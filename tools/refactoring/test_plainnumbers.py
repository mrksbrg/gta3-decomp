"""plainnumbers.py: the limits behind "Primitive Obsession", as measured with made-up files"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import plainnumbers  # noqa: E402


def made(*groups):
    """A file of `n` functions with these parameter types, for each (n, types)"""
    heads = [", ".join("%s a%d" % (t, k) for k, t in enumerate(types)) for n, types in groups for _ in range(n)]
    return plainnumbers.functions("\n".join("static void\nFunction%d(%s)\n{\n\tDo(%d);\n}\n" % (k, h, k) for k, h in enumerate(heads)))


class Limits(unittest.TestCase):
    def test_as_measured(self):
        other = "CPed *"
        for groups, answer in (([(6, ["int"] * 4)], False), ([(7, ["int"] * 2)], True), ([(10, ["int"])], False), ([(11, ["int"])], True), ([(12, ["float"] * 3)], True), ([(12, ["bool"] * 3)], True),
                               ([(12, ["int32"] * 3)], False), ([(12, ["uint32"] * 3)], False), ([(12, ["int &"] * 3)], True), ([(12, ["const char *"] * 3)], True), ([(12, ["const CVector &"] * 3)], False),
                               ([(15, ["int"] * 2), (35, [other] * 2)], False), ([(16, ["int"] * 2), (34, [other] * 2)], True), ([(5, ["int"] * 3), (5, [])], True), ([(5, ["int"] * 3), (20, [other] * 3)], False)):
            self.assertEqual(plainnumbers.flagged(made(*groups)), answer, groups)

    def test_what_counts(self):
        text = "void\nA(int a, float, // int c\n  const float &b, int32 d, bool e = true)\n{\n\tif(a) { }\n\tfor(int i = 0; i < a; i++) { }\n}\nvoid C::B(void) const\n{\n}\nint F(int a);\n"
        self.assertEqual(plainnumbers.functions(text), [("A", 3, 5, "int a, float, const float &b, int32 d, bool e"), ("C::B", 0, 0, "")])


if __name__ == "__main__":
    unittest.main()
