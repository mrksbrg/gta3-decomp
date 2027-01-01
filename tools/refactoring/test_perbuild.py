"""Tests of argmap.py with a function that stands once per build, as RenderIndexedPrimitive_UV2 in screendroplets.cpp"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callorder  # noqa: E402

HEAD = "Draw(int type, float *v, int nv, short *i, int ni)"
OLD = "static void %s;\n\nvoid\nFlush(void)\n{\n\tDraw(3, aV, nV,\n\t\taI, nI);\n}\n\n#ifdef D3D\nvoid\n%s\n{\n\tLock(v, nv);\n\tCopy(i, ni, type);\n}\n#endif\n\n#ifdef GL\nvoid\n%s\n{\n\tBind(type);\n\tSend(i, ni);\n\tSend(v, nv);\n}\n#endif\n" % (HEAD, HEAD, HEAD)
STRUCT = "struct Mesh\n{\n\tfloat *v;\n\tint nv;\n\tshort *i;\n\tint ni;\n};\n\n"
NEW = STRUCT + OLD.replace("float *v, int nv, short *i, int ni", "const Mesh &mesh").replace("(3, aV, nV,\n\t\taI, nI)", "(3,\n\t\t{ aV, nV, aI, nI })").replace("Lock(v, nv)", "Lock(mesh.v, mesh.nv)") \
    .replace("Copy(i, ni, type)", "Copy(mesh.i, mesh.ni, type)").replace("Send(i, ni)", "Send(mesh.i, mesh.ni)").replace("Send(v, nv)", "Send(mesh.v, mesh.nv)")
F = "src/a.cpp"


def ask(old, new):
    return argmap.compare({F: old}, {F: new}, {}, callorder.effects_of({F: old}))[0]


class PerBuild(unittest.TestCase):
    def test_a_right_step(self):
        self.assertEqual([], ask(OLD, NEW))
        self.assertEqual([], ask(OLD.replace("\n", "\r\n"), NEW.replace("\n", "\r\n")))
        other = lambda t: t.replace("#endif\n\n#ifdef GL\n", "#else\n")  # noqa: E731
        self.assertEqual([], ask(other(OLD), other(NEW)))

    def test_faults_in_each_of_them_and_at_the_call(self):
        for a, b in (("Lock(mesh.v, mesh.nv)", "Lock(mesh.v, mesh.ni)"), ("Copy(mesh.i, mesh.ni, type)", "Copy(mesh.i, mesh.nv, type)"), ("Copy(mesh.i, mesh.ni, type)", "Copy(mesh.i, type, mesh.ni)"),
                     ("Send(mesh.i, mesh.ni)", "Send(mesh.i, mesh.nv)"), ("Send(mesh.v, mesh.nv)", "Send(mesh.v, mesh.ni)"), ("\tBind(type);\n", ""), ("\tBind(type);\n", "\tBind(3);\n"),
                     ("\tSend(mesh.i, mesh.ni);\n\tSend(mesh.v, mesh.nv);\n", "\tSend(mesh.v, mesh.nv);\n\tSend(mesh.i, mesh.ni);\n"), ("aV, nV, aI, nI", "aV, nI, aI, nV"), ("#ifdef GL", "#ifdef GLES"), ("#ifdef D3D", "#ifndef D3D"),
                     ("int nv;\n\tshort *i;\n\tint ni;", "int ni;\n\tshort *i;\n\tint nv;"), ("float *v;", "double *v;")):
            with self.subTest(a=a, b=b):
                self.assertIn(a, NEW)
                self.assertTrue(ask(OLD, NEW.replace(a, b, 1)))

    def test_only_where_no_build_has_both(self):
        bare = lambda t: t.replace("#endif\n\n#ifdef GL\n", "\n")  # noqa: E731
        self.assertTrue(ask(bare(OLD), bare(NEW)))  # under the same #if
        self.assertIsNone(argmap.one_of_each({F: bare(OLD)}, {F: bare(NEW)}))
        half = NEW[:NEW.index("#ifdef GL")] + OLD[OLD.index("#ifdef GL"):]
        self.assertTrue(ask(OLD, half))  # only one of them has changed
        gone = NEW[:NEW.index("#ifdef GL")]
        self.assertTrue(ask(OLD, gone))
        other = lambda t: t.replace("\nDraw(int type, ", "\nDraw(char type, ", 1)  # noqa: E731
        self.assertIsNone(argmap.one_of_each({F: other(OLD)}, {F: other(NEW)}))  # an overload: a build may have both

    def test_every_body_is_read_once(self):
        pairs = argmap.one_of_each({F: OLD}, {F: NEW})
        self.assertEqual(2, len(pairs))
        for a, b in pairs:
            self.assertEqual((OLD.count("\n"), NEW.count("\n")), (a[F].count("\n"), b[F].count("\n")))
        self.assertEqual([True, False], ["Lock(" in b[F] for _, b in pairs])
        self.assertEqual([False, True], ["Bind(" in b[F] for _, b in pairs])


if __name__ == "__main__":
    unittest.main()
