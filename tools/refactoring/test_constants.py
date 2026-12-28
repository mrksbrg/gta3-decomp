#!/usr/bin/env python
"""Tests of constants.py: a table of constants against the old switch, with planted faults. The program needs the compiler of the played build."""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constants  # noqa: E402
import machine  # noqa: E402

START = """#include "types.h"
#include "ValueTable.h"
enum eEvent { EVENT_A, EVENT_B, EVENT_C = 700, EVENT_D };
enum eCrime { CRIME_NONE, CRIME_X, CRIME_Y };
struct Wanted { int level; int chaos; void Clear(void); };
static int gSpecial;
static int gBits;

"""
OLD = START.replace('#include "ValueTable.h"\n', "") + """eCrime
CrimeOf(eEvent event)
{
	switch(event){
	case EVENT_A:
	case EVENT_C: return CRIME_X;
	case EVENT_B: return CRIME_Y;	// a remark
	default: break;
	}
	return CRIME_NONE;
}

static void
SetChaos(Wanted *w, short level)
{
	w->Clear();
	switch(level){
	case 0:
		w->chaos = 5;
		break;
	case 1:
		w->chaos = 0x3C;
		break;
	}
	w->Clear();
}
"""
NEW = START + """static const ValueRow<eEvent, eCrime> CrimesOfEvents[] = {
	{ EVENT_A, CRIME_X },
	{ EVENT_C, CRIME_X },
	{ EVENT_B, CRIME_Y },	// a remark
};

eCrime
CrimeOf(eEvent event)
{
	return FindValue<eEvent, eCrime>(CrimesOfEvents, event, CRIME_NONE);
}

static const ValueRow<short, int> ChaosOfLevels[] = {
	{ 0, 5 },
	{ 1, 0x3C },
};

static void
SetChaos(Wanted *w, short level)
{
	w->Clear();
	w->chaos = FindValue<short, int>(ChaosOfLevels, level, w->chaos);
	w->Clear();
}
"""
# the texts show these
FAULTS = (("{ EVENT_A, CRIME_X }", "{ EVENT_A, CRIME_Y }"), ("{ EVENT_A, CRIME_X }", "{ EVENT_D, CRIME_X }"), ("\t{ EVENT_C, CRIME_X },\n", ""), ("{ EVENT_C, CRIME_X },", "{ EVENT_C, CRIME_X },\n\t{ EVENT_D, CRIME_X },"),
          ("{ EVENT_C, CRIME_X },", "{ EVENT_C, CRIME_X },\n\t{ EVENT_C, CRIME_X },"), ("event, CRIME_NONE)", "event, CRIME_X)"), ("0x3C", "60"), ("static int gBits;", "static int gBits = 1;"),
          ("\tw->Clear();\n\tw->chaos", "\tw->chaos"), ("\tw->chaos = FindValue<short, int>(ChaosOfLevels, level, w->chaos);\n\tw->Clear();", "\tw->Clear();\n\tw->chaos = FindValue<short, int>(ChaosOfLevels, level, w->chaos);"),
          ("(CrimesOfEvents, event", "(ChaosOfLevels, event"), ("static void\nSetChaos", "static int gMore;\nstatic void\nSetChaos"))
# only the program shows these
QUIET = (("(ChaosOfLevels, level, w->chaos)", "(ChaosOfLevels, w->level, w->chaos)"), ("(ChaosOfLevels, level, w->chaos)", "(ChaosOfLevels, level, w->chaos) + 1"), ("w->chaos = Find", "w->chaos += Find"), ("(ChaosOfLevels, level, w->chaos)", "(ChaosOfLevels, level, 0)"), ("(ChaosOfLevels, level", "(ChaosOfLevels, -level"),
         ("event, CRIME_NONE)", "event == EVENT_D ? EVENT_A : event, CRIME_NONE)"), ("ValueRow<short, int> ChaosOfLevels", "ValueRow<unsigned char, int> ChaosOfLevels", "FindValue<short, int>", "FindValue<unsigned char, int>"))


def text_problem(old, new):
    return constants.check({"src/a.cpp": (old, new)})[0][1]


class Texts(unittest.TestCase):
    def test_the_same(self):
        self.assertEqual(text_problem(OLD, NEW), "")

    def test_planted_faults(self):
        for a, b in FAULTS:
            self.assertIn(a, NEW)
            self.assertTrue(text_problem(OLD, NEW.replace(a, b, 1)), (a, b))

    def test_the_program_is_needed_for_these(self):
        for a, b, *more in QUIET:
            self.assertIn(a, NEW)

    def test_cases_that_do_more(self):
        for a, b in (("return CRIME_Y;", "return Other(event);"), ("\t\tw->chaos = 5;\n\t\tbreak;", "\t\tw->chaos = 5;"), ("w->chaos = 0x3C;", "w->level = 0x3C;"), ("w->chaos = 0x3C;", "w->chaos += 0x3C;"),
                     ("w->chaos = 0x3C;", "w->chaos = w->level;"), ("case 1:", "case 1:\n\t\tw->Clear();"), ("case EVENT_A:", "case EVENT_A: if(gBits) return CRIME_Y;")):
            self.assertIn(a, OLD)
            self.assertTrue(text_problem(OLD.replace(a, b, 1), NEW), (a, b))

    def test_a_break_that_nothing_reaches(self):
        old = OLD.replace("return CRIME_X;", "return CRIME_X;\n\t\tbreak;").replace("return CRIME_Y;", "return CRIME_Y; break;")
        self.assertNotEqual(old, OLD)
        self.assertEqual(text_problem(old, NEW), "")
        for a, b in FAULTS:
            self.assertTrue(text_problem(old, NEW.replace(a, b, 1)), (a, b))
        for a, b in (("return CRIME_Y; break;", "break; return CRIME_Y;"), ("return CRIME_Y; break;", "return CRIME_Y; break; break;"), ("return CRIME_Y; break;", "return CRIME_Y; gBits++; break;"),
                     ("return CRIME_Y; break;", "gBits = 1; return CRIME_Y; break;"), ("return CRIME_Y; break;", "if(gBits) return CRIME_Y; break;"), ("return CRIME_Y; break;", "return CRIME_Y; continue;")):
            self.assertIn(a, old)
            self.assertTrue(text_problem(old.replace(a, b), NEW), b)

    def test_a_pointer_that_nothing_else_uses(self):
        old, new = [t.replace("\tw->Clear();\n", "") for t in (OLD, NEW)]
        self.assertIn("nothing else in the function uses that pointer", text_problem(old, new))

    def test_a_variable_that_may_be_unset(self):
        old = "int\nF(int a)\n{\n\tint x;\n\tswitch(a){\n\tcase 1: x = 2; break;\n\t}\n\treturn x + 1;\n}\n"
        new = "static const ValueRow<int, int> T[] = {\n\t{ 1, 2 },\n};\nint\nF(int a)\n{\n\tint x;\n\tx = FindValue<int, int>(T, a, x);\n\treturn x + 1;\n}\n"
        self.assertIn("may be unset", text_problem(old, new))
        self.assertEqual(text_problem(old.replace("int x;", "int x = 0;"), new.replace("int x;", "int x = 0;")), "")

    def test_an_input_that_is_a_call(self):
        old, new = OLD.replace("switch(event)", "switch(Next(event))"), NEW.replace("CrimesOfEvents, event", "CrimesOfEvents, Next(event)")
        self.assertEqual(text_problem(old, new), "")
        loop = NEW.replace("\treturn FindValue<eEvent, eCrime>(CrimesOfEvents, event, CRIME_NONE);", "\tfor(const ValueRow<eEvent, eCrime> &r : CrimesOfEvents)\n\t\tif(r.key == Next(event) || r.key == Next(event))\n\t\t\treturn r.value;\n\treturn CRIME_NONE;")
        self.assertTrue(text_problem(old, loop))

    def test_lines_of_other_builds(self):
        old = OLD.replace("\tcase 1:\n\t\tw->chaos = 0x3C;\n\t\tbreak;\n", "#ifdef MORE\n\tcase 1:\n\t\tw->chaos = 0x3C;\n\t\tbreak;\n#endif\n")
        self.assertTrue(text_problem(old, NEW))
        self.assertEqual(text_problem(old, NEW.replace("\t{ 1, 0x3C },\n", "#ifdef MORE\n\t{ 1, 0x3C },\n#endif\n")), "")
        self.assertTrue(text_problem(old, NEW.replace("\t{ 1, 0x3C },\n", "#ifndef MORE\n\t{ 1, 0x3C },\n#endif\n")))

    def test_the_helper(self):
        self.assertEqual(constants.check({constants.HELPER: ("", constants.HELPER_TEXT)})[0][1], "")
        self.assertTrue(constants.check({constants.HELPER: ("", constants.HELPER_TEXT.replace("== key", "!= key"))})[0][1])


def build_is_there():
    try:
        import identical
        identical.Compiler()
        return machine.WINDOWS
    except (RuntimeError, OSError, AttributeError):
        return False


@unittest.skipUnless(build_is_there(), "needs the compiler of the played build")
class Program(unittest.TestCase):
    """The loops over the inputs are short here: eEvent is looked at in full once, a short always"""

    def proven(self, old, new):
        root = tempfile.mkdtemp(prefix="test-constants-")
        os.makedirs(os.path.join(root, "src"))
        for name, text in (("types.h", "#pragma once\n#define nil nullptr\n"), ("ValueTable.h", constants.HELPER_TEXT)):
            with open(os.path.join(root, "src", name), "w") as f:
                f.write(text)
        try:
            return constants.played("src/a.cpp", old, new, root)
        finally:
            import shutil
            shutil.rmtree(root, ignore_errors=True)

    def test_every_input(self):
        problems, said = self.proven(OLD, NEW)
        self.assertEqual(problems, [])
        self.assertIn("4294967296 of eEvent, 65536 of short", said)
        self.assertIn("each of the 5 rows", said)

    def test_what_the_texts_do_not_show(self):
        small = [t.replace("enum eEvent {", "enum eEvent : unsigned short {") for t in (OLD, NEW)]
        for a, b, *more in QUIET:
            new = small[1].replace(a, b, 1)
            if more:
                new = new.replace(*more)
            try:
                problems = self.proven(small[0], new)[0]
            except (constants.Refused, RuntimeError) as e:  # a RuntimeError: the program does not even compile
                problems = [str(e)]
            self.assertTrue(problems, (a, b))

    def test_a_variable_in_the_table(self):
        old, new = [t.replace("chaos = 5", "chaos = gSpecial").replace("{ 0, 5 }", "{ 0, gSpecial }").replace("enum eEvent {", "enum eEvent : unsigned short {") for t in (OLD, NEW)]
        self.assertEqual(text_problem(old, new), "")
        with self.assertRaises(RuntimeError):
            self.proven(old, new)


if __name__ == "__main__":
    unittest.main()
