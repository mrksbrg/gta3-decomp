"""The form with the vector holds the code: what the check takes and what it refuses"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vectorform  # noqa: E402

H, C = "src/entities/Push.h", "src/entities/Push.cpp"
HEAD = ("class CPush\n{\npublic:\n\tCVector m_speed;\n\tvoid Push(float jx, float jy, float jz, float px, float py, float pz);\n"
        "\tvoid Push(const CVector &j, const CVector &p) { Push(j.x, j.y, j.z, p.x, p.y, p.z); }\n\tint other;\n};\n")
HEAD2 = ("class CPush\n{\npublic:\n\tCVector m_speed;\n\tvoid Push(float jx, float jy, float jz, float px, float py, float pz) { Push(CVector(jx, jy, jz), CVector(px, py, pz)); }\n"
         "\tvoid Push(const CVector &j, const CVector &p);\n\tint other;\n};\n")
CODE = ('#include "common.h"\n\nvoid\nCPush::Push(float jx, float jy, float jz, float px, float py, float pz)\n{\n\tCVector com = Centre();\n'
        "\tCVector turn = Cross(CVector(px, py, pz)-com, CVector(jx, jy, jz));\n\tif(jz > 0.0f)\n\t\tm_speed += turn;\n}\n")
CODE2 = ('#include "common.h"\n\nvoid\nCPush::Push(const CVector &j, const CVector &p)\n{\n\tCVector com = Centre();\n'
         "\tCVector turn = Cross(p-com, j);\n\tif(j.z > 0.0f)\n\t\tm_speed += turn;\n}\n")
STEP = {H: (HEAD, HEAD2), C: (CODE, CODE2)}


def why(h=HEAD2, c=CODE2, step=None):
    return vectorform.check(step or {H: (HEAD, h), C: (CODE, c)})[0][1]


class VectorForm(unittest.TestCase):
    def test_right(self):
        self.assertEqual(why(), "")
        self.assertIn("after it has called Centre", vectorform.check(STEP)[0][2])

    def test_a_form_that_was_not_there(self):
        old = HEAD.replace("\tvoid Push(const CVector &j, const CVector &p) { Push(j.x, j.y, j.z, p.x, p.y, p.z); }\n", "")
        self.assertEqual(why(step={H: (old, HEAD2), C: (CODE, CODE2)}), "")

    def test_faults_in_the_code(self):
        for a, b in (("p-com, j", "j-com, p"), ("j.z > 0", "j.y > 0"), ("> 0.0f", "< 0.0f"), ("m_speed +=", "m_speed -="), ("Centre()", "Centre(j)"), ("&j, const CVector &p", "&p, const CVector &j"),
                     ("CVector turn", "j.x = 0.0f;\n\tCVector turn"), ("\tif(", "\tOther();\n\tif(")):
            self.assertIn(a, CODE2)
            self.assertTrue(why(c=CODE2.replace(a, b, 1)), a)

    def test_faults_in_the_header(self):
        for a, b in (("CVector(jx, jy, jz), CVector(px, py, pz)", "CVector(px, py, pz), CVector(jx, jy, jz)"), ("(jx, jy, jz)", "(jx, jx, jz)"), ("{ Push(", "{ Pull("), ("const CVector &p);", "CVector &p);"),
                     ("int other", "float other"), ("&p);", "&p) { }"), ("void Push(const", "virtual void Push(const"), (")); }", ")); other = 1; }")):
            self.assertIn(a, HEAD2)
            self.assertTrue(why(h=HEAD2.replace(a, b, 1)), a)

    def test_a_reference_is_no_copy(self):
        for line, fine in (("m_speed = com;", False), ("other++;", False), ("float far = 1.0f;", True), ("com = Centre();", True)):
            step = {H: STEP[H], C: tuple(t.replace("\tCVector turn", "\t%s\n\tCVector turn" % line) for t in STEP[C])}
            self.assertEqual(why(step=step) == "", fine, line)
        by_value = lambda t: t.replace("const CVector &j, const CVector &p", "CVector j, CVector p")  # noqa: E731
        step = {H: tuple(by_value(t) for t in STEP[H]), C: tuple(by_value(t).replace("\tCVector turn", "\tm_speed = com;\n\tCVector turn") for t in STEP[C])}
        self.assertEqual(why(step=step), "")

    def test_off(self):
        import own
        self.assertFalse(vectorform.ON)
        self.assertNotIn(vectorform.RECIPE, own.RECIPES)


if __name__ == "__main__":
    unittest.main()
