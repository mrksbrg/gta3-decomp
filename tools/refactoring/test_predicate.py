"""Tests of predicate.py: python -m unittest test_predicate. No compiler and no game."""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import predicate  # noqa: E402

BEFORE = """int gTimer;

void
CPed::Other(void)
{
	if(m_nState == 3)
		Stop();
}

void
CPed::Collide(CPed *ped)
{
	int dist = 3;
	if(bUsed || ped->IsBig() && !(dist > 2 && m_state == 4)
#ifdef MOBILE
	   && dist != 7
#endif
	   && ped->m_x[1] == 2 || IsLast())
		Go(dist);
}
"""
MOVED = """ped->IsBig() && !(dist > 2 && m_state == 4)
#ifdef MOBILE
	   && dist != 7
#endif
	   && ped->m_x[1] == 2"""
HELPER = """bool
CPed::IsBadHit(CPed *ped, int dist)
{
	return %s;
}

""" % MOVED
AFTER = BEFORE.replace("void\nCPed::Collide", HELPER + "void\nCPed::Collide").replace(MOVED + " || IsLast", "IsBadHit(ped, dist) || IsLast")


def nothing(owner, name):
    return ()


class ConditionMoved(unittest.TestCase):
    def go(self, after, before=BEFORE, sets=nothing):
        self.assertNotEqual(before, after)
        return predicate.why_not(before, after, sets)

    def test_a_right_step(self):
        self.assertNotIn("return ped->IsBig() && !(dist > 2 && m_state == 4)", AFTER.split("CPed::Collide")[1])
        self.assertEqual(self.go(AFTER), "")
        self.assertEqual(self.go(AFTER.replace("return " + MOVED, "return (" + MOVED + ")")), "")

    def test_a_static_function_with_this(self):
        old = BEFORE.replace("m_state", "this->m_state")
        new = AFTER.replace("bool\nCPed::IsBadHit(CPed *ped, int dist)", "static bool\nIsBadHit(CPed *me, CPed *ped, int dist)").replace("m_state", "me->m_state")
        self.assertEqual(self.go(new.replace("IsBadHit(ped, dist)", "IsBadHit(this, ped, dist)"), old), "")
        self.assertIn("same names", self.go(new.replace("IsBadHit(ped, dist)", "IsBadHit(ped, ped, dist)"), old))

    def test_wrong_words(self):
        for was, now in (("dist > 2", "dist >= 2"), ("dist > 2", "2 < dist"), ("m_state == 4", "m_state == 5"), ("!(dist", "(dist"), ("dist != 7", "dist != 8"),
                         ("#ifdef MOBILE", "#ifndef MOBILE"), ("m_x[1]", "m_x[0]"), ("== 4) \n", "== 4)\n"), ("\n#endif\n\t   && ped->m_x[1] == 2", " && ped->m_x[1] == 2\n#endif\n")):
            changed = HELPER.replace(was, now)
            if changed != HELPER:
                self.assertNotEqual(self.go(AFTER.replace(HELPER, changed)), "", (was, now))
        swapped = HELPER.replace("dist > 2 && m_state == 4", "m_state == 4 && dist > 2")
        self.assertIn("word for word", self.go(AFTER.replace(HELPER, swapped)))
        self.assertIn("word for word", self.go(AFTER.replace("IsBadHit(ped, dist) || IsLast()", "!IsBadHit(ped, dist) || IsLast()")))
        self.assertIn("changed, too", self.go(AFTER.replace("Go(dist)", "Go(dist + 1)")))
        self.assertIn("same names", self.go(AFTER.replace("IsBadHit(ped, dist)", "IsBadHit(ped, gTimer)")))
        self.assertIn("same names", self.go(AFTER.replace("(CPed *ped, int dist)", "(CPed *dist, int ped)")))

    def step(self, condition, moved, call=None, **more):
        """A function with this condition, of which `moved` becomes a helper"""
        old = "void\nCPed::Go(int a, int b, int c)\n{\n\tif(%s)\n\t\tStop();\n}\n" % condition
        new = "bool\nCPed::IsIt(int a, int b, int c)\n{\n\treturn %s;\n}\n\n" % moved + old.replace(condition, call or condition.replace(moved, "IsIt(a, b, c)", 1))
        return self.go(new, old, **more)

    def test_the_order_of_and_and_or(self):
        self.assertEqual(self.step("a || b && c", "b && c"), "")
        self.assertEqual(self.step("a || b || c", "a || b"), "")
        self.assertEqual(self.step("a || b || c", "b || c"), "")
        self.assertEqual(self.step("a && (b || c)", "b || c", "a && IsIt(a, b, c)"), "")
        self.assertEqual(self.step("!(a && b) && c", "a && b"), "")
        for condition, moved, call in (("a || b && c", "a || b", None), ("a && b || c", "b || c", None), ("(a || b) && c", "b && c", "a || IsIt(a, b, c)"),
                                       ("!a && b", "a && b", None), ("a == b && c", "b && c", None), ("a + b > c", "b > c", None),
                                       ("a && b && c", "a && c", "IsIt(a, b, c) && b")):
            self.assertNotEqual(self.step(condition, moved, call), "", (condition, moved))

    def test_what_may_not_move(self):
        for moved in ("(a = b)", "a++ > b", "--a", "(a += 2) > b", "(a <<= 1)", "(b, a)", "a ? b : c", "a > 1 && m_x[b++] == 2", "Is(a = 2)"):
            self.assertIn("the condition has", self.step("c || " + moved, moved), moved)
        for moved in ("a == b", "a <= b", "a >= b", "a != b", "a << 2 > b", "Is(a, b)", "sizeof(a) > 2"):
            self.assertEqual(self.step("c || " + moved, moved), "", moved)

    def test_calls_that_set_something(self):
        sets = lambda owner, name: {"m_nState"} if name == "Count" else {"a random number"} if name == "Rnd" else ()  # noqa: E731
        self.assertEqual(self.step("a || Is(b)", "Is(b)", sets=sets), "")
        for call in ("Count(b)", "ped->Count()", "CGeneral::Rnd()", "Is(Count(b))"):
            self.assertIn("may set", self.step("a || " + call, call, sets=sets), call)

    def test_several_places(self):
        twice = "\nvoid\nCPed::Again(CPed *ped, int dist)\n{\n\tif(%s)\n\t\tStop();\n}\n" % MOVED
        self.assertIn("at 2 places", self.go(AFTER + twice, BEFORE + twice))
        self.assertIn("one place only", self.go(AFTER.replace("Go(dist);", "Go(IsBadHit(ped, dist));")))
        self.assertIn("one changed function", self.go(AFTER.replace("Stop();", "Stop(1);")))

    def test_what_a_helper_may_do(self):
        for was, now in (("return ped", "gTimer = 1;\n\treturn ped"), ("return ped", "if(dist)\n\t\treturn ped"), ("== 2;\n}", "== 2;\n\tStop();\n}")):
            self.assertIn("does more", self.go(AFTER.replace(HELPER, HELPER.replace(was, now))))
        self.assertIn("one new function", self.go(AFTER + "\nvoid\nCPed::More(void)\n{\n}\n"))


if __name__ == "__main__":
    unittest.main()
