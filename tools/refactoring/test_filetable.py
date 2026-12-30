#!/usr/bin/env python
"""Tests of filetable.py: a constant table moves to the place in front of its function. No game, no compiler."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import filetable  # noqa: E402

FILE = "src/renderer/Some.cpp"
HEADER = "enum { PARTICLE_SPARK, PARTICLE_BLOOD = 4, PARTICLE_RAIN };\n#define MAX_RAIN (8)\n#define NEXT_RAIN Next()\nextern int gList[];\nextern int &gOther;\n"
OLD = """#include "common.h"

static int *gpBlood;
static int *gpRain[MAX_RAIN];

static void
Choose(tEntry *entry, int32 type)
{
	struct tRow
	{
		int32 type;
		int **pp;
	};
	static const tRow aRows[] = {
		{ PARTICLE_BLOOD, &gpBlood }, // red
#ifdef WET
		{ PARTICLE_RAIN, gpRain },
#endif
		{ PARTICLE_SPARK, nil },
	};

	for ( const tRow &row : aRows )
		if ( row.type == type )
			entry->pp = row.pp;
}

void
Last(void)
{
	Choose(nil, 1);
}
"""
BLOCK = OLD[OLD.index("	struct tRow"):OLD.index("	for (")]
NEW = OLD.replace(BLOCK, "").replace("static void\nChoose", "\n".join(l[1:] if l.startswith("\t") else l for l in BLOCK.split("\n")) + "static void\nChoose")
FAULTS = [("{ PARTICLE_BLOOD, &gpBlood }", "{ PARTICLE_BLOOD, nil }"), ("#ifdef WET", "#ifndef WET"), ("static const tRow", "static tRow"), ("row.type == type", "row.type != type")]


def grep(word, tip=None):
    return {"src/renderer/Some.h": HEADER} if word in HEADER else {}


def ask(old, new, taken=lambda *a: None):
    return filetable.check({FILE: (old, new)}, None, grep, taken)[0][1]


class FileTable(unittest.TestCase):
    def both(self, a, b):
        """The same change in old and new, so that only its meaning can be refused"""
        self.assertIn(a, OLD)
        self.assertIn(a, NEW)
        return ask(OLD.replace(a, b), NEW.replace(a, b))

    def test_it_moves(self):
        self.assertEqual(ask(OLD, NEW), "")
        self.assertEqual(self.both("nil }", "-1 }"), "")
        self.assertEqual(self.both("nil }", "gList }"), "")
        self.assertEqual(self.both("nil }", "&gpRain[3] }"), "")
        self.assertEqual(self.both("nil }", "MAX_RAIN }"), "")

    def test_planted_faults(self):
        for a, b in FAULTS + [("aRows[]", "aLines[]"), ("int **pp", "int *pp"), ("PARTICLE_SPARK, nil },\n", "PARTICLE_SPARK, nil },\n\t{ 1, nil },\n"), ("Choose(nil, 1)", "Choose(nil, 2)")]:
            self.assertIn(a, NEW)
            self.assertTrue(ask(OLD, NEW.replace(a, b, 1)), (a, b))
        self.assertTrue(ask(NEW, OLD))
        self.assertTrue(ask(OLD, OLD))

    def test_what_the_compiler_cannot_fill_in(self):
        for value in ("gpBlood", "Next()", "NEXT_RAIN", "gOther", "&gOther", "gpRain[1]", "*gpRain", "1 + 2", "Unknown", "&Unknown", "(int**)0", "&gpRain[n]", "-gList"):
            self.assertTrue(self.both("nil }", value + " }"), value)

    def test_a_name_that_means_something_else(self):
        self.assertIn("declares, too", self.both("int32 type)\n", "int32 gpBlood)\n"))
        self.assertIn("another place", ask(OLD + "static int aRows;\n", NEW + "static int aRows;\n"))
        self.assertIn("somewhere", ask(OLD, NEW, lambda names, family, tip: "%s is somewhere" % names[0]))
        self.assertIn("member", self.both("Choose(tEntry", "CSome::Choose(tEntry"))
        self.assertIn("#define", self.both("	for (", "#define nil 7\n	for ("))

    def test_where_it_stood(self):
        block = lambda a, b: ask(OLD.replace("	struct tRow", a + "	struct tRow").replace("	for (", b + "	for ("), NEW.replace("	for (", a + b + "	for ("))  # noqa: E731
        self.assertEqual(block("	Begin();\n", ""), "")
        self.assertIn("in the body", block("	{\n", "	}\n"))
        self.assertIn("under an #if", block("#ifdef WET\n", "#endif\n"))
        self.assertIn("middle of a statement", block("	if ( type )\n", ""))

    def test_only_one_file(self):
        self.assertTrue(any(w for _, w, _ in filetable.check({FILE: (OLD, NEW), "src/a.cpp": (OLD, NEW)}, None, grep, lambda *a: None)))
        self.assertTrue(filetable.check({"src/a.h": (OLD, NEW)}, None, grep, lambda *a: None)[0][1])
        self.assertTrue(ask("", NEW))


if __name__ == "__main__":
    unittest.main()
