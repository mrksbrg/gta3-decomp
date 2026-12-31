#!/usr/bin/env python
"""Tests of rowtable.py: tables with several values per row against the old code, with planted faults"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import machine  # noqa: E402
import own  # noqa: E402
from unittest import mock  # noqa: E402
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

    def test_empty_statements(self):
        for a, b, same in (("a ; ; b ;", "a ; b ;", True), ("for ( ; ; ) x ;", "for ( ; ) x ;", False), ("if ( a ) ; b ;", "if ( a ) b ;", False),
                           ("a ( ; ; ) ; ;", "a ( ; ; ) ;", True), ("a ; b ;", "a ; c ;", False)):
            self.assertEqual(rowtable.without_empty(a.split()) == rowtable.without_empty(b.split()), same, a)

    def test_cases_in_blocks(self):
        def read(text):
            return rowtable.read_cases(rowtable.split(text))
        self.assertEqual(read("case A: { x = 1; break; } case B: { C::k.y[2] = 3; return z; }"), read("case A: x = 1; break; case B: C::k.y[2] = 3; return z;"))
        for block in ("{ int x = 1; break; }", "{ T *x = 1; break; }", "{ T x(1); break; }", "{ T::U x = 1; break; }", "{ extern T x[]; if (x[0]) return; break; }", "{ Go(1); return 2; break; }"):
            (labels, said_, how), other = read("case A: " + block + " case B: y = 2; break;")
            self.assertEqual((said_[0], said_[-1], how), ("{", "}", "return" if "Go" in block else "break"), block)  # it keeps its braces
            self.assertNotIn("break", said_)
        for block in ("{ x = 1; if (y) break; }", "{ int x = 1; if (y) break; break; }", "{ int x = 1; }", "{ int x = 1; break; x = 2; }", "{ int x = 1; break; } x = 2;", "{ int x = 1; { break; } }", "{ return 1; Go(1); }",
                      "{ int x = 1; while (x) { break; } break; }", "{ int x = 1; continue; break; }", "{ int x = 1; case C: break; }"):
            with self.assertRaises(rowtable.Refused, msg=block):
                read("case A: " + block + " case B: y = 2; break;")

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


VOICES = """enum { COP = 1, NURSE, FAN, BOSS };
struct Ped { short model; short GetModelIndex(void) const { return model; } };
struct Voices {
	int Cop(int sound);
	int Nurse(int sound);
	int Fan(int sound, int model);
	int Boss(int model, int sound);
	int Other(int sound);
	int Get(Ped *ped, int sound);
};
"""
CALLS = VOICES + """
int
Voices::Get(Ped *ped, int sound)
{
	switch(ped->GetModelIndex()) {
	case COP:
		return Cop(sound);
	case NURSE:
		return Nurse(sound);
	case FAN:
		return Fan(sound, ped->GetModelIndex());
	case BOSS:
		return Boss(ped->GetModelIndex(), sound);
	default:
		return Other(sound);
	}
}
"""
CALLS_NEW = VOICES + """
typedef int (Voices::*GetVoice)(int sound);
typedef int (Voices::*GetVoiceOfModel)(int sound, int model);

struct VoiceRow
{
	short model;
	GetVoice get;
};

struct ModelRow
{
	short model;
	GetVoiceOfModel get;
};

static const VoiceRow aVoices[] = {
	{ COP, &Voices::Cop },
	{ NURSE, &Voices::Nurse },
};

static const ModelRow aModels[] = {
	{ FAN, &Voices::Fan },
};

int
Voices::Get(Ped *ped, int sound)
{
	for(const VoiceRow &row : aVoices)
		if(row.model == ped->GetModelIndex())
			return (this->*row.get)(sound);

	for(const ModelRow &other : aModels)
		if(other.model == ped->GetModelIndex())
			return (this->*other.get)(sound, ped->GetModelIndex());

	switch(ped->GetModelIndex()) {
	case BOSS:
		return Boss(ped->GetModelIndex(), sound);
	default:
		return Other(sound);
	}
}
"""


class Functions(unittest.TestCase):
    """Rows that name a function"""
    def setUp(self):
        self.was, rowtable.FUNCTIONS = rowtable.FUNCTIONS, True

    def tearDown(self):
        rowtable.FUNCTIONS = self.was

    def test_the_same(self):
        self.assertEqual(said(CALLS, CALLS_NEW), "")

    def test_marked(self):
        text = lambda old, new: rowtable.check({"src/core/a.cpp": (old, new)})[0][2]  # noqa: E731
        self.assertIn(rowtable.MARK, text(CALLS, CALLS_NEW))
        self.assertNotIn(rowtable.MARK, text(OLD, NEW))
        self.assertNotIn(rowtable.MARK, text(TEXTS, TEXTS_NEW))

    def test_off(self):
        rowtable.FUNCTIONS = False
        self.assertNotEqual(said(CALLS, CALLS_NEW), "")

    def test_planted_faults(self):
        for a, b in (("COP, &Voices::Cop", "COP, &Voices::Nurse"), ("	{ NURSE, &Voices::Nurse },\n", ""), ("{ FAN, ", "{ BOSS, "), ("&Voices::Fan", "&Others::Fan"),
                     ("	case BOSS:\n", "	case COP:\n	case BOSS:\n"), ("return Other(sound);", "return Cop(sound);"), ("row.get)(sound)", "row.get)(sound + 1)"),
                     ("(this->*row", "(ped->*row"), ("row.model == ped", "row.model != ped"), ("return (this->*row.get)(sound);", "(this->*row.get)(sound);"),
                     ("typedef int (Voices::*GetVoice)", "typedef int Unused;\ntypedef int (Voices::*GetVoice)")):
            self.assertEqual(CALLS_NEW.count(a) > 0, True, a)
            self.assertNotEqual(said(CALLS, CALLS_NEW.replace(a, b, 1)), "", b)

    def test_an_input_that_may_change_something(self):
        self.assertNotEqual(said(CALLS.replace("GetModelIndex", "TakeModel"), CALLS_NEW.replace("GetModelIndex", "TakeModel")), "")


CAMS = """enum { NEAR_CAM = 1, FAR_CAM, TOP_CAM, SIDE_CAM, NO_CAM };
int gCount;
struct Vec { float x; };
struct Cam {
	enum { MODE_CAR = 1, MODE_PED, MODE_BOAT, MODE_TRAIN, MODE_NONE };
	short Mode;
	float Speed;
	void Car(const Vec &target, float speed);
	void Ped(const Vec &target, float speed);
	void Boat(const Vec &target, float speed);
	void Train(const Vec &target, float speed);
	void Dead(void);
};
struct LowCam : Cam { void Ped(const Vec &target, float speed); };
"""
CAM_OLD = CAMS + """
static void
ProcessMode(Cam *cam, const Vec &target, float other)
{
	switch(cam->Mode) {
	case Cam::MODE_CAR:
		cam->Car(target, cam->Speed);
		break;
	case Cam::MODE_PED:
	case Cam::MODE_BOAT:
		cam->Ped(target, cam->Speed);
		break;
	case Cam::MODE_TRAIN:
		cam->Train(target, cam->Speed);
		break;
	default:
		cam->Dead();
		break;
	}
}
"""
CAM_NEW = CAMS + """
typedef void (Cam::*ProcessCam)(const Vec &target, float speed);

struct ModeRow
{
	short mode;
	ProcessCam process;
};

static const ModeRow aModes[] = {
	{ Cam::MODE_CAR, &Cam::Car },
	{ Cam::MODE_PED, &Cam::Ped },
	{ Cam::MODE_BOAT, &Cam::Ped },
	{ Cam::MODE_TRAIN, &Cam::Train },
};

static void
ProcessMode(Cam *cam, const Vec &target, float other)
{
	for(const ModeRow &row : aModes) {
		if(row.mode == cam->Mode) {
			(cam->*row.process)(target, cam->Speed);
			return;
		}
	}
	cam->Dead();
}
"""
DOORS = HEAD + """
static void
Turn(int32 door)
{
	gOther = 0;
	switch(door) {
	case RED:
		gVolume = 1;
		Play(3, 0.5f);
		break;
	case BLUE:
		gVolume = 2;
		Play(4, 0.5f);
		break;
	case GREEN:
		++gCount;
		break;
	case GREY:
		Play(7, 1.0f);
		break;
	default:
		break;
	}
}
"""
DOORS_NEW = HEAD + """
static void
Turn(int32 door)
{
	struct Row { int32 door; int volume; int sample; };
	static const Row aRows[] = { { RED, 1, 3 }, { BLUE, 2, 4 } };
	struct Counter { int32 door; int *count; };
	static const Counter aCounters[] = { { GREEN, &gCount } };
	gOther = 0;
	for(const Row &row : aRows)
		if(row.door == door) {
			gVolume = row.volume;
			Play(row.sample, 0.5f);
			return;
		}
	for(const Counter &counter : aCounters)
		if(counter.door == door) {
			++*counter.count;
			return;
		}
	switch(door) {
	case GREY:
		Play(7, 1.0f);
		break;
	default:
		break;
	}
}
"""
RUNS = COUNT.replace("	default: Play(0, 0.0f); break;\n", "	default: break;\n").replace("case GREEN: ++gOther; break;", "case GREEN: ++gOther;")
RUNS_NEW = COUNT_NEW.replace("	Play(0, 0.0f);\n", "")


class Wider(unittest.TestCase):
    """The three kinds of tables that the owner allowed on 30 December 2026"""
    def faults(self, old, new, *changes):
        self.assertEqual(said(old, new), "")
        for a, b in changes:
            self.assertEqual(new.count(a) > 0, True, a)
            self.assertNotEqual(said(old, new.replace(a, b, 1)), "", (a, b))

    def test_blocks_in_the_smaller_switch(self):
        """A case that stays may be a block with what it declares: the three that lane mac found on 30 December 2026"""
        for block in ("{ extern int gOther; gOther = 1; if(gOther == 7) { gCount = 0; return; } break; }", "{ int a = 3; Play(a, 1.0f); return; break; }", "if(gCount) return; ++gOther; break;"):
            old = COUNT.replace("	default: Play", "	case GREY: %s\n	default: Play" % block)
            new = COUNT_NEW.replace("	Play(0, 0.0f);\n", "	switch(kind) {\n	case GREY: %s\n	default: Play(0, 0.0f); break;\n	}\n" % block)
            self.assertNotIn("GREY: %s", old + new)
            self.assertEqual(said(old, new), "", block)
            for a, b in (("gOther = 1", "gOther = 2"), ("== 7", "== 8"), ("gCount = 0; return;", "gCount = 0;"), ("int a = 3; ", "int a = 4; "), ("Play(a, 1.0f); return;", "Play(a, 1.0f);"), ("1.0f", "2.0f"), ("if(gCount) return;", "if(!gCount) return;"),
                         ("++gOther; break;", "++gOther;"), ("break; }", "}"), ("extern int gOther; ", ""), ("case GREY: ", "case BLUE: ")):
                worse = new.replace(block, block.replace(a, b)) if "case" not in a else new.replace(a, b)
                if worse != new and not ("return; break; }" in block and a == "break; }"):  # nobody reaches that one
                    self.assertNotEqual(said(old, worse), "", (block, a, b))

    def off(self, name, old, new):
        was = getattr(rowtable, name)
        try:
            setattr(rowtable, name, False)
            self.assertNotEqual(said(old, new), "", name)
        finally:
            setattr(rowtable, name, was)

    def test_functions_of_another_class(self):
        self.off("OBJECTS", CAM_OLD, CAM_NEW)
        self.faults(CAM_OLD, CAM_NEW, ("MODE_CAR, &Cam::Car", "MODE_CAR, &Cam::Ped"), ("	{ Cam::MODE_BOAT, &Cam::Ped },\n", ""), ("MODE_BOAT, &Cam::Ped", "MODE_BOAT, &Cam::Boat"),
                    ("MODE_PED, ", "MODE_NONE, "), ("&Cam::Train", "&LowCam::Train"), ("&Cam::Train", "&Train"), ("&Cam::Train", "Cam::Train"), ("(cam->*row", "(this->*row"), ("(cam->*row", "(other->*row"),
                    ("(target, cam->Speed)", "(target, other)"), ("(target, cam->Speed)", "(target)"), ("			return;\n", ""), ("			return;\n", "			break;\n"),
                    ("row.mode == cam", "row.mode != cam"), ("			return;\n", "			cam->Dead();\n			return;\n"), ("	cam->Dead();\n}", "}"), ("::MODE_TRAIN, ", "::MODE_CAR, "),
                    ("(cam->*row.process)(target, cam->Speed);", "gCount = (cam->*row.process)(target, cam->Speed);"), ("typedef void (Cam::*", "typedef void (LowCam::*"))

    def test_only_a_pointer_of_just_this_class(self):
        for head in ("LowCam *cam", "Cam &cam", "Cam **cam", "Low::Cam *cam", "Ptr<Cam> cam", "Cam *&cam", "auto *cam", "struct Cam *cam"):  # the last one is right, but not needed
            a, b = CAM_OLD.replace("Cam *cam", head), CAM_NEW.replace("Cam *cam", head)
            self.assertNotEqual(said(a, b), "", head)
        self.assertEqual(said(CAM_OLD.replace("Cam *cam", "const Cam *cam"), CAM_NEW.replace("Cam *cam", "const Cam *cam")), "")  # the compiler asks for const functions then
        for line in ("	LowCam *cam = gLow;\n", "	Cam *cam = gCam;\n"):  # another variable of that name
            a, b = CAM_OLD.replace("{\n	switch", "{\n" + line + "	switch"), CAM_NEW.replace("{\n	for", "{\n" + line + "	for")
            self.assertNotEqual(said(a, b), "", line)

    def test_a_call_that_gives_the_pointer(self):
        old, new = CAM_OLD.replace("cam->", "Cams::Get(FAR_CAM)->"), CAM_NEW.replace("cam->", "Cams::Get(FAR_CAM)->")
        old, new = (t.replace("switch(Cams::Get(FAR_CAM)->Mode)", "switch(other)").replace("== Cams::Get(FAR_CAM)->Mode", "== other") for t in (old, new))
        for text, right in (("static Cam *Get(int n);", True), ("Cam *Get(int n);", False), ("static LowCam *Get(int n);", False), ("static Cam &Get(int n);", False), ("static const Cam *Get(int n);", False),
                            ("static Cam *Get(int n); static LowCam *Get(short n);", False), ("static Cam **Get(int n);", False), ("static Ptr<Cam> Get(int n);", False), ("static CamPointer Get(int n);", False), ("int n;", False)):
            with mock.patch.object(rowtable, "class_text", lambda name: (text,) if name == "Cams" else ()):
                self.assertEqual(said(old, new) == "", right, text)
        with mock.patch.object(rowtable, "class_text", lambda name: ("static Cam *Get(int n);",) if name == "Cams" else ()):
            self.faults(old, new, ("Cams::Get(FAR_CAM)->*", "Cams::Get(TOP_CAM)->*"), ("Cams::Get(FAR_CAM)->*", "Cams::Get()->*"), ("Cams::Get(FAR_CAM)->*", "Others::Get(FAR_CAM)->*"), ("MODE_CAR, &Cam::Car", "MODE_CAR, &Cam::Ped"))
            for line in ("	struct Cams { static Cam *Get(int n); };\n",):
                self.assertNotEqual(said(old.replace("{\n	switch", "{\n" + line + "	switch"), new.replace("{\n	for", "{\n" + line + "	for")), "")
        with mock.patch.object(rowtable, "class_text", lambda name: ("static Cam *Get(int n);",) * 2):  # two classes of that name
            self.assertNotEqual(said(old, new), "")

    def test_a_class_that_the_function_hides(self):
        line = "	struct Cam { enum { MODE_CAR = 9 }; };\n"
        self.assertNotEqual(said(CAM_OLD.replace("{\n	switch", "{\n" + line + "	switch"), CAM_NEW.replace("{\n	for", "{\n" + line + "	for")), "")

    def test_several_loops_with_a_bare_return(self):
        self.off("LEAVES", DOORS, DOORS_NEW)
        self.faults(DOORS, DOORS_NEW, ("{ RED, 1, 3 }", "{ RED, 2, 3 }"), ("{ RED, 1, 3 }", "{ BLUE, 1, 3 }"), ("{ BLUE, 2, 4 }", "{ GREEN, 2, 4 }"), (", { BLUE, 2, 4 }", ""), ("&gCount", "&gOther"),
                    ("			Play(row.sample, 0.5f);\n			return;\n", "			Play(row.sample, 0.5f);\n"), ("			Play(row.sample, 0.5f);\n			return;\n", "			Play(row.sample, 0.5f);\n			break;\n"),
                    ("			++*counter.count;\n			return;\n", "			++*counter.count;\n"), ("			++*counter.count;\n			return;\n", "			++*counter.count;\n			break;\n"),
                    ("{ GREEN, &gCount }", "{ GREY, &gCount }"), ("	case GREY:\n		Play(7", "	case GREEN:\n		Play(7"), ("	switch(door) {\n	case GREY", "	switch(gOther) {\n	case GREY"), ("Play(7, 1.0f);", "Play(8, 1.0f);"))

    def test_what_stands_behind_several_loops(self):
        old = DOORS.replace("	default:\n		break;\n	}\n", "	default:\n		break;\n	}\n	gWet = 0.0f;\n")
        new = DOORS_NEW.replace("	default:\n		break;\n	}\n", "	default:\n		break;\n	}\n	gWet = 0.0f;\n")
        self.assertNotEqual(said(old, new), "")  # a row returns, so it leaves the last line out
        right = new.replace("			return;\n", "			gWet = 0.0f;\n			return;\n")
        self.assertEqual(said(old, right), "")
        self.assertNotEqual(said(old, right.replace("			gWet = 0.0f;\n", "", 1)), "")

    def test_a_case_that_runs_on_into_an_empty_default(self):
        self.off("RUNS_ON", RUNS, RUNS_NEW)
        self.faults(RUNS, RUNS_NEW, ("{ GREEN, &gOther }", "{ GREEN, &gCount }"), (", { GREEN, &gOther }", ""), ("{ BLUE, &gCount }", "{ GREY, &gCount }"))
        self.assertEqual(said(RUNS.replace("default: break;", "case GREY: default: break;"), RUNS_NEW), "")
        for behind in ("default: Play(0, 0.0f); break;", "default: return;", "case GREY: break; default: break;", "case GREY: ++gCount; break;", "case GREY: break;", "default: ++gCount;", "default: break; ++gCount;"):
            self.assertNotEqual(said(RUNS.replace("default: break;", behind), RUNS_NEW), "", behind)
        self.assertNotEqual(said(RUNS.replace("BLUE: ++gCount; break;", "BLUE: ++gCount;"), RUNS_NEW), "")  # runs on into a case that does something



BRANCHES = HEAD + """
struct CPad { short Mode; static CPad *GetPad(int32 pad); static CPad *TakePad(int32 pad); };
void Print(const char *text);
#define X(f) ((f) * 2)
static void
Texts(bool onFoot, int32 kind)
{
	gOther = 0;
	switch(kind) {
	case RED: gOther = X(1); break;
	case BLUE: gOther = X(2); break;
	}
	if(onFoot) {
		switch(CPad::GetPad(0)->Mode) {
		case 0: Print("A"); Play(X(1), 0.5f); Print("B"); break;
		case 1: Print("C"); Play(X(1), 0.5f); Print("A"); break;
		default: return;
		}
	} else {
		Print("Z");
		switch(CPad::GetPad(0)->Mode) {
		case 0: Print("D"); break;
		case 1: Print("E"); break;
		default: return;
		}
	}
	gCount = 0;
	Print("End");
#undef X
}
"""
BRANCHES_TABLES = """struct FootRow { short mode; const char *first; const char *second; };
static const FootRow aFootRows[] = { { 0, "A", "B" }, { 1, "C", "A" } };
struct CarRow { short mode; const char *text; };
static const CarRow aCarRows[] = { { 0, "D" }, { 1, "E" } };
"""
BRANCHES_NEW = BRANCHES.replace("static void\nTexts", BRANCHES_TABLES + "static void\nTexts").replace(
    BRANCHES[BRANCHES.index("	if(onFoot)"):BRANCHES.index("#undef X")], """	if(onFoot) {
		for(const FootRow &row : aFootRows)
			if(row.mode == CPad::GetPad(0)->Mode) {
				Print(row.first); Play(X(1), 0.5f); Print(row.second);
				gCount = 0;
				Print("End");
				return;
			}
	} else {
		Print("Z");
		for(const CarRow &row : aCarRows)
			if(row.mode == CPad::GetPad(0)->Mode) {
				Print(row.text);
				gCount = 0;
				Print("End");
				return;
			}
	}
""")


class OnlyDefault(unittest.TestCase):
    """ControllerTextKeyboard.cpp, 31 December 2026: a table took all cases of a switch, and `switch (key) { default: return ...; }` stayed"""
    def test_only_default(self):
        old = "int f(int k)\n{\n	switch (k) {\n	case 1: return 2;\n	default: return g(k);\n	}\n	return 0;\n}\n"
        ask = lambda a, b: bool(rowtable.only_default({"src/a.cpp": (a, b)}))  # noqa: E731
        lone = old.replace("	case 1: return 2;\n", "")
        self.assertTrue(ask(old, lone))
        self.assertTrue(ask(old, lone.replace("return g(k)", 'log("case 1:"); break')))  # `case` in a text is none
        self.assertTrue(ask(old + lone, lone + lone))
        for a, b in ((old, old), (lone, lone), (lone, old), (old, "int f(int k)\n{\n	return g(k);\n}\n"), (old, old.replace("	case 1: return 2;\n	default: return g(k);\n", "	default: return g(k);\n	case 1: return 2;\n")),
                     (old, old + "// switch (k) { default: }\n")):
            self.assertFalse(ask(a, b), b)

    def test_only_a_new_step(self):
        import own
        texts = (OLD, NEW.replace("	gCount++;", "	switch(sound) {\n	default: gCount++;\n	}"))
        for tip, times in ((None, 1), ("c", 0)):
            with mock.patch.object(own.trial, "texts", lambda *a: texts), mock.patch.object(own.rowtable, "check", lambda *a: [("src/a.cpp", "", "fine")]):
                found = own.compared("L", ["src/a.cpp"], "b", tip)
            self.assertEqual(len(found[0]), times)
            self.assertEqual(found[1], "" if times else "fine")


class InABranch(unittest.TestCase):
    """A switch in a branch of an `if`, with a rest behind the `if`: FrontendController.cpp, PrintController"""
    def test_the_same(self):
        self.assertEqual(said(BRANCHES, BRANCHES_NEW), "")
        one = BRANCHES_NEW[:BRANCHES_NEW.index("	} else {\n")] + BRANCHES[BRANCHES.index("	} else {\n"):]
        one = one.replace("struct CarRow { short mode; const char *text; };\nstatic const CarRow aCarRows[] = { { 0, \"D\" }, { 1, \"E\" } };\n", "")
        self.assertNotEqual(said(BRANCHES, one), "")  # for another mode the last lines would run now
        self.assertEqual(said(BRANCHES, one.replace("	} else {", "		return;\n	} else {")), "")  # only one of the two
        self.assertEqual(said(BRANCHES, BRANCHES_NEW.replace('Print("End");\n				return;', 'Print("End");\n				break;')), "")  # nothing stands behind the loops

    def test_off(self):
        try:
            rowtable.INSIDE = False
            self.assertNotEqual(said(BRANCHES, BRANCHES_NEW), "")
            self.assertEqual(said(OLD, NEW), "")
        finally:
            rowtable.INSIDE = True

    def test_planted_faults(self):
        n = 0
        end = "				gCount = 0;\n				Print(\"End\");\n				return;\n"
        for a, b in (('{ 0, "A", "B" }', '{ 0, "B", "A" }'), ('{ 0, "A", "B" }', '{ 2, "A", "B" }'), (', { 1, "C", "A" }', ""), ('{ 1, "E" }', '{ 1, "D" }'), ("&row : aFootRows", "&row : aCarRows"),
                     ("				gCount = 0;\n", ""), ('				Print("End");\n', ""), (end, end.replace("				return;\n", "")), (end, "				break;\n"),
                     ("	}\n#undef", "	}\n	gCount = 0;\n#undef"), ("	}\n#undef", '	}\n	gCount = 0;\n	Print("End");\n#undef'), ("if(onFoot)", "if(!onFoot)"), ("	} else {\n", "	}\n	{\n"),
                     ('		Print("Z");\n', ""), ('Print("Z")', 'Print("Y")'), ("GetPad(0)", "GetPad(1)"), ("GetPad(0)", "TakePad(0)"), ("row.mode ==", "row.mode !="), ("X(1), 0.5f); Print(row", "X(2), 0.5f); Print(row"),
                     ("gOther = X(2)", "gOther = X(1)"), ("	gOther = 0;\n", ""), ("#undef X\n", ""), ("row.first); Play(X(1), 0.5f); Print(row.second", "row.second); Play(X(1), 0.5f); Print(row.first"),
                     ("	} else {\n		Print(\"Z\");\n", "	} else {\n		return;\n		Print(\"Z\");\n"), ("		for(const FootRow", "		if(kind)\n		for(const FootRow"),
                     ("		for(const CarRow", "		gCount = 1;\n		for(const CarRow"), ("const char *first; const char *second;", "const char *second; const char *first;")):
            self.assertGreater(BRANCHES_NEW.count(a), 0, a)
            self.assertNotEqual(said(BRANCHES, BRANCHES_NEW.replace(a, b, 1)), "", (a, b))
            n += 1
        self.assertEqual(n, 27)

    def test_a_call_that_is_not_known_or_a_variable_in_the_head(self):
        self.assertNotEqual(said(BRANCHES.replace("GetPad(0)", "TakePad(0)"), BRANCHES_NEW.replace("GetPad(0)", "TakePad(0)")), "")
        self.assertNotEqual(said(BRANCHES.replace("GetPad(0)", "GetPad(gCount)"), BRANCHES_NEW.replace("GetPad(0)", "GetPad(gCount)")), "")
        self.assertNotEqual(said(BRANCHES.replace("if(onFoot)", "if(int row = kind)"), BRANCHES_NEW.replace("if(onFoot)", "if(int row = kind)")), "")

    def test_the_rest_only_moved(self):
        """No table: another recipe has to look at it"""
        new = BRANCHES.replace('		case 1: Print("E"); break;', '		case 1: Print("E"); gCount = 0; Print("End"); return;')
        self.assertNotEqual(new, BRANCHES)
        self.assertNotEqual(said(BRANCHES, new), "")


class Overloads(unittest.TestCase):
    """Several functions of one name in the file, such as the four CPed::SetObjective: they are told apart by their place"""
    MORE = "\nstatic void\nQueue(float loud)\n{\n\tgWet = loud;\n}\n"
    LESS = "\nstatic void\nQueue(int32 sound, int32 other)\n{\n\tgOther = other;\n}\n"

    def test_one_of_several(self):
        for before, after in (("", self.MORE), (self.MORE, ""), (self.LESS, self.MORE)):
            old, new = [t.replace("\nstatic void\nQueue(int32 sound)", before + "\nstatic void\nQueue(int32 sound)", 1) + after for t in (OLD, NEW)]
            self.assertEqual(said(old, new), "")
            for a, b in (("{ BLUE, 10, 3, 0.5f }", "{ BLUE, 10, 4, 0.5f }"), ("gVolume = 0;", "gVolume = 1;"), ("Queue(int32 sound)\n", "Queue(uint32 sound)\n")) + \
                    ((("gWet = loud;", "gWet = 0.0f;"),) if self.MORE in new else ()) + ((("gOther = other;", "gOther = sound;"),) if self.LESS in new else ()):
                self.assertEqual(new.count(a), 1, a)
                self.assertNotEqual(said(old, new.replace(a, b)), "", a)

    def test_the_functions_stay(self):
        old, new = OLD + self.MORE, NEW + self.MORE
        for other in (NEW, NEW + self.LESS, new + self.LESS, NEW.replace("\nstatic void\nQueue(", self.MORE + "\nstatic void\nQueue(", 1)):
            self.assertNotEqual(said(old, other), "")
        self.assertNotEqual(said(OLD, new), "")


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

    def test_functions(self):
        self.assertEqual(self.of(CALLS, CALLS_NEW), "")
        self.assertIn("another type", self.of(CALLS, CALLS_NEW.replace("	short model;\n	GetVoice get", "	int model;\n	GetVoice get")))
        for old in (CALLS.replace("int Cop(int sound);", "unsigned Cop(int sound);"), CALLS.replace("int Fan(int sound, int model);", "int Fan(int sound, short model);")):
            head = old[:old.index("int\nVoices::Get(")]
            self.assertIn("another kind of function", self.of(old, head + CALLS_NEW[len(VOICES):]))

    def test_wider(self):
        for old, new in ((CAM_OLD, CAM_NEW), (DOORS, DOORS_NEW), (RUNS, RUNS_NEW)):
            self.assertEqual(self.of(old, new), "")
        for name in ("Car", "Train"):  # another kind of function than the typedef says
            a = "void %s(const Vec &target, float speed)" % name
            old, new = (t.replace(a, a.replace("float speed", "int speed"), 1) for t in (CAM_OLD, CAM_NEW))
            self.assertIn("another kind of function", self.of(old, new))
        two = "void Train(const Vec &target, float speed);", "void Train(const Vec &target, float speed); void Train(const Vec &target, int speed);"
        self.assertNotEqual(self.of(CAM_OLD.replace(*two), CAM_NEW.replace(*two)), "")

    def test_a_name_that_the_class_has_too(self):
        own_cop = ("struct Voices {", "struct Voices {\n	enum { COP = 7 };")
        self.assertRegex(self.of(CALLS.replace(*own_cop), CALLS_NEW.replace(*own_cop)), "something else in the function|another type")

    def test_a_variable_in_the_table(self):
        self.assertIn("compiler refuses", self.of(OLD.replace("Play(4,", "Play(gCount,"), NEW.replace("20, 4,", "20, gCount,")))


if __name__ == "__main__":
    unittest.main()
