"""Tests of putback.py: python tools/refactoring/test_putback.py"""
import concurrent.futures
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import identical  # noqa: E402
import putback  # noqa: E402

FILE = "src/core/World.cpp"
OLD = '''#include "common.h"
extern int gA, gB;
int First(int);
void Second(int);
void Third(int*);

void
Work(int *p, float f)
{
	int n = gA;
	First(n);
	if(p[0] > 3 && f < 2.0f){
		p[1] = First(p[0]) + n;
		Second(p[1]);
#ifdef VC_PED_PORTS
		Third(p);
#endif
		gB = p[2] * 5;
		Third(p);
	}
	Second(gB);
}
'''
BLOCK = OLD[OLD.index("\t\tp[1] = First"):OLD.index("\t}\n\tSecond(gB)")]
HELPER = "static void\nDoIt(int *p, int n)\n{\n" + BLOCK.replace("\n\t\t", "\n\t")[1:] + "}\n\n"
NEW = OLD.replace(BLOCK, "\t\tDoIt(p, n);\n").replace("void\nWork(", HELPER + "void\nWork(")


def compiler():
    try:
        return identical.Compiler() if identical.machine.WINDOWS else None
    except RuntimeError:
        return None


@unittest.skipUnless(compiler(), "no Windows build here")
class PutBack(unittest.TestCase):
    def go(self, new, old=OLD):
        a = putback.commit_with("HEAD", {FILE: old})
        return putback.check(compiler(), a, putback.commit_with(a, {FILE: new}))

    def change(self, was, now):
        self.assertEqual(NEW.count(was), 1, was)
        return NEW.replace(was, now)

    def test_a_right_step(self):
        said = self.go(NEW)
        self.assertIn("DoIt put back, with", said)
        self.assertIn("not the played build", said)

    def test_wrong_steps(self):
        port = "#ifdef VC_PED_PORTS\n\tThird(p);\n#endif\n"
        wrong = {
            "a line went past an #if block": self.change("\tSecond(p[1]);\n" + port, port + "\tSecond(p[1]);\n"),
            "the block stayed behind in the caller": self.change(port, "").replace("\t\tDoIt(p, n);\n", "\t\tDoIt(p, n);\n" + port),
            "the block is gone": self.change(port, ""),
            "another order of two calls": self.change("\tgB = p[2] * 5;\n\tThird(p);\n", "\tThird(p);\n\tgB = p[2] * 5;\n"),
            "a value read later": self.change("DoIt(p, n);", "DoIt(p, gA);"),
            "a value read earlier": self.change("\tint n = gA;\n", "\tint n = gA, late = p[2];\n").replace("DoIt(p, n);", "DoIt(p, n, late);")
            .replace("DoIt(int *p, int n)", "DoIt(int *p, int n, int late)").replace("gB = p[2] * 5", "gB = late * 5"),
            "another number": self.change("p[2] * 5", "p[2] * 6"),
            "another operator": self.change("p[0] > 3", "p[0] >= 3"),
            "called twice": self.change("DoIt(p, n);", "DoIt(p, n); DoIt(p, n);"),
            "called too late": self.change("\t\tDoIt(p, n);\n\t}\n\tSecond(gB);", "\t}\n\tSecond(gB);\n\tif(p[0] > 3 && f < 2.0f) DoIt(p, n);"),
        }
        self.all_refused(wrong)

    def test_an_assert_that_names_its_function(self):
        """A helper that takes an assert along changes the text that the assert prints, and nothing else."""
        old = OLD.replace("\tint n = gA;\n", "\tint n = gA;\n\tassert(p != nil);\n", 1)
        self.assertNotEqual(old, OLD)
        helper = "static void\nLook(int *p)\n{\n\tassert(p != nil);\n}\n\n"
        at = [f.start for f in putback.cppscan.functions(old) if "int n = gA;" in f.text][0]
        rows = old.replace("\tassert(p != nil);\n", "\tLook(p);\n").split("\n")
        new = "\n".join(rows[:at - 1]) + "\n" + helper + "\n".join(rows[at - 1:])

        def go(text, recipe="C"):
            a = putback.commit_with("HEAD", {FILE: old})
            return putback.without_names(compiler(), a, putback.commit_with(a, {FILE: text}), recipe)
        with self.assertRaisesRegex(identical.Refused, "not the same code"):
            self.go(new, old)
        self.assertIn("without the function's name", go(new))
        for wrong in (new.replace("assert(p != nil)", "assert(p == nil)"), new.replace("\tLook(p);\n", ""), new.replace("p[2] * 5", "p[2] * 6")):
            with self.assertRaisesRegex(identical.Refused, "not the same code"):
                go(wrong)

    def test_helpers_on_both_sides(self):
        """Recipe D gives work to a helper that was there already: check() cannot put that one back, on_both_sides() can."""
        small = "static bool\nIsBig(int *p, int n)\n{\n\treturn p[n] > 3 && p[n] < 90 && p[n+1] != 7;\n}\n\n"
        same = "p[0] > 3 && p[0] < 90 && p[0+1] != 7"
        old = small + OLD.replace("p[0] > 3", same)
        old = old.replace("\tSecond(gB);\n}", "\tif(IsBig(p, 2))\n\t\tThird(p);\n\tSecond(gB);\n}")
        self.assertIn("if(IsBig(p, 2))", old)

        def go(text, recipe="D"):
            a = putback.commit_with("HEAD", {FILE: old})
            with mock.patch.object(putback, "problems", lambda *x, **k: []):
                return putback.on_both_sides(compiler(), a, putback.commit_with(a, {FILE: text}), recipe)
        new = old.replace(same, "IsBig(p, 0)")
        self.assertNotEqual(new, old)
        with self.assertRaises(identical.Refused):
            self.go(new, old)
        self.assertIn("put back on both sides", go(new))
        for wrong, recipe in ((new.replace("IsBig(p, 0)", "IsBig(p, 1)"), "D"), (new.replace("p[n] < 90", "p[n] <= 90"), "D"), (new.replace("IsBig(p, 0)", "!IsBig(p, 0)"), "D"), (new, "A")):
            with self.assertRaises(identical.Refused):
                go(wrong, recipe)

    def all_refused(self, wrong, says=""):
        def one(text):
            try:
                return "accepted: " + self.go(text)
            except identical.Refused as e:
                return str(e)
        with concurrent.futures.ThreadPoolExecutor(3) as pool:
            for name, said in zip(wrong, pool.map(one, wrong.values())):
                with self.subTest(name):
                    self.assertNotIn("accepted: ", said)
                    self.assertIn(says, said)

    def test_a_helper_that_stays_a_call(self):
        self.all_refused({"it calls itself": self.change("\tThird(p);\n}", "\tThird(p);\n\tif(n == 77) DoIt(p, n);\n}")}, "not the same code")

    def test_lines_that_this_build_switches_off(self):
        """The case of DrawMissionTitle: the helper holds an #ifdef and its #else, and only one of them is played."""
        port, both = "#ifdef VC_PED_PORTS\n\tThird(p);\n#endif\n", "#ifdef VC_PED_PORTS\n\tThird(p);\n\tgA = p[3];\n#else\n\tSecond(p[4]);\n#endif\n"
        old = OLD.replace(port.replace("\t", "\t\t"), both.replace("\t", "\t\t"))
        new = NEW.replace(port, both)
        self.assertIn("the same with 1 other settings of VC_PED_PORTS", self.go(new, old))
        fault = lambda a, b: new.replace(both, both.replace(a, b))  # noqa: E731
        with concurrent.futures.ThreadPoolExecutor(3) as pool:
            for text in (fault("p[3]", "p[2]"), fault("gA", "gB"), fault("\tThird(p);\n\tgA = p[3];\n", "\tgA = p[3];\n\tThird(p);\n"),
                         fault("\tgA = p[3];\n", ""), fault("p[4]", "p[5]"), fault("ifdef", "ifndef")):
                self.assertNotEqual(text, new)
                pool.submit(self.assertRaises, identical.Refused, self.go, text, old).result()

    def test_strictly(self):
        """What a person would have to read is no evidence for a step."""
        port = "#ifdef VC_PED_PORTS\n\tThird(p);\n#endif\n"
        for lines, says in ((port.replace("Third(p)", "NotDeclared(p)"), "that setting proves nothing"),
                            ("#if 0\n\tThird(p);\n#endif\n", "nothing is known of it")):
            old = OLD.replace(port.replace("\t", "\t\t"), lines.replace("\t", "\t\t"))
            with self.subTest(says):
                a = putback.commit_with("HEAD", {FILE: old})
                b = putback.commit_with(a, {FILE: NEW.replace(port, lines)})
                self.assertIn("put back", putback.check(compiler(), a, b, False))
                with self.assertRaises(identical.Refused) as e:
                    putback.check(compiler(), a, b)
                self.assertIn(says, str(e.exception))

    def test_what_it_cannot_judge(self):
        self.all_refused({"no new function": OLD.replace("p[2] * 5", "5 * p[2]"), "not static": NEW.replace("static void\nDoIt", "void\nDoIt")}, "new ")


class InTwo(unittest.TestCase):
    """The commit between, for a step that puts its new functions into a new file. No compiler needed."""
    WORLD, NEW_FILE = "src/core/World.cpp", "src/core/WorldMore.cpp"
    MORE = '#include "common.h"\n\nvoid\nCWorld::DoIt(int *p)\n{\n\tp[1] = 2;\n}\n'

    def test_it(self):
        old = OLD.replace("Work(", "CWorld::Work(")
        a = putback.commit_with("HEAD", {FILE: old})
        new = old.replace("\tint n = gA;\n", "\tint n = gA;\n\tDoIt(p);\n")
        b = putback.commit_with(a, {FILE: new, self.NEW_FILE: self.MORE})
        m = putback.in_two(a, b, [FILE, self.NEW_FILE])
        self.assertEqual(putback.text_of(m, FILE).split(), new.replace("void\nCWorld::Work", self.MORE.split("\n", 2)[2] + "\nvoid\nCWorld::Work").split())
        self.assertEqual(putback.guard.git("diff", "--name-only", a, m).split(), [FILE])
        with self.assertRaises(identical.Refused):
            putback.in_two(a, putback.commit_with(a, {FILE: old, self.NEW_FILE: self.MORE}), [FILE, self.NEW_FILE])

    def test_marked(self):
        text, names = putback.marked("void\nA::f()\n{\n}\n", "bool\nA::g(int n)\n{\n\treturn n;\n}\n\nvoid\nA::f()\n{\n\treturn A::g(1);\n}\n")
        self.assertEqual((text.count("__forceinline bool\nA::g(int n)"), text.count("__forceinline"), names), (1, 1, ["A::g"]))
        with self.assertRaises(identical.Refused):
            putback.marked("void\nf()\n{\n}\n", "int\ng(int n)\n{\n\treturn n;\n}\n\nvoid\nf()\n{\n}\n")


if __name__ == "__main__":
    unittest.main()
