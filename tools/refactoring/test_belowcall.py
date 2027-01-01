"""belowcall.py: a static function that stands below its first call"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import belowcall  # noqa: E402

HELPER = "static bool\nIsNeeded(void)\n{\n\treturn a > 0;\n}\n\n"
USER = "static void\nRender(void)\n{\n\tif(IsNeeded())\n\t\tBlur();\n}\n\n"


def half(a, b):
    return "#ifdef GTA_PS2\n" + a + "#else\n" + b + "#endif\n"


class Below(unittest.TestCase):
    def names(self, text):
        return [n for n, _ in sorted(belowcall.found(text))]

    def test_wrong(self):
        for t in (USER + HELPER, "#ifdef GTA_PS2\n" + USER + HELPER + "#endif\n", half(HELPER, USER + HELPER), half(USER, HELPER), half(HELPER, USER), "#if 0\n" + USER + HELPER + "#endif\n",
                  USER + HELPER.replace("static bool\n", "static bool "), "// static bool IsNeeded(void);\n" + USER + HELPER, USER + "static bool IsNeeded(void);\n" + HELPER,
                  half("static bool IsNeeded(void);\n", USER) + HELPER, (USER + HELPER).replace("\n", "\r\n")):
            self.assertEqual(self.names(t), ["IsNeeded"], t)

    def test_right(self):
        for t in (HELPER + USER, "static bool IsNeeded(void);\n" + USER + HELPER, "bool IsNeeded(void);\n" + USER + HELPER, half(HELPER + USER, HELPER + USER), half(HELPER, HELPER) + USER, HELPER + half(USER, USER),
                  USER.replace("IsNeeded", "x.IsNeeded") + HELPER, USER.replace("IsNeeded", "x->IsNeeded") + HELPER, USER.replace("IsNeeded", "CCam::IsNeeded") + HELPER,
                  "#define ASK \\\n\tIsNeeded()\n" + HELPER, "// IsNeeded()\n" + HELPER, HELPER.replace("return a > 0;", "return IsNeeded();"),
                  "void\nGo(void)\n{\n\tif(speed(1)) return;\n}\n\nvoid\nStop(void)\n{\n\tstatic CVector speed(0.0f);\n}\n"):
            self.assertEqual(self.names(t), [], t)

    def test_the_line(self):
        self.assertEqual(belowcall.found(USER + HELPER), {("IsNeeded", 4)})

    def test_only_what_the_step_makes(self):
        self.assertTrue(belowcall.problems("src/core/main.cpp", HELPER + USER, USER + HELPER))
        self.assertEqual(belowcall.problems("src/core/main.cpp", USER + HELPER, "int a;\n" + USER + HELPER), [])
        self.assertEqual(belowcall.problems("src/core/main.cpp", USER + HELPER, HELPER + USER), [])
        self.assertEqual(belowcall.problems("src/core/main.h", HELPER + USER, USER + HELPER), [])
        self.assertEqual(belowcall.problems("src/core/main.cpp", USER + HELPER, ""), [])
        self.assertTrue(belowcall.problems("src/core/skyfs.c", None, USER + HELPER))


if __name__ == "__main__":
    unittest.main()
