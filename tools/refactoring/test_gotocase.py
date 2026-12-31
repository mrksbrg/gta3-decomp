#!/usr/bin/env python
"""Tests of gotocase.py: jumps between the cases of a switch written out, and the switch that keeps the rule off"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gotocase  # noqa: E402
import rowtable  # noqa: E402

OLD = """enum { RED = 1, BLUE, GREEN, GREY };
struct Sample { int m_nSampleIndex; int m_nBank; } m_sQueueSample;
int Length(int sample);
void Add(void);
int gCount;
void
Queue(int sound)
{
	int near;
	switch(sound) {
	case RED:
		near = 80;
		m_sQueueSample.m_nSampleIndex = SFX_RED;
		goto Shared;
	case BLUE:
		near = 50;
		m_sQueueSample.m_nSampleIndex = SFX_BLUE;
	Shared:
		m_sQueueSample.m_nBank = 1;
		m_sQueueSample.m_nBank = Length(m_sQueueSample.m_nSampleIndex);
		break;
	case GREEN:
		near = 30;
		m_sQueueSample.m_nSampleIndex = SFX_GREEN;
		m_sQueueSample.m_nBank = 1;
		m_sQueueSample.m_nBank = Length(SFX_GREEN);
		break;
	default:
		return;
	}
	gCount = near;
	Add();
}
"""
NEW = OLD[:OLD.index("void\nQueue")] + """struct Row { int sound; int near; int sample; };
static const Row aRows[] = {
	{ RED, 80, SFX_RED },
	{ BLUE, 50, SFX_BLUE },
	{ GREEN, 30, SFX_GREEN },
};
void
Queue(int sound)
{
	int near;
	for(const Row &row : aRows)
		if(row.sound == sound) {
			near = row.near;
			m_sQueueSample.m_nSampleIndex = row.sample;
			m_sQueueSample.m_nBank = 1;
			m_sQueueSample.m_nBank = Length(row.sample);
			gCount = near;
			Add();
			return;
		}
}
"""


class Gotos(unittest.TestCase):
    def setUp(self):
        self.was, rowtable.GOTOS = rowtable.GOTOS, True

    def tearDown(self):
        rowtable.GOTOS = self.was

    def said(self, old, new):
        return rowtable.check({"src/core/a.cpp": (old, new)})[0][1]

    def test_the_same(self):
        self.assertEqual(self.said(OLD, NEW), "")
        self.assertEqual(self.said(OLD.replace("SFX_RED;\n", "SFX_RED; // hot\n"), NEW), "")

    def test_off(self):
        rowtable.GOTOS = False
        self.assertNotEqual(self.said(OLD, NEW), "")

    def test_off_until_the_owner_says_so(self):
        self.assertTrue(self.was)  # on since 31 December 2026

    def test_planted_faults(self):
        for a, b in (("{ RED, 80", "{ RED, 50"), ("80, SFX_RED", "80, SFX_BLUE"), ("	{ BLUE, 50, SFX_BLUE },\n", ""), ("{ GREEN", "{ GREY"), ("Length(row.sample)", "Length(row.near)"), ("			m_sQueueSample.m_nBank = 1;\n", ""),
                     ("			Add();\n", ""), ("			return;\n", "			break;\n")):
            self.assertEqual(NEW.count(a), 1, a)
            if "break" not in b:  # nothing stands behind the loop: a break is the same there
                self.assertNotEqual(self.said(OLD, NEW.replace(a, b)), "", b)

    def test_old_code_that_is_something_else(self):
        jump, shared = "		goto Shared;\n", "	Shared:\n"
        for a, b in ((jump, "		goto Other;\n"), (jump, "		if(sound)\n			goto Shared;\n"), (jump, "		if(sound) goto Shared;\n"), (jump, "		{\n		goto Shared;\n		}\n"), (jump, jump + "		Add();\n"),
                     (jump, ""), (jump, "		break;\n"), (shared, shared + "		if(sound)\n			Add();\n"), (shared, shared + "		near++;\n"), (shared, shared + "		goto Shared;\n"),
                     (shared, shared + "#ifdef FIX\n		Add();\n#endif\n"), (shared, shared + "		int far = 3;\n"), (shared, shared + "		{\n"), (shared, "	Shared: Add();\n"),
                     (shared, ""), ("	gCount = near;\n", "	gCount = near;\n" + shared + "		Add();\n		return;\n"), (shared, "		near = 50;\n" + shared + "		near = 40;\n"),
                     (shared, "		m_sQueueSample.m_nBank = 3;\n" + shared), ("Length(m_sQueueSample.m_nSampleIndex)", "Length(near)"), (jump, "		m_sQueueSample.m_nSampleIndex = Length(2);\n" + jump),
                     ("		m_sQueueSample.m_nBank = 1;\n		m_sQueueSample.m_nBank = Length(m", "		Add();\n		m_sQueueSample.m_nBank = 1;\n		m_sQueueSample.m_nBank = Length(m")):
            self.assertIn(a, OLD)
            self.assertNotEqual(self.said(OLD.replace(a, b, 1), NEW), "", b)

    def test_a_label_of_another_switch(self):
        two = OLD.replace("	gCount = near;\n", "	switch(near) {\n	case 1:\n		goto Shared;\n	case 2:\n		Add();\n		break;\n	}\n	gCount = near;\n")
        self.assertRaises(gotocase.Refused, gotocase.written_out, two, NEW)

    def test_what_is_read_as_a_constant(self):
        read = lambda *l: gotocase.constants_read(list(l))[-1]  # noqa: E731
        name = "m_sQueueSample.m_nSampleIndex"
        self.assertEqual(read("\t%s = SFX_A;" % name, "\tx = Length(%s);" % name), "\tx = Length(SFX_A);")
        self.assertEqual(read("\t%s = SFX_A;" % name, "\tb = 2;", "\tx = Length(%s);" % name), "\tx = Length(SFX_A);")
        for between in ("\tAdd();", "\tb = Length(2);", "\t%s = Length(2);" % name, "\t}", "#ifdef X", "\t%s = other;" % name):
            self.assertIn(name + ")", read("\t%s = SFX_A;" % name, between, "\tx = Length(%s);" % name), between)
        self.assertIn("byte)", read("\tbyte = SFX_A;", "\tx = Length(byte);"))  # it may not hold the whole number
        self.assertIn(name + "2)", read("\t%s = SFX_A;" % name, "\tx = Length(%s2);" % name))

    def test_a_goto_that_stays(self):
        self.assertNotEqual(self.said(OLD, NEW.replace("	int near;\n	for", "	int near;\n	if(sound == 9)\n		goto Out;\nOut:\n	for")), "")
        self.assertTrue(re.search("goto", gotocase.written_out(OLD, OLD)))


if __name__ == "__main__":
    unittest.main()
