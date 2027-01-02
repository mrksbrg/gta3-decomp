"""halves.py: two functions of one name in the two halves of an #if, and guard.py for the one that is left of two equal ones"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import everybranch  # noqa: E402
import guard  # noqa: E402
import halves  # noqa: E402

LIMIT = """static void
Limit(CCam *cam)
{
	if(cam->Alpha > 89.5f) cam->Alpha = 89.5f;
	else if(cam->Alpha < -89.5f) cam->Alpha = -89.5f;
}

"""
BLOCK = "	if(Alpha > 89.5f) Alpha = 89.5f;\n	else if(Alpha < -89.5f) Alpha = -89.5f;\n"
CALL = "	Limit(this);\n"


def text(up="", down="", first=BLOCK, second=BLOCK, front="", behind="", turn="#else"):
    return "#include \"common.h\"\n" + front + "#ifdef FREE_LOOK\n" + up + "void\nCCam::Process(void)\n{\n	Beta = 1.0f;\n" + first + "	Free();\n}\n" + turn + "\n" + down + \
        "void\nCCam::Process(void)\n{\n	Beta = 2.0f;\n" + second + "	Look();\n}\n#endif\n" + behind


NONE, ONE, TWO, MERGED = text(), text(LIMIT, first=CALL), text(LIMIT, LIMIT, CALL, CALL), text(first=CALL, second=CALL, front=LIMIT)
LOWER = text(down=LIMIT, second=CALL)


class Second(unittest.TestCase):
    def test_the_other_half(self):
        self.assertEqual(halves.second(ONE, TWO), {"Limit"})
        self.assertEqual(halves.second(LOWER, TWO), {"Limit"})
        other = LIMIT.replace("89.5f", "60.0f")
        self.assertEqual(halves.second(ONE, text(LIMIT, other, CALL, CALL)), {"Limit"})  # the scope only: logic.py says that this is a fault
        self.assertEqual(halves.second(ONE.replace("\n", "\r\n"), TWO), {"Limit"})

    def test_the_first_one_changes(self):
        for new in (TWO.replace("-89.5f", "-88.5f", 1), TWO.replace("static void", "void", 1), TWO.replace("else if", "if", 1)):
            self.assertEqual(halves.second(ONE, new), set())

    def test_no_second_one(self):
        self.assertEqual(halves.second(NONE, ONE), set())
        self.assertEqual(halves.second(TWO, MERGED), set())
        self.assertEqual(halves.second(ONE, ONE), set())

    def test_other_places(self):
        for turn in ("#elif defined(OTHER)", "#elif defined(OTHER)\n#else", "#endif\n#ifndef FREE_LOOK", "#endif\n#ifdef OTHER"):
            self.assertEqual(halves.second(text(LIMIT, first=CALL, turn=turn), text(LIMIT, LIMIT, CALL, CALL, turn=turn)), set(), turn)
        self.assertEqual(halves.second(ONE, text(LIMIT, first=CALL, second=CALL, front=LIMIT)), set())
        self.assertEqual(halves.second(ONE, text(LIMIT + LIMIT.replace("CCam *cam", "CCam *cam, int n"), first=CALL)), set())

    def test_the_name_is_used_elsewhere(self):
        use = "void\nCCam::Other(void)\n{\n	Limit(this);\n}\n"
        for before in (dict(behind=use), dict(front=use), dict(front="static void Limit(CCam *cam);\n"), dict(front="#define LIMIT(x) Limit(x)\n")):
            self.assertEqual(halves.second(text(LIMIT, first=CALL, **before), text(LIMIT, LIMIT, CALL, CALL, **before)), set(), before)
        self.assertEqual(halves.second(text(LIMIT, first=CALL, second=BLOCK + "	Limit(pOther);\n"), text(LIMIT, LIMIT, CALL, CALL + "	Limit(pOther);\n")), set())

    def test_it_is_static(self):
        self.assertEqual(halves.second(ONE, text(LIMIT, LIMIT.replace("static void", "void"), CALL, CALL)), set())

    def test_the_switch(self):
        halves.SWITCH = False
        try:
            self.assertEqual(halves.second(ONE, TWO), set())
        finally:
            halves.SWITCH = True


class Logic(unittest.TestCase):
    def go(self, before, after):
        return everybranch.by_logic({"src/core/Cam.cpp": (before, after)}, None, None)

    def test_right_ones(self):
        for a, b in ((NONE, ONE), (ONE, TWO), (TWO, MERGED), (NONE, LOWER), (LOWER, TWO)):
            self.assertEqual(self.go(a, b), [])

    def test_faults_in_either_half(self):
        for a, b in (("> 89.5f", "> 88.5f"), ("else if", "if"), ("< -89.5f", "> -89.5f"), ("Alpha = -89.5f", "Alpha = 89.5f"), ("Alpha = 89.5f", "Beta = 89.5f")):
            self.assertIn(a, LIMIT)
            bad = LIMIT.replace(a, b, 1)
            self.assertTrue(self.go(ONE, text(LIMIT, bad, CALL, CALL)), a)
            self.assertTrue(self.go(ONE, text(bad, LIMIT, CALL, CALL)), a)
            self.assertTrue(self.go(LOWER, text(bad, LIMIT, CALL, CALL)), a)
            different = text(LIMIT, bad, CALL, CALL)  # two that differ must not become one
            self.assertTrue(self.go(different, MERGED), a)
            self.assertTrue(self.go(different, text(first=CALL, second=CALL, front=bad)), a)
        self.assertTrue(self.go(ONE, text(LIMIT, LIMIT, CALL, "")))
        self.assertTrue(self.go(TWO, text(first="", second=CALL, front=LIMIT)))


class Guard(unittest.TestCase):
    def removed(self, a, b, dedup=True):
        return guard.compare(a, b, dedup)[0]

    def test_one_of_two(self):
        self.assertEqual(self.removed(TWO, MERGED), [])
        self.assertTrue(self.removed(TWO, MERGED, False))

    def test_what_stood_in_one_half_only(self):
        self.assertTrue(self.removed(ONE, text(first=CALL, front=LIMIT)))
        self.assertTrue(self.removed(LOWER, text(second=CALL, front=LIMIT)))

    def test_two_that_differ(self):
        for bad in (LIMIT.replace("89.5f", "60.0f"), LIMIT.replace("> 89.5f", "> 60.0f"), LIMIT + LIMIT.replace("Limit", "More")):
            self.assertTrue(self.removed(text(LIMIT, bad, CALL, CALL), MERGED))
            self.assertTrue(self.removed(text(bad, LIMIT, CALL, CALL), MERGED))

    def test_it_has_to_stand_in_front(self):
        self.assertTrue(self.removed(TWO, text(first=CALL, second=CALL)))
        self.assertTrue(self.removed(TWO, text(first=CALL, second=CALL, front=LIMIT.replace("-89.5f", "-x"))))
        self.assertTrue(self.removed(TWO, text(first=CALL, second=CALL, front="#ifdef OTHER\n" + LIMIT + "#endif\n")))

    def test_one_half_uses_it_elsewhere(self):
        """What counts is how many went in each half, not whether the other half still has one in another place (StayInsideSectors, LimitSpeed)."""
        more = CALL + "\tif(Beta > 89.5f) Beta -= 1.0f;\n"
        for first, second in ((more, CALL), (CALL, more), (more, more)):
            a, b = text(LIMIT, LIMIT, first, second), text(first=first, second=second, front=LIMIT)
            self.assertEqual(self.removed(a, b), [])
            self.assertTrue(self.removed(a, b, False))
        # one value goes in one half only, or nothing stands in front for it
        a = text(LIMIT, LIMIT, more, CALL)
        self.assertTrue(self.removed(a, text(first=more, second=CALL)))
        self.assertTrue(self.removed(a, text(first=more, second=CALL, front=LIMIT.replace("89.5f", "60.0f"))))
        self.assertTrue(self.removed(text(LIMIT + LIMIT.replace("Limit", "More"), LIMIT, CALL, more), text(first=CALL, second=more, front=LIMIT)))
        self.assertTrue(self.removed(text(LIMIT, LIMIT.replace("> 89.5f", "> 60.0f"), more, CALL), text(first=more, second=CALL, front=LIMIT)))


if __name__ == "__main__":
    unittest.main()
