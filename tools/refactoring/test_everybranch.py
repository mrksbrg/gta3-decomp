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


if __name__ == "__main__":
    unittest.main()
