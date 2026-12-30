"""`T const &` and `const T &` are one type: every check reads them alike"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import cppscan  # noqa: E402
import logic  # noqa: E402
import taken  # noqa: E402

OLD = """static void
Draw(CVector const &pos, float w, float h, int n)
{
	Line(pos.x, w);
	Line(pos.y, h);
	Show(n);
}

void
All(CVector const &at, float a, float b)
{
	Draw(at, a, b, 3);
}
"""
NEW = OLD.replace("static void\nDraw(CVector const &pos, float w, float h, int n)", "struct Size\n{\n	float w;\n	float h;\n	int n;\n};\n\nstatic void\nDraw(CVector const &pos, Size const &size)").replace(
    ", w)", ", size.w)").replace(", h)", ", size.h)").replace("Show(n)", "Show(size.n)").replace("Draw(at, a, b, 3)", "Draw(at, { a, b, 3 })")


def swapped(text):
    return text.replace("CVector const &", "const CVector &").replace("Size const &", "const Size &")


def by_argmap(a, b):
    a, b = cppscan.const_first(a), cppscan.const_first(b)
    return argmap.compare({"a.cpp": a}, {"a.cpp": b}, {}, None)[0]


def by_logic(a, b):
    return logic.compared(["a.cpp"], texts_of={"a.cpp": (a, b)}, alone=True)


class ConstFirst(unittest.TestCase):
    def test_what_changes(self):
        for a, b in (("(CVector const &a, int b, RwRGBA const& c)", "(const CVector &a, int b, const RwRGBA& c)"), ("CVector const &Get();", "const CVector &Get();"), ("static A::B const & X();", "static const A::B & X();"),
                     ("(unsigned int const &u)", "(const unsigned int &u)"), ("for (auto const &x : l)", "for (const auto &x : l)"), ("Map<int, T const &> m;", "Map<int, const T &> m;")):
            self.assertEqual(cppscan.const_first(a), b)
            self.assertEqual(cppscan.const_first(b), b)

    def test_what_stays(self):
        for a in ("void f(T *const &p)", "const T const &a", "int G() const &;", "operator T const &()", "// (T const &x)", '"(T const &x)"', "(T const &&x)", "return T const &a", "(T * const & p)", "(T const *p)", "long\nT const &x"):
            self.assertEqual(cppscan.const_first(a), a)

    def test_a_step_in_each_spelling(self):
        for a in (OLD, swapped(OLD)):
            for b in (NEW, swapped(NEW)):
                self.assertEqual(by_logic(a, b), [])
                self.assertEqual(taken.problems("V", {"a.cpp": (a, b)}), [])
                for was, now in (("{ a, b, 3 }", "{ b, a, 3 }"), ("size.w)", "size.h)"), ("Draw(at", "Draw(CVector()"), ("pos.x", "pos.y"), ("{ a, b, 3 }", "{ a, b, 4 }")):
                    self.assertIn(was, b)
                    self.assertNotEqual(by_logic(a, b.replace(was, now)), [], now)

    def test_another_type_is_another_type(self):
        for kind in ("CVector", "CVector const *", "CVector2D const &"):
            new = NEW.replace("CVector const &pos", "%s%spos" % (kind, "" if kind[-1] in "&*" else " "))
            self.assertNotEqual(by_logic(OLD, new), [], kind)

    def test_it_can_be_off(self):
        cppscan.CONST_FIRST = False
        try:
            self.assertEqual(cppscan.const_first("(T const &a)"), "(T const &a)")
        finally:
            cppscan.CONST_FIRST = True


if __name__ == "__main__":
    unittest.main()
