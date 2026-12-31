"""python -m unittest test_cppscan_ends"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402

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


if __name__ == "__main__":
    unittest.main()
