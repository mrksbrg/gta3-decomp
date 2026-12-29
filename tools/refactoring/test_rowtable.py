#!/usr/bin/env python
"""Tests of rowtable.py: tables with several values per row against the old code, with planted faults"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import machine  # noqa: E402
import own  # noqa: E402
import rowtable  # noqa: E402
import unproven  # noqa: E402

HEAD = """enum { RED = 1, BLUE, GREEN, GREY };
int gCount, gOther, gVolume, *gPlace;
float gWet;
int strcmp(const char *a, const char *b);
void Play(int sample, float volume);
struct CGeneral { static unsigned short GetRandomNumber(void); };
typedef int int32;
#define nil 0
"""
OLD = HEAD + """
static void
Queue(int32 sound)
{
	gOther = 0;
	switch(sound) {
	case RED:
	case BLUE:
		gVolume = 10;
		Play(3, 0.5f);
		break;
	case GREEN:
		gVolume = 20;
		Play(4, 0.25f);
		break;
	case GREY:
		return;
	default:
		gVolume = 0;
		break;
	}
	gCount++;
}
"""
TABLE = """	struct Row {
		int32 sound;
		int volume;
		int sample;
		float loud;
	};
	static const Row aRows[] = {
		{ RED, 10, 3, 0.5f },
		{ BLUE, 10, 3, 0.5f },
		{ GREEN, 20, 4, 0.25f },
	};
"""
OLD = OLD.replace("	case GREY:\n		return;\n", "")
NEW = HEAD + """
static void
Queue(int32 sound)
{
""" + TABLE + """
	gOther = 0;
	for(const Row &row : aRows) {
		if(row.sound == sound) {
			gVolume = row.volume;
			Play(row.sample, row.loud);
			gCount++;
			return;
		}
	}
	gVolume = 0;
	gCount++;
}
"""
NAMES = HEAD + """
int
Find(const char *name)
{
	if(strcmp(name, "red") == 0) return 1;
	if(strcmp(name, "blue") == 0) return 2;
	if(strcmp(name, "green") == 0) return 3;
	return 0;
}
"""
NAMES_NEW = HEAD + """
struct Name
{
	const char *name;
	int value;
};

static const Name aNames[] = {
	{ "red", 1 },
	{ "blue", 2 },
	{ "green", 3 },
};

int
Find(const char *name)
{
	for(const Name &n : aNames)
		if(strcmp(name, n.name) == 0)
			return n.value;
	return 0;
}
"""
COUNT = HEAD + """
static void
Count(int32 kind)
{
	switch(kind) {
	case RED: return;
	case BLUE: ++gCount; break;
	case GREEN: ++gOther; break;
	default: Play(0, 0.0f); break;
	}
}
"""
COUNT_NEW = HEAD + """
static void
Count(int32 kind)
{
	struct Row { int32 kind; int *count; };
	static const Row aRows[] = { { RED, nil }, { BLUE, &gCount }, { GREEN, &gOther } };
	for(const Row &row : aRows)
		if(row.kind == kind) {
			if(row.count)
				++*row.count;
			return;
		}
	Play(0, 0.0f);
}
"""
TEXTS = HEAD + """
static void
Say(const char *&text)
{
	switch(CGeneral::GetRandomNumber() % 4) {
	case 0: text = "a" "b"; break;
	case 1: text = "c"; break;
	case 2: text = "d"; break;
	case 3: Play(1, 1.0f); break;
	}
}
"""
TEXTS_NEW = HEAD + """
static void
Say(const char *&text)
{
	static const char *const aTexts[] = { "a" "b", "c", "d" };
	int32 choice = CGeneral::GetRandomNumber() % 4;
	switch(choice) {
	case 3: Play(1, 1.0f); break;
	default: text = aTexts[choice]; break;
	}
}
"""


def said(old, new, root=None):
    return rowtable.check({"src/core/a.cpp": (old, new)}, root)[0][1]


class RowTable(unittest.TestCase):
    def refused(self, old, new, why, *changes):
        for a, b in changes:
            self.assertEqual(new.count(a), 1, a)
            new = new.replace(a, b)
        self.assertRegex(said(old, new), why)

    def test_the_same(self):
        for old, new in ((OLD, NEW), (NAMES, NAMES_NEW), (COUNT, COUNT_NEW), (TEXTS, TEXTS_NEW)):
            self.assertEqual(said(old, new), "")

    def test_two_values_of_a_row_swapped(self):
        self.refused(OLD, NEW, "for GREEN", ("{ GREEN, 20, 4, 0.25f }", "{ GREEN, 4, 20, 0.25f }"))
        self.refused(OLD, NEW, "Play|for RED", ("Play(row.sample", "Play(row.volume"), ("gVolume = row.volume", "gVolume = row.sample"))

    def test_a_row_is_missing(self):
        self.refused(OLD, NEW, "for BLUE", ("		{ BLUE, 10, 3, 0.5f },\n", ""))
        self.refused(NAMES, NAMES_NEW, "other names", ('	{ "blue", 2 },\n', ""))
        self.refused(COUNT, COUNT_NEW, "for RED", ("{ RED, nil }, ", ""))
        self.refused(TEXTS, TEXTS_NEW, "no row for 2", (', "d" }', " }"))

    def test_a_row_too_many_or_twice(self):
        self.refused(OLD, NEW, "for GREY", ("0.25f },\n", "0.25f },\n		{ GREY, 20, 4, 0.25f },\n"))
        self.refused(OLD, NEW, "twice", ("{ BLUE,", "{ RED,"))
        self.refused(TEXTS, TEXTS_NEW, "no number reaches", ('"d" }', '"d", "e", "f" }'))

    def test_two_rows_exchanged(self):
        self.refused(OLD, NEW, "for BLUE", ("{ BLUE, 10, 3, 0.5f }", "{ BLUE, 20, 4, 0.25f }"), ("{ GREEN, 20, 4, 0.25f }", "{ GREEN, 10, 3, 0.5f }"))
        self.refused(COUNT, COUNT_NEW, "for BLUE", ("{ BLUE, &gCount }, { GREEN, &gOther }", "{ BLUE, &gOther }, { GREEN, &gCount }"))
        self.refused(TEXTS, TEXTS_NEW, "for 1", ('"c", "d"', '"d", "c"'))

    def test_everything_else(self):
        self.refused(OLD, NEW, "everything else", ("	gVolume = 0;\n", "	gVolume = 1;\n"))
        self.refused(OLD, NEW, "everything else", ("	gVolume = 0;\n", ""))
        self.refused(NAMES, NAMES_NEW, "everything else", ("	return 0;\n", "	return 1;\n"))

    def test_names_in_another_order(self):
        self.refused(NAMES, NAMES_NEW, "another order", ('	{ "red", 1 },\n	{ "blue", 2 },\n', '	{ "blue", 2 },\n	{ "red", 1 },\n'))
        self.refused(NAMES.replace('"blue"', '"red"'), NAMES_NEW, "twice")

    def test_a_value_that_one_case_left_alone(self):
        old = OLD.replace("		gVolume = 20;\n", "")
        self.assertNotEqual(old, OLD)
        self.refused(old, NEW, "for GREEN")
        self.refused(OLD.replace("	default:\n		gVolume = 0;\n		break;\n", ""), NEW, "everything else")

    def test_what_stands_behind(self):
        self.refused(OLD, NEW, "for RED", ("row.loud);\n			gCount++;\n", "row.loud);\n"))
        self.refused(OLD, NEW, "goes on", ("			return;\n", ""))
        self.refused(OLD, NEW, "something else", ("	gOther = 0;\n", "	gOther = 1;\n"))
        self.refused(OLD, NEW, "asks for something else", ("row.sound == sound", "row.volume == sound"))
        self.refused(OLD, NEW, "asks for something else", ("row.sound == sound", "row.sound != sound"))
        self.refused(OLD, NEW + "int gMore;\n", "something else in the file")

    def test_break_and_the_rest(self):
        old = OLD.replace("	default:\n		gVolume = 0;\n		break;\n", "")
        new = NEW.replace("			gCount++;\n			return;\n", "			break;\n").replace("	gVolume = 0;\n", "")
        self.assertEqual(said(old, new), "")

    def test_old_code_that_cannot_be_read(self):
        self.refused(OLD.replace("		Play(3, 0.5f);\n		break;\n", "		Play(3, 0.5f);\n"), NEW, "runs on")
        self.refused(OLD.replace("switch(sound)", "switch(Next(sound))"), NEW, "no plain name")
        self.refused(OLD.replace("		Play(4, 0.25f);\n		break;", "		if(gWet) break;\n		Play(4, 0.25f);\n		break;"), NEW, "from its middle")

    def test_no_plain_constant(self):
        self.refused(OLD.replace("Play(4,", "Play(gCount++,"), NEW, "no plain constant", ("20, 4,", "20, gCount++,"))

    def test_a_sum_in_an_expression(self):
        old = NAMES.replace("return 2;", "return 5 - -2;").replace("return 1;", "return 5 - 1;").replace("return 3;", "return 5 - 3;")
        self.refused(old, NAMES_NEW, "no single word", ("return n.value", "return 5 - n.value"), ('"blue", 2', '"blue", -2'))

    def test_a_name_that_the_function_hides(self):
        self.refused(OLD.replace("	gOther = 0;\n", "	int gOther = 0, RED = 5;\n"), NEW, "means something else", ("	gOther = 0;\n", "	int gOther = 0, RED = 5;\n"))

    def test_another_function_has_a_table_of_that_name(self):
        other = TEXTS_NEW[len(HEAD):].replace("Say", "Shout")
        self.assertEqual(said(TEXTS + other, TEXTS_NEW + other), "")

    def test_the_step_tool_takes_it(self):
        self.assertIn(rowtable.RECIPE, own.RECIPES)
        self.assertIn(rowtable.RECIPE, own.WHAT)
        self.assertIn(rowtable.RECIPE, unproven.RECIPES)

    def test_a_fault_in_every_row(self):
        """Each value of each row replaced by that of another row, and each row left out"""
        planted = 0
        for old, new in ((OLD, NEW), (NAMES, NAMES_NEW), (COUNT, COUNT_NEW)):
            rows = re.findall(r"\{ (?:[A-Z]+|\"\w+\"), [^{}]* \}", new)
            self.assertEqual(len(rows), 3)
            cells = [r[2:-2].split(", ") for r in rows]
            for i, row in enumerate(rows):
                for k in range(len(cells[i])):
                    for other in cells:
                        if other[k] != cells[i][k]:
                            changed = "{ %s }" % ", ".join(cells[i][:k] + [other[k]] + cells[i][k + 1:])
                            self.assertNotEqual(said(old, new.replace(row, changed)), "", changed)
                            planted += 1
                self.assertNotEqual(said(old, re.sub(re.escape(row) + ",?", "", new)), "", row)
                planted += 1
        self.assertGreater(planted, 40)

    def test_a_wrong_text_for_everything_else(self):
        self.refused(TEXTS, TEXTS_NEW, "not read once", ("text = aTexts[choice]", 'text = "a"'))
        self.refused(COUNT, COUNT_NEW, "everything else", ("Play(0, 0.0f)", "Play(1, 0.0f)"))


@unittest.skipUnless(machine.WINDOWS and os.path.isdir(os.path.join(machine.REPO, "build", "obj")), "needs the compiler and a build")
class RowTableCompiled(unittest.TestCase):
    def of(self, old, new):
        return said(old, new, machine.REPO)

    def test_the_same(self):
        for old, new in ((OLD, NEW), (NAMES, NAMES_NEW), (COUNT, COUNT_NEW), (TEXTS, TEXTS_NEW)):
            self.assertEqual(self.of(old, new), "")

    def test_another_type(self):
        self.assertIn("volume can not hold 20", self.of(OLD, NEW.replace("int volume;", "bool volume;")))
        self.assertIn("loud has another type", self.of(OLD, NEW.replace("float loud;", "double loud;")))
        self.assertIn("input is compared in another type", self.of(OLD, NEW.replace("int32 sound;\n		int volume", "unsigned char sound;\n		int volume")))
        self.assertIn("sample can not hold - 4", self.of(OLD.replace("Play(4,", "Play(-4,"), NEW.replace("20, 4,", "20, -4,").replace("int sample;", "unsigned sample;")))

    def test_a_type_in_an_expression(self):
        old = NAMES.replace("return 1;", "return gCount % 1;").replace("return 2;", "return gCount % 2;").replace("return 3;", "return gCount % 3;")
        new = NAMES_NEW.replace("return n.value", "return gCount % n.value")
        self.assertEqual(self.of(old, new), "")
        self.assertIn("value has another type", self.of(old, new.replace("int value;", "unsigned value;")))

    def test_a_variable_in_the_table(self):
        self.assertIn("compiler refuses", self.of(OLD.replace("Play(4,", "Play(gCount,"), NEW.replace("20, 4,", "20, gCount,")))


if __name__ == "__main__":
    unittest.main()
