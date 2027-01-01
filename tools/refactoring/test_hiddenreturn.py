#!/usr/bin/env python3
"""Tests of hiddenreturn.py: a step that writes out a macro with a hidden jump is proved, planted mistakes are refused."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hiddenreturn  # noqa: E402
import logic  # noqa: E402

HEAD = """static int gShown;
void Show(const char *name, int *value, bool whole);

"""
MACRO = """#define LINE(varType, name, value) \\
	do { \\
		if(counter == row){ \\
			varType a = value; \\
			Show(name, &a, varType##_WHOLE); \\
			return 0; \\
		} counter++; \\
	} while(0)

"""
OLD = HEAD + "int\nBuild(int row, int first, int second)\n{\n" + MACRO + """	int counter = 4;
	LINE(int, "A", first);
	if (second > 0) {
		LINE(int, "B", second);
	}
	return counter;
#undef LINE
}
"""
HELPER = """static bool
ShowLine(int &counter, int row, const char *name, int value)
{
	if (counter == row) {
		int a = value;
		Show(name, &a, int_WHOLE);
		return true;
	}
	counter++;
	return false;
}

"""
NEW = HEAD + HELPER + "int\nBuild(int row, int first, int second)\n{\n" + MACRO + """	int counter = 4;
	if (ShowLine(counter, row, "A", first))
		return 0;
	if (second > 0) {
		if (ShowLine(counter, row, "B", second))
			return 0;
	}
	return counter;
#undef LINE
}
"""


def problems(old, new):
    return logic.check(["src/core/Lines.cpp"], texts_of={"src/core/Lines.cpp": (old, new)})


class Steps(unittest.TestCase):
    def setUp(self):
        self.was, hiddenreturn.ON = hiddenreturn.ON, True

    def tearDown(self):
        hiddenreturn.ON = self.was

    def test_right_step(self):
        self.assertEqual(problems(OLD, NEW), [])

    def test_off(self):
        hiddenreturn.ON = False
        self.assertTrue(problems(OLD, NEW))

    def test_planted(self):
        for a, b in (
                ('"A", first)', '"A", second)'), ('"A", first)', '"B", first)'), ('"B", second)', '"B", first)'),
                ("		return 0;\n	if (second", "		return 1;\n	if (second"), ("			return 0;\n	}\n	return counter", "			return counter;\n	}\n	return counter"),
                ("		return true;", "		return false;"), ("	return false;", "	return true;"), ("	counter++;\n	return", "	return"),
                ("	counter++;\n	return", "	counter += 2;\n	return"), ("counter == row) {", "counter != row) {"), ("counter == row) {", "counter >= row) {"),
                ("int &counter", "int counter"), ("		int a = value;", "		int a = value + 1;"), ("&a, int_WHOLE", "&a, float_WHOLE"), ("second > 0", "second >= 0"),
                ("int counter = 4", "int counter = 3"), ("	if (ShowLine(counter, row, \"A\", first))\n		return 0;\n", ""),
                ("	if (ShowLine(counter, row, \"A\", first))\n		return 0;\n", "	ShowLine(counter, row, \"A\", first);\n"),
                ("	if (ShowLine(counter, row, \"A\", first))", "	if (!ShowLine(counter, row, \"A\", first))"),
                ("		Show(name, &a, int_WHOLE);\n", ""), ("		Show(name, &a, int_WHOLE);\n", "		Show(name, &a, int_WHOLE);\n" * 2),
                ("	if (counter == row) {\n", "	counter++;\n	if (counter == row) {\n")):
            self.assertEqual(NEW.count(a) > 0, True, a)
            with self.subTest(a=a, b=b):
                self.assertTrue(problems(OLD, NEW.replace(a, b, 1)))

    def test_other_macro(self):
        for a, b in (("return 0; \\", "return 1; \\"), ("counter++; \\", "counter--; \\"), ("== row", "!= row")):
            with self.subTest(a=a):
                self.assertTrue(problems(OLD, OLD.replace(a, b, 1)))
                self.assertTrue(problems(OLD.replace(a, b, 1), NEW))

    def test_changed_call(self):
        for a, b in (('"A", first', '"A", second'), ("	LINE(int, \"A\", first);\n", ""), ('int, "B"', 'float, "B"')):
            with self.subTest(a=a):
                self.assertTrue(problems(OLD, OLD.replace(a, b, 1)))


class Text(unittest.TestCase):
    def test_lines_stay(self):
        old = OLD.replace('"A", first', '"A",\n		first')
        new = hiddenreturn.written_out(old)
        self.assertEqual(new.count("\n"), old.count("\n"))
        self.assertIn('Show("A", &a, int_WHOLE); return 0;', new)

    def test_brackets_and_strings(self):
        new = hiddenreturn.written_out(OLD.replace('"A", first', '"A, (", Max(first, second)'))
        self.assertIn("int a = Max(first, second);", new)
        self.assertIn('Show("A, (", &a, int_WHOLE)', new)

    def test_before_and_after(self):
        text = "void F() { LINE(1); }\n" + OLD + "void G() { LINE(2); }\n"
        new = hiddenreturn.written_out(text)
        self.assertIn("LINE(1)", new)
        self.assertIn("LINE(2)", new)

    def test_other_macros_stay(self):
        text = "#define TWICE(x) ((x) * 2)\nint F() { return TWICE(3); }\n"
        self.assertEqual(hiddenreturn.written_out(text), text)

    def test_refused(self):
        for a, b in (
                ('"A", first)', '"A")'), ('LINE(int, "A", first);', "LINE;"), ("#undef LINE\n", "#undef LINE\n#define LINE(a) return\n" * 0 + "#define LINE(a) return a\n"),
                ("varType##_WHOLE", "#varType"), ('"A", first', '"A",\n#ifdef X\n first\n#endif\n'), ("	int counter = 4;\n", "	int counter = 4;\n#define TWO(x) LINE(int, x, 1); return 2\n"),
                ("#define LINE(varType, name, value)", "#ifdef X\n#define LINE(varType, name, value)")):
            self.assertIn(a, OLD)
            with self.subTest(b=b):
                with self.assertRaises(hiddenreturn.Refused):
                    hiddenreturn.written_out(OLD.replace(a, b, 1))

    def test_switched_on(self):
        self.assertTrue(hiddenreturn.ON)


if __name__ == "__main__":
    unittest.main()
