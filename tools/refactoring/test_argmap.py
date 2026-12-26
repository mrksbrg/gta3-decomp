"""Tests of argmap.py: python -m unittest test_argmap. No compiler and no game."""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callorder  # noqa: E402

OLD = """#include "a.h"

static void
Quad(float x, float y, float w, float h, uint8 a, bool on)
{
	if(on)
		Vertex(x, y, a);
	Vertex(x + w, y + h, a);
#ifdef OTHER
	Mark(w);
#endif
}

void
CDraw::Both(CPed *ped)
{
	Quad(1.0f, 2.0f, m_w, m_h, 255, true);
#ifdef PS2
	Quad(ped->x, ped->y, Wide(ped), 4.0f, 128, false);
#else
	Quad(ped->x + 1.0f, ped->y, 3.0f, 4.0f, 128, false);
#endif
}
"""
STRUCT = "struct Box\n{\n\tfloat x, y, w, h;\n};\n\n"
NEW = OLD.replace("static void\nQuad(float x, float y, float w, float h, uint8 a", STRUCT + "static void\nQuad(const Box &box, uint8 a") \
    .replace("Vertex(x, y, a)", "Vertex(box.x, box.y, a)").replace("x + w, y + h", "box.x + box.w, box.y + box.h").replace("Mark(w)", "Mark(box.w)") \
    .replace("Quad(1.0f, 2.0f, m_w, m_h,", "Quad({ 1.0f, 2.0f, m_w, m_h },").replace("Quad(ped->x, ped->y, Wide(ped), 4.0f,", "Quad({ ped->x, ped->y, Wide(ped), 4.0f },") \
    .replace("Quad(ped->x + 1.0f, ped->y, 3.0f, 4.0f,", "Quad({ ped->x + 1.0f, ped->y, 3.0f, 4.0f },")
MEMBER_OLD = {"src/a.h": "class CLine\n{\npublic:\n\tstatic void Draw(float x, float y, uint8 a, uint8 b);\n\tvoid Other(float x);\n};\n",
              "src/a.cpp": "void\nCLine::Draw(float x, float y, uint8 a, uint8 b)\n{\n\tGo(x, y, a, b);\n}\n",
              "src/b.cpp": "void\nF(void)\n{\n\tCLine::Draw(g_x, g_y, 1, 2);\n}\n"}
MEMBER_NEW = {"src/a.h": MEMBER_OLD["src/a.h"].replace("float x, float y, uint8 a", "const CVector2D &pos, uint8 a"),
              "src/a.cpp": MEMBER_OLD["src/a.cpp"].replace("float x, float y, uint8 a", "const CVector2D &pos, uint8 a").replace("Go(x, y", "Go(pos.x, pos.y"),
              "src/b.cpp": MEMBER_OLD["src/b.cpp"].replace("g_x, g_y", "CVector2D(g_x, g_y)")}


class Arguments(unittest.TestCase):
    def go(self, new, old=OLD, others=None, more=""):
        old, new = [t if isinstance(t, dict) else {"src/a.cpp": t} for t in (old, new)]
        texts = {**old, **(others or {}), "src/more.cpp": more}
        return argmap.compare(old, new, others or {}, callorder.effects_of(texts))

    def refused(self, new, says="", **more):
        bad, _ = self.go(new, **more)
        self.assertTrue(bad)
        self.assertIn(says, bad[0])

    def test_a_right_step(self):
        self.assertNotIn("Quad(1.0f", NEW)
        bad, read = self.go(NEW)
        self.assertEqual([], bad)
        self.assertEqual(["Quad: x, y, w, h are all float, are they in their places at every call?"], read)

    def test_arguments_that_changed_places(self):
        for was, now in (("{ 1.0f, 2.0f, m_w, m_h }", "{ 2.0f, 1.0f, m_w, m_h }"), ("m_w, m_h }", "m_h, m_w }"),
                         ("ped->x, ped->y, Wide", "ped->y, ped->x, Wide"),  # only another platform compiles this one
                         ("3.0f, 4.0f }", "4.0f, 3.0f }"), ("Vertex(box.x, box.y, a)", "Vertex(box.y, box.x, a)"), ("Mark(box.w)", "Mark(box.h)"),
                         ("float x, y, w, h;", "float x, y, h, w;"), ("box.x + box.w", "box.w + box.x"), ("{ 1.0f, 2.0f, m_w, m_h }", "{ 1.0f, 2.0f, m_w, m_w }")):
            self.assertIn(was, NEW)
            self.refused(NEW.replace(was, now, 1))

    def test_the_whole_function_and_the_calls_agree(self):
        """Two fields that changed places everywhere are right, although their names say otherwise."""
        new = NEW
        for was, now in (("box.w", "box.T"), ("box.h", "box.w"), ("box.T", "box.h"), ("m_w, m_h }", "m_h, m_w }"), ("3.0f, 4.0f }", "4.0f, 3.0f }"), ("Wide(ped), 4.0f }", "4.0f, Wide(ped) }")):
            new = new.replace(was, now)
        self.assertEqual([], self.go(new)[0])

    def test_other_changes(self):
        for was, now, says in (("Go", "Go", None), ("x + 1.0f", "x + 2.0f", "old text"), ("128, true", "", None), ("if(on)", "if(!on)", "in more than names"), ("m_h }, 255", "m_h }, 254", "old text"),
                               ("#ifdef PS2", "#ifndef PS2", "old text"), ("float x, y, w, h;", "double x, y, w, h;", "exactly the types"), ("float x, y, w, h;", "float x, y, w, h;\n\tBox(void) { Go(); }", "more than to store"),
                               ("const Box &box", "Box &box", "not const"), ("Mark(box.w)", "Mark(box)", "in more than names")):
            if says:
                self.assertIn(was, NEW)
                self.refused(NEW.replace(was, now), says)

    def test_by_value_and_with_a_constructor(self):
        self.assertEqual([], self.go(NEW.replace("const Box &box", "Box box"))[0])
        made = NEW.replace("float x, y, w, h;", "float x, y, w, h;\n\tBox(float x, float y, float w, float h) : x(x), y(y), w(w), h(h) {}")
        self.assertEqual([], self.go(made)[0])
        self.assertEqual([], self.go(made.replace("{ 1.0f, 2.0f, m_w, m_h }", "Box(1.0f, 2.0f, m_w, m_h)"))[0])
        self.refused(made.replace("w(w), h(h)", "w(h), h(w)"))
        self.refused(made.replace("float w, float h) :", "float h, float w) :"))

    def test_a_struct_made_elsewhere(self):
        self.refused(NEW.replace("Quad({ 1.0f, 2.0f, m_w, m_h }", "Quad(box"), "made in the call")

    def test_a_struct_of_a_file_that_the_step_leaves_alone(self):
        """The header only says that the struct is there (`struct CPlace;`)."""
        place = "struct CPlace\n{\n\tfloat x;\n\tfloat y;\n};\n"
        new = {f: t.replace("const CVector2D &pos", "const CPlace &pos").replace("CVector2D(g_x, g_y)", "{ g_x, g_y }") for f, t in MEMBER_NEW.items()}
        new["src/a.h"] = "struct CPlace;\n\n" + new["src/a.h"]
        there = {"src/place.h": place}
        self.assertEqual([], self.go(new, MEMBER_OLD, there)[0])
        self.assertEqual([], self.go({**new, "src/a.h": new["src/a.h"][len("struct CPlace;\n\n"):]}, MEMBER_OLD, there)[0])
        # the file with the call may include the header that defines it
        inc = '#include "place.h"\n'
        old = {**MEMBER_OLD, "src/b.cpp": '#include "a.h"\n' + MEMBER_OLD["src/b.cpp"]}
        more = {**new, "src/b.cpp": '#include "a.h"\n' + inc + new["src/b.cpp"]}
        guarded = "#ifndef PLACE_H\n#define PLACE_H\n#define MOST 10\n\nclass CEntity;\n\n%s\nclass cMore\n{\npublic:\n\tint32 g_x;\n\tvoid Reset() { g_x = 0; }\n};\n\nVALIDATE_SIZE(cMore, 4);\n#endif\n" % place
        self.assertEqual([], self.go(more, old, {"src/place.h": guarded})[0])
        for text, says in ((guarded.replace("MOST", "g_x"), "stand here already: g_x"), (guarded.replace("cMore", "CLine"), "already: CLine"), (guarded.replace("class CEntity;", "enum { g_y, OTHER };"), "already: g_y"),
                           (guarded.replace("class CEntity;", "void F(int);"), "already: F"), (guarded.replace("class CEntity;", "#include \"b.h\""), "includes others"), (guarded.replace("class CEntity;", "#pragma pack(1)"), "#pragma"),
                           (guarded.replace("class CEntity;", "static int32 x;"), "more than types"), (guarded.replace("struct CPlace", "struct CPlaces"), "")):
            self.refused(more, says, old=old, others={"src/place.h": text})
        for b in (inc + '#include "a.h"\n', '#include "a.h"\n#ifdef PS2\n' + inc + "#endif\n", '#include "a.h"\n#include "other.h"\n', '#include "a.h"\n#include "other.h"\n' + inc):
            self.refused({**more, "src/b.cpp": b + new["src/b.cpp"]}, old=old, others={"src/place.h": guarded, "src/other.h": "int32 z;\n"})
        self.refused(new, old=MEMBER_OLD)  # nobody defines it
        self.refused(new, old=MEMBER_OLD, others={"src/place.h": place, "src/other.h": place.replace("x;", "z;")})  # two of that name
        self.refused(new, old=MEMBER_OLD, others={"src/place.h": place.replace("float y;", "int32 y;")})
        self.refused({**new, "src/a.h": "struct CMore;\n" + new["src/a.h"]}, "old text", old=MEMBER_OLD, others=there)
        self.refused({**new, "src/b.cpp": new["src/b.cpp"].replace("g_x, g_y", "g_y, g_x")}, old=MEMBER_OLD, others=there)

    def test_what_the_arguments_call(self):
        two = lambda t: t.replace("1.0f, 2.0f, m_w", "Left(), Right(), m_w")  # noqa: E731
        quiet = "int Left(void)\n{\n\treturn m_a;\n}\nint Right(void)\n{\n\treturn m_a;\n}\n"
        self.assertEqual([], self.go(two(NEW), two(OLD), more=quiet)[0])
        self.refused(two(NEW), "both use m_a", old=two(OLD), more=quiet.replace("return m_a", "return m_a++", 1))
        draws = lambda t: t.replace("1.0f, 2.0f, m_w", "GetRandomNumber(), GetRandomNumber(), m_w")  # noqa: E731
        self.refused(draws(NEW), "random", old=draws(OLD))
        steps = lambda t: t.replace("1.0f, 2.0f, m_w", "i++, 2.0f, m_w")  # noqa: E731
        self.refused(steps(NEW), "changes something", old=steps(OLD))

    def test_calls_in_another_order(self):
        """The values are in their places, but the struct has the fields the other way round."""
        old, new = OLD.replace("1.0f, 2.0f, m_w, m_h", "1.0f, 2.0f, Left(), Right()"), NEW.replace("1.0f, 2.0f, m_w, m_h", "1.0f, 2.0f, Right(), Left()")
        for was, now in (("float x, y, w, h;", "float x, y, h, w;"), ("3.0f, 4.0f }", "4.0f, 3.0f }"), ("Wide(ped), 4.0f }", "4.0f, Wide(ped) }")):
            new = new.replace(was, now)
        self.refused(new, "another order", old=old, more="int Left(void)\n{\n\treturn 1;\n}\nint Right(void)\n{\n\treturn 2;\n}\n")

    def test_several_files(self):
        bad, read = self.go(MEMBER_NEW, MEMBER_OLD)
        self.assertEqual([], bad)
        self.assertEqual(2, len(read))  # x and y, a and b
        self.refused(dict(MEMBER_NEW, **{"src/b.cpp": MEMBER_NEW["src/b.cpp"].replace("g_x, g_y", "g_y, g_x")}), old=MEMBER_OLD)
        self.refused(dict(MEMBER_NEW, **{"src/a.h": MEMBER_OLD["src/a.h"]}), old=MEMBER_OLD)
        left = {"src/c.cpp": "void\nG(void)\n{\n#ifdef PS2\n\tCLine::Draw(1, 2, 3, 4);\n#endif\n}\n"}
        self.refused(MEMBER_NEW, "still calls", old=MEMBER_OLD, others=left)
        self.assertEqual([], self.go(MEMBER_NEW, MEMBER_OLD, {"src/c.cpp": left["src/c.cpp"].replace("CLine", "CBox")})[0])
        self.assertTrue(self.go(MEMBER_NEW, MEMBER_OLD, {"src/c.cpp": left["src/c.cpp"].replace("CLine::Draw", "p->Draw")})[0])  # no other class has one
        self.refused(MEMBER_NEW, "in a macro", old=MEMBER_OLD, others={"src/c.h": "#define D(a) CLine::Draw(a, a, a, a)\n"})

    def test_a_struct_that_is_handed_on(self):
        old = OLD.replace("static void\nQuad", "static void\nInner(float x, float y, float w, float h, int n)\n{\n\tVertex(x - w, y - h, n);\n}\n\nstatic void\nQuad", 1).replace("\tif(on)", "\tInner(x, y, w, h, 1);\n\tif(on)")
        new = NEW.replace("static void\nQuad", "static void\nInner(const Box &b, int n)\n{\n\tVertex(b.x - b.w, b.y - b.h, n);\n}\n\nstatic void\nQuad", 1).replace("\tif(on)", "\tInner(box, 1);\n\tif(on)")
        self.assertEqual([], self.go(new, old)[0])
        self.refused(new.replace("b.x - b.w, b.y - b.h", "b.y - b.w, b.x - b.h"), old=old)
        self.refused(new.replace("Inner(box, 1)", "Inner({ box.x, box.y, box.h, box.w }, 1)"), old=old)
        self.assertEqual([], self.go(new.replace("Inner(box, 1)", "Inner({ box.x, box.y, box.w, box.h }, 1)"), old)[0])

    def test_what_it_cannot_follow(self):
        self.refused(OLD, "no function")
        self.refused(NEW + "void (*p)(void) = Quad;\n", "without a call", old=OLD + "void (*p)(void) = Quad;\n")
        self.refused(NEW + "#define Q Quad(1)\n", "macro", old=OLD + "#define Q Quad(1)\n")
        self.refused(NEW.replace("bool on)", "bool on = true)"), "no function", old=OLD.replace("bool on)", "bool on = true)"))


if __name__ == "__main__":
    unittest.main()
