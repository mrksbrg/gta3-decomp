#!/usr/bin/env python
"""Recipe V and R in a function with an #if: own.py alone answers for every branch, also for the code under `#if 0`."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import everybranch  # noqa: E402
import own  # noqa: E402
import trial  # noqa: E402

BEFORE = """int
Damage(int kind)
{
	float delta = 4.0f;
	float speed = 0.0f;
	int anim = 1;
	if (kind == 1) {
#ifdef SOME_SWITCH
		delta = 5.0f;
#else
		delta = 6.0f;
#endif
#if 0
		speed = 2.0f;
#endif
		anim = 7;
	}
	Use(delta);
	Use(speed);
	return anim;
}
"""
AFTER = """struct tResult
{
	float delta;
	float speed;
	int anim;
};

static void
FindResult(int kind, tResult &result)
{
	if (kind == 1) {
#ifdef SOME_SWITCH
		result.delta = 5.0f;
#else
		result.delta = 6.0f;
#endif
#if 0
		result.speed = 2.0f;
#endif
		result.anim = 7;
	}
}

int
Damage(int kind)
{
	tResult result = { 4.0f, 0.0f, 1 };
	FindResult(kind, result);
	Use(result.delta);
	Use(result.speed);
	return result.anim;
}
"""


class Followed(unittest.TestCase):
    def ask(self, after):
        keep, trial.texts = trial.texts, lambda f, base, tip: (BEFORE, after)
        try:
            return everybranch.check(["src/a.cpp"], "HEAD", "HEAD", "R")
        finally:
            trial.texts = keep

    def test_every_branch_is_followed(self):
        self.assertEqual(self.ask(AFTER), ([], "taken.py and logic.py"))

    def test_a_fault_in_either_branch(self):
        for a, b in (("5.0f", "5.5f"), ("6.0f", "6.5f"), ("result.delta = 5.0f", "result.speed = 5.0f"), ("result.delta = 6.0f", "result.speed = 6.0f")):
            self.assertEqual(AFTER.count(a), 1)
            self.assertTrue(self.ask(AFTER.replace(a, b))[0], b)

    def test_a_fault_under_if_0(self):
        for a, b in (("speed = 2.0f", "speed = 3.0f"), ("result.speed = 2.0f", "result.delta = 2.0f"), ("		result.speed = 2.0f;\n", "")):
            self.assertEqual(AFTER.count(a), 1)
            self.assertTrue(self.ask(AFTER.replace(a, b))[0], b)

    def test_a_line_goes_to_another_branch(self):
        self.assertTrue(self.ask(AFTER.replace("#endif\n		result.anim = 7;\n", "		result.anim = 7;\n#endif\n"))[0])
        self.assertTrue(self.ask(AFTER.replace("#ifdef SOME", "#ifndef SOME"))[0])

    def test_the_name_for_0_stays_inside(self):
        text = "#if 0 // old\nint a;\n#endif\n# if 0\n#endif\n#if 0x1\n#endif\n#if 01\n#endif\n"
        self.assertEqual(everybranch.never_built(text).count(everybranch.NEVER), 2)


if __name__ == "__main__":
    unittest.main()
