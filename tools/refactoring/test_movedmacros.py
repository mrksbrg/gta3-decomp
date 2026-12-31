"""python -m unittest test_movedmacros"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import identical  # noqa: E402
import movedmacros  # noqa: E402

OLD = """#include "a.h"
int g;

static void
Other(int a)
{
	g = a;
}

#ifdef PC
int
Draw(int a, int b)
{
	int sum = 0;

#define TWICE(x) \\
	{ sum += (x) * 2; }

#define BOTH(x, y) \\
	{ TWICE(x); TWICE(y); }

	TWICE(a);
	BOTH(a, b);
	return sum;
#undef TWICE
#undef BOTH
}
#endif
"""
MACROS = OLD[OLD.index("#define TWICE"):OLD.index("	TWICE(a);\n")]
HELPER = "static void\nAddBoth(int a, int b, int &sum)\n{\n	BOTH(a, b);\n}\n\n"
NEW = OLD.replace(MACROS, "").replace("int\nDraw(", MACROS + HELPER + "int\nDraw(").replace("	BOTH(a, b);\n	return", "	AddBoth(a, b, sum);\n	return")


def odd(before, after):
    return identical.first_change(identical.outside(before), identical.outside(movedmacros.put_back(before, after)))


class Moved(unittest.TestCase):
    def refused(self, new, old=OLD):
        self.assertNotEqual(new, NEW)
        self.assertIsNotNone(odd(old, new))

    def test_right(self):
        self.assertIsNotNone(identical.first_change(identical.outside(OLD), identical.outside(NEW)))
        self.assertIsNone(odd(OLD, NEW))

    def test_nothing_moved(self):
        self.assertEqual(movedmacros.put_back(OLD, OLD), OLD)

    def test_other_words(self):
        self.refused(NEW.replace("(x) * 2", "(x) * 3"))
        self.refused(NEW.replace("BOTH(x, y)", "BOTH(y, x)"))

    def test_one_left_out(self):
        self.refused(NEW.replace("#define BOTH(x, y) \\\n	{ TWICE(x); TWICE(y); }\n", ""))

    def test_one_more(self):
        self.refused(NEW.replace("static void\nAddBoth", "#define THIRD 3\nstatic void\nAddBoth"))

    def test_other_order(self):
        a, b = MACROS.split("\n\n")[:2]
        self.refused(NEW.replace(a + "\n\n" + b, b + "\n\n" + a))

    def test_twice(self):
        self.refused(NEW.replace(MACROS, MACROS + MACROS))

    def test_too_far(self):
        self.refused(NEW.replace(MACROS, "").replace("static void\nOther", MACROS + "static void\nOther"))

    def test_behind(self):
        self.refused(NEW.replace(MACROS, "") + MACROS)

    def test_other_if(self):
        self.refused(NEW.replace(MACROS, "").replace("#ifdef PC\n", MACROS + "#ifdef PC\n"))
        self.refused(NEW.replace(MACROS, "#ifdef X\n" + MACROS + "#endif\n"))

    def test_named_before(self):
        old, new = (t.replace("	g = a;", "	g = TWICE(a);") for t in (OLD, NEW))
        self.refused(new, old)
        old, new = (t.replace("int g;", "#define TWICE(x) x\nint g;") for t in (OLD, NEW))
        self.refused(new, old)

    def test_named_in_the_function_before_it(self):
        old, new = (t.replace("int sum = 0;", "int sum = TWICE(0);") for t in (OLD, NEW))
        self.refused(new, old)

    def test_named_between(self):
        self.refused(NEW.replace("int\nDraw(", "int h = BOTH(1, 2);\nint\nDraw("))

    def test_something_between_the_macros(self):
        self.refused(NEW.replace("#define BOTH", "int h;\n#define BOTH"))

    def test_undefined_early(self):
        self.refused(NEW.replace("int\nDraw(", "#undef TWICE\nint\nDraw("))

    def test_under_an_if_inside(self):
        old = OLD.replace("#define TWICE", "#ifdef X\n#define TWICE").replace("	TWICE(a);\n", "#endif\n	TWICE(a);\n")
        new = NEW.replace("	int sum = 0;\n\n", "	int sum = 0;\n\n#ifdef X\n#endif\n")
        self.refused(new, old)


if __name__ == "__main__":
    unittest.main()
