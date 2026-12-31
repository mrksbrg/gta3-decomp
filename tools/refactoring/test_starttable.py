#!/usr/bin/env python
"""Tests of starttable.py: a table instead of a chain of strncmp"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import own  # noqa: E402
import starttable  # noqa: E402

OLD = """#include "common.h"

void
Pad::Typed(char c)
{
	typed[0] = c;
#define _CHEAT(str) strncmp(str, typed, sizeof(str)-1)
	// money
	if ( !_CHEAT("ABC") )
		Money();
	else if ( !_CHEAT("AB") )
		Tank();
#ifdef MORE
	else if ( !_CHEAT("DE") )
		CPed::Dodo();
#endif
	else if ( !_CHEAT("FGH") )
		Rain();
#undef _CHEAT
	Count();
}
"""
NEW = """#include "common.h"

struct tCheat
{
	const char *buttons;
	void (*cheat)();
};

static const tCheat aCheats[] = {
	// money
	{ "ABC", Money },
	{ "AB", Tank },
#ifdef MORE
	{ "DE", CPed::Dodo },
#endif
	{ "FGH", Rain },
};

void
Pad::Typed(char c)
{
	typed[0] = c;
	for ( const tCheat &row : aCheats ) {
		if ( strncmp(row.buttons, typed, strlen(row.buttons)) == 0 ) {
			row.cheat();
			break;
		}
	}
	Count();
}
"""


class StartTable(unittest.TestCase):
    def setUp(self):
        self.was, starttable.ON = starttable.ON, True

    def tearDown(self):
        starttable.ON = self.was

    def said(self, old, new, f="src/core/a.cpp"):
        return starttable.check({f: (old, new)})[0][1]

    def test_off(self):
        self.assertTrue(self.was)  # on since 31 December 2026
        starttable.ON = False
        self.assertIn("off", self.said(OLD, NEW))
        self.assertIn("starttable.py", own.RECIPES.values())

    def test_the_same(self):
        self.assertEqual(self.said(OLD, NEW), "")
        plain = OLD.replace("#define _CHEAT(str) strncmp(str, typed, sizeof(str)-1)\n", "").replace("#undef _CHEAT\n", "")
        for w in ("ABC", "AB", "DE", "FGH"):
            plain = plain.replace('_CHEAT("%s")' % w, 'strncmp("%s", typed, %d)' % (w, len(w)))
        self.assertEqual(self.said(plain, NEW), "")
        self.assertNotEqual(self.said(plain.replace("typed, 2", "typed, 1"), NEW), "")

    def test_planted_faults(self):
        for a, b in (('	{ "ABC", Money },\n	{ "AB", Tank },\n', '	{ "AB", Tank },\n	{ "ABC", Money },\n'), ('"ABC", Money', '"ABC", Tank'), ('"ABC", Money', '"ABD", Money'), ('	{ "FGH", Rain },\n', ""), ("#ifdef MORE", "#ifndef MORE"),
                     ("#ifdef MORE", "#ifdef LESS"), ("			break;\n", ""), ("			break;\n", "			return;\n"), ("== 0", "!= 0"), ("== 0", "<= 0"), ("strncmp(", "strnicmp("), ("typed, strlen", "other, strlen"), ("strlen(row.buttons)", "strlen(typed)"),
                     ("	typed[0] = c;\n", ""), ("	Count();\n", ""), ("Typed(char c)", "Typed(int c)"), ('"common.h"', '"other.h"'), ("static const tCheat", "static tCheat"), ("(*cheat)()", "(*cheat)(int)"), ('	{ "FGH", Rain },\n', '	{ "FGH", Rain },\n	{ "X", Rain },\n')):
            self.assertEqual(NEW.count(a), 1, a)
            self.assertNotEqual(self.said(OLD, NEW.replace(a, b)), "", a + " -> " + b)

    def test_chains_that_are_refused(self):
        for a, b in (("sizeof(str)-1", "sizeof(str)"), ("sizeof(str)-1", "2"), ('if ( !_CHEAT("FGH") )', 'if ( !_CHEAT("FGH") && c )'), ('if ( !_CHEAT("FGH") )', 'if ( _CHEAT("FGH") )'), ("		Rain();\n", "		Rain();\n	else\n		Money();\n"),
                     ("Rain();", "Rain(1);"), ("		Rain();\n", "		Rain();\n		Money();\n"), ("	else if ( !_CHEAT(\"AB\") )", "	if ( !_CHEAT(\"AB\") )"), ("#undef _CHEAT\n", ""), ("	// money\n	if", "	if ( c )\n	if")):
            self.assertEqual(OLD.count(a), 1, a)
            self.assertNotEqual(self.said(OLD.replace(a, b), NEW), "", b)
        self.assertNotEqual(self.said(OLD, NEW, "src/core/a.h"), "")


if __name__ == "__main__":
    unittest.main()
