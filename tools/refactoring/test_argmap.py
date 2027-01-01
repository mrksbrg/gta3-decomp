"""Tests of argmap.py: python -m unittest test_argmap. No compiler and no game."""

import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callorder  # noqa: E402
import early  # noqa: E402
import guard  # noqa: E402
import replayed  # noqa: E402
import unset  # noqa: E402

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


# two functions of one name, and a struct that stands further down
AREA = "struct Area\n{\n\tfloat x;\n\tfloat y;\n\tfloat far;\n};\n\n"
TWICE_OLD = {"src/s.h": "class CPtrList;\nclass CStream\n{\npublic:\n\tstatic void Do(CPtrList &list, float x, float y, float far);\n\tstatic void Do(CPtrList &list);\n};\n",
             "src/s.cpp": """#include "s.h"

void
CStream::Add(CSector *s, const CVector &pos)
{
	float far = pos.x + 80.0f;
	Do(s->a);
	Do(s->a, pos.x, pos.y, far);
	CStream::Do(s->b, pos.x, pos.y, far);
}

""" + AREA + """static void
Ask(CEntity *e, const Area &area)
{
	Go(e, area.x, area.y, area.far);
}

void
CStream::Do(CPtrList &list, float x, float y, float far)
{
	if(list.first)
		Ask(list.first, { x, y, far });
}

void
CStream::Do(CPtrList &list)
{
	Go(list.first, 0, 0, 0);
}
"""}
TWICE_NEW = {"src/s.h": "struct Area;\n" + TWICE_OLD["src/s.h"].replace("float x, float y, float far", "const Area &area"),
             "src/s.cpp": TWICE_OLD["src/s.cpp"].replace(AREA, "").replace("void\nCStream::Add", AREA + "void\nCStream::Add", 1).replace("float x, float y, float far", "const Area &area")
             .replace("pos.x, pos.y, far)", "{ pos.x, pos.y, far })").replace("{ x, y, far }", "area")}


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
        self.assertEqual([], read)  # the body reads all four, so it says which field each of them is

    def test_a_macro_for_the_arguments(self):
        """`#define ARGS a, b` is written out: with it, a right step is read, and one with two values in each other's place is refused"""
        old = "void\nSeek(Path *near, Path *other)\n{\n\tUse(near);\n\tKeep(other);\n}\nvoid\nGo(void)\n{\n#define ARGS gA, \\\n\tgB\n\tSeek(ARGS);\n#undef ARGS\n}\n"
        new = "struct Two {\n\tPath *near;\n\tPath *other;\n};\nvoid\nSeek(const Two &two)\n{\n\tUse(two.near);\n\tKeep(two.other);\n}\nvoid\nGo(void)\n{\n\tSeek({ gA, gB });\n}\n"
        self.assertEqual(([], []), self.go(new, old=old))
        inside = new.replace("\tSeek({ gA, gB });\n", "#define ARGS { gA, \\\n\tgB }, 0\n\tSeek(ARGS);\n#undef ARGS\n")
        self.refused(inside, old=old)  # one argument too many
        self.refused(new.replace("{ gA, gB }", "{ gB, gA }"), old=old)
        kept = new.replace("\tSeek({ gA, gB });\n", "#define ARGS gA, \\\n\tgB\n\tSeek({ ARGS });\n#undef ARGS\n")
        self.assertEqual(([], []), self.go(kept, old=old))
        self.refused(kept.replace("ARGS gA, \\\n\tgB", "ARGS gB, \\\n\tgA"), old=old)
        left = new.replace("\tSeek({ gA, gB });\n", "#define ARGS gA, \\\n\tgB\n\tSeek({ gA, gB });\n#undef ARGS\n")  # used nowhere any more
        self.assertEqual(([], []), self.go(left, old=old))
        for what, was, now in (("other words", "ARGS gA, \\\n\tgB", "ARGS gB, \\\n\tgA"), ("another name", "#define ARGS", "#define LIST"), ("swapped values", "Seek({ gA, gB })", "Seek({ gB, gA })"),
                               ("no #undef any more", "#undef ARGS\n", ""), ("tested by an #ifdef", "\tSeek({", "#ifdef ARGS\n\tgA = 0;\n#endif\n\tSeek({"),
                               ("used in a branch", "\tSeek({", "#ifdef WIDE\n\tKeep(ARGS);\n#endif\n\tSeek({"), ("used in another macro", "\tSeek({", "#define ALL Seek(ARGS)\n\tSeek({"),
                               ("defined twice", "#undef ARGS\n", "#undef ARGS\n#define ARGS gA, gB\n#undef ARGS\n")):
            self.assertIn(was, left)
            if what != "no #undef any more":  # guard.py refuses that one
                self.refused(left.replace(was, now), old=old)
        self.refused(left, old=old.replace("#define ARGS gA, \\\n\tgB\n\tSeek(ARGS);\n#undef ARGS\n", "\tSeek(gA, gB);\n"))  # a macro that wasn't there
        for what, was, now in (("under an #if", "#define ARGS", "#ifdef WIDE\n#define ARGS"), ("with a parameter", "#define ARGS gA", "#define ARGS(x) gA"),
                               ("used behind its #undef", "\tSeek(ARGS);\n#undef ARGS\n", "#undef ARGS\n\tSeek(ARGS);\n"), ("in another macro", "\tSeek(ARGS);", "#define ALL Seek(ARGS)\n\tSeek(ARGS);"),
                               ("ended twice", "#undef ARGS\n", "#undef ARGS\n#undef ARGS\n"), ("no list", "gA, \\\n\tgB\n", "gA; gB\n")):
            self.assertIn(was, old)
            text = old.replace(was, now) + ("#endif\n" if "#ifdef" in now else "")
            self.assertEqual(text, argmap.with_lists(text), what)
        two = old.replace("#undef ARGS\n", "#undef ARGS\n#define ARGS gB, gA\n\tSeek(ARGS);\n#undef ARGS\n")
        self.assertEqual(two, argmap.with_lists(two), "two of one name")
        text = argmap.with_lists(old.replace("Use(near);", 'Use(near, "ARGS"); // ARGS'))
        self.assertIn('"ARGS"); // ARGS', text)
        self.assertEqual((old.count("\n"), 1), (text.count("\n"), text.count("Seek(gA, gB)")))

    def test_a_default_value_that_every_call_wrote(self):
        old = {"src/a.h": "bool Look(int a, bool b, bool c = false);\n", "src/a.cpp": "bool\nLook(int a, bool b, bool c)\n{\n\treturn a && b && c;\n}\nvoid\nGo(void)\n{\n\tLook(1, gA, gB);\n}\n"}
        struct = "struct Two {\n\tbool b;\n\tbool c;\n};\n"
        new = {"src/a.h": struct + "bool Look(int a, const Two &two);\n", "src/a.cpp": "bool\nLook(int a, const Two &two)\n{\n\treturn a && two.b && two.c;\n}\nvoid\nGo(void)\n{\n\tLook(1, { gA, gB });\n}\n"}
        self.assertEqual(([], []), self.go(new, old=old))
        left = dict(old, **{"src/a.cpp": old["src/a.cpp"].replace("gA, gB)", "gA)")})
        for now in ("{ gA, gB }", "{ gA, false }", "{ gA }"):  # a call that left it out stays with a person
            self.refused(dict(new, **{"src/a.cpp": new["src/a.cpp"].replace("{ gA, gB }", now)}), old=left)
        self.refused(new, old=old, others={"src/b.cpp": "void\nElse(void)\n{\n\tLook(1, gA);\n}\n"})
        self.refused(dict(new, **{"src/a.cpp": new["src/a.cpp"].replace("{ gA, gB }", "{ gB, gA }")}), old=old)
        self.refused(dict(new, **{"src/a.h": struct + "bool Look(int a, const Two &two = {});\n"}), old=old)
        first = dict(old, **{"src/a.h": "bool Look(int a = 1, bool b = false, bool c = false);\n"})  # the first one is in no struct
        self.refused(new, old=first)

    def test_a_struct_that_another_function_got(self):
        struct = "struct Two {\n\tPath *near;\n\tPath *other;\n};\n"
        old = struct + "void\nSeek(Path *near, Path *other)\n{\n\tUse(near);\n\tKeep(other);\n}\nstatic void\nEach(const Two &both)\n{\n\tSeek(both.near, both.other);\n}\n"
        new = struct + "void\nSeek(const Two &two)\n{\n\tUse(two.near);\n\tKeep(two.other);\n}\nstatic void\nEach(const Two &both)\n{\n\tSeek(both);\n}\n"
        ask = lambda a, b, safe: argmap.compare({"src/a.cpp": a}, {"src/a.cpp": b}, {}, callorder.effects_of({"src/a.cpp": a}), safe)[0]  # noqa: E731
        yes = lambda name, var: (name, var) == ("Each", "both")  # noqa: E731
        self.assertEqual([], ask(old, new, yes))
        self.assertTrue(ask(old, new, lambda name, var: False))  # somebody may change it on the way
        for what, a, b in (("the other way round", old.replace("both.near, both.other", "both.other, both.near"), new), ("one field twice", old.replace("both.near, both.other", "both.near, both.near"), new),
                           ("another variable", old, new.replace("Seek(both);", "Seek(gBoth);")), ("not const", old.replace("const Two &both", "Two &both"), new.replace("const Two &both", "Two &both")),
                           ("a copy", old.replace("const Two &both", "Two both"), new.replace("const Two &both", "Two both"))):
            self.assertTrue(ask(a, b, yes), what)

    def test_two_of_one_type(self):
        """Each of the three places where two values can change places, by itself, is seen"""
        old = "void\nSeek(Path *near, Path *other)\n{\n\tUse(near);\n\tKeep(other);\n}\nvoid\nGo(void)\n{\n\tSeek(gA, gB);\n}\n"
        new = "struct Two {\n\tPath *near;\n\tPath *other;\n};\nvoid\nSeek(const Two &two)\n{\n\tUse(two.near);\n\tKeep(two.other);\n}\nvoid\nGo(void)\n{\n\tSeek({ gA, gB });\n}\n"
        self.assertEqual(([], []), self.go(new, old=old))
        for a, b in (("{ gA, gB }", "{ gB, gA }"), ("\tPath *near;\n\tPath *other;\n", "\tPath *other;\n\tPath *near;\n"), ("Use(two.near);\n\tKeep(two.other)", "Use(two.other);\n\tKeep(two.near)"), ("{ gA, gB }", "{ gA, gA }")):
            self.refused(new.replace(a, b), old=old)
        bad, read = self.go(new.replace("\tKeep(two.other);\n", ""), old=old.replace("\tKeep(other);\n", ""))  # only its name says which field it is
        self.assertEqual(([], ["Seek: near, other are all Path *, are they in their places at every call?"]), (bad, read))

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

    def test_replayed_lines_ask_here_too(self):
        """2026-12-27: five steps whose lines runs execute stayed "not proven", because logic.py doesn't follow a struct."""
        import logic
        from unittest import mock
        swapped = NEW.replace("{ 1.0f, 2.0f, m_w, m_h }", "{ 2.0f, 1.0f, m_w, m_h }")
        for new, fine in ((NEW, True), (swapped, False), (NEW.replace("Vertex(box.x, box.y, a)", "Vertex(box.y, box.x, a)"), False),
                          (OLD.replace("Vertex(x, y, a)", "Vertex(y, x, a)"), False)):
            with mock.patch.object(logic, "check", lambda *a: ["Quad: other arguments"]), mock.patch.object(argmap, "check", lambda *a, new=new: self.go(new)):
                self.assertEqual([] if fine else ["Quad: other arguments"], replayed.other_logic(["src/a.cpp"], "HEAD", None))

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

    def test_the_include_that_a_caller_needs(self):
        """replayed.py takes it for no change of the file, where compare() does."""
        place = "#pragma once\n\nstruct CPlace\n{\n\tfloat x, y;\n\tuint8 a;\n};\n".replace("#pragma once\n\n", "#ifndef P\n#define P\n\n") + "#endif\n"
        old = '#include "common.h"\n#include "a.h"\n\nvoid\nF(void)\n{\n\tCLine::Draw(g_x, g_y, 1);\n}\n'
        new = old.replace('"a.h"\n', '"a.h"\n#include "place.h"\n').replace("g_x, g_y, 1", "{ g_x, g_y, 1 }")
        head = "class CLine\n{\n\tstatic void Draw(float x, float y, uint8 a);\n};\n"
        step = {"src/a.h": (head, "struct CPlace;\n\n" + head.replace("float x, float y, uint8 a", "const CPlace &place")), "src/b.cpp": (old, new)}

        def left(text=new, header=place, step=step, f="src/b.cpp"):
            out = argmap.without_struct_include(f, old, text, step, lambda: {"src/place.h": header, "src/other.h": "struct COther\n{\n\tint a;\n};\n"})
            return bool(replayed.outside(old, out)) or bool(replayed.directives(out) - replayed.directives(old))
        self.assertTrue(replayed.outside(old, new))
        self.assertFalse(left())
        for more in (dict(header=place.replace("#define P\n", "#define P\n#define g_x g_y\n")), dict(header=place.replace("#define P\n", '#define P\n#include "b.h"\n')), dict(header=place.replace("CPlace", "CPlaces")),
                     dict(step={"src/b.cpp": (old, new)}), dict(step={**step, "src/a.h": (head, head)}), dict(step={**step, "src/a.h": (step["src/a.h"][1],) * 2}), dict(text=new.replace("place.h", "other.h")),
                     dict(text=new.replace('"a.h"\n#include "place.h"', '"place.h"\n#include "a.h"').replace('"common.h"\n#include "place.h"\n#include "a.h"', '"common.h"\n#include "place.h"\n#include "a.h"')),
                     dict(text=new.replace('#include "place.h"', '#ifdef PS2\n#include "place.h"\n#endif')), dict(text=new.replace('#include "place.h"', '#include "place.h"\n#define g_x 2')),
                     dict(text=new.replace('#include "place.h"', '#include "place.h"\nstatic int32 x = F();'))):
            self.assertTrue(left(**more), more)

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
        self.assertEqual([], read)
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

    def test_a_declaration_without_names(self):
        old = dict(MEMBER_OLD, **{"src/a.h": MEMBER_OLD["src/a.h"].replace("float x, float y, uint8 a, uint8 b", "float, float, uint8, uint8")})
        new = dict(MEMBER_NEW, **{"src/a.h": MEMBER_NEW["src/a.h"].replace("&pos, uint8 a, uint8 b", "&, uint8, uint8")})
        for o, n in ((old, new), (old, MEMBER_NEW), (MEMBER_OLD, new)):
            self.assertEqual([], self.go(n, o)[0])
        for was, now in (("&, uint8, uint8", "&, uint8, float"), ("&, uint8, uint8", "&, uint8"), ("&, uint8, uint8", "&, uint8 b, uint8 a")):
            self.refused(dict(new, **{"src/a.h": new["src/a.h"].replace(was, now)}), old=old)
        self.refused(dict(new, **{"src/b.cpp": new["src/b.cpp"].replace("g_x, g_y", "g_y, g_x")}), old=old)
        self.refused(MEMBER_NEW, "another place", old=dict(old, **{"src/a.h": MEMBER_OLD["src/a.h"].replace("float x, float y", "float y, float x")}))
        # one type under two names, in the header and in the definition
        ints = lambda t, f: t.replace("uint8 a, uint8 b", "int32 a, uint8 b" if f == "src/a.h" else "int a, uint8 b")  # noqa: E731
        old, new = [{f: ints(t, f) for f, t in x.items()} for x in (MEMBER_OLD, MEMBER_NEW)]
        self.assertEqual([], self.go(new, old)[0])
        self.refused(dict(new, **{"src/a.h": new["src/a.h"].replace("int32 a", "uint32 a")}), old=old)

    def test_a_default_value(self):
        head = lambda t: {**t, "src/a.h": t["src/a.h"].replace("uint8 b)", "uint8 b = 3)")}  # noqa: E731
        old, new = head(MEMBER_OLD), head(MEMBER_NEW)
        old["src/b.cpp"] += "\nvoid\nG(void)\n{\n\tCLine::Draw(g_z, g_w, 7);\n}\n"
        new["src/b.cpp"] += "\nvoid\nG(void)\n{\n\tCLine::Draw(CVector2D(g_z, g_w), 7);\n}\n"
        self.assertEqual([], self.go(new, old)[0])
        for f, was, now in (("src/a.h", "b = 3", "b = 4"), ("src/a.h", "b = 3", "b"), ("src/a.h", "a, uint8 b = 3", "a = 3, uint8 b = 3"), ("src/a.h", "&pos, uint8 a, uint8 b = 3", "&pos = CVector2D(0, 0), uint8 a = 1, uint8 b = 3"),
                            ("src/b.cpp", "g_w), 7", "g_w), 7, 3"), ("src/b.cpp", "g_y), 1, 2", "g_y), 1"), ("src/b.cpp", "g_w), 7", "g_w)"), ("src/b.cpp", "g_z, g_w", "g_w, g_z")):
            self.assertIn(was, new[f])
            self.refused({**new, f: new[f].replace(was, now)}, old=old)
        # a call with fewer arguments that the step left behind
        self.refused(new, "still calls", old=old, others={"src/c.cpp": "void\nH(void)\n{\n\tCLine::Draw(1, 2, 3);\n}\n"})
        # the one with the default value changed places with its neighbour, everywhere
        turned = {f: t.replace("uint8 a, uint8 b", "uint8 b, uint8 a") for f, t in new.items()}
        self.refused(turned, old=old)
        # it went into the struct
        old = {"src/a.h": "class CLine\n{\n\tstatic void Draw(uint8 a, float x, float y = 1.0f);\n};\n", "src/a.cpp": "void\nCLine::Draw(uint8 a, float x, float y)\n{\n\tGo(x, y, a);\n}\n"}
        new = {"src/a.h": old["src/a.h"].replace("float x, float y = 1.0f", "const CVector2D &p = CVector2D(1.0f, 1.0f)"), "src/a.cpp": old["src/a.cpp"].replace("float x, float y", "const CVector2D &p").replace("x, y", "p.x, p.y")}
        self.refused(new, "default value", old=old)

    def test_a_cast_in_the_braces(self):
        """Braces do not make a float of an int by themselves, as the call did"""
        for was, now in (("m_w", "(float)m_w"), ("m_n + 1", "(float)(m_n + 1)"), ("-m_n", "(float)-m_n"), ("Wide(this)", "(float)Wide(this)"), ("ped->a[2].n", "(float)ped->a[2].n"),
                         ("(float)m_n", "m_n"), ("(float)m_n", "(float)m_n"), ("(m_n + 1)", "(float)(m_n + 1)"), ("CDraw::ms_n", "(float)CDraw::ms_n")):
            old, new = OLD.replace("2.0f, m_w,", "2.0f, %s," % was), NEW.replace("2.0f, m_w,", "2.0f, %s," % now)
            self.assertEqual([], self.go(new, old=old)[0], now)
        for was, now in (("m_n", "(int)m_n"), ("m_n", "(uint8)m_n"), ("m_n", "(double)m_n"), ("m_n", "(float)m_k"), ("m_n", "(float)-m_n"), ("m_n + 1", "(float)m_n + 1"), ("m_n + 1", "1 + (float)m_n"),
                         ("m_n / 2", "(float)m_n / 2"), ("(float)m_n / 2", "(float)(m_n / 2)"), ("m_n * m_k", "(float)m_n * m_k"), ("(int)m_f", "(float)m_f"), ("m_f", "(float)(int)m_f"), ("m_n", "(float)(m_n, m_k)"),
                         ("m_n", "(float*)m_n"), ("m_n", "(CFoo)m_n"), ("m_n ? 1 : 2", "(float)m_n ? 1 : 2"), ("(m_n)[0]", "(float)(m_n)[1]"), ("m_n", "(float)m_n++"), ("m_n", "(const float)m_n")):
            old, new = OLD.replace("2.0f, m_w,", "2.0f, %s," % was), NEW.replace("2.0f, m_w,", "2.0f, %s," % now)
            self.assertNotEqual(OLD, old)
            self.assertNotEqual(NEW, new)
            self.refused(new, old=old)
        # two that changed places, with their casts
        self.refused(NEW.replace("m_w, m_h }", "(float)m_h, (float)m_w }"))
        # only in the braces: beside them the call turns the number into the other type as before
        self.refused(NEW.replace("}, 255, true", "}, (uint8)255, true"))
        self.refused(NEW, old=OLD.replace("m_h, 255, true", "m_h, (uint8)255, true"))
        # and nowhere else
        self.refused(NEW.replace("Mark(box.w)", "Mark((float)box.w)"))
        self.refused(NEW.replace("Vertex(box.x, box.y, a)", "Vertex((float)box.x, box.y, a)"))
        # the type of the field is still the one of the parameter
        self.refused(NEW.replace("float x, y, w, h;", "float x, y;\n\tint w;\n\tfloat h;").replace("2.0f, m_w,", "2.0f, (int)m_w,"))
        # a class, a pointer or an enum is no plain number
        for kind in ("CVector", "float *", "eKind"):
            old, new = [x.replace("float w", kind + " w") for x in (OLD, NEW)]
            new = new.replace("float x, y, w, h;", "float x, y;\n\t%s w;\n\tfloat h;" % kind)
            self.assertEqual([], self.go(new, old=old)[0], kind)
            self.refused(new.replace("2.0f, m_w,", "2.0f, (%s)m_w," % kind), old=old)

    def test_another_class_with_a_function_of_that_name(self):
        place = "struct CPlace\n{\n\tfloat x, y;\n\tuint8 a, b;\n};\n"
        others = {"src/man.h": place + "class CMan\n{\npublic:\n\tvoid Draw(int n, const CPlace &p);\n};\nextern CMan Man;\n", "src/man.cpp": "CMan Man;\n\nvoid\nCMan::Draw(int n, const CPlace &p)\n{\n\tGo(p.x);\n}\n"}
        old = {**MEMBER_OLD, "src/a.cpp": MEMBER_OLD["src/a.cpp"].replace("Go(x, y, a, b);", "Man.Draw(1, { x, y, a, b });")}
        new = {f: t.replace("float x, float y, uint8 a, uint8 b", "const CPlace &p").replace("{ x, y, a, b }", "{ p.x, p.y, p.a, p.b }").replace("g_x, g_y, 1, 2", "{ g_x, g_y, 1, 2 }") for f, t in old.items()}
        whole = {**new, "src/a.cpp": new["src/a.cpp"].replace("{ p.x, p.y, p.a, p.b }", "p")}
        self.assertIn("Man.Draw(1, p)", whole["src/a.cpp"])
        for n in new, whole:
            self.assertEqual([], self.go(n, old, others)[0])
            self.refused({**n, "src/b.cpp": n["src/b.cpp"].replace("g_x, g_y", "g_y, g_x")}, old=old, others=others)
            self.refused({**n, "src/a.cpp": n["src/a.cpp"].replace("Draw(1,", "Draw(2,")}, old=old, others=others)
        self.refused({**new, "src/a.cpp": new["src/a.cpp"].replace("p.x, p.y", "p.y, p.x")}, old=old, others=others)
        # the fields have other names than the parameters: the call says which is which
        named = {**others, "src/man.h": others["src/man.h"].replace("float x, y;", "float left, top;"), "src/man.cpp": others["src/man.cpp"].replace("p.x", "p.left")}
        self.assertEqual([], self.go(whole, old, named)[0])
        self.refused({**whole, "src/b.cpp": whole["src/b.cpp"].replace("g_x, g_y", "g_y, g_x")}, old=old, others=named)
        self.refused(whole, old=old, others={**named, "src/man.h": named["src/man.h"].replace("left, top", "top, left").replace("uint8 a, b", "uint8 b; float a")})
        # the object is of the same class, of an unknown one, of two, or a local variable
        for f, was, now in (("src/man.h", "extern CMan", "extern CLine"), ("src/man.h", "extern CMan Man;", ""), ("src/man.h", "extern CMan Man;", "extern CMan Man;\nextern CLine Man;"), ("src/man.cpp", "CMan::Draw", "CMan::Drew")):
            self.assertIn(was, others[f])
            self.refused(whole, old=old, others={**others, f: others[f].replace(was, now)})
        local = lambda t: {**t, "src/a.cpp": t["src/a.cpp"].replace("{\n\tMan", "{\n\tCLine Man;\n\tMan")}  # noqa: E731
        self.refused(local(whole), old=local(old), others=others)

    def test_an_element_of_an_array_of_another_class(self):
        man = "class CMan\n{\npublic:\n\tvoid Draw(int n, float x);\n};\n"
        others = {"src/man.h": man, "src/man.cpp": "void\nCMan::Draw(int n, float x)\n{\n\tGo(x);\n}\n"}
        has, calls = "CMan aMen[2];\n\n", "Go(x, y, a, b);"

        def step(call="aMen[0].Draw(1, x);", before=has, inside=""):
            old = {**MEMBER_OLD, "src/a.cpp": before + MEMBER_OLD["src/a.cpp"].replace(calls, inside + calls + "\n\t" + call)}
            new = {f: t.replace("float x, float y, uint8 a, uint8 b", "const CPlace &p").replace(calls, "Go(p.x, p.y, p.a, p.b);").replace("(1, x)", "(1, p.x)").replace("g_x, g_y, 1, 2", "{ g_x, g_y, 1, 2 }")
                   for f, t in old.items()}
            for f in new:
                if f.endswith(".h"):
                    new[f] = "struct CPlace\n{\n\tfloat x, y;\n\tuint8 a, b;\n};\n" + new[f]
            return new, old
        for call in "aMen[0].Draw(1, x);", "aMen[i].Draw(1, x);":
            new, old = step(call)
            self.assertEqual([], self.go(new, old, others)[0], call)
            self.refused({**new, "src/a.cpp": new["src/a.cpp"].replace("(1, p.x)", "(1, p.y)")}, old=old, others=others)
            self.refused({**new, "src/a.cpp": new["src/a.cpp"].replace("(1, p.x)", "(2, p.x)")}, old=old, others=others)
            self.refused({**new, "src/b.cpp": new["src/b.cpp"].replace("g_x, g_y", "g_y, g_x")}, old=old, others=others)
        new, old = step(before="")  # a header has it
        self.assertEqual([], self.go(new, old, {**others, "src/man.h": man + "extern CMan aMen[2];\n"})[0])
        same_class = "CLine"
        for (new, old), there in ((step(before=""), others),  # declared nowhere
                                  (step(before="%s aMen[2];\n\n" % same_class), others),  # an array of the class itself
                                  (step(before="CLine aMen[2];\n\n"), others),  # a class without this function
                                  (step(before="CMan *aMen;\n\n"), others),
                                  (step(inside="CMan *aMen = m_men;\n\t"), others),  # another one in the function
                                  (step(), {**others, "src/c.h": "extern CLine aMen[2];\n"}),
                                  (step("aMen[Next()].Draw(1, x);"), others), (step("m_p->aMen[0].Draw(1, x);"), others)):
            self.refused(new, old=old, others=there)

    def test_a_declaration_in_another_class(self):
        # the same name and the same types: it is no declaration of the changed function
        twin = "class CTwin\n{\npublic:\n\tvoid Draw(float, float, uint8, uint8);\n};\n"
        place = "struct CPlace\n{\n\tfloat x, y;\n\tuint8 a, b;\n};\n"
        for before, after in (("", twin), (twin, "")):
            old = {**MEMBER_OLD, "src/a.h": before + MEMBER_OLD["src/a.h"] + after}
            new = {f: t.replace("float x, float y, uint8 a, uint8 b", "const CPlace &p").replace("Go(x, y, a, b)", "Go(p.x, p.y, p.a, p.b)").replace("g_x, g_y, 1, 2", "{ g_x, g_y, 1, 2 }") for f, t in old.items()}
            new["src/a.h"] = place + new["src/a.h"]
            self.assertEqual([], self.go(new, old)[0])
            self.refused({**new, "src/b.cpp": new["src/b.cpp"].replace("g_x, g_y", "g_y, g_x")}, old=old)
            for was, now in (("Draw(float, float, uint8, uint8)", "Draw(const CPlace &p)"), ("Draw(float, float, uint8, uint8)", "Draw(float, uint8, float, uint8)"), ("Draw(float, float,", "Draw(float, float = 1.0f,")):
                self.assertIn(was, new["src/a.h"])
                self.refused({**new, "src/a.h": new["src/a.h"].replace(was, now)}, old=old)
            # the one of the class itself stays the old one
            self.refused({**new, "src/a.h": new["src/a.h"].replace("static void Draw(const CPlace &p)", "static void Draw(float x, float y, uint8 a, uint8 b)")}, old=old)

    def test_a_variable_that_may_be_unset(self):
        old = "static void\nQuad(float x, float y, int n)\n{\n\tGo(x, y, n);\n}\n\nvoid\nF(void)\n{\n\tint mi, k;\n\tif(m_a)\n\t\tmi = 1;\n\tQuad(g_x, g_y, k);\n\tGo(mi);\n}\n"
        new = old.replace("float x, float y", "const CVector2D &p").replace("Go(x, y", "Go(p.x, p.y").replace("g_x, g_y", "CVector2D(g_x, g_y)")
        self.assertEqual([], self.go(new, old)[0])
        said = lambda names, f="F": "src/a.cpp %s: %s may be read before it is set, so it needs identical code" % (f, names)  # noqa: E731

        def stays(problem, n=new, o=old):
            stay, read = argmap.without_unset([problem, "another"], {"src/a.cpp": o}, {"src/a.cpp": n})
            self.assertEqual(problem != stay[0], bool(read))
            self.assertEqual("another", stay[-1])
            return problem == stay[0]
        self.assertFalse(stays(said("`mi`")))
        for problem in (said("`k`"), said("`mi`, `k`"), said("`mi`", "Quad"), "src/a.cpp F: it is known to read a variable that is not always set, so it needs identical code", "src/a.cpp F hands `mi` over"):
            self.assertTrue(stays(problem), problem)
        self.assertTrue(stays(said("`mi`"), new.replace("mi = 1", "mi = 2")))
        self.assertTrue(stays(said("`mi`"), new.replace("Go(mi)", "Go(mi, 0)")))
        self.assertTrue(stays(said("`mi`"), new.replace("g_y), k", "g_y), mi"), old.replace("g_y, k", "g_y, mi")))

    def test_a_checked_variable_of_the_function_that_gets_the_struct(self):
        old = "static void\nQuad(float x, float y)\n{\n\tint mi;\n\tif(m_a)\n\t\tmi = 1;\n\tGo(x, y, mi);\n}\n\nvoid\nF(void)\n{\n\tQuad(g_x, g_y);\n}\n"
        new = old.replace("float x, float y", "const CVector2D &p").replace("Go(x, y", "Go(p.x, p.y").replace("g_x, g_y", "CVector2D(g_x, g_y)")
        said = "src/a.cpp Quad: `mi` may be read before it is set, so it needs identical code"
        stays = lambda o: argmap.without_unset([said], {"src/a.cpp": o}, {"src/a.cpp": new})[0]  # noqa: E731
        self.assertEqual([said], stays(old))
        row = dict(file="src/a.cpp", function="Quad", variable="mi", commit="0" * 40, reason="read", scope="")
        with mock.patch.object(unset, "list_of_checked", lambda: [row]), mock.patch.object(guard, "git", lambda *a: old):
            self.assertEqual([], stays(old))
            self.assertEqual([said], stays(old.replace("if(m_a)", "if(m_b)")))  # no longer what was read
            row["variable"] = "k"
            self.assertEqual([said], stays(old))

    def test_the_address_of_a_variable_that_may_be_unset(self):
        old = "static bool\nPick(float x, float y, int *n)\n{\n\treturn Go(x, y, n);\n}\n\nvoid\nF(void)\n{\n\tint mi;\n\tif(Pick(g_x, g_y, &mi))\n\t\tGo(mi);\n}\n"
        new = old.replace("float x, float y", "const CVector2D &p").replace("Go(x, y", "Go(p.x, p.y").replace("g_x, g_y", "CVector2D(g_x, g_y)")
        self.assertEqual([], self.go(new, old)[0])
        said = "src/a.cpp F: `mi` may be read before it is set, so it needs identical code"
        stays = lambda n, o: argmap.without_unset([said], {"src/a.cpp": o}, {"src/a.cpp": n})[0]  # noqa: E731
        self.assertEqual([], stays(new, old))
        self.assertEqual(1, len(argmap.without_unset([said], {"src/a.cpp": old}, {"src/a.cpp": new})[1]))
        for arg in ("mi", "*&mi", "&mi + 1", "g_a & mi", "Get(mi)", "&g_a[mi]"):
            self.assertEqual([said], stays(new.replace("&mi", arg), old.replace("&mi", arg)), arg)
        self.assertEqual([said], stays(new.replace("Go(mi)", "Go(mi + 1)"), old))

    SEEK = "inline void\nSeek(CPed *ped, CNode *node, float near, float far, CNode *one, int runs = 3)\n{\n\tif(--runs > 0)\n\t\tSeek(ped, node->next, near, far, one, runs);\n\tUse(ped, near, far, one);\n}\n\n" \
           "void\nCPed::Find(void)\n{\n\tSeek(this, m_a, 1.0f, 2.0f, m_b);\n\tSeek(this, m_a, 1.0f, 2.0f, m_b, 5);\n}\n"
    SOUGHT = "struct Range\n{\n\tfloat near;\n\tfloat far;\n};\n\n" + SEEK.replace("float near, float far", "const Range &range").replace("near, far, one, runs", "{ range.near, range.far }, one, runs") \
        .replace("Use(ped, near, far", "Use(ped, range.near, range.far").replace("1.0f, 2.0f", "{ 1.0f, 2.0f }")

    def test_a_default_value_in_the_head_of_a_function(self):
        """`int runs = 3` of a function that only its file knows, as in PedAI.cpp"""
        self.assertEqual([], self.go(self.SOUGHT, self.SEEK)[0])
        for v in ("-1", "0x10", "nil", "true"):
            self.assertEqual([], self.go(self.SOUGHT.replace("runs = 3", "runs = " + v), self.SEEK.replace("runs = 3", "runs = " + v))[0], v)
        full = self.SOUGHT.replace("2.0f }, m_b);", "2.0f }, m_b, 3);")  # says what the old call left out: the same values, so that is no fault
        self.assertEqual([], self.go(full, self.SEEK)[0])

    def test_faults_with_a_default_value_in_the_head(self):
        for a, b in (("runs = 3", "runs = 4"), ("runs = 3", "runs"), ("runs = 3", "runs = Count()"), ("m_b, 5)", "m_b)"), ("m_b, 5)", "m_b, 3)"), ("2.0f }, m_b);", "2.0f }, m_b, 4);"), ("}, one, runs)", "}, one)"),
                     ("{ 1.0f, 2.0f }, m_b);", "{ 2.0f, 1.0f }, m_b);"), ("{ range.near, range.far }", "{ range.far, range.near }"), ("const Range &range, CNode *one", "const Range &range, CNode *one = nil"),
                     ("CNode *one, int runs = 3", "int runs, CNode *one = nil"), ("2.0f }, m_b);", "2.0f });"), ("m_b, 5);", "m_b, 5, 6);"), ("int runs = 3", "bool runs = 3"), ("int runs = 3", "int turns = 3"),
                     ("void\nCPed::Find(void)\n{\n", "void\nCPed::Find(void)\n{\n\tm_f = Seek;\n"), ("void\nCPed::Find(void)", "#define GO Seek(1)\nvoid\nCPed::Find(void)")):
            self.assertIn(a, self.SOUGHT)
            self.refused(self.SOUGHT.replace(a, b, 1), old=self.SEEK)
        self.refused(self.SOUGHT, old=self.SEEK, others={"src/c.cpp": "void\nF(void)\n{\n\tSeek(a, b, 1, 2, c);\n}\n"})  # another file knows it
        twice = "void Seek(CPed *ped);\n"
        self.refused(twice + self.SOUGHT, old=twice + self.SEEK)

    def test_a_default_value_in_a_header(self):
        head = lambda t: {**t, "src/a.h": t["src/a.h"].replace("uint8 b)", "uint8 b = 3)")}  # noqa: E731
        old, new = head(MEMBER_OLD), head(MEMBER_NEW)
        line = "src/a.h:4 is outside functions and no plain declaration: static void Draw(const CVector2D &pos, uint8 a, uint8 b = 3);"
        self.assertEqual(([], []), argmap.without_unset([line], old, new))
        for other in (line.replace("Draw", "Other"), line.replace("a.h", "b.h"), line.replace("a.h", "a.cpp")):
            self.assertEqual([other], argmap.without_unset([other], old, new)[0])

    def test_two_functions_of_one_name(self):
        """CStreaming::ProcessEntitiesInSectorList: the struct moves up, and is handed on as a whole"""
        self.assertIn("Ask(list.first, area)", TWICE_NEW["src/s.cpp"])
        bad, read = self.go(TWICE_NEW, TWICE_OLD)
        self.assertEqual([], bad)
        self.assertEqual([], read)
        fields = {**TWICE_NEW, "src/s.cpp": TWICE_NEW["src/s.cpp"].replace("Ask(list.first, area)", "Ask(list.first, { area.x, area.y, area.far })")}
        self.assertEqual([], self.go(fields, TWICE_OLD)[0])

    def test_faults_with_two_functions_of_one_name(self):
        s = "src/s.cpp"
        for was, now in (("Do(s->a, { pos.x, pos.y, far })", "Do(s->a, { pos.y, pos.x, far })"), ("Do(s->a, { pos.x, pos.y, far })", "Do(s->a)"), ("Do(s->a);", "Do(s->b);"),
                         ("Do(s->a);", "Do(s->a, { pos.x, pos.y, far });"), ("Do(s->b, {", "Do(s->a, {"), ("Ask(list.first, area)", "Ask(list.first, { area.y, area.x, area.far })"),
                         ("float x;\n\tfloat y;", "float y;\n\tfloat x;"), ("area.x, area.y, area.far", "area.y, area.x, area.far"), ("Go(list.first, 0, 0, 0)", "Go(list.first, 0, 0, 1)"),
                         ("\tif(list.first)\n", ""), ("far = pos.x", "far = pos.y"), (AREA, "#ifdef OTHER\n" + AREA + "#endif\n"), (AREA, "#define float int\n" + AREA)):
            self.assertIn(was, TWICE_NEW[s])
            self.assertTrue(self.go({**TWICE_NEW, s: TWICE_NEW[s].replace(was, now, 1)}, TWICE_OLD)[0], (was, now))

    def test_where_the_number_of_arguments_does_not_tell(self):
        two = "Do(CPtrList &list)", "Do(CPtrList &list, int n)"
        for t in TWICE_OLD, TWICE_NEW:
            self.assertIn(two[0], t["src/s.cpp"])
        old, new = [{f: x.replace(*two).replace("Do(s->a);", "Do(s->a, 1);") for f, x in t.items()} for t in (TWICE_OLD, TWICE_NEW)]
        self.assertIn("same number", self.go(new, old)[0][0])
        more = "\nvoid\nCStream::Say(int a)\n{\n}\n\nvoid\nCStream::Say(float a)\n{\n}\n"  # they don't change: no reason to refuse
        self.assertEqual([], self.go(*[{**t, "src/s.cpp": t["src/s.cpp"] + more} for t in (TWICE_NEW, TWICE_OLD)])[0])
        for more in ("void\nF(void)\n{\n\tg = &CStream::Do;\n}\n", "#define DO(x) CStream::Do(x)\n"):
            self.assertIn("without a call", self.go(TWICE_NEW, TWICE_OLD, others={"src/m.cpp": more})[0][0])
        still = "void\nF(void)\n{\n\tCStream::Do(l, 1, 2, 3);\n}\n"
        self.assertIn("the old way", self.go(TWICE_NEW, TWICE_OLD, others={"src/m.cpp": still})[0][0])
        self.assertEqual([], self.go(TWICE_NEW, TWICE_OLD, others={"src/m.cpp": still.replace("(l, 1, 2, 3)", "(l)")})[0])
        inside = [{**t, "src/s.cpp": t["src/s.cpp"].replace("pos.x, pos.y, far", "Do(s->a), pos.y, far", 1)} for t in (TWICE_OLD, TWICE_NEW)]
        self.assertTrue(self.go(inside[1], inside[0])[0])

    def test_what_it_cannot_follow(self):
        self.refused(OLD, "no function")
        self.refused(NEW + "void (*p)(void) = Quad;\n", "without a call", old=OLD + "void (*p)(void) = Quad;\n")
        self.refused(NEW + "#define Q Quad(1)\n", "macro", old=OLD + "#define Q Quad(1)\n")
        self.refused(NEW.replace("bool on)", "bool on = Is())"), "", old=OLD.replace("bool on)", "bool on = Is())"))  # with a plain value it can: the next tests


class NoName(unittest.TestCase):
    """A parameter without a name in the definition, and another class whose own function has the same last name"""
    H = "struct Tri\n{\n\tuint16 a, b, c;\n\tvoid Set(const Vec *v, int a, int b, int c, uint8 surf);\n};\n\nstruct Plane\n{\n\tvoid Set(const Pos &p, const Pos &q);\n" \
        "\tvoid Set(const Vec *v, Tri &tri) { Set(v[tri.a].Get(), v[tri.b].Get()); }\n};\n"
    C = "void\nTri::Set(const Vec *, int a, int b, int c, uint8 surf)\n{\n\tthis->a = a;\n\tthis->b = b;\n\tthis->c = c;\n\tKeep(surf);\n}\n"
    U = "void\nLoad(Tri *tris, int *from, int *more)\n{\n\ttris[0].Set(gVecs, from[0], from[1], from[2], 7);\n}\n"
    S = "struct Corners\n{\n\tint a;\n\tint b;\n\tint c;\n};\n\n"

    def go(self, *swaps, old=()):
        was = {"src/t.h": self.H, "src/t.cpp": self.C, "src/u.cpp": self.U}
        now = {"src/t.h": self.S + self.H.replace("int a, int b, int c", "const Corners &corners"),
               "src/t.cpp": self.C.replace("int a, int b, int c", "const Corners &corners").replace("= a;", "= corners.a;").replace("= b;", "= corners.b;").replace("= c;", "= corners.c;"),
               "src/u.cpp": self.U.replace("from[0], from[1], from[2]", "{ from[0], from[1], from[2] }")}
        for side, changes in ((was, old), (now, swaps)):
            for a, b in changes:
                self.assertTrue(any(a in t for t in side.values()), a)
                for f in side:
                    side[f] = side[f].replace(a, b)
        return argmap.compare(was, now, {}, callorder.effects_of(was))[0]

    def test_a_right_step(self):
        self.assertEqual([], self.go())

    def test_two_without_a_name(self):
        both = (("Vec *, ", "Vec *, const Vec *, "), ("Vec *v, int", "Vec *v, const Vec *w, int"), ("Vec *v, const Corners", "Vec *v, const Vec *w, const Corners"), ("Set(gVecs,", "Set(gVecs, gOther,"))
        old, new = [x for x in both if "Corners" not in x[0]], [x for x in both if "int" not in x[0]]
        self.assertEqual([], self.go(*new, old=old))
        self.assertTrue(self.go(*new, ("gVecs, gOther", "gOther, gVecs"), old=old))

    def test_planted(self):
        for a, b in (("{ from[0], from[1]", "{ from[1], from[0]"), ("= corners.a;", "= corners.b;"), ("Set(gVecs,", "Set(gOther,"), ("Set(gVecs,", "Set(nil,"), ("}, 7)", "}, 8)"),
                     ("Set(gVecs, { from[0], from[1], from[2] }", "Set({ from[0], from[1], from[2] }, gVecs"), ("(const Vec *, const Corners &corners", "(const Corners &corners, const Vec *"),
                     ("(const Vec *, ", "(const Pos *, "), ("(const Vec *, ", "("), ("Set(const Vec *, ", "Set(const Vec *v, "),
                     ("Set(v[tri.a].Get(), v[tri.b].Get())", "Set(v[tri.b].Get(), v[tri.a].Get())"), ("const Pos &p, const Pos &q", "const Pos &q, const Pos &p")):
            with self.subTest(a + " -> " + b):
                self.assertTrue(self.go((a, b)))

    def test_the_bare_call_is_the_changed_function(self):
        """In a body of the class itself, or of one that declares no such function, two swapped values are still refused"""
        for h in ("struct Tri\n{\n", "struct Other\n{\n"):
            call = h + "\tvoid Again(int *n) { Set(gVecs, n[0], n[1], n[2], 7); }\n"
            old = [("struct Tri\n{\n", call if "Tri" in h else call + "};\nstruct Tri\n{\n")]
            new = [(x, y.replace("n[0], n[1], n[2]", "{ n[0], n[1], n[2] }")) for x, y in old]
            self.assertTrue(self.go(*[(x, y.replace("n[0], n[1]", "n[1], n[0]")) for x, y in new], old=old))

    def test_a_member_that_only_uses_the_name(self):
        """`int n = Set(...)` in a class declares no function Set there"""
        classes = argmap.classes_around([w for w, _ in argmap.words("struct A { int n = Set(1); void F() { Set(2); } }; struct B { void Set(int); void F() { Set(3); A::Set(4); b.Set(5); } };")], ("Set",))
        t = [w for w, _ in argmap.words("struct A { int n = Set(1); void F() { Set(2); } }; struct B { void Set(int); void F() { Set(3); A::Set(4); b.Set(5); } };")]
        self.assertEqual(["A", "", "B", "B", "", ""], [classes[i] for i, x in enumerate(t) if x == "Set"])


class OtherNumber(unittest.TestCase):
    """`car->Hurt(1, 2)` next to a changed CPed::Hurt that takes four arguments: another class has a Hurt, too"""
    H = "class CPed\n{\npublic:\n\tvoid Hurt(int by, float much, int part, int side);\n};\nclass CCar\n{\npublic:\n\tvoid Hurt(int by, float much);\n};\n"
    C = ('#include "Ped.h"\n\nvoid\nCPed::Hurt(int by, float much, int part, int side)\n{\n\tgBy = by;\n\tgMuch = much;\n\tgPart = part;\n\tgSide = side;\n}\n\n'
         "static void\nHurtBoth(CPed *ped, CCar *car, int n)\n{\n\tped->Hurt(1, 2.0f, 3, n);\n\tcar->Hurt(4, 5.0f);\n}\n")
    STEP = (("class CPed\n", "struct Place\n{\n\tint part;\n\tint side;\n};\n\nclass CPed\n"), ("float much, int part, int side", "float much, const Place &place"),
            ("gPart = part", "gPart = place.part"), ("gSide = side", "gSide = place.side"), ("3, n)", "{ 3, n })"))

    def go(self, *faults):
        old = {"src/peds/Ped.h": self.H, "src/peds/Ped.cpp": self.C}
        new = dict(old)
        for a, b in self.STEP + faults:
            self.assertTrue(any(a in t for t in new.values()), a)
            new = {f: t.replace(a, b) for f, t in new.items()}
        return argmap.compare(old, new, {}, callorder.effects_of(old))[0]

    def test_a_right_step(self):
        self.assertEqual([], self.go())

    def test_planted(self):
        for a, b in (("car->Hurt(4, 5.0f)", "car->Hurt(5, 5.0f)"), ("car->Hurt(4, 5.0f)", "car->Hurt(4, 5.0f, 6)"), ("car->Hurt(4, 5.0f)", "car->Hurt(4, { 5.0f })"), ("\tcar->Hurt(4, 5.0f);\n", ""),
                     ("{ 3, n }", "{ n, 3 }"), ("ped->Hurt(1, 2.0f, { 3, n })", "ped->Hurt(1, 2.0f)"), ("ped->Hurt(1, 2.0f, { 3, n })", "ped->Hurt(1, 2.0f, 3, n)"),
                     ("place.part;", "place.side;"), ("ped->Hurt(1, 2.0f", "car->Hurt(1, 2.0f")):
            with self.subTest(a + " -> " + b):
                self.assertTrue(self.go((a, b)))


class Addresses(unittest.TestCase):
    """early.py: what a value depends on that something can change before its use"""

    def test_the_address_of_a_variable(self):
        types = {"a#1": "CVector", "p#1": "CVector *", "n#1": "int"}
        reads = lambda words, refs=frozenset(): early.reads(words.split(), types, refs, frozenset())  # noqa: E731
        for words in ("& a#1", "{ & a#1 , & n#1 }", "( & a#1 )"):
            self.assertEqual((False, set(), set()), reads(words), words)
            self.assertEqual((False, set(), set()), reads(words, {"a#1"}), words)
        for words, names in (("a#1", {"a#1"}), ("{ & a#1 , n#1 }", {"n#1"}), ("n#1 & a#1", {"n#1", "a#1"}), ("& a#1 . x", {"a#1"}), ("& p#1 [ n#1 ]", {"p#1", "n#1"}), ("( n#1 ) & a#1", {"n#1", "a#1"})):
            self.assertEqual(names, reads(words)[1], words)

class MemberArrays(unittest.TestCase):
    """early.Source.arrays_in: the name of an array in a class is an address, as that of the file's own arrays"""
    USE = "void\nA::Find(void)\n{\n\tLook(m_szZzzPath, 1);\n}\n"

    def ask(self, *headers):
        return early.Source("HEAD", (self.USE,) + headers).arrays_in(self.USE)

    def test_member(self):
        self.assertEqual({"m_szZzzPath"}, self.ask("class A\n{\npublic:\n\tint a;\n\tchar    m_szZzzPath[80];\n};\n"))

    def test_no_array_everywhere(self):
        good = "class A\n{\n\tchar m_szZzzPath[80];\n};\n"
        for bad in ("class A\n{\n\tchar *m_szZzzPath;\n};\n", "class A\n{\n\tint m_szZzzPath;\n};\n", "#define m_szZzzPath path\n", "void Set(char m_szZzzPath[]);\n",
                    "class B\n{\n\tconst char *m_szZzzPath;\n};\n"):
            self.assertEqual(frozenset(), self.ask(bad), bad)
            self.assertEqual(frozenset(), self.ask(good, bad), bad)
        self.assertEqual(frozenset(), self.ask())

    def test_an_element_is_memory(self):
        free = self.ask("class A\n{\n\tchar m_szZzzPath[80];\n};\n")
        self.assertFalse(early.reads(["m_szZzzPath"], {}, frozenset(), free)[0])
        self.assertTrue(early.reads("m_szZzzPath [ 0 ]".split(), {}, frozenset(), free)[0])
        self.assertTrue(early.reads("* m_szZzzPath".split(), {}, frozenset(), free)[0])
        self.assertTrue(early.reads("b -> m_szZzzPath".split(), {}, frozenset(), free)[0])


if __name__ == "__main__":
    unittest.main()
