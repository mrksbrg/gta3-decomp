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
        for cls, name, kind in (("Node", "pos", "CVector"), ("Node", "text", "const char *"), ("Node", "bits", "unsigned int"), ("Node", "x", "float"), ("Node", "y", "float"), ("CVector", "z", "float"), ("CVector2D", "y", "float"), ("Low", "own", "int"), ("Low", "pos", "CVector"), ("Low", "text", "float"),
                                ("Both", "plain", "int"), ("Odd", "a", "int"), ("Lost", "a", "int")):
            self.assertEqual(classes.field(cls, name, texts), kind, (cls, name))

    def test_no_certain_field(self):
        for cls, name in (("Node", "flags"), ("Node", "near"), ("Node", "hidden"), ("Node", "inner"), ("Node", "list"), ("Node", "RED"), ("Node", "GetPos"), ("Node", "given"), ("Node", "none"),
                          ("CVector2D", "z"), ("CVector", "a"), ("Two", "a"), ("Odd", "b"), ("Lost", "b"), ("Self", "b"), ("Gone", "a")):
            self.assertIsNone(classes.field(cls, name, texts), (cls, name))

    def test_a_parameter_of_the_same_name(self):
        """CColLine: the constructor and Set() call their parameters as the fields"""
        line = "\n\tCVector p0;\n\tint pad0;\n\tCVector p1;\n\tLine(void) { };\n\tLine(const CVector &p0, const CVector &p1) { this->p0 = p0; this->p1 = p1; };\n\tvoid Set(const CVector &p0, int n = F(1, 2), const CVector &p1 = NONE);\n%s"
        ask = lambda name, more="", text=line: classes.field("Line", name, lambda c: {"Line": (text % more,), "Base": ("float p0, only;",)}.get(c, ()))  # noqa: E731
        self.assertEqual((ask("p0"), ask("p1"), ask("pad0")), ("CVector", "CVector", "int"))
        self.assertEqual(classes.of_value("l.p0.x", "void F(const Line &l) {}\n", lambda c: (line % "",) if c == "Line" else ()), "float")
        for more in ("\tfloat p0;\n", "\tvoid (*p0)(int);\n", "\tFIELD(float, p0);\n", "\tfloat (p0);\n", "\tfloat p0[2];\n", "\tint p0 : 3;\n", "\tint p0(void);\n", "\tfloat a, p0;\n", "\tLine(int n) : p0(n) { }\n", "\tstatic const int N = sizeof(p0);\n"):
            self.assertIsNone(ask("p0", more), more)
        for text in ("\n\tvoid Set(int p0);\n\tvoid Get(int p0);\n%s", ": public Base\n\tvoid Set(int p0);\n%s", ": public Base\n\tvoid Set(int p0);\n\tvoid Get(int p0);\n%s", "\n\tCVector p0[2];\n\tvoid Set(int p0);\n%s", "\n\tint p0 : 3;\n\tvoid Set(int p0);\n%s"):
            self.assertIsNone(ask("p0", "", text), text)

    def test_functions(self):
        for cls, name, kind in (("Node", "Get", (True, "Node *")), ("Node", "GetPos", (False, "const CVector &")), ("Low", "Get", (True, "Node *")), ("Node", "Call", (False, "int"))):
            self.assertEqual(classes.returned(cls, name, texts), kind, name)
        for cls, name in (("Node", "Twice"), ("Node", "pos"), ("Node", "None"), ("Lost", "Get"), ("Two", "a")):
            self.assertIsNone(classes.returned(cls, name, texts), name)

    def test_a_value(self):
        head = "void F(const Node &node, Node *p, int n)\n{\n\tNode own;\n\tn = n*own;\n%s}\n"
        for value, kind in (("node.pos", "CVector"), ("node.pos.y", "float"), ("p->pos", "CVector"), ("own.bits", "unsigned int"), ("p -> pos . x", "float")):
            self.assertEqual(classes.of_value(value, head % "", texts), kind, value)
        for value in ("node->pos", "p.pos", "node.pos->x", "node", "node.near", "node.flags", "node.none", "other.pos", "node.pos.a", "node.text.x", "(node).pos", "node.GetPos().x", "Node::pos", "n.pos", "node.pos + 1", "-node.pos", "node.pos.x.y"):
            self.assertIsNone(classes.of_value(value, head % "", texts), value)
        for line in ("Low node;", "Node a, node;", "Node *node = 0;", "for (int node : l) ;", "int node;", "Two a, *node;", "Two node, a;", "auto node = 1;", "Two node[3];", "Two node(1);", "Two node{1};"):
            self.assertIsNone(classes.of_value("node.pos", head % ("\t" + line + "\n"), texts), line)
        self.assertEqual(classes.of_value("s.a", "struct Mine { float a; };\nvoid F(Mine &s) {}\n", texts), "float")  # a struct of the file
        self.assertIsNone(classes.of_value("s.a", "struct Two { float a; };\nvoid F(Two &s) {}\n", texts))  # and one of that name elsewhere


if __name__ == "__main__":
    unittest.main()
