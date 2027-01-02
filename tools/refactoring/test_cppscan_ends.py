"""python -m unittest test_cppscan_ends"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import logic  # noqa: E402

FIRST = "static bool\nIsFlat(int a)\n{\n	switch (a) {\n	case 1:\n		return true;\n	default:\n		return false;\n	%s\n"
SECOND = "\nvoid\nCRoad::Draw(int a)\n{\n	float x;\n	if (IsFlat(a)) {\n		x = 1.0f;\n	}\n	Use(x);\n}\n"


def seen(text):
    return [(f.name, f.start, f.end) for f in cppscan.functions(text)]


class Ends(unittest.TestCase):
    def test_both_on_one_line(self):
        self.assertEqual(seen(FIRST % "}}" + SECOND), [("IsFlat", 1, 9), ("CRoad::Draw", 11, 19)])

    def test_with_spaces_behind(self):
        self.assertEqual(len(seen(FIRST % "}} " + SECOND)), 2)

    def test_as_usual(self):
        self.assertEqual(seen(FIRST % "}\n}" + SECOND), [("IsFlat", 1, 10), ("CRoad::Draw", 12, 20)])

    def test_deeper_ones_end_nothing(self):
        text = "void\nDraw(int a)\n{\n	if (a) {\n		if (a > 1) {\n			Use(a);\n		}}\n	Use(2);\n}\n"
        self.assertEqual(seen(text), [("Draw", 1, 9)])

    def test_a_table_in_a_function_ends_nothing(self):
        text = "void\nDraw(int a)\n{\n	static int t[][1] = { { 1 },\n	{ 2 }};\n	Use(t);\n}\n"
        self.assertEqual(seen(text), [("Draw", 1, 7)])



MACRO = "#define FixCar(a, b) \\\ndo { \\\n	b += a; \\\n	a = 0; \\\n} while(0)\n"
LOOP = "\t\tfor (int i = 0; i < 6; i++)\n\t\t{\n" + MACRO + "\t\t\tFixCar(a, b);\n\t\t\tFixCar(b, a);\n#undef FixCar\n\t\t}\n"
OLD = "void\nFix(int type, int &a, int &b)\n{\n\tif (type & 1)\n\t{\n" + LOOP + "\t}\n\telse\n\t{\n\t\ta = 1;\n\t}\n\tUse(a, b);\n}\n"
NEW = "static void\nFixCars(int &a, int &b)\n{\n" + LOOP + "}\n\n" + OLD.replace(LOOP, "\t\tFixCars(a, b);\n")


class MacroInside(unittest.TestCase):
    """`} while(0)` of a macro in the first column ended the function"""
    def same(self, new):
        self.assertNotEqual(OLD, new)
        return not logic.check(["src/a.cpp"], "a", "b", texts_of={"src/a.cpp": (OLD, new)})

    def test_the_whole_function(self):
        self.assertEqual([("Fix", 1, OLD.count("\n"))], seen(OLD))
        self.assertEqual(["FixCars", "Fix"], [n for n, _, _ in seen(NEW)])
        self.assertEqual(OLD.rstrip("\n"), cppscan.functions(OLD)[0].text)

    def test_a_brace_that_opens(self):
        self.assertEqual([("Draw", 5, 8)], seen("#define BOTH(a) \\\n{ \\\n	Go(a); \\\n}\nvoid Draw(int a) {\n	BOTH(a);\n	Use(a);\n}\n"))

    def test_without_the_backslash_it_ends(self):
        self.assertEqual(("Fix", 1, 12), seen(OLD.replace("a = 0; \\\n", "a = 0;\n"))[0])

    def test_a_right_step(self):
        self.assertTrue(self.same(NEW))

    def test_faults(self):
        for a, b in (("i < 6", "i < 7"), ("FixCar(a, b);", "FixCar(b, a);"), ("b += a;", "b -= a;"), ("a = 0;", "b = 0;"), ("a = 1;", "a = 2;"), ("Use(a, b)", "Use(b, a)"),
                     ("\t\tFixCars(a, b);", "\t\tFixCars(b, a);"), ("\telse\n", ""), ("\t\t\tFixCar(b, a);\n", ""), ("type & 1", "type & 2")):
            self.assertIn(a, NEW)
            self.assertFalse(self.same(NEW.replace(a, b, 1)), a)


ADD = "#define ADD(x, y) x += y\n"
SUB = "#define ADD(x, y) x -= y\n"
USE = "void\nFix%d(int &a, int &b)\n{\n" + "%s\tADD(a, b);\n#undef ADD\n\tUse(a, b);\n}\n"
TWO = USE % (1, ADD) + "\n" + USE % (2, SUB)


class MacroText(unittest.TestCase):
    """logic.py shows a call of a macro as a call: its own text must be the old one"""
    def refused(self, old, new):
        return logic.check(["src/a.cpp"], "a", "b", texts_of={"src/a.cpp": (old, new)})

    def test_faults(self):
        for a, b in ((ADD, SUB), ("ADD(x, y) x", "ADD(y, x) x"), ("x += y\n", "x += y; \\\n\tx++\n")):
            for old in (USE % (1, ADD), ADD + "\n" + USE % (1, "")):
                self.assertNotEqual(old, old.replace(a, b, 1))
                self.assertTrue(any("macro `ADD`" in r for r in self.refused(old, old.replace(a, b, 1))), (a, old))

    def test_two_of_one_name_change_places(self):
        self.assertFalse(self.refused(TWO, TWO.replace("Use(a, b);", "Use(a, b); // same")))
        self.assertTrue(self.refused(TWO, USE % (1, SUB) + "\n" + USE % (2, ADD)))

    def test_a_comment_or_a_line_break_changes_nothing(self):
        self.assertFalse(self.refused(TWO, TWO.replace(ADD, "#define ADD(x, y) \\\n\tx += y // add\n")))


class AHeaderOverTwoLines(unittest.TestCase):
    """`int8 font) {` further in ends the header that the line in column 0 begins"""

    def found(self, text):
        return [(f.name, f.start, f.end) for f in cppscan.functions(text)]

    def test_it_is_a_function(self):
        self.assertEqual(self.found("uint8 Add(int a,\n\tint b) {\n\n\treturn a;\n}\n\nvoid\nNext(void)\n{\n}\n"), [("Add", 1, 5), ("Next", 7, 10)])

    def test_a_block_is_none(self):
        for text in ("void\nF(int a)\n{\n\tif(a &&\n\t   b) {\n\t\tG();\n\t}\n}\n", "void F(int a) {\n\tif(a) {\n\t\tG();\n\t}\n}\n"):
            self.assertEqual([x[0] for x in self.found(text)], ["F"])

    def test_a_table_is_none(self):
        self.assertEqual(self.found("static int a[] = {\n\tF(1), G(2) };\nint b = H(1,\n\t2);\n"), [])


if __name__ == "__main__":
    unittest.main()
