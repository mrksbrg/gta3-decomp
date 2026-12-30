"""classes.py: what a class declares, or no answer"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import classes  # noqa: E402

TEXTS = {"Node": ("\npublic:\n\tCVector pos;\n\tstatic Node *Get(int n);\n\tconst CVector &GetPos(void) const { return pos; }\n\tuint32 flags : 3;\n\tint near[4];\n\tfloat x, y;\n\tstruct In { int hidden; } in;\n"
                  "\tint Twice(int a);\n\tint Twice(float a);\n\tvoid Set(void) { int inner; inner = 1; }\n\tList<int> list;\n\tenum { RED, BLUE };\n\tconst char *text;\n\tunsigned int bits;\n\tint Call(int given);\n",),
         "Low": (": public Node\n\tint own;\n\tfloat text;\n",), "Two": ("int a;", "int a;"), "Odd": (": public List<int>\n\tint a;\n",), "Lost": (": public Gone\n\tint a;\n",), "Self": (": public Self\n\tint a;\n",),
         "Both": (": public Node, public Plain\n",), "Plain": ("int plain;\n",)}


def texts(name):
    return TEXTS.get(name, ())


class Classes(unittest.TestCase):
    def test_fields(self):
        for cls, name, kind in (("Node", "pos", "CVector"), ("Node", "text", "const char *"), ("Node", "bits", "unsigned int"), ("Low", "own", "int"), ("Low", "pos", "CVector"), ("Low", "text", "float"),
                                ("Both", "plain", "int"), ("Odd", "a", "int"), ("Lost", "a", "int")):
            self.assertEqual(classes.field(cls, name, texts), kind, (cls, name))

    def test_no_certain_field(self):
        for cls, name in (("Node", "flags"), ("Node", "near"), ("Node", "x"), ("Node", "y"), ("Node", "hidden"), ("Node", "inner"), ("Node", "list"), ("Node", "RED"), ("Node", "GetPos"), ("Node", "given"), ("Node", "none"),
                          ("Two", "a"), ("Odd", "b"), ("Lost", "b"), ("Self", "b"), ("Gone", "a")):
            self.assertIsNone(classes.field(cls, name, texts), (cls, name))

    def test_functions(self):
        for cls, name, kind in (("Node", "Get", (True, "Node *")), ("Node", "GetPos", (False, "const CVector &")), ("Low", "Get", (True, "Node *")), ("Node", "Call", (False, "int"))):
            self.assertEqual(classes.returned(cls, name, texts), kind, name)
        for cls, name in (("Node", "Twice"), ("Node", "pos"), ("Node", "None"), ("Lost", "Get"), ("Two", "a")):
            self.assertIsNone(classes.returned(cls, name, texts), name)


if __name__ == "__main__":
    unittest.main()
