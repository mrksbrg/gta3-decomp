"""handed.py: one body for functions that differ in the one they call"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import handed  # noqa: E402

HEADER = "class CEntity\n{\npublic:\n	int m_n;\n};\nclass CGarage : public CEntity\n{\npublic:\n	float fMost;\n	bool Third(CEntity *e, float f);\n	static bool Inside(CGarage *g, int i, float f);\n};\n"
LOOP = "	float most = 1.0f;\n	for(int i = 0; i < 9; i++){\n		int n = Of(e, i);\n		if(%s(%s, n, %s))\n			return true;\n	}\n	return false;\n"
FIRST = "static bool\nIsOut(CGarage *g, int i, float f)\n{\n	return i > f;\n}\n\nstatic bool\nIsIn(CGarage *g, int i, float f)\n{\n	return i < f;\n}\n\n"
OLD = FIRST + "static bool\nAnyOut(CGarage *garage, CEntity *e, float f)\n{\n" + LOOP % ("IsOut", "garage", "f") + "}\n\nstatic bool\nAnyIn(CGarage *garage, CEntity *e, float f)\n{\n" + LOOP % ("IsIn", "garage", "f") + "}\n\n" \
    "bool\nCGarage::Third(CEntity *e, float f)\n{\n" + LOOP % ("Inside", "this", "f") + "}\n\nbool\nCGarage::Inside(CGarage *g, int i, float f)\n{\n	return i == f;\n}\n"
SHARED = "static bool\nAny(CGarage *garage, CEntity *e, float f, bool (*test)(CGarage*, int, float))\n{\n" + LOOP % ("test", "garage", "f") + "}\n\n"
NEW = FIRST + SHARED + "static bool\nAnyOut(CGarage *garage, CEntity *e, float f)\n{\n	return Any(garage, e, f, IsOut);\n}\n\nstatic bool\nAnyIn(CGarage *garage, CEntity *e, float f)\n{\n	return Any(garage, e, f, IsIn);\n}\n\n" \
    "bool\nCGarage::Third(CEntity *e, float f)\n{\n	return Any(this, e, f, Inside);\n}\n\nbool\nCGarage::Inside(CGarage *g, int i, float f)\n{\n	return i == f;\n}\n"


class Handed(unittest.TestCase):
    def go(self, new=NEW, old=OLD, header=HEADER, more=None):
        with mock.patch.object(handed, "ON", True):
            (_, why, said), = handed.check({"src/a.cpp": (old, new)}, {"src/a.h": header, **(more or {})})
        self.assertEqual(bool(why), not said)
        return why

    def test_three_twins(self):
        self.assertEqual("", self.go())
        self.assertEqual("", self.go(NEW.replace("\n", "\r\n"), OLD.replace("\n", "\r\n")))
        self.assertEqual("", self.go(NEW.replace("f, Inside", "f, CGarage::Inside")))

    def test_off(self):
        self.assertIn("off", handed.check({"src/a.cpp": (OLD, NEW)}, {})[0][1]) if not handed.ON else None

    def test_faults(self):
        for a, b, says in (
                ("f, IsOut)", "f, IsIn)", "IsOut"), ("f, IsIn)", "f, Inside)", "is not"), ("f, IsIn)", "f, nil)", "not one function"), ("f, IsIn)", "f, &IsIn)", ""),
                ("return Any(garage, e, f, IsOut)", "return !Any(garage, e, f, IsOut)", "does more"), ("return Any(garage, e, f, IsOut)", "Any(garage, e, f, IsOut);\n	return false", "does more"),
                ("Any(garage, e, f, IsOut)", "Any(garage, e, f + 1, IsOut)", "more than a variable"), ("Any(garage, e, f, IsOut)", "Any(garage, e, 1.0f, IsOut)", "not the type"), ("Any(garage, e, f, IsOut)", "Any(nil, e, f, IsOut)", "not the type"),
                ("Any(this, e, f", "Any(e, this, f", "not the type"), ("i < 9", "i < 8", "did"), ("i = 0", "i = 1", "did"), ("			return true;", "			return false;", "did"), ("if(test(", "if(!test(", "did"),
                ("	float most = 1.0f;", "	static float most = 1.0f;", "static variable"), ("test(garage, n, f)", "test(garage, i, f)", "did"), ("		if(test(", "		test(garage, n, f);\n		if(test(", "did"),
                ("	float most = 1.0f;", "	bool (*last)(CGarage*, int, float) = test;\n	float most = 1.0f;", "more with test"), ("(CGarage*, int, float))\n", "(CGarage*, int, int))\n", "other parameters"),
                ("bool (*test)", "int (*test)", "another result"), ("float f, bool (*test)", "int f, bool (*test)", "not the type"), ("static bool\nAny(", "static int\nAny(", "something else than"),
                ("static bool\nAny(", "bool\nAny(", "static function"), ("Any(CGarage *garage, CEntity *e, float f,", "Any(CGarage *garage, CEntity *e, const float &f,", "not the type"),
                ("	return i > f;", "	return i >= f;", ""), ("\n\nstatic bool\nAnyOut", "\n\n#define IsOut IsIn\nstatic bool\nAnyOut", ""), ("static bool\nAnyIn(", "#ifdef A\nstatic bool\nAnyIn(", ""),
                ("static bool\nAnyOut(CGarage *garage, CEntity *e, float f)", "static bool\nAnyOut(CGarage *garage, CEntity *e, int f)", "head"), ("\n\nbool\nCGarage::Inside", "\n\nint32 nMore;\n\nbool\nCGarage::Inside", "something else")):
            with self.subTest(a=a, b=b):
                self.assertIn(a, NEW)
                why = self.go(NEW.replace(a, b, 1))
                self.assertTrue(why)
                if a != "f, IsOut)":
                    self.assertIn(says, why)

    def test_names_that_mean_something_else(self):
        """`Of` is a member in the old class, and a function of the file in the new body"""
        self.assertIn("may be a member", self.go(header=HEADER.replace("	float fMost;", "	float fMost;\n	int Of(CEntity *e, int i);")))
        self.assertIn("may be a member", self.go(header=HEADER.replace("	int m_n;", "	int Of(CEntity *e, int i);")))  # of the class that it is made from
        self.assertEqual("", self.go(header=HEADER.replace("	float fMost;", "	float most;")))  # a variable of its own hides it in both
        both = NEW.replace("CGarage *garage, CEntity *e, float f, bool", "CGarage *garage, CEntity *e, float ff, bool").replace("test(garage, n, f)", "test(garage, n, f)")
        self.assertIn("another thing", self.go(both))

    def test_the_function_that_is_handed_in(self):
        self.assertIn("is a macro", self.go(more={"src/b.h": "#define IsIn(a, b, c) false\n"}))
        self.assertIn("not one function", self.go(more={"src/b.cpp": "static bool\nIsIn(int a)\n{\n	return a;\n}\n"}))
        self.assertIn("more than one Inside", self.go(header=HEADER.replace("	float fMost;", "	float fMost;\n	static bool Inside(int i);")))
        self.assertIn("used elsewhere", self.go(more={"src/b.cpp": "extern bool Any(int);\n"}))

    def test_one_is_not_enough(self):
        one = OLD[:OLD.index("static bool\nAnyIn(")]
        self.assertIn("fewer than 2", self.go(NEW[:NEW.index("static bool\nAnyIn(")], one))


if __name__ == "__main__":
    unittest.main()
