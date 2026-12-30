"""Tests of everybranch.py: python -m unittest test_everybranch. No game, no compiler."""

import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import everybranch  # noqa: E402
import leftout  # noqa: E402
import samewords  # noqa: E402

FILE = "src/core/a.cpp"
KNOWN = {("", "defined ON"): True, ("", "defined OFF"): False, ("", "defined ALSO_OFF"): False}
OLD = """void
F(int a, int b)
{
	Move(a);
#ifdef OFF
	if(a == 3){
		Turn(a, b);
		Stop(b);
	}
#else
	Wait(a);
#endif
	End(b);
}
"""
# words in the old order, the branch taken into a helper
WORDS = """#ifdef OFF
static void
TurnAndStop(int a, int b)
{
	if(a == 3){
		Turn(a, b);
		Stop(b);
	}
}
#endif

void
F(int a, int b)
{
	Move(a);
#ifdef OFF
	TurnAndStop(a, b);
#else
	Wait(a);
#endif
	End(b);
}
"""
# a guard: other words, the same logic
LOGIC = WORDS.replace("	if(a == 3){\n		Turn(a, b);\n		Stop(b);\n	}\n", "	if(a != 3)\n		return;\n	Turn(a, b);\n	Stop(b);\n")
FAULTS = {
    "a constant": ("== 3", "== 4", "!= 3", "!= 4"),
    "arguments swapped": ("Turn(a, b)", "Turn(b, a)"),
    "a statement dropped": ("\tStop(b);\n", ""),
    "an operator": ("a == 3", "a >= 3", "a != 3", "a < 3"),
    "the condition turned": ("a == 3", "a != 3", "a != 3", "a == 3"),
    "another call": ("Stop(b)", "Halt(b)"),
    "two calls in the other order": ("Turn(a, b);\n", "Stop(b);\n", "Stop(b);\n", "Turn(a, b);\n"),
    "arguments of the helper swapped": ("\tTurnAndStop(a, b)", "\tTurnAndStop(b, a)"),
    "the helper is not called": ("\tTurnAndStop(a, b);\n", ""),
    "out of the branch into played code": ("#ifdef OFF\n\tTurnAndStop(a, b);\n", "\tTurnAndStop(a, b);\n#ifdef OFF\n"),
    "out of played code into the branch": ("#ifdef OFF\n\tTurnAndStop", "#ifdef OFF\n\tWait(a);\n\tTurnAndStop"),
    "the #if around the call turned": ("#ifdef OFF\n\tTurnAndStop", "#ifndef OFF\n\tTurnAndStop"),
    "another #if around the call": ("#ifdef OFF\n\tTurnAndStop", "#ifdef ALSO_OFF\n\tTurnAndStop"),
}


# two conditions, one bracket: no reader of the whole text gets through
SHARED = OLD.replace("""#ifdef OFF
	if(a == 3){
		Turn(a, b);
		Stop(b);
	}
#else
	Wait(a);
#endif
""", """#ifdef OFF
	if(a == 3 && b){
#else
	if(a == 3){
#endif
		Turn(a, b);
		if(b > 2)
			Stop(b);
	}
""")
SHARED_NEW = "static void\nTurnAndStop(int a, int b)\n{\n\tTurn(a, b);\n\tif(b > 2)\n\t\tStop(b);\n}\n\n" + SHARED.replace("\t\tTurn(a, b);\n\t\tif(b > 2)\n\t\t\tStop(b);\n", "\t\tTurnAndStop(a, b);\n")


class SharedBracket(unittest.TestCase):
    def ask(self, new, old=SHARED):
        import logic
        texts = {FILE: (old, new)}
        with mock.patch.object(samewords, "texts_of", lambda *a: texts), mock.patch.object(leftout, "table", lambda: dict(KNOWN)):
            return everybranch.by_logic_alone([FILE], "HEAD", None, logic.check([FILE], "HEAD", None, texts_of=texts))

    def test_each_version_by_itself(self):
        import logic
        self.assertIn("cannot be read", logic.check([FILE], "HEAD", None, texts_of={FILE: (SHARED, SHARED_NEW)})[0])
        self.assertEqual([], self.ask(SHARED_NEW))
        for a, b in (("b > 2", "b > 3"), ("Turn(a, b);", "Turn(b, a);"), ("\t\tTurnAndStop(a, b);", "\t\tTurnAndStop(b, a);"), ("a == 3 && b", "a == 4 && b"), ("a == 3 && b", "a == 3 || b"),
                     ("if(a == 3){", "if(a == 4){"), ("#ifdef", "#ifndef"), ("\t\tTurnAndStop(a, b);\n", ""), ("\tEnd(b);", "\tEnd(a);"), ("ifdef OFF", "ifdef ALSO_OFF")):
            self.assertIn(a, SHARED_NEW)
            self.assertTrue(self.ask(SHARED_NEW.replace(a, b, 1)), (a, b))

    def test_what_logic_py_has_found_stays(self):
        with mock.patch.object(everybranch, "by_logic", lambda *a: []), mock.patch.object(samewords, "has_settings", lambda *a: True), mock.patch.object(samewords, "texts_of", lambda *a: {}):
            self.assertEqual([], everybranch.by_logic_alone([FILE], "HEAD", None, ["x: cannot be read: ends early"]))
            for odd in (["x: another value"], ["x: cannot be read: ends early", "y: another value"]):
                self.assertEqual(odd, everybranch.by_logic_alone([FILE], "HEAD", None, odd))
        with mock.patch.object(samewords, "has_settings", lambda *a: False):
            self.assertEqual(["x: cannot be read"], everybranch.by_logic_alone([FILE], "HEAD", None, ["x: cannot be read"]))


def planted(text, fault):
    way = FAULTS[fault]
    if fault == "two calls in the other order":
        i, j = text.index("Turn(a, b);"), text.index("Stop(b);")
        return text[:i] + "Stop(b);" + text[i + 11:j] + "Turn(a, b);" + text[j + 8:]
    for old, new in zip(way[::2], way[1::2]):
        if old in text:
            return text.replace(old, new, 1)
    raise AssertionError("no place for " + fault)


class Base(unittest.TestCase):
    def ask(self, new, old=OLD, recipe="E"):
        with mock.patch.object(samewords, "texts_of", lambda *a: {FILE: (old, new)}), mock.patch.object(leftout, "table", lambda: KNOWN):
            return everybranch.check([FILE], "old", "new", recipe)


class Accepted(Base):
    def test_the_same_words(self):
        self.assertEqual(([], "samewords.py"), self.ask(WORDS))

    def test_the_same_logic_in_every_combination(self):
        self.assertEqual(([], "logic.py"), self.ask(LOGIC))

    def test_with_crlf(self):
        self.assertEqual(([], "samewords.py"), self.ask(WORDS.replace("\n", "\r\n")))


class Planted(Base):
    def test_every_fault_is_refused_both_ways(self):
        for good in (WORDS, LOGIC):
            for fault in FAULTS:
                with self.subTest(fault=fault, way="words" if good is WORDS else "logic"):
                    bad = planted(good, fault)
                    self.assertNotEqual(good, bad)
                    self.assertTrue(self.ask(bad)[0], bad)

    def test_a_function_that_only_the_other_branch_has_is_gone(self):
        old = OLD + "\n#ifdef OFF\nvoid\nG(int a)\n{\n	Turn(a, a);\n}\n#endif\n"
        self.assertTrue(self.ask(LOGIC, old)[0])

    def test_something_outside_functions(self):
        for good in (WORDS, LOGIC):
            old, new = ("#ifdef OFF\nint gSpeed = %d;\n#endif\n" % n + t for n, t in ((3, OLD), (4, good)))
            self.assertTrue(self.ask(new, old)[0])

    def test_a_split_and_too_many_conditions(self):
        self.assertTrue(self.ask(WORDS, recipe="S")[0])
        with mock.patch.object(everybranch, "MOST", 1):
            self.assertIn("more than 1", self.ask(LOGIC)[0][-1])


class Parts(unittest.TestCase):
    def test_atoms(self):
        self.assertEqual({"defined A", "defined B"}, everybranch.atoms("defined A && !defined B"))
        self.assertEqual({"defined A"}, everybranch.atoms("!defined A"))
        self.assertEqual({"VERSION > 1"}, everybranch.atoms("VERSION > 1"))

    def test_conditions_only_around_or_in_what_changed(self):
        other = "#ifdef ALSO_OFF\nvoid\nH()\n{\n	End(1);\n}\n#endif\n"
        self.assertEqual({"defined OFF"}, everybranch.conditions((OLD + other, WORDS + other)))

    def test_resolved_keeps_the_line_numbers(self):
        for off in (False, True):
            text = everybranch.resolved(FILE, OLD, {("", "defined OFF"): off})
            self.assertEqual(OLD.count("\n"), text.count("\n"))
            self.assertEqual((off, not off), ("Turn" in text, "Wait" in text))
            self.assertNotIn("#", text)


BEFORE = """#define WITH_PADS
#include "common.h"
#include "Pad.h"
#include "World.h"

#ifdef OFF
#define SPEED 3
#undef SLOW
int nLast = 0;
static const float aTurn[2] = { 1.0f, 2.0f };
CVector vecAt(1.0f, 0.0f, 0.0f);

static int
Half(int a)
{
	return a / 2;
}

void
Go(int a)
{
	nLast = Half(a) * SPEED;
	Turn(vecAt, a);
}

void
Stop(void)
{
	Turn(vecAt, 0);
	Wait(nLast);
}
#endif
"""
HEAD = BEFORE[:BEFORE.index("int nLast")]
AFTER = BEFORE[:BEFORE.index("static int\n")] + BEFORE[BEFORE.index("void\nStop"):]
MOVED = HEAD + "extern int nLast;\nextern CVector vecAt;\n\n" + BEFORE[BEFORE.index("static int\n"):BEFORE.index("void\nStop")] + "#endif\n"
MOVE_FAULTS = {  # what stands in the new file, what somebody might write by mistake
    "an include is missing": ('#include "Pad.h"\n', ""),
    "the includes are in another order": ('#include "Pad.h"\n#include "World.h"\n', '#include "World.h"\n#include "Pad.h"\n'),
    "a macro that a header may ask for is missing": ("#define WITH_PADS\n", ""),
    "a macro is missing": ("#define SPEED 3\n", ""),
    "a macro has another value": ("SPEED 3", "SPEED 4"),
    "an #undef is missing": ("#undef SLOW\n", ""),
    "an extern is missing": ("extern int nLast;\n", ""),
    "an extern has another type": ("extern int nLast", "extern float nLast"),
    "an extern is a pointer": ("extern int nLast", "extern int *nLast"),
    "an extern of a constructed variable has another type": ("extern CVector vecAt", "extern CVector2D vecAt"),
    "an extern that the original does not have": ("extern int nLast;", "extern int nLast;\nextern int nMore;"),
    "the variable is defined twice": ("extern int nLast;", "int nLast = 0;"),
    "another value": ("a / 2", "a / 3"),
    "a statement is gone": ("\tTurn(vecAt, a);\n", ""),
    "a helper is gone": ("static int\nHalf(int a)\n{\n\treturn a / 2;\n}\n", ""),
    "another #if": ("#ifdef OFF", "#ifndef OFF"),
    "no #if": ("#ifdef OFF\n", "#ifdef OFF\n#endif\n#if 1\n"),
    "a macro after its use": ("#define SPEED 3\n#undef SLOW\n", "#undef SLOW\n#define SPEED 3\n"),
    "a function above what it uses": (MOVED[MOVED.index("static int\n"):MOVED.index("#endif")],
                                      MOVED[MOVED.index("void\nGo"):MOVED.index("#endif")] + MOVED[MOVED.index("static int\n"):MOVED.index("void\nGo")]),
}


class Moves(unittest.TestCase):
    """A pure move of lines that the played build leaves out: nothing else looks at them."""
    def setUp(self):
        on = [mock.patch.object(everybranch, "MOVES", True), mock.patch.object(everybranch.splits, "NEW_LINES", True)]
        for p in on:
            p.start()
            self.addCleanup(p.stop)

    def test_it_is_off(self):
        """until the owner has decided"""
        with mock.patch.object(everybranch, "MOVES", False):
            self.assertIn("needs the same machine code", self.ask()[0][0])
        with open(everybranch.__file__.replace(".pyc", ".py"), encoding="utf-8") as f:
            self.assertIn("\nMOVES = False", f.read())

    def ask(self, after=AFTER, moved=MOVED, more=()):
        texts = {"src/core/a.cpp": after, "src/core/b.cpp": moved}
        texts.update(more)

        def git(*args):
            return BEFORE if args[-1] == "BASE:src/core/a.cpp" else None
        with mock.patch.object(everybranch.guard, "git", git), mock.patch.object(everybranch.splits, "text_of", lambda f, tip: texts[f]):
            return everybranch.check(sorted(texts), "BASE", None, "S")

    def test_a_right_one(self):
        self.assertEqual(([], "splits.py"), self.ask())

    def test_planted_faults(self):
        for name, (right, wrong) in sorted(MOVE_FAULTS.items()):
            self.assertEqual(1, MOVED.count(right), name)
            self.assertTrue(self.ask(moved=MOVED.replace(right, wrong))[0], name)

    def test_faults_in_what_stays(self):
        for name, right, wrong in (("an include is gone", '#include "Pad.h"\n', ""), ("a variable is gone", "int nLast = 0;\n", "extern int nLast;\n"),
                                   ("another value", "int nLast = 0", "int nLast = 1"), ("a statement is gone", "\tWait(nLast);\n", ""),
                                   ("a constant is gone", "static const float aTurn[2] = { 1.0f, 2.0f };\n", ""),
                                   ("set up in another order", "int nLast = 0;\n", ""),
                                   ("the function is still there", "void\nStop", "void\nGo(int a)\n{\n\tnLast = 1;\n}\n\nvoid\nStop")):
            self.assertEqual(1, AFTER.count(right), name)
            after = AFTER.replace(right, wrong)
            if name == "set up in another order":
                after = after.replace("CVector vecAt(1.0f, 0.0f, 0.0f);\n", "CVector vecAt(1.0f, 0.0f, 0.0f);\nint nLast = 0;\n")
            self.assertTrue(self.ask(after=after)[0], name)

    def test_a_name_that_is_defined_further_down(self):
        """crossplatform.cpp calls realpath() of the system, and defines one of its own below that."""
        user, own = "void\nFind(void)\n{\n\tReal(1);\n}\n", "int\nReal(int a)\n{\n\treturn a;\n}\n"
        head = '#include "common.h"\n\n'
        ask = lambda old: everybranch.moved_whole(old, {"a.cpp": head + user, "b.cpp": head + own}, "")  # noqa: E731
        self.assertEqual([], ask(head + user + own))
        self.assertIn("Real is not declared", ask(head + own + user)[0])  # planted: there it was the file's own one
        self.assertIn("Real is not declared", ask(head + own.replace("int\n", "static int\n", 1) + user)[0])

    def test_the_value_of_a_variable_is_no_declaration(self):
        """glfw.cpp: `static RwBool ForegroundApp = TRUE;` does not declare TRUE."""
        head, one = '#include "common.h"\n\n', "void\nOne(void)\n{\n\tApp = TRUE;\n}\n"
        two = "void\nTwo(void)\n{\n\tOther = TRUE;\n}\n"
        ask = lambda var, rest: everybranch.moved_whole(head + var + one + two, {"a.cpp": head + var + one, "b.cpp": head + rest + two}, "")  # noqa: E731
        self.assertEqual([], ask("static RwBool App = TRUE;\n", ""))
        self.assertIn("Other is not declared", ask("static RwBool App = TRUE;\nstatic RwBool Other = FALSE;\n", "")[0])
        self.assertIn("TRUE is not declared", ask("#define TRUE 1\nstatic RwBool App = TRUE;\n", "")[0])
        self.assertIn("TRUE is not declared", ask("enum { FALSE, TRUE };\nstatic RwBool App = TRUE;\n", "")[0])

    def test_an_undef_that_says_nothing(self):
        head, two = '#include "common.h"\n\n', "#define TWICE(a) ((a) * 2)\nint\nOne(int a)\n{\n\treturn TWICE(a);\n}\n#undef TWICE\n"
        three, uses_it = "int\nThree(void)\n{\n\treturn 3;\n}\n", "int\nThree(void)\n{\n\treturn TWICE(3);\n}\n"
        ask = lambda old, one, other: everybranch.moved_whole(old, {"a.cpp": one, "b.cpp": other}, "")  # noqa: E731
        self.assertEqual([], ask(head + two + three, head + two, head + three))
        self.assertTrue(ask(head + two + uses_it, head + two, head + uses_it))  # planted: it means another TWICE
        self.assertTrue(ask(head + two + three, head + two.replace("#undef TWICE\n", ""), head + three))  # the file with the macro keeps it
        self.assertTrue(ask(head + "#undef TWICE\n" + three + two, head + two, head + three))  # that of a header
        late = head + two + '#include "late.h"\n' + three
        self.assertTrue(ask(late, head + two + '#include "late.h"\n', head + '#include "late.h"\n' + three))  # a header sees it

    def test_a_table_of_texts(self):
        old = "const char *aNames[][MAX] = { { \"a, b\", \"c\" } };\n"
        item = lambda t: everybranch.splits.items(t)[0]  # noqa: E731
        was = everybranch.as_extern(item(old))
        self.assertEqual("aNames", was[0][0])
        self.assertEqual(was, everybranch.as_extern(item("extern const char *aNames[][MAX];\n")))
        for wrong in ("extern char *aNames[][MAX];\n", "extern const char *aNames[][MIN];\n", "extern const char **aNames[][MAX];\n", "extern const char *aName[][MAX];\n"):
            self.assertNotEqual(was, everybranch.as_extern(item(wrong)), wrong)

    def test_a_new_line_that_declares_a_function(self):
        """splits.new_prototypes() compares that line."""
        after = AFTER.replace("\tWait(nLast);\n", "\tWait(nLast);\n\tGo(1);\n")
        before = BEFORE.replace("\tWait(nLast);\n", "\tWait(nLast);\n\tGo(1);\n")
        for line, right in (("void Go(int a);\n", True), ("void Go(float a);\n", False), ("", False)):
            with mock.patch.object(sys.modules[__name__], "BEFORE", before), mock.patch.object(everybranch.splits.name_is_taken, "__defaults__", (None, lambda *a: {}, lambda n: {})):
                self.assertEqual(right, not self.ask(after=after.replace("void\nStop", line + "\nvoid\nStop"))[0], line)

    def test_only_from_one_file_to_new_ones(self):
        self.assertTrue(self.ask(more={"src/core/c.cpp": MOVED})[0])  # the functions are there twice


if __name__ == "__main__":
    unittest.main()
