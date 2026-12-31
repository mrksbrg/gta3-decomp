"""Tests of picknum.py, the check of Recipe Q, with planted faults: python -m unittest test_picknum. No compiler and no game."""
import itertools
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import own  # noqa: E402
import picknum  # noqa: E402
import unproven  # noqa: E402

F = "src/core/PadCar.cpp"
PAD = """class CControllerState
{
public:
	int16 LeftStickX, LeftStickY;
	int16 Square, Triangle, Cross, Circle;
	float GetLeftStickX(void) { return LeftStickX/32767.0f; };
};
class CPad
{
public:
	CControllerState NewState;
	CControllerState OldState;
	int16 Mode;
};
"""
FRONT = """#include "common.h"

static bool
IsJustDown(int16 now, int16 before)
{
	return !!(now && !before);
}

#ifdef DETECT_PAD_INPUT_SWITCH
#define CURMODE (IsAffectedByController ? Mode : 0)
#else
#define CURMODE (Mode)
#endif

"""
HELPER = """static int16
PickByMode(int16 mode, const int16 (&values)[4])
{
	return mode >= 0 && mode < ARRAY_SIZE(values) ? values[mode] : 0;
}

"""


def old(head, values, asked="CURMODE", zero="false"):
    """Two numbers of one value stand at one case, as in the game"""
    out = "%s\n{\n\tif ( ArePlayerControlsDisabled() )\n\t\treturn 0;\n\n\tswitch (%s)\n\t{\n" % (head, asked)
    for v in dict.fromkeys(values):
        out += "".join("\t\tcase %d:\n" % n for n, x in enumerate(values) if x == v) + "\t\t{\n\t\t\treturn %s;\n\n\t\t\tbreak;\n\t\t}\n\n" % v
    return out + "\t}\n\n\treturn %s;\n}\n" % zero


def new(head, values, asked="CURMODE", twice=""):
    return "%s\n{\n\tif ( ArePlayerControlsDisabled() )\n\t\treturn 0;\n\n\treturn %sPickByMode(%s, { %s });\n}\n" % (head, twice, asked, ", ".join(values))


HORN = ("bool CPad::GetHorn(void)", ["!!NewState.Square", "!!NewState.Cross", "!!NewState.Cross", "!!NewState.Circle"], "CURMODE", "!!")
DOWN = ("bool CPad::HornJustDown(void)", ["IsJustDown(NewState.%s, OldState.%s)" % (k, k) for k in ("Square", "Cross", "Circle", "Square")], "CURMODE", "!!")
BRAKE = ("int16 CPad::GetHandBrake(void)", ["NewState.Square", "NewState.Square", "NewState.Triangle", "NewState.Circle"], "CURMODE", "")
GUN = ("static int16\nTurnGunWith(int16 mode, int16 stick, int16 dpad)", ["stick", "stick", "dpad", "stick"], "mode", "")
ALL = HORN, DOWN, BRAKE, GUN
AFTER = "\nvoid\nCPad::Clear(void)\n{\n\tMode = 0;\n}\n"


def files(case, helper=HELPER, change=lambda t: t, both=lambda t: t):
    head, values, asked, twice = case
    return both(FRONT + old(head, values, asked) + AFTER), change(both(FRONT + helper + new(head, values, asked, twice) + AFTER))


def why(a, b, pad=PAD):
    return "; ".join(w for _, w, _ in picknum.check({F: (a, b)}, pad) if w)


class PickByNumber(unittest.TestCase):
    def right(self, a, b):
        self.assertEqual(why(a, b), "")

    def wrong(self, a, b, said="", pad=PAD):
        self.assertNotEqual(a, b)
        self.assertIn(said, why(a, b, pad) or self.fail("not noticed:\n" + b[-900:]))

    def test_the_four_kinds(self):
        for case in ALL:
            self.right(*files(case))
        self.assertIn(picknum.RECIPE, own.RECIPES)
        self.assertIn(picknum.RECIPE, unproven.RECIPES)

    def test_with_the_helper_there_already(self):
        a, b = files(BRAKE)
        self.right(a.replace(FRONT, FRONT + HELPER), b)

    def test_every_change_of_the_values(self):
        for head, values, asked, twice in ALL:
            a, faults = files((head, values, asked, twice))[0], []
            for p, q in itertools.permutations(range(4), 2):
                faults.append([values[q] if n == p else v for n, v in enumerate(values)])
                faults.append([values[q] if n == p else values[p] if n == q else v for n, v in enumerate(values)])
            for p in range(4):
                faults += [values[:p] + values[p + 1:], values[:p] + [values[p]] + values[p:]]
                faults += [values[:p] + [x] + values[p + 1:] for x in ("!" + values[p], "!(%s)" % values[p], values[p] + " + 0", "0", "true")]
            for f in faults:
                if f != values:
                    self.wrong(a, files((head, f, asked, twice))[1])

    def test_the_helper(self):
        for x, y in ((">= 0", "> 0"), (">= 0", ">= 1"), ("< ARRAY", "<= ARRAY"), (": 0;", ": 1;"), ("[4]", "[5]"), ("[4]", "[3]"), ("values[mode] :", "values[0] :"), ("&&", "||"),
                     ("const int16 (", "const int8 ("), ("static int16", "static int8"), ("int16 mode", "int8 mode"), ("int16 mode", "uint16 mode"), ("static ", ""), ("\treturn", "\tmode++;\n\treturn")):
            self.assertIn(x, HELPER)
            for case in ALL:
                self.wrong(*files(case, HELPER.replace(x, y)))
        small = HELPER.replace("int16 (&", "int8 (&").replace("static int16", "static int8")
        self.wrong(*files(BRAKE, small), said="does not fit")
        self.right(*files(HORN, small))  # 0 or 1 fits

    def test_the_type_of_the_function(self):
        """`!!` in front makes 0 or 1 of a number: no difference for a bool only"""
        head, values, asked, _ = BRAKE
        self.wrong(*files((head, values, asked, "!!")), said="`!!`")
        self.right(*files((head.replace("int16", "bool", 1), values, asked, "!!")))
        self.right(*files((head.replace("int16", "bool", 1), values, asked, "")))
        self.wrong(*files((head.replace("int16", "float", 1), values, asked, "")), said="plain number")

    def test_the_number(self):
        a, b = files(BRAKE)
        for x in ("Mode", "0", "-CURMODE", "CURMODE + 1", "GetMode()"):
            self.wrong(a, b.replace("PickByMode(CURMODE", "PickByMode(" + x))
        self.wrong(*files(BRAKE[:2] + ("Mode", "")), said="neither CURMODE")
        self.wrong(*files(BRAKE[:2] + ("Next()", "")), said="neither CURMODE")
        self.wrong(*files((GUN[0].replace("int16 mode", "int32 mode"),) + GUN[1:]), said="neither CURMODE")
        self.wrong(*files((GUN[0].replace("int16 mode", "int16 &mode"),) + GUN[1:]), said="neither CURMODE")
        for x, y in (("Mode : 0)", "Mode++ : 0)"), ("(Mode)", "(Next())"), ("Mode : 0)", "Mode : 1)")):
            self.wrong(*files(BRAKE, both=lambda t: t.replace("CURMODE " + x, "CURMODE " + y).replace(x, y)), said="CURMODE")

    def test_values_that_may_not_be_read_for_every_number(self):
        for x in ("pad->x", "*stick", "Next()", "aStick[mode]", "stick / dpad", "NewState.Nothing", "stick++", "stick = 2", "IsJustDown(Next(), stick)", "this", "NewState.GetLeftStickX()", "Other",
                  "stick + dpad", "!!stick + dpad", "IsJustDown(stick, dpad) + 1", "IsJustDown(stick)", "stick, dpad"):
            self.wrong(*files((GUN[0], ["stick", "stick", x, "dpad"], "mode", "")))
        for kind in ("int16 *stick", "int16 &stick", "float stick", "int32 stick", "uint16 stick", "CPad stick"):
            self.wrong(*files((GUN[0].replace("int16 stick", kind),) + GUN[1:]))
        self.wrong(*files((GUN[0], ["NewState.Cross"] * 3 + ["dpad"], "mode", "")), said="CPad only")
        self.wrong(*files((BRAKE[0].replace("CPad", "CMenu"),) + BRAKE[1:]), said="CPad only")

    def test_the_old_switch(self):
        a, b = files(BRAKE)
        for x, y in (("return false;\n}\n\nvoid", "return 1;\n}\n\nvoid"), ("return false;\n}\n\nvoid", "return NewState.Cross;\n}\n\nvoid"), ("case 3:", "case 4:"), ("case 3:", "default:"), ("case 3:", "case THREE:"),
                     ("case 3:", "case 3:\n\t\tdefault:"), ("\t\t\treturn NewState.Triangle;", "\t\t\tShow();\n\t\t\treturn NewState.Triangle;"), ("\t\t\treturn NewState.Triangle;", "\t\t\tif(Mode)\n\t\t\t\treturn NewState.Triangle;"),
                     ("\tswitch", "\tif(Mode)\n\tswitch"), ("\tswitch", "\tShow();\n\tswitch"), ("\t}\n\n\treturn false;", "\t}\n\tShow();\n\n\treturn false;"), ("\t\t\treturn NewState.Triangle;", "")):
            self.assertIn(x, a)
            self.wrong(a.replace(x, y, 1), b)

    def test_all_else_in_the_file(self):
        a, b = files(BRAKE)
        for x, y in (("Mode = 0", "Mode = 1"), ('"common.h"', '"other.h"'), ("now && !before", "now || !before"), ("return 0;\n\n", "return 1;\n\n"), ("!!(now", "(now"), ("static bool", "bool"), ("(void)\n{\n\tif", "(int)\n{\n\tif"),
                     (AFTER, AFTER + "\nint gMore;\n"), (AFTER, AFTER + "\nstatic int\nMore(void)\n{\n\treturn 1;\n}\n"), ("#ifdef DETECT", "#ifndef DETECT"), ("PickByMode(CURMODE, { ", "PickByMode(CURMODE, { }), PickByMode(CURMODE, { ")):
            self.assertIn(x, b)
            self.wrong(a, b.replace(x, y, 1))
        self.wrong(a, b.replace(HELPER, "#ifdef MORE\n" + HELPER + "#endif\n"))
        self.wrong(a, b.replace(HELPER, "").replace(AFTER, "\n" + HELPER + AFTER))
        self.assertIn("not one function", why(a, a))
        two = files(HORN, "")
        cut = lambda t: t[t.index("bool CPad::GetHorn"):t.index(AFTER)]  # noqa: E731
        self.wrong(a + cut(two[0]), b + cut(two[1]), said="not one function")

    def test_a_name_that_hides_another(self):
        for line in ("CControllerState NewState;", "int16 Mode = 2;", "bool IsAffectedByController = true;"):
            self.wrong(*files(BRAKE, both=lambda t: t.replace("\tif ( Are", "\t%s\n\tif ( Are" % line)), said="hides")
        self.wrong(*files(GUN, both=lambda t: t.replace("\tif ( Are", "\t{ int16 stick = 3; }\n\tif ( Are")), said="hides")

    def test_the_function_that_compares(self):
        self.wrong(*files(DOWN, both=lambda t: t.replace("now && !before", "now && gCount++")), said="IsJustDown")

    def test_with_an_if_inside(self):
        """Another number of cases in one build needs another table: refused. The same values under both: fine"""
        with_if = lambda t: t.replace("\tif ( Are", "#ifdef MORE\n\tShow();\n#endif\n\tif ( Are")  # noqa: E731
        self.right(*files(BRAKE, both=with_if))
        a, b = files(BRAKE)
        self.wrong(with_if(a), with_if(b).replace("\tShow();", "\tHide();"))
        self.wrong(a.replace("\t\tcase 3:", "#ifdef MORE\n\t\tcase 3:").replace("\t}\n\n\treturn false;", "#endif\n\t}\n\n\treturn false;"), b)

    def test_the_header(self):
        a, b = files(BRAKE)
        for x, y in (("int16 Mode", "uint32 Mode"), ("CControllerState OldState", "CKeyboardState OldState"), ("\tint16 Square, Triangle", "\tfloat Square, Triangle")):
            self.wrong(a, b, pad=PAD.replace(x, y))
        self.wrong(a, b, pad="")
        self.assertEqual(len(cppscan.functions(b)), 4)


if __name__ == "__main__":
    unittest.main()
