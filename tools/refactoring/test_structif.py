"""Tests of structif.py, and of unproven.judge() for a struct with an #if inside: python -m unittest test_structif. No compiler and no game."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import callorder  # noqa: E402
import everyswitch  # noqa: E402
import replayed  # noqa: E402
import structif  # noqa: E402
import test_unproven  # noqa: E402
import unproven  # noqa: E402

OLD = """void
CMenu::Draw(int from)
{
	int last = Last(from);
	int height = Height(from);
	float y = 40.0f;
#ifdef SCROLL
	int first = First(from);
#endif
#ifdef CUSTOM
	int chosen = Chosen(from);
#endif
	for(int i = 0; i < last; i++){
		Line(i, height, y);
#ifdef SCROLL
		Move(i, first);
#endif
#ifdef CUSTOM
		Mark(i, chosen);
#endif
		Show(i, height);
	}
	Done();
}
"""
STRUCT = """struct RowsOfPage
{
	int height;
#ifdef SCROLL
	int first;
#endif
#ifdef CUSTOM
	int chosen;
#endif
	float y;
};
"""
CALL = """		DrawRow(i, { height,
#ifdef SCROLL
			first,
#endif
#ifdef CUSTOM
			chosen,
#endif
			y });
"""
NEW = STRUCT + """
static void
DrawRow(int i, const RowsOfPage &rows)
{
	Line(i, rows.height, rows.y);
#ifdef SCROLL
	Move(i, rows.first);
#endif
#ifdef CUSTOM
	Mark(i, rows.chosen);
#endif
	Show(i, rows.height);
}

""" + OLD[:OLD.index("		Line(")] + CALL + OLD[OLD.index("	}\n"):]


class Lines(unittest.TestCase):
    def test_the_struct(self):
        body = STRUCT[STRUCT.index("{") + 1:STRUCT.rindex("}")]
        self.assertEqual(structif.of_struct(body), ["", "ifdef SCROLL", "ifdef CUSTOM", ""])
        for a, b in (("#endif\n#ifdef CUSTOM\n", "#else\n"), ("#ifdef CUSTOM", "#elif defined CUSTOM"), ("#endif\n#ifdef CUSTOM\n\tint chosen;\n", "#ifdef CUSTOM\n\tint chosen;\n#endif\n"),
                     ("#endif\n\tfloat y;", "\tfloat y;"), ("\tint first;\n", ""), ("\tint first;\n", "\tint\n"), ("\tint first;\n", "\tint first() { return 1; }\n"), ("#ifdef SCROLL\n", "#define SCROLL\n"),
                     ("#ifdef SCROLL\n", "#pragma pack(1)\n"), ("\tint height;\n#ifdef SCROLL\n", "\tint\n#ifdef SCROLL\n height;\n")):
            with self.subTest(b):
                self.assertEqual(body.count(a), 1)
                self.assertIsNone(structif.of_struct(body.replace(a, b)))

    def test_the_values(self):
        body = CALL[CALL.index("{") + 1:CALL.rindex("}")]
        self.assertEqual(structif.of_values(body), ["", "ifdef SCROLL", "ifdef CUSTOM", ""])
        self.assertEqual(structif.of_values("a, F(b, 2)\n#ifdef X\n, c\n#endif\n"), ["", "", "ifdef X"])
        for a, b in (("first,\n", "first\n"), ("first,\n", ",\n"), ("height,\n", "height\n"), ("\t\t\tfirst,\n", ""), ("#endif\n\t\t\ty", "#else\n\t\t\tz,\n#endif\n\t\t\ty"), ("first,\n", "first +\n"),
                     ("first,\n", ", first,\n")):
            with self.subTest(b):
                self.assertEqual(body.count(a), 1)
                self.assertNotEqual(structif.of_values(body.replace(a, b)), ["", "ifdef SCROLL", "ifdef CUSTOM", ""])

    def test_only_its_own_lines_go(self):
        out = structif.without(NEW, {"RowsOfPage"}, OLD)
        self.assertEqual(replayed.directives(out), replayed.directives(OLD))
        self.assertEqual(out.count("\n"), NEW.count("\n"))
        self.assertEqual(structif.without(NEW, {"Other"}, OLD), NEW)
        self.assertEqual(structif.without(NEW, {"RowsOfPage"}, OLD + STRUCT), NEW)  # not a new one
        swapped = NEW.replace("#ifdef SCROLL\n\t\t\tfirst", "#ifdef CUSTOM\n\t\t\tfirst")
        self.assertTrue(replayed.directives(structif.without(swapped, {"RowsOfPage"}, OLD)) - replayed.directives(OLD))


class Judged(unittest.TestCase):
    """The whole of unproven.judge() with a repository of its own"""
    def judge(self, new, old=OLD):
        case = test_unproven.Repository("setUp")
        case.setUp()
        self.addCleanup(case.doCleanups)
        base = case.commit(old, "menu")
        case.commit(new, "step")
        with mock.patch.object(replayed, "folders", lambda b, t: lambda: None), mock.patch.object(replayed, "state", lambda f, b: {}):
            return unproven.judge([test_unproven.FILE], base, "HEAD", "V")

    def test_right(self):
        no, why, read = self.judge(NEW)
        self.assertEqual(([], []), (no, read))
        self.assertIn("every field followed", why)

    def test_faults(self):
        S, U, V = (lambda a, b: NEW.replace(STRUCT, STRUCT.replace(a, b))), (lambda a, b: NEW.replace(a, b)), (lambda a, b: NEW.replace(CALL, CALL.replace(a, b)))
        faults = {
            "another #if in the struct": S("ifdef SCROLL", "ifdef CUSTOM"), "turned round in the struct": S("ifdef SCROLL", "ifndef SCROLL"),
            "none in the struct": S("#ifdef SCROLL\n\tint first;\n#endif\n", "\tint first;\n"), "an #else in the struct": S("\tint first;\n#endif", "\tint first;\n#else\n\tint other;\n#endif"),
            "another #if at the value": V("ifdef SCROLL", "ifdef CUSTOM"), "turned round at the value": V("ifdef SCROLL", "ifndef SCROLL"),
            "none at the value": V("#ifdef SCROLL\n\t\t\tfirst,\n#endif\n", "\t\t\tfirst,\n"), "an #else at the value": V("\t\t\tfirst,\n#endif", "\t\t\tfirst,\n#else\n\t\t\t0,\n#endif"),
            "both under one #if": V("#endif\n#ifdef CUSTOM\n", ""),
            "another #if at the use": U("#ifdef SCROLL\n\tMove(i, rows", "#ifdef CUSTOM\n\tMove(i, rows"), "turned round at the use": U("#ifdef SCROLL\n\tMove(i, rows", "#ifndef SCROLL\n\tMove(i, rows"),
            "none at the use": U("#ifdef SCROLL\n\tMove(i, rows.first);\n#endif\n", "\tMove(i, rows.first);\n"), "an #else at the use": U("\tMove(i, rows.first);\n#endif", "\tMove(i, rows.first);\n#else\n\tMove(i, 0);\n#endif"),
            "no use": U("#ifdef SCROLL\n\tMove(i, rows.first);\n#endif\n", ""),
            "a field without a value": V("#ifdef CUSTOM\n\t\t\tchosen,\n#endif\n", ""), "a plain field without a value": V("\t\t\ty });", "\t\t});"),
            "another order between the braces": V("height,\n", "y,\n").replace("\t\t\ty });", "\t\t\theight });"),
            "the two switched fields in another order": V("#ifdef SCROLL\n\t\t\tfirst,\n#endif\n#ifdef CUSTOM\n\t\t\tchosen,\n#endif\n", "#ifdef CUSTOM\n\t\t\tchosen,\n#endif\n#ifdef SCROLL\n\t\t\tfirst,\n#endif\n"),
            "another order in the struct": S("#ifdef SCROLL\n\tint first;\n#endif\n#ifdef CUSTOM\n\tint chosen;\n#endif\n", "#ifdef CUSTOM\n\tint chosen;\n#endif\n#ifdef SCROLL\n\tint first;\n#endif\n"),
            "another value": V("\t\t\tfirst,", "\t\t\tchosen,"), "the wrong field": U("Mark(i, rows.chosen)", "Mark(i, rows.height)"),
            "another type": S("int first;", "float first;"), "a reference": S("int first;", "int &first;"), "an array": S("int first;", "int first[2];"),
            "written by the helper": U("\tShow(i, rows.height);", "\trows.height++;\n\tShow(i, rows.height);"),
            "a new #if around old code": U("\tShow(i, rows.height);\n", "#ifdef SCROLL\n\tShow(i, rows.height);\n#endif\n"),
            "a new #if around nothing": U("\tDone();\n", "#ifdef SCROLL\n#endif\n\tDone();\n"), "a new line outside": U("struct RowsOfPage", "int gNew;\n\nstruct RowsOfPage"),
            "a #define": S("struct RowsOfPage\n{\n", "struct RowsOfPage\n{\n#define SCROLL\n"), "a start value": S("int first;", "int first = 0;")}
        self.assertEqual(len(set(faults.values()) - {NEW}), len(faults))
        for name, new in sorted(faults.items()):
            with self.subTest(name):
                self.assertTrue(self.judge(new)[0], name)


CORNERS = """void
CPed::Walk(int size)
{
	int left = 0;
	int right = 0;
	int top = 0;
	if (Look()) {
#ifndef BETTER
		if (Upside()) {
			Stop();
		} else {
#else
			Begin(size);
#endif
			left = Left(size);
			right = Right(size);
			top = Top(size);
#ifndef BETTER
		}
		if (left && right)
			top = 0;
#endif
	}
	Go(left, right, top);
}
"""
CORNERS_NEW = """struct Corners
{
	int left;
	int right;
	int top;
};

static void
FindCorners(int size, Corners &c)
{
#ifdef BETTER
	Begin(size);
#endif
	c.left = Left(size);
	c.right = Right(size);
	c.top = Top(size);
}

void
CPed::Walk(int size)
{
	Corners c = { 0, 0, 0 };
	if (Look()) {
#ifndef BETTER
		if (Upside()) {
			Stop();
		} else {
#endif
			FindCorners(size, c);
#ifndef BETTER
		}
		if (c.left && c.right)
			c.top = 0;
#endif
	}
	Go(c.left, c.right, c.top);
}
"""


class CutInTwo(Judged):
    """An #if with an #else, of which one part goes into the helper"""
    def judge(self, new, old=CORNERS, recipe="R"):
        case = test_unproven.Repository("setUp")
        case.setUp()
        self.addCleanup(case.doCleanups)
        base = case.commit(old, "walk")
        case.commit(new, "step")
        with mock.patch.object(replayed, "folders", lambda b, t: lambda: None), mock.patch.object(replayed, "state", lambda f, b: {}), \
                mock.patch.object(callorder, "src_texts", lambda tip: {test_unproven.FILE: new}):
            return unproven.judge([test_unproven.FILE], base, "HEAD", recipe)[0]

    OTHER = CORNERS.replace("\tGo(left", "#ifdef BETTER\n\tMore();\n#endif\n\tGo(left"), CORNERS_NEW.replace("\tGo(c.left", "#ifdef BETTER\n\tMore();\n#endif\n\tGo(c.left")

    def test_right(self):
        self.assertEqual(self.judge(self.OTHER[1], self.OTHER[0]), [])

    def test_faults(self):
        old, new = self.OTHER
        helper, H = new[new.index("static void"):new.index("void\nCPed::Walk")], lambda a, b: new.replace(helper, helper.replace(a, b))
        for name, text in (("turned round in the helper", H("#ifdef", "#ifndef")), ("none in the helper", H("#ifdef BETTER\n\tBegin(size);\n#endif\n", "\tBegin(size);\n")),
                           ("lost in the helper", H("#ifdef BETTER\n\tBegin(size);\n#endif\n", "")), ("another one in the helper", H("BETTER", "SCROLL")), ("behind it", H("#ifdef BETTER\n\tBegin(size);\n#endif\n\tc.left = Left(size);\n", "\tc.left = Left(size);\n#ifdef BETTER\n\tBegin(size);\n#endif\n")),
                           ("more inside", H("#endif\n\tc.left = Left(size);", "\tc.left = Left(size);\n#endif")), ("a #define", H("#ifdef BETTER", "#define BETTER\n#ifdef BETTER")),
                           ("an #undef behind it", H("#endif\n", "#endif\n#undef BETTER\n")), ("a new #if around old code", H("\tc.top = Top(size);", "#ifdef BETTER\n\tc.top = Top(size);\n#endif")),
                           ("turned round in the caller", new.replace("#ifndef BETTER\n\t\tif (Upside", "#ifdef BETTER\n\t\tif (Upside")), ("the call under the #if", new.replace("#endif\n\t\t\tFindCorners(size, c);\n", "\t\t\tFindCorners(size, c);\n#endif\n")),
                           ("the start kept in both", new.replace("\t\t\tFindCorners", "#ifdef BETTER\n\t\t\tBegin(size);\n#endif\n\t\t\tFindCorners")), ("fields swapped", H("c.left = Left", "c.left = Right"))):
            with self.subTest(name):
                self.assertNotEqual(text, new)
                self.assertTrue(self.judge(text, old))

    def test_the_lines(self):
        count = replayed.collections.Counter
        old = "#ifdef A\n#else\n#endif\n"
        for more, left in ((["#ifdef A", "#endif"], []), (["#ifdef A", "#endif", "#else"], []), (["#ifdef B", "#endif"], ["#ifdef B", "#endif"]), (["#endif"], ["#endif"]), (["#ifdef A"], ["#ifdef A"]),
                           (["#ifdef A", "#endif", "#define X"], ["#define X"]), (["#else"], ["#else"]), (["#elif A", "#ifdef A", "#endif"], ["#elif A"])):
            self.assertEqual(replayed.cut_in_two(count(more), old, "#ifdef A\n\tF();\n#else\n#endif\n"), count(left), more)
        for new in ("#ifdef A\n#endif\n", "#ifdef A\n\n#else\n\tF();\n#endif\n", "#ifdef A\n\tF();\n#else\n#endif\n#ifdef A\n\tF();\n#else\n\t// nothing\n#endif\n#ifdef A\n#endif\n"):
            self.assertEqual(replayed.cut_in_two(count(["#ifdef A", "#endif"]), "#ifdef A\n\tF();\n#endif\n", new), count(["#ifdef A", "#endif"]), new)


class CutInTwoByE(CutInTwo):
    """The same with a struct that stood there before, so the step is a plain Recipe E"""
    NEW = CutInTwo.OTHER[1]
    HELPER = NEW[NEW.index("static void"):NEW.index("void\nCPed::Walk")]
    OTHER = NEW.replace(HELPER, "").replace("#endif\n\t\t\tFindCorners(size, c);\n", "#else\n\t\t\tBegin(size);\n#endif\n\t\t\tc.left = Left(size);\n\t\t\tc.right = Right(size);\n\t\t\tc.top = Top(size);\n"), NEW

    def judge(self, new, old=CORNERS, recipe="E"):
        return super().judge(new, old, recipe)


class Together(unittest.TestCase):
    """everyswitch.py compiles every combination of the switches in the struct"""
    def test_all(self):
        choice = {"ON_SCROLL": "SCROLL", "OFF_CUSTOM": "CUSTOM", "ON_OTHER": "OTHER"}
        self.assertEqual(everyswitch.together(OLD, NEW, choice), ["OFF_CUSTOM /DON_SCROLL"])
        self.assertEqual(everyswitch.together(OLD, OLD, choice), [])
        self.assertEqual(everyswitch.describe("OFF_CUSTOM /DON_SCROLL"), "CUSTOM off, SCROLL on")


if __name__ == "__main__":
    unittest.main()
