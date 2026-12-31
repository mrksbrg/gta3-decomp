#!/usr/bin/env python
"""Tests of sameif.py: a new struct or table stands under the #if of all that use it. No compiler."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sameif  # noqa: E402

OLD = """#include "common.h"
#ifdef PC
static void
Choose(eAction action, int k)
{
}
#endif

static void
Always(int k)
{
}
"""
STRUCT = "struct tOrder\n{\n\teAction action;\n\tint k;\n};\n\n"
USED = OLD.replace("Choose(eAction action, int k)", "Choose(const tOrder &order)")


class SameIf(unittest.TestCase):
    def ask(self, new, old=OLD):
        return sameif.problems(old, new)

    def test_struct(self):
        good = USED.replace("#ifdef PC\n", "#ifdef PC\n" + STRUCT)
        self.assertEqual([], self.ask(good))
        self.assertEqual([], self.ask(good.replace("\n", "\r\n")))
        bad = USED.replace("#ifdef PC\n", STRUCT + "#ifdef PC\n")
        self.assertIn("line 2: `tOrder` stands outside the `#ifdef PC`", self.ask(bad)[0])
        self.assertTrue(self.ask(USED.replace("#ifdef PC\n", "#ifdef MAC\n" + STRUCT.rstrip("\n") + "\n#endif\n#ifdef PC\n").replace("#ifdef MAC\n", "").replace("};\n#endif\n", "};\n")))

    def test_used_outside_too(self):
        both = USED.replace("Always(int k)", "Always(const tOrder &order)")
        self.assertEqual([], self.ask(both.replace("#ifdef PC\n", STRUCT + "#ifdef PC\n")))

    def test_else_is_another_place(self):
        old = OLD.replace("#endif", "#else\nstatic void\nOther(int k)\n{\n}\n#endif")
        new = old.replace("Other(int k)", "Other(const tOrder &order)")
        self.assertEqual([], self.ask(new.replace("#else\n", "#else\n" + STRUCT), old))
        self.assertTrue(self.ask(new.replace("#ifdef PC\n", STRUCT + "#ifdef PC\n"), old))

    def test_two_levels(self):
        new = USED.replace("#ifdef PC\n", "#ifdef PC\n#if A\n").replace("}\n#endif", "}\n#endif\n#endif", 1)
        self.assertEqual([], self.ask(new.replace("#if A\n", "#if A\n" + STRUCT)))
        self.assertIn("`#if A`", self.ask(new.replace("#if A\n", STRUCT + "#if A\n"))[0])
        self.assertIn("`#ifdef PC`", self.ask(new.replace("#ifdef PC\n", STRUCT + "#ifdef PC\n"))[0])

    def test_table(self):
        old = OLD.replace("{\n}", "{\n\tint n = k;\n}", 1)
        table = "static const int aRows[] = {\n\t1,\n\t2,\n};\n\n"
        new = old.replace("int n = k;", "int n = aRows[k];")
        self.assertEqual([], self.ask(new.replace("#ifdef PC\n", "#ifdef PC\n" + table), old))
        self.assertTrue(self.ask(new.replace("#ifdef PC\n", table + "#ifdef PC\n"), old))

    def test_what_was_there_stays(self):
        old = USED.replace("#ifdef PC\n", STRUCT + "#ifdef PC\n")
        self.assertEqual([], self.ask(old.replace("Always(int k)", "Always(int n)"), old))

    def test_not_used_or_only_announced(self):
        self.assertEqual([], self.ask(OLD.replace("#ifdef PC\n", STRUCT + "#ifdef PC\n")))
        self.assertEqual([], self.ask(USED.replace("#ifdef PC\n", "struct tOrder;\n#ifdef PC\n")))


RUN = """#include "common.h"
int
main(void)
{
#ifdef PS2_MENU
	Stop();
#else
	Restart();
	first = false;
#endif
	End();
}
"""
HELPER = "static void\nRestartAfterGame(void)\n{\n\tRestart();\n\tfirst = false;\n}\n"
CALLS = RUN.replace("\tRestart();\n\tfirst = false;\n", "\tRestartAfterGame();\n")


class Function(unittest.TestCase):
    """84b0650ab in glfw.cpp: with PS2_MENU on, the names in the new function don't exist"""
    def ask(self, helper, new=CALLS, old=RUN):
        return sameif.problems(old, new.replace("int\nmain", helper + "\nint\nmain"))

    def test_out_of_an_else(self):
        self.assertIn("line 2: `RestartAfterGame` stands outside the `#ifndef PS2_MENU`", self.ask(HELPER)[0])
        self.assertTrue(self.ask(HELPER.replace("\n", "\r\n"), CALLS))
        self.assertTrue(self.ask(HELPER.replace("static void\n", "static void ")))
        self.assertTrue(self.ask(HELPER.replace("static void\nRestart", "static const char *\nRestart")))
        self.assertTrue(self.ask(HELPER.replace("(void)\n{", "(int a,\n\tint b)\n{", 1)))
        self.assertTrue(self.ask("#ifdef OTHER\nint k;\n#endif\n" + HELPER))

    def test_under_the_same_condition(self):
        for first in ("#ifndef PS2_MENU", "#if !defined(PS2_MENU)", "#  ifndef PS2_MENU", "#if !defined PS2_MENU"):
            self.assertEqual([], self.ask(first + "\n" + HELPER + "#endif\n"), first)
        self.assertEqual([], self.ask("#ifdef PS2_MENU\nint k;\n#else\n" + HELPER + "#endif\n"))

    def test_out_of_the_first_half(self):
        new = RUN.replace("\tStop();", "\tRestartAfterGame();")
        self.assertIn("`#ifdef PS2_MENU`", self.ask(HELPER, new)[0])
        self.assertEqual([], self.ask("#if defined(PS2_MENU)\n" + HELPER + "#endif\n", new))

    def test_half_of_the_conditions(self):
        new = CALLS.replace("\tRestartAfterGame();", "#if A > 1\n\tRestartAfterGame();\n#endif")
        self.assertIn("`#if A > 1`", self.ask("#ifndef PS2_MENU\n" + HELPER + "#endif\n", new)[0])

    def test_used_outside_too(self):
        self.assertEqual([], self.ask(HELPER, CALLS.replace("\tEnd();", "\tRestartAfterGame();")))
        self.assertEqual([], self.ask(HELPER, CALLS.replace("\tStop();", "\tRestartAfterGame();")))

    def test_only_what_is_new(self):
        old = RUN.replace("int\nmain", HELPER + "\nint\nmain")
        self.assertEqual([], sameif.problems(old, CALLS.replace("int\nmain", HELPER + "\nint\nmain")))
        self.assertEqual([], self.ask("static void RestartAfterGame(void);\n"))


if __name__ == "__main__":
    unittest.main()
