"""Tests of cppscan.functions for functions inside a class or a namespace, as CGeneral::GetATanOfXY in General.h."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import logic  # noqa: E402

F = "src/core/a.h"
OLD = """#ifndef A
#define A

class CAngle
{
public:
	static float Turn(float x, float y){
		if(Abs(x) < Abs(y)){
			if(y > 0.0f){
				if(x > 0.0f)
					return 0.5f*PI - Atan2(x / y, 1.0f);
				else
					return 0.5f*PI + Atan2(-x / y, 1.0f);
			}else{
				return 1.5f*PI + Atan2(x / -y, 1.0f);
			}
		}else{
			return Atan2(y / x, 1.0f);
		}
	}

	static float Limit(float angle)
	{
		while (angle >= 180.0f) {
			angle -= 360.0f;
		}
#ifdef BOTH
		while (angle < -180.0f)
			angle += 360.0f;
#endif

		return angle;
	}

	static bool IsZero(float a) { return a == 0.0f; }
	int m_n;
};

namespace one
{
	namespace
	{
		struct Two : public Base<int>
		{
			int n;
			Two(int a)
			 : Base<int>(a), n(0)
			{
				n = a;
			}
			bool operator<<(int b)
			{
				return n < b;
			}
			int Get();
		};
	}
}

int
one::Get(void)
{
	return 1;
}
#endif
"""
BLOCK = """			if(y > 0.0f){
				if(x > 0.0f)
					return 0.5f*PI - Atan2(x / y, 1.0f);
				else
					return 0.5f*PI + Atan2(-x / y, 1.0f);
			}else{
				return 1.5f*PI + Atan2(x / -y, 1.0f);
			}
"""
NEW = OLD.replace(BLOCK, "			return Steep(x, y);\n").replace(
    "	static float Turn(", "	static float Steep(float x, float y)\n	{\n" + "".join(l[1:] for l in BLOCK.splitlines(True)) + "	}\n\n	static float Turn(")


def said(new, old=OLD):
    return logic.compared([F], texts_of={F: (old, new)}, alone=True)


class Inside(unittest.TestCase):
    def test_they_are_seen(self):
        found = cppscan.functions(OLD)
        self.assertEqual([f.name for f in found], ["CAngle::Turn", "CAngle::Limit", "one::Two::Two", "one::Two::operator<<", "one::Get"])
        lines = OLD.split("\n")
        for f in found:
            self.assertEqual("\n".join(lines[f.start - 1:f.end]), f.text)
            self.assertEqual(OLD.count(f.text), 1)
            self.assertEqual([(x.start, x.end, x.text) for x in cppscan.functions(f.text)], [(1, f.end - f.start + 1, f.text)], f.name)
            self.assertEqual(f.text.split("\n")[-1].strip(), "}")

    def test_what_is_none(self):
        for text in ("struct S {\n\tint a[2] = {\n\t\t1, 2\n\t};\n};\n", "enum E\n{\n\tA,\n\tB\n};\n", "static const T a[] = {\n\t{ F(1),\n\t}\n};\n",
                     "#define X \\\nstruct S \\\n{ \\\n\tint F() \\\n\t{ \\\n\t\treturn 1; \\\n\t} \\\n};\n", "class C\n{\n  int F()\n  {\n    return 1;\n  }\n};\n"):
            self.assertEqual(cppscan.functions(text), [], text)

    def test_a_change_in_one_is_seen(self):
        for a, b, name in (("angle -= 360", "angle -= 180", "CAngle::Limit"), ("return n < b", "return n > b", "one::Two::operator<<"), ("Atan2(y / x", "Atan2(x / y", "CAngle::Turn")):
            self.assertEqual(cppscan.changed_functions(OLD, OLD.replace(a, b)), ([name], False))
        self.assertEqual(cppscan.changed_functions(OLD, OLD.replace("int m_n", "int m_o")), ([], True))
        self.assertEqual(cppscan.changed_functions(OLD, OLD.replace("a == 0.0f", "a != 0.0f")), ([], True))

    def test_a_step(self):
        self.assertEqual(said(NEW), [])
        for a, b in (("return Steep(x, y)", "return Steep(y, x)"), ("return Steep(x, y)", "Steep(x, y)"), ("			return Steep(x, y);\n", ""), ("Steep(float x, float y)", "Steep(float y, float x)"),
                     ("0.5f*PI - Atan2(x / y", "0.5f*PI - Atan2(y / x"), ("return 1.5f*PI + ", "return 0.5f*PI + "), ("Abs(x) < Abs(y)", "Abs(x) <= Abs(y)"), ("y > 0.0f", "y >= 0.0f"),
                     ("return Atan2(y / x", "return -Atan2(y / x"), ("angle -= 360.0f", "angle -= 180.0f"), ("angle += 360.0f", "angle -= 360.0f"), ("Steep(float x, float y)", "Steep(float x, int y)"),
                     ("n = a;", "n = 0;"), ("return n < b", "return n <= b")):
            self.assertIn(a, NEW)
            self.assertTrue(said(NEW.replace(a, b, 1)), a)


if __name__ == "__main__":
    unittest.main()
