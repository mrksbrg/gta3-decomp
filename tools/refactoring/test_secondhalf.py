"""Tests of cppscan.second_half: a helper for the #elif half of `#ifdef X` / `#elif Y` stands in `#if !defined X && Y`."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import wrapped  # noqa: E402

OLD = """int CPad::Find()
{
#ifdef DINPUT
	return Ask(5);
#elif defined GLFW
	for (int i = 0; i < 20; i++) {
		if (m_new[i] + 3 > 7)
			return Map(i);
	}
	return 0;
#else
	return 9;
#endif
}
"""
HELPER = """#if !defined DINPUT && defined GLFW
static int FindPressed(CPad *self)
{
	for (int i = 0; i < 20; i++) {
		if (self->m_new[i] + 3 > 7)
			return Map(i);
	}
	return 0;
}
#endif

"""
LOOP = "\tfor (int i = 0; i < 20; i++) {\n\t\tif (m_new[i] + 3 > 7)\n\t\t\treturn Map(i);\n\t}\n\treturn 0;\n"
NEW = HELPER + OLD.replace(LOOP, "\treturn FindPressed(this);\n")
LINE = "#if !defined DINPUT && defined GLFW"


class SecondHalf(unittest.TestCase):
    def accepted(self, old, new):
        """By the guard, and by wrapped.py as a helper with an #if of its own"""
        try:
            return not guard.compare(old, new)[0] and bool(wrapped.found(old, new))
        except wrapped.Refused:
            return False

    def test_a_right_step(self):
        self.assertNotEqual(OLD, NEW.replace(HELPER, ""))
        for line in (LINE, "#if !defined(DINPUT) && defined GLFW", "#if ! defined DINPUT  &&  defined GLFW"):
            self.assertTrue(self.accepted(OLD, NEW.replace(LINE, line)), line)
        for first in ("#if defined DINPUT", "#if defined(DINPUT)"):
            self.assertTrue(self.accepted(OLD.replace("#ifdef DINPUT", first), NEW.replace("#ifdef DINPUT", first)), first)

    def test_a_longer_second_condition(self):
        for y in ("defined GLFW && VERSION > 2", "(defined GLFW || defined SDL)"):
            a, b = OLD.replace("#elif defined GLFW", "#elif " + y), NEW.replace("defined GLFW", y)
            self.assertTrue(self.accepted(a, b), y)

    def test_planted_conditions(self):
        for line in ("#if defined DINPUT && defined GLFW", "#if !defined GLFW && defined DINPUT", "#if !defined DINPUT || defined GLFW", "#if !defined DINPUT && !defined GLFW",
                     "#if !defined DINPUT && defined SDL", "#if !defined DINPUT", "#if defined GLFW", "#ifdef GLFW", "#ifndef DINPUT", "#if !(defined DINPUT && defined GLFW)",
                     "#if !defined DINPUT && defined GLFW || defined SDL", "#if !defined DINPUT && defined GLFW && VERSION", "#if !defined SDL && defined GLFW",
                     "#if !DINPUT && defined GLFW", "#if !defined DINPUT && GLFW", "#if (!defined DINPUT) && defined GLFW || 1", "#if 1"):
            self.assertFalse(self.accepted(OLD, NEW.replace(LINE, line)), line)

    def test_an_or_without_brackets(self):
        """`#elif A || B` is `!X && (A || B)`, and never `!X && A || B`"""
        y = "defined GLFW || defined SDL"
        self.assertFalse(self.accepted(OLD.replace("#elif defined GLFW", "#elif " + y), NEW.replace("defined GLFW", y)))

    def test_an_earlier_elif_left_out(self):
        two = "#elif defined SDL\n\treturn 4;\n#elif defined GLFW"
        self.assertFalse(self.accepted(OLD.replace("#elif defined GLFW", two), NEW.replace("#elif defined GLFW", two)))
        self.assertFalse(self.accepted(OLD.replace("#elif defined GLFW", two), NEW.replace("#elif defined GLFW", two).replace(LINE, "#if !defined SDL && defined GLFW")))

    def test_the_other_halves(self):
        """The lines of the #ifdef or of the #else may not go to such a helper, and none of its own may change"""
        first = HELPER.replace(LOOP.replace("m_new", "self->m_new"), "\treturn Ask(5);\n") + OLD.replace("return Ask(5)", "return FindPressed(this)")
        last = HELPER.replace(LOOP.replace("m_new", "self->m_new"), "\treturn 9;\n") + OLD.replace("return 9", "return FindPressed(this)")
        self.assertIn("return Ask(5);\n}\n#endif", first)
        self.assertIn("return 9;\n}\n#endif", last)
        self.assertFalse(self.accepted(OLD, first))
        self.assertFalse(self.accepted(OLD, last))
        for a, b in (("i < 20", "i < 21"), ("+ 3", "- 3"), ("i++", "i += 2"), ("return 0", "return 1")):
            self.assertFalse(self.accepted(OLD, NEW.replace(a, b, 1)), a)

    def test_what_it_reads(self):
        half = cppscan.second_half
        self.assertEqual("elif Y after ifdef X", half("elif Y after ifdef X"))
        self.assertEqual("elif Y after ifdef X", half("elif Y after if defined(X)"))
        self.assertEqual("elif Y after if X > 2", half("elif Y after if X > 2"))
        self.assertEqual("elif Y after if X > 2", half("if !(X > 2) && Y"))
        self.assertEqual("elif Y after ifdef X", half("if !(defined X) && Y"))
        for c in ("if !(X) && ", "if !(X && Y", "if !(X)) && Y", "if (!(X)) && Y", "if !(X) == 2 && Y", "if !(X) || Y", "if !(X) Y", "if !!(X) && Y", "if !() && Y",
                  "if !(X) && A || B", "if !(X) && A ? B : C", "if !(X) && (A", "if !(X) && A) || (B", "elif Z after elif Y after if X"):
            self.assertEqual("", half(c), c)
        for c in ("elif Z after elif Y after ifdef X", "elif Y after ifndef X", "elif Y after if !(X)", "if X && Y", "if !X && Y", "if !defined X",
                  "if !defined X && A || B", "if !defined X && A ? B : C", "if !defined X && (A", "if !defined X && A) || (B", "if !defined (X && Y", "else of ifdef X", "ifdef X"):
            self.assertEqual("", half(c), c)


class LongerFirst(SecondHalf):
    """The same behind `#if A && B`: the helper stands in `#if !(A && B) && Y`"""
    A = "defined RW && !defined SDL2"

    def accepted(self, old, new):
        return SecondHalf.accepted(self, old.replace("#ifdef DINPUT", "#if " + self.A), new.replace("#ifdef DINPUT", "#if " + self.A).replace("!defined DINPUT", "!(%s)" % self.A))

    def test_a_right_step(self):
        for line in (LINE, "#if !(defined RW && !defined SDL2) && defined GLFW", "#if ! (defined RW && !defined SDL2)  &&  defined GLFW"):
            self.assertTrue(self.accepted(OLD, NEW.replace(LINE, line)), line)

    def test_an_or_inside(self):
        for a in ("defined RW || defined SDL2", "(defined RW || VERSION > 2) && defined SDL2"):
            self.A = a
            self.assertTrue(self.accepted(OLD, NEW), a)
            self.assertFalse(self.accepted(OLD, NEW.replace(LINE, "#if !%s && defined GLFW" % a)), a)

    def test_planted_first_conditions(self):
        for line in ("(defined RW && !defined SDL2) && defined GLFW", "!(defined RW || !defined SDL2) && defined GLFW", "!(defined RW && defined SDL2) && defined GLFW",
                     "!(!defined SDL2 && defined RW) && defined GLFW", "!(defined RW) && !defined SDL2 && defined GLFW", "!defined RW && !defined SDL2 && defined GLFW",
                     "!(defined RW && !defined SDL2 && defined GLFW)", "!(defined RW && !defined SDL2 && defined GLFW", "!(defined RW && !defined SDL2)) && defined GLFW",
                     "!defined RW && defined GLFW", "!(defined RW) && defined GLFW", "!(defined RW && !defined SDL2)", "!(defined RW && !defined SDL2) || defined GLFW",
                     "!(defined RW && !defined SDL2) && !defined GLFW", "!((defined RW) && !defined SDL2) && defined GLFW", "defined RW && !defined SDL2 && defined GLFW",
                     "!!(defined RW && !defined SDL2) && defined GLFW", "!(defined RW && !defined SDL2) && defined GLFW || 1"):
            self.assertFalse(self.accepted(OLD, NEW.replace(LINE, "#if " + line)), line)


if __name__ == "__main__":
    unittest.main()
