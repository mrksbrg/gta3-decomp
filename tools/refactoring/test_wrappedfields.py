#!/usr/bin/env python
"""Rule K: a new function inside an #if that rests on the check of Recipe R or V, in every setting"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import guard  # noqa: E402
import samewords  # noqa: E402
import trial  # noqa: E402
import wrapped  # noqa: E402

FILE = "src/core/Some.cpp"
OLD = """#include "common.h"

void
Turn(CCam *cam, float speed)
{
	float x = speed;
	float y = 2.0f * speed;
	bool byMouse = false;
#ifdef WITH_MOUSE
	if(cam->Mouse > 0.0f){
		x = cam->Mouse * 3.0f;
		y = 0.0f;
		byMouse = true;
	}
#endif
	cam->Add(x, y, byMouse);
}
"""
NEW = """#include "common.h"

// How the camera is turned
struct CamTurn
{
	float x;
	float y;
	bool byMouse;
};

#ifdef WITH_MOUSE
static void
TurnWithMouse(CCam *cam, CamTurn &turn)
{
	if(cam->Mouse > 0.0f){
		turn.x = cam->Mouse * 3.0f;
		turn.y = 0.0f;
		turn.byMouse = true;
	}
}
#endif

void
Turn(CCam *cam, float speed)
{
	CamTurn turn = { speed, 2.0f * speed, false };
#ifdef WITH_MOUSE
	TurnWithMouse(cam, turn);
#endif
	cam->Add(turn.x, turn.y, turn.byMouse);
}
"""
HEAD = "#ifdef WITH_MOUSE\nstatic void"
FAULTS = [("turn.x = cam->Mouse * 3.0f", "turn.x = cam->Mouse * 2.0f"), ("\t\tturn.y = 0.0f;\n", ""), ("turn.byMouse = true", "turn.byMouse = false"), ("{ speed, 2.0f * speed, false }", "{ 2.0f * speed, speed, false }"),
          ("speed, false }", "speed, true }"), ("\tfloat y;\n", "\tint y;\n"), ("(turn.x, turn.y,", "(turn.y, turn.x,"), ("CamTurn &turn", "CamTurn turn"), (HEAD, HEAD.replace("ifdef", "ifndef")), (HEAD, HEAD.replace("WITH_MOUSE", "FIX_BUGS")),
          (HEAD, "static int count = 3;\n" + HEAD), ("static void", "static int count = 3;\nstatic void"), ("static void", "#define Mouse Other\nstatic void"), ("> 0.0f", ">= 0.0f"),
          ("#ifdef WITH_MOUSE\n\tTurnWithMouse(cam, turn);\n#endif\n", ""), ("#ifdef WITH_MOUSE\n\tTurnWithMouse", "#ifdef FIX_BUGS\n\tTurnWithMouse")]


def ask(what, new, old=OLD, recipe="R"):
    with mock.patch.object(trial, "texts", lambda f, base, tip=None: (old, new)), mock.patch.object(trial, "files_of", lambda *a: [FILE]):
        return what(recipe, [FILE], "HEAD", None) if what is wrapped.fields_everywhere else what("it")


class Fields(unittest.TestCase):
    def test_the_step_itself(self):
        self.assertEqual([], ask(wrapped.fields_everywhere, NEW))

    def test_planted_faults(self):
        for a, b in FAULTS:
            self.assertEqual(1, NEW.count(a), a)
            self.assertNotEqual([], ask(wrapped.fields_everywhere, NEW.replace(a, b)), b)

    def test_no_line_of_the_preprocessor_comes_along(self):
        """An #if around a new function may hold nothing else, also for the steps that only samewords.py compares"""
        plain = {FILE: (OLD, NEW[:NEW.index("// How")] + NEW[NEW.index("#ifdef"):])}
        self.assertEqual([], samewords.outside(plain))
        for line in ("#define Mouse Other", "#define Mouse 70.0f", "#undef Mouse", "#pragma pack(1)", "#error no"):
            odd = {FILE: (OLD, plain[FILE][1].replace("static void", line + "\nstatic void"))}
            self.assertNotEqual([], samewords.outside(odd), line)
            self.assertNotEqual([], ask(wrapped.fields_everywhere, NEW.replace("static void", line + "\nstatic void")), line)

    def test_a_new_file(self):
        self.assertNotEqual([], ask(wrapped.fields_everywhere, NEW, old=""))

    def test_the_switch(self):
        for recipe in ("R", "V", "E"):
            for on in (False, True):
                with mock.patch.object(guard, "git", lambda *a: "x\n\nRecipe: %s\n" % recipe), mock.patch.object(wrapped, "FIELDS", on), mock.patch.object(trial, "allows", lambda *a: False), \
                        mock.patch.object(wrapped, "fields_everywhere", lambda *a: []):
                    self.assertEqual(on and recipe != "E", ask(wrapped.excused, NEW))

    def test_it_is_on(self):
        self.assertTrue(wrapped.FIELDS)


if __name__ == "__main__":
    unittest.main()
