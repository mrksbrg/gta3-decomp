#!/usr/bin/env python
"""Tests of lookrow.py: a row that is looked up instead of the cases that set constants"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lookrow  # noqa: E402
import own  # noqa: E402
import rowtable  # noqa: E402

OLD = """#include "common.h"

void
Play(int i)
{
	uint32 sample;
	bool8 loud;

	Begin();
	loud = FALSE;
	switch(gEvents[i]) {
	case BELL:
		sample = SFX_BELL;
		loud = TRUE;
		break;
	case DOOR:
	case GATE:
		sample = SFX_DOOR;
		break;
#ifdef EXTRA
	case HORN:
		sample = SFX_HORN;
		loud = TRUE;
		break;
#endif
	case TALK:
		sample = Pick(i);
		break;
	default:
		return;
	}
	Queue(sample, loud);
}
"""
TABLE = """struct tSound
{
	int16 sound;
	uint32 sample;
	bool8 loud;
};

static const tSound aSounds[] = {
	{ BELL, SFX_BELL, TRUE },
	{ DOOR, SFX_DOOR, FALSE },
	{ GATE, SFX_DOOR, FALSE },
#ifdef EXTRA
	{ HORN, SFX_HORN, TRUE },
#endif
};

static const tSound*
FindSound(int16 sound)
{
	for(const tSound &row : aSounds)
		if(row.sound == sound)
			return &row;
	return nil;
}

"""
NEW = """#include "common.h"

""" + TABLE + """void
Play(int i)
{
	uint32 sample;
	bool8 loud;
	int16 sound;

	Begin();
	loud = FALSE;
	sound = gEvents[i];
	const tSound *row = FindSound(sound);
	if(row != nil) {
		sample = row->sample;
		loud = row->loud;
	} else switch(sound) {
	case TALK:
		sample = Pick(i);
		break;
	default:
		return;
	}
	Queue(sample, loud);
}
"""


class LookRow(unittest.TestCase):
    def setUp(self):
        self.was, lookrow.ON = lookrow.ON, True

    def tearDown(self):
        lookrow.ON = self.was

    def said(self, old, new, f="src/core/a.cpp"):
        return lookrow.check({f: (old, new)})[0][1]

    def test_off(self):
        self.assertTrue(self.was)  # on since 31 December 2026
        lookrow.ON = False
        self.assertIn("off", self.said(OLD, NEW))
        self.assertIn("lookrow.py", own.RECIPES.values())

    def test_the_same(self):
        self.assertEqual(self.said(OLD, NEW), "")
        self.assertEqual(self.said(OLD, NEW.replace("\n", "\r\n")), "")
        plain = OLD.replace("gEvents[i]", "i")  # the value is a name already
        self.assertEqual(self.said(plain, NEW.replace("	int16 sound;\n\n	Begin", "\n	Begin").replace("	sound = gEvents[i];\n", "").replace("FindSound(sound)", "FindSound(i)").replace("switch(sound)", "switch(i)")), "")

    def test_a_constant_that_was_set_in_front(self):  # the row says it again
        self.assertEqual(self.said(OLD.replace("		sample = SFX_BELL;\n		loud", "		loud = FALSE;\n		sample = SFX_BELL;\n		loud"), NEW), "")
        self.assertNotEqual(self.said(OLD.replace("	loud = FALSE;\n	switch", "	loud = FALSE;\n	loud = Ask();\n	switch"), NEW.replace("	loud = FALSE;\n	sound", "	loud = FALSE;\n	loud = Ask();\n	sound")), "")
        self.assertNotEqual(self.said(OLD.replace("	loud = FALSE;\n	switch", "	switch"), NEW.replace("	loud = FALSE;\n	sound", "	sound")), "")

    def test_planted_faults(self):
        for a, b in (("BELL, SFX_BELL, TRUE", "BELL, SFX_BELL, FALSE"), ("BELL, SFX_BELL", "BELL, SFX_DOOR"), ("	{ GATE, SFX_DOOR, FALSE },\n", ""), ("{ GATE", "{ DOOR"), ("{ GATE", "{ TALK"), ("{ GATE", "{ FENCE"),
                     ("SFX_HORN, TRUE", "SFX_HORN, FALSE"), ("#ifdef EXTRA", "#ifndef EXTRA"), ("#ifdef EXTRA\n", ""), ("#ifdef EXTRA", "#ifdef MORE"), ("== sound", "!= sound"), ("return &row", "return aSounds"), ("return nil", "return &aSounds[0]"),
                     ("FindSound(int16", "FindSound(uint8"), ("uint32 sample;\n	bool8 loud;\n};", "bool8 loud;\n	uint32 sample;\n};"), ("uint32 sample;\n	bool8 loud;\n};", "float sample;\n	bool8 loud;\n};"),
                     ("row != nil", "row == nil"), ("= row->sample", "= row->loud"), ("		loud = row->loud;\n", ""), ("		loud = row->loud;\n", "		loud = row->loud;\n		Begin();\n"), ("else switch(sound)", "switch(sound)"), ("else switch(sound)", "else switch(i)"),
                     ("Pick(i)", "Pick(1)"), ("	case TALK:\n		sample = Pick(i);\n		break;\n", ""), ("	default:\n		return;\n", "	default:\n		break;\n"), ("Queue(sample, loud)", "Queue(sample, sound)"), ("Queue(sample, loud)", "Queue(loud, sample)"),
                     ("sound = gEvents[i]", "sound = gEvents[0]"), ("	int16 sound;\n\n	Begin", "	uint8 sound;\n\n	Begin"), ("	Begin();\n", ""), ('"common.h"', '"other.h"'), ("static const tSound aSounds", "static tSound aSounds"),
                     ("	{ DOOR, SFX_DOOR, FALSE },\n", "	{ DOOR, SFX_DOOR, FALSE },\n	{ DOOR, SFX_BELL, FALSE },\n"), ("DOOR, SFX_DOOR, FALSE", "DOOR, SFX_DOOR + 1, FALSE"), ("DOOR, SFX_DOOR, FALSE", "DOOR, SFX_DOOR")):
            self.assertEqual(NEW.count(a), 2 if a == "#ifdef EXTRA\n" and NEW.count(a) == 2 else 1, a)
            self.assertNotEqual(self.said(OLD, NEW.replace(a, b)), "", a + " -> " + b)

    def test_cases_that_are_no_row(self):
        for a, b in (("		sample = SFX_BELL;\n", "		sample = i;\n"), ("		sample = SFX_BELL;\n", "		Begin();\n		sample = SFX_BELL;\n"), ("		loud = TRUE;\n		break;\n	case DOOR", "		loud = TRUE;\n	case DOOR"),
                     ("		loud = TRUE;\n		break;\n	case DOOR", "		loud = TRUE;\n		return;\n	case DOOR"), ("		loud = TRUE;\n		break;\n	case DOOR", "		loud = !loud;\n		break;\n	case DOOR")):
            self.assertEqual(OLD.count(a), 1, a)
            self.assertNotEqual(self.said(OLD.replace(a, b), NEW), "", b)
        self.assertNotEqual(self.said(OLD, NEW, "src/core/a.h"), "")

    def test_what_the_compiler_is_asked(self):
        asked = lookrow.questions({"BELL": {"sample": "SFX_BELL"}}, [("int16", "sound"), ("uint8", "sample")], "int16", ["gEvents", "[", "i", "]"])
        self.assertIn("RowSame<int16, RowBare<decltype((gEvents [ i ]))>::type>", asked)
        self.assertIn("(long long)(uint8)(SFX_BELL) == (long long)(SFX_BELL)", asked)
        self.assertIn("(long long)(int16)(BELL) == (long long)(BELL)", asked)
        self.assertTrue(callable(rowtable.refused))


if __name__ == "__main__":
    unittest.main()
