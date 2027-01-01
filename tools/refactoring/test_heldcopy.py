"""Recipe A with a copy of what was a `const T &`: only if nothing can write to such an object while the function still reads it"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callorder  # noqa: E402
import heldcopy  # noqa: E402

TOP = "CRGBA gColor;\nCRGBA aColors[4];\nstruct Item { CRGBA m_color; int m_n; };\nItem gItem;\nint gCount;\nuint8 *gBytes = (uint8*)&gColor;\nCRGBA *gFirst = &gColor;\n\nclass CGuard { public: ~CGuard() { gColor.r = 1; } };\n\n%s"
OLD = """static void
Draw(int n, float x, float y, const CRGBA &col, const CRGBA &back)
{
%s	Show(n, x, y, col.r, back.g);
%s}

void
All(CRGBA own)
{
	Draw(1, 2.0f, 3.0f, own, CRGBA(1, 2, 3, 4));
	Draw(2, 2.0f, 3.0f, gColor, own);
}
"""
SHOW = "void\nShow(int n, float x, float y, int r, int g)\n{\n%s}\n\n"


def new_of(old, first="col", second="back"):
    text = old.replace("const CRGBA &col, const CRGBA &back)", "const ItemColors &colors)").replace("col.r, back.g", "colors.col.r, colors.back.g")
    text = text.replace("3.0f, own, CRGBA(1, 2, 3, 4))", "3.0f, { own, CRGBA(1, 2, 3, 4) })").replace("3.0f, gColor, own)", "3.0f, { gColor, own })").replace("= col;", "= colors.col;")
    return text.replace("static void\nDraw", "struct ItemColors\n{\n\tCRGBA %s;\n\tCRGBA %s;\n};\n\nstatic void\nDraw" % (first, second))


def ask(before="", after="", show="\tint a = n;\n\ta++;\n", more="", change=lambda t: t, old=lambda t: t):
    top = TOP % (more + SHOW % show)
    was = old(top + OLD % (before, after))
    now = change(new_of(was))
    return argmap.compare({"src/a.cpp": was}, {"src/a.cpp": now}, {}, callorder.effects_of({"src/a.cpp": was}))[0]


class Copied(unittest.TestCase):
    def test_a_copy_is_fine(self):
        self.assertEqual(ask(), [])
        self.assertEqual(ask(before="\tgCount = n;\n\tint i = 0;\n\ti += 2;\n"), [])  # other things may be set
        self.assertEqual(ask(before="\tCRGBA mine(1, 2, 3, 4);\n\tmine.r = 2;\n\tmine = CRGBA(n, n, n, n);\n"), [])  # an object of its own
        self.assertEqual(ask(after="\tgItem.m_color = col;\n"), [])  # after everything has been read
        self.assertEqual(ask(after="\tgColor.r = 0;\n"), [])
        self.assertEqual(ask(before="\tconst CRGBA &one = aColors[1];\n\tgCount = one.r;\n"), [])  # a name for it, through which nobody writes
        self.assertEqual(ask(more="static void\nAdd(CItem **items, int16 *count, CItem *item)\n{\n\tif(items) items[*count] = item;\n}\n\n", before="\tAdd(gItems, &gFound, gLast);\n"), [])

    def test_what_a_parameter_points_to(self):
        for one, group, fine in (("CEntity **p", "CVector", True), ("CEntity *p[]", "CVector", True), ("int16 *p", "CVector", True), ("int32 *p", "CVector", True), ("int32 *p", "CRect", False), ("int16 *p", "CRGBA", False),
                                 ("uint8 *p", "CVector", False), ("float *p", "CVector", False), ("CVector *p", "CVector", False), ("void *p", "CVector", False), ("char *p", "CVector", False), ("CEntity *p", "CVector", False),
                                 ("tThing *p", "CVector", False), ("CEntity *&p", "CVector", False), ("int16 &p", "CVector", False), ("", "CVector", False), ("CVector ***p", "CVector", False)):
            its = next(g for g in heldcopy.SAME if group in g)
            self.assertEqual(heldcopy.elsewhere("p[i]", "", one, its), fine, one)
            self.assertEqual(heldcopy.elsewhere("p", "*", one, its), fine, one)
            for path, stars in (("p[i][j]", ""), ("p[i]", "*"), ("p[i].x", ""), ("p->x", ""), ("p", "**"), ("p", ""), ("q", "*")):
                self.assertFalse(heldcopy.elsewhere(path, stars, one, its), (path, stars, one))

    def test_something_writes_to_such_an_object(self):
        for line in ("gColor.r = 0;", "gColor = back;", "aColors[n].a--;", "gItem.m_color.g += 2;", "aColors[1] = gColor;", "CRGBA *p = &gColor;\n\tp->r = 1;", "CRGBA *p = &gColor;\n\t*p = back;",
                     "CRGBA &p = gColor;\n\tp = CRGBA(1, 1, 1, 1);", "CRGBA &p = gColor;\n\tp.b = 1;", "const CRGBA &p = gColor;\n\t((CRGBA&)p) = back;", "const CRGBA &p = gColor;\n\t(CRGBA&)p = back;", "const CRGBA *p = &gColor;\n\t((CRGBA*)p)->r = 1;", "static CRGBA kept;\n\tkept = back;", "memcpy(&gColor, &aColors[1], 4);", "gItem = Item();\n\tgItem.m_color = gColor;",
                     "uint8 *q = (uint8*)&gColor;\n\tq[1] = 2;", "int *q = (int*)&gColor, *s;\n\tq[0]++;", "gBytes[2] = 2;", "gFirst->r = 1;", "aColors[1].rwRGBA.red = 1;", "TheItem().m_color.r = 2;", "gColor.color32 = 0;", "CGuard guard;"):
            why = ask(before="\t%s\n" % line)
            self.assertTrue(why and "would be a copy now" in why[0], (line, why))

    def test_a_function_that_it_calls_does(self):
        self.assertIn("Show: it sets gColor.r", ask(show="\tgColor.r = n;\n")[0])
        far = "static void\nDeep(void)\n{\n\taColors[2] = gColor;\n}\n\nstatic void\nMid(void)\n{\n\tDeep();\n}\n\n"
        self.assertIn("Show > Mid > Deep: it sets aColors[2]", ask(more=far, show="\tMid();\n")[0])
        self.assertIn("nothing in src/ says", ask(show="\tUnknown(n);\n")[0])
        self.assertIn("by its address", ask(show="\t(*gHook)(n);\n")[0])
        self.assertIn("by its address", ask(show="\taHooks[n](n);\n")[0])
        old = lambda t: t.replace("Show(n, x, y, col.r, back.g);", "Show(n, x, y, col.r, back.g);\n\tOther(col);")  # noqa: E731
        change = lambda t: t.replace("Other(col);", "Other(colors.col);")  # noqa: E731
        self.assertIn("Other: it takes the address of c", ask(old=old, change=change, more="static void\nOther(const CRGBA &c)\n{\n\tShow(&c, 1, 1, 1, 1);\n}\n\n")[0])
        self.assertEqual(ask(old=old, change=change, more="static void\nOther(const CRGBA &c)\n{\n\tgCount = c.r;\n}\n\n"), [])

    def test_a_loop_has_no_last_read(self):
        self.assertTrue(ask(before="\tfor(int i = 0; i < 2; i++){\n", after="\tgColor.r = 0;\n\t}\n"))

    def test_read_again_after_the_write(self):
        self.assertTrue(ask(before="\tgItem.m_color = col;\n"))
        self.assertTrue(ask(after="\tgColor.r = 0;\n\tgCount = col.g;\n", change=lambda t: t.replace("= col.g", "= colors.col.g")))

    def test_an_argument_changes_it(self):
        turn = "static int\nTurn(int n)\n{\n\tgColor.r = n;\n\treturn n;\n}\n\n"
        self.assertTrue(ask(more=turn, old=lambda t: t.replace("Draw(2, 2.0f", "Draw(Turn(2), 2.0f")))
        same = "static int\nSame(int n)\n{\n\treturn n;\n}\n\n"
        self.assertEqual(ask(more=same, old=lambda t: t.replace("Draw(2, 2.0f", "Draw(Same(2), 2.0f")), [])

    def test_wrong_places(self):
        for a, b in (("{ own, CRGBA(1, 2, 3, 4) }", "{ CRGBA(1, 2, 3, 4), own }"), ("colors.col.r", "colors.back.r"), ("{ gColor, own }", "{ own, own }"), ("CRGBA back;", "RwRGBA back;"),
                     ("CRGBA back;", "CRGBA &back;"), ("\tCRGBA col;\n", "\tCRect col;\n"), ("const ItemColors &colors", "ItemColors &colors")):
            self.assertTrue(ask(change=lambda t: t.replace(a, b, 1) if a in t else self.fail(a)), (a, b))

    def test_only_types_whose_copy_is_their_numbers(self):
        for kind, one in (("CMatrix", None), ("CColPoint", None), ("CRGBA", "CRGBA"), ("CVector", "CVector"), ("float", "float"), ("double", None), ("CPed", None)):
            self.assertEqual(heldcopy.value_type("const %s &" % kind), one)
        self.assertIsNone(heldcopy.value_type("CRGBA &"))
        self.assertIsNone(heldcopy.value_type("CRGBA"))

    def test_a_plain_number(self):
        was = TOP % """static int
Turn(int n)
{
	gCount = n;
	return n;
}

static bool
IsNear(const CVector &pos, const float &Z, const float &dZ)
{
	return Z - dZ <= pos.z && Z + dZ >= pos.z;
}

bool
Ask(const CVector &pos, float z, const float &d)
{
	return IsNear(pos, z, d);
}
"""
        new = was.replace("const float &Z, const float &dZ)", "const Height &h)").replace("return Z - dZ <= pos.z && Z + dZ", "return h.Z - h.dZ <= pos.z && h.Z + h.dZ").replace("(pos, z, d)", "(pos, { z, d })").replace("static bool", "struct Height\n{\n\tfloat Z;\n\tfloat dZ;\n};\n\nstatic bool")

        def say(*changes):
            a, b = was, new
            for x, y in changes:
                self.assertTrue(x in a or x in b, x)
                a, b = a.replace(x, y), b.replace(x, y)
            return argmap.compare({"src/a.cpp": a}, {"src/a.cpp": b}, {}, callorder.effects_of({"src/a.cpp": a}))[0]
        self.assertEqual(say(), [])
        self.assertEqual(say((" >= pos.z;", " >= Abs(pos.z);")), [])
        for bad in ("gCount = 1;", "gCount++;", "--gCount;", "gCount += 2;", "gItem.m_n = 3;", "Turn(1);", "gTable[1](2);", "(*gFirstOne)(2);", "delete gFirst;", "*gWhere <<= 1;"):
            self.assertTrue(say(("{\n\treturn Z", "{\n\t%s\n\treturn Z" % bad), ("{\n\treturn h.Z", "{\n\t%s\n\treturn h.Z" % bad)), bad)
        self.assertTrue(say((" >= pos.z;", " >= pos.z && Turn(1);")))  # the value is read anew after a call
        for x, y in (("{ z, d }", "{ d, z }"), ("h.Z - h.dZ", "h.dZ - h.Z"), ("h.Z + h.dZ", "h.Z + h.Z"), ("{ z, d }", "{ z, z }"), ("float dZ;\n}", "double dZ;\n}"), ("float dZ;\n}", "int dZ;\n}"), ("float dZ;\n}", "const float &dZ;\n}"),
                     ("const Height &h", "Height &h"), ("h.dZ >= pos.z", "h.dZ > pos.z")):
            self.assertTrue(say((x, y)), (x, y))
        self.assertTrue(say(("(pos, { z, d })", "(pos, { z, Turn(1) })"), ("(pos, z, d)", "(pos, z, Turn(1))")))
        self.assertTrue(say(("static bool\nIsNear", "static bool\nIsNear"), ("const float &Z, const float &dZ", "float &Z, float &dZ")))

    def test_it_can_be_off(self):
        heldcopy.COPIED = False
        try:
            self.assertTrue(ask())
        finally:
            heldcopy.COPIED = True


if __name__ == "__main__":
    unittest.main()
