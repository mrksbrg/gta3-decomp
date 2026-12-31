"""Tests of members.py and taken.py: Recipe V with a member function, whose header names the new struct in one line."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import everybranch  # noqa: E402
import members  # noqa: E402
import samewords  # noqa: E402
import taken  # noqa: E402

H, C = "src/v/Menu.h", "src/v/Menu.cpp"
HEAD = """#ifndef MENU_H
#define MENU_H
#include "Base.h"

struct Other
{
	int a;
};

class CMenu : public CBase
{
public:
	void Draw();
	int Fade(int a);
private:
	int m_nRow;
	void Hide();
};
#endif
"""
NAMED = HEAD.replace("class CMenu", "struct RowTexts;\n\nclass CMenu").replace("\tvoid Hide();\n", "\tvoid Hide();\n\tvoid DrawRow(int i, const RowTexts &row);\n")
OLD = """#include "Menu.h"

void
CMenu::Draw()
{
	for (int i = 0; i < 4; i++) {
		float left = Left(i);
		float right = Right(i);
		float y = i * 10.0f;
		if (m_nRow == i)
			Print(left, y);
		Print(right, y);
	}
	Go();
}
"""
STRUCT = """struct RowTexts
{
	float left;
	float right;
	float y;
};

"""
HELPER = """void
CMenu::DrawRow(int i, const RowTexts &row)
{
	if (m_nRow == i)
		Print(row.left, row.y);
	Print(row.right, row.y);
}

"""
CALL = "		DrawRow(i, { left, right, y });\n"
NEW = OLD.replace("		if (m_nRow == i)\n			Print(left, y);\n		Print(right, y);\n", CALL).replace("void\nCMenu::Draw()", STRUCT + HELPER + "void\nCMenu::Draw()")


def look(head=NAMED, new=NEW, was=HEAD, old=OLD, others=None, vendor=()):
    texts = {H: (was, head), C: (old, new)}
    world = dict({f: a for f, (_, a) in texts.items()}, **(others or {}))
    try:
        return [(m.name, m.line) for m in members.look(texts, lambda w, tip=None: {f: t for f, t in world.items() if w.lower() in t.lower()}, lambda names: {n: "vendor/x.h" for n in names if n in vendor})]
    except members.Refused as e:
        return str(e)


class Forward(unittest.TestCase):
    def test_the_form(self):
        self.assertEqual(look(), [("DrawRow", 1 + NAMED[:NAMED.index("\tvoid DrawRow")].count("\n"))])
        self.assertEqual(len(look(NAMED.replace("struct RowTexts;\n\n", "struct RowTexts;\n"))), 1)
        above = HEAD.replace("struct Other", "struct RowTexts;\n\nstruct Other").replace("\tvoid Hide();\n", "\tvoid Hide();\n\tvoid DrawRow(int i, const RowTexts &row);\n")
        self.assertEqual(look(above)[0][0], "DrawRow")
        both = lambda t: t.replace("(int i, const RowTexts &row)", "(int i, const RowTexts &row, const RowTexts &last)").replace("y })", "y }, { left, right, y })")  # noqa: E731
        self.assertEqual(look(both(NAMED), both(NEW))[0][0], "DrawRow")

    def test_the_header_line(self):
        f = "struct RowTexts;\n"
        for why, head in (
                ("not 2", NAMED.replace(f, f + "struct More;\n")),
                ("under an #if", NAMED.replace(f, "#ifdef Y\n" + f + "#endif\n")),
                ("outside of all brackets", HEAD.replace("\tint a;\n};", "\tint a;\nstruct RowTexts;\n};").replace("\tvoid Hide();\n", "\tvoid Hide();\n\tvoid DrawRow(int i, const RowTexts &row);\n")),
                ("in no macro", NAMED.replace(f, "#define X \\\n" + f)),
                ("only as `const", NAMED.replace("const RowTexts &row", "RowTexts &row")),
                ("only as `const", NAMED.replace("const RowTexts &row", "const RowTexts *row")),
                ("only as `const", NAMED.replace("const RowTexts &row", "RowTexts row")),
                ("only as `const", NAMED.replace("\tint m_nRow;\n", "\tint m_nRow;\n\tRowTexts *m_pRow;\n")),
                ("only as `const", NAMED.replace("int Fade(int a)", "int Fade(const RowTexts &a)")),
                ("only as `const", NAMED.replace("\tvoid DrawRow(int i, const RowTexts &row);\n", "")),
                ("nothing else", NAMED.replace("int m_nRow", "long m_nRow")),
                ("nothing else", NAMED.replace(f, f + "int gMore;\n"))):
            found = look(head)
            self.assertIn(why, found if isinstance(found, str) else "accepted %s" % found, head)
        for line in ("class RowTexts;\n", "struct RowTexts { int a; };\n", "struct RowTexts *gRow;\n", "typedef struct RowTexts RowTexts;\n", "extern struct RowTexts gRow;\n", ""):
            self.assertIsInstance(look(NAMED.replace(f, line)), (str, list))
            self.assertNotEqual(look(NAMED.replace(f, line)), look(), line)

    def test_in_the_half_of_its_class(self):
        """As in Frontend.h: the class stands in the #else of `#ifdef PS2_MENU`, and the line `struct X;` with it."""
        f, line = "struct RowTexts;\n", "\tvoid DrawRow(int i, const RowTexts &row);\n"

        def go(begin, change=lambda t: t, new=None):
            was = HEAD.replace('#include "Base.h"\n', begin).replace("#endif\n", "#endif\n#endif\n")
            head = was.replace("class CMenu", f + "\nclass CMenu").replace("\tvoid Hide();\n", "\tvoid Hide();\n" + line)
            changed = change(head)
            return look(changed, was=was)
        half = '#ifdef PS2_MENU\n#include "Menu_PS2.h"\n#else\n#include "Base.h"\n'
        for begin in (half, '#ifndef PS2_MENU\n', "#if defined A || defined B\nint a;\n#else\n", "#if A > 2\n"):
            self.assertEqual(go(begin)[0][0], "DrawRow", begin)
        up = lambda t, where: t.replace(f + "\n", "", 1).replace(where, f + where, 1)  # noqa: E731
        for why, begin, change in (("in the other half", half, lambda t: up(t, "#else\n")), ("above the #if", half, None), ("deeper", half, lambda t: t.replace(f, "#ifdef Y\n" + f + "#endif\n")),
                                   ("behind an #elif", half.replace("#else", "#elif defined X"), None), ("in the #else behind an #elif", half.replace("#else", "#elif defined X\n#else"), None),
                                   ("the class deeper", half, lambda t: t.replace("class CMenu", "#ifdef Y\nclass CMenu").replace("};\n#endif", "};\n#endif\n#endif")),
                                   ("behind the class", half, lambda t: t.replace(f + "\n", "").replace("};\n#endif", "};\n" + f + "#endif")),
                                   ("used by another struct, too", half, lambda t: t.replace("\nclass CMenu", "\nstruct Row\n{\n\tRowTexts *a;\n};\n\nclass CMenu"))):
            if change:
                self.assertIsInstance(go(begin, change), str, why)
            elif why != "above the #if":
                self.assertIn("under an #if", go(begin), why)

    def test_the_struct(self):
        for why, kw in (
                ("in use already", dict(others={"src/v/Bus.cpp": "struct RowTexts { int a; };\n"})),
                ("in use already", dict(others={"src/v/Bus.h": "#ifdef Z\nclass RowTexts;\n#endif\n"})),
                ("in use already", dict(old=OLD + "struct RowTexts;\n", new=NEW + "struct RowTexts;\n")),
                ("occurs in vendor", dict(vendor=("RowTexts",))),
                ("defined once", dict(new=NEW.replace("struct RowTexts\n", "struct RowText\n"))),
                ("defined once", dict(new=NEW + "\nnamespace x { struct RowTexts { int b; }; }\n")),
                ("defined once", dict(new=NEW.replace("struct RowTexts\n", "class RowTexts\n")))):
            found = look(**kw)
            self.assertIn(why, found if isinstance(found, str) else "accepted %s" % found, kw)

    def test_the_rules_for_the_function_stay(self):
        self.assertIn("the helper is private", look(HEAD.replace("class CMenu", "struct RowTexts;\n\nclass CMenu").replace("\tvoid Draw();\n", "\tvoid Draw();\n\tvoid DrawRow(int i, const RowTexts &row);\n")))
        self.assertIsInstance(look(NAMED.replace("\tvoid DrawRow(", "\tvirtual void DrawRow(")), str)

    def values(self, new=NEW, head=NAMED):
        both = {H: (HEAD, head), C: (OLD, new)}
        return taken.problems("V", both) or samewords.outside(taken.without_definitions(both)) or everybranch.by_logic(both, "HEAD", None, taken.without_definitions(both))

    def test_the_values(self):
        self.assertEqual(self.values(), [])
        for a, b in (("{ left, right, y }", "{ right, left, y }"), ("{ left, right, y }", "{ left, right, left }"), ("Print(row.right, row.y)", "Print(row.left, row.y)"), ("m_nRow == i", "m_nRow != i"),
                     ("	Print(row.right, row.y);\n", ""), ("DrawRow(i, {", "DrawRow(i + 1, {"), ("Go();", "Stop();")):
            self.assertIn(a, NEW)
            self.assertNotEqual(self.values(NEW.replace(a, b)), [], (a, b))
        self.assertNotEqual(self.values(head=NAMED.replace("struct Other\n{\n\tint a;", "struct Other\n{\n\tlong a;")), [])

    def test_the_header_alone_changes_nothing_else(self):
        self.assertEqual(cppscan.blank(NAMED).count("RowTexts"), 2)
        left = members.without_forward(H, HEAD, NAMED, {H: (HEAD, NAMED), C: (OLD, NEW)}, lambda w, tip=None: {}, lambda names: {}, None)[0]
        self.assertEqual(left, HEAD.replace("\tvoid Hide();\n", "\tvoid Hide();\n\tvoid DrawRow(int i, const RowTexts &row);\n"))

    def test_an_older_struct_beside_it(self):
        """A struct of two fields that a header has long had is no matter of this step; a new one is, in each place"""
        small = "struct Small\n{\n\tint a;\n\tint b;\n};\n\n"
        with_small = lambda x: x.replace("class CMenu", small + "class CMenu", 1).replace("void Draw();", "void Draw(const Small &s);")  # noqa: E731
        use = lambda x: x.replace("Draw()", "Draw(const Small &s)").replace("\tGo();", "\tGo(s.a);")  # noqa: E731
        ask = lambda head, new, was=HEAD, old=OLD: " ".join(taken.problems("V", {H: (was, head), C: (old, new)}))  # noqa: E731
        self.assertEqual(ask(with_small(NAMED), use(NEW), with_small(HEAD), use(OLD)), "")
        self.assertIn("Small has 2 fields", ask(with_small(NAMED), use(NEW), HEAD, use(OLD)))  # the step brings it
        self.assertIn("Small has 2 fields", ask(with_small(NAMED).replace("\tint b;\n};", "\tfloat b;\n};"), use(NEW), with_small(HEAD), use(OLD)))  # the step changes it
        self.assertIn("RowTexts has 2 fields", ask(with_small(NAMED), use(NEW).replace("\tfloat y;\n};", "};"), with_small(HEAD), use(OLD)))
        self.assertIn("Small has 2 fields", ask(with_small(HEAD), use(OLD).replace("Go(s.a)", "Go(s.b)"), with_small(HEAD), use(OLD)))  # nothing new at all
        self.assertIn("RowTexts stands in", ask(with_small(NAMED).replace("struct RowTexts;\n", STRUCT), use(NEW).replace(STRUCT, ""), with_small(HEAD), use(OLD)))


if __name__ == "__main__":
    unittest.main()
