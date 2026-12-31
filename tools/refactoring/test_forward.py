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


if __name__ == "__main__":
    unittest.main()
