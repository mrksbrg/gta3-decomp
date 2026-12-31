"""Recipes V and R with a struct that has an #if inside: the same questions as for any other, in every way to choose the #if lines"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import everybranch  # noqa: E402
import own  # noqa: E402
import taken  # noqa: E402
import trial  # noqa: E402
from unittest import mock  # noqa: E402

OLD = """void
CMenu::Draw(int from)
{
	float x = Left(from);
	float y = Top(from);
	int n = 2;
#ifdef WIDE
	float w = Wide(n);
#endif
	Line(x, y);
#ifdef WIDE
	Stretch(w, x);
#endif
	Show(n, y);
	Done();
}
"""
NEW = """struct MenuRow
{
	float x;
	float y;
#ifdef WIDE
	float w;
#endif
	int n;
};

static void
DrawRow(const MenuRow &row)
{
	Line(row.x, row.y);
#ifdef WIDE
	Stretch(row.w, row.x);
#endif
	Show(row.n, row.y);
}

void
CMenu::Draw(int from)
{
	float x = Left(from);
	float y = Top(from);
	int n = 2;
#ifdef WIDE
	float w = Wide(n);
#endif
#ifdef WIDE
	DrawRow({ x, y, w, n });
#else
	DrawRow({ x, y, n });
#endif
	Done();
}
"""


def ask(new, old=OLD, recipe="V"):
    with mock.patch.object(trial, "texts", lambda f, base, tip: (old, new)):
        return own.fields_followed(recipe, ["src/core/Menu.cpp"], "HEAD", None)[0]


class StructSettings(unittest.TestCase):
    def test_it_is_the_same(self):
        self.assertEqual(taken.with_settings({"a.cpp": (OLD, NEW)}), {"MenuRow": ["defined WIDE"]})
        self.assertEqual(ask(NEW), [])

    def test_faults_in_one_setting(self):
        for a, b in (("{ x, y, w, n }", "{ x, y, n, w }"), ("{ x, y, w, n }", "{ y, x, w, n }"), ("{ x, y, w, n }", "{ x, y, x, n }"), ("{ x, y, n }", "{ y, x, n }"), ("{ x, y, n }", "{ x, y, 3 }"),
                     ("{ x, y, n }", "{ x, y }"), ("{ x, y, w, n }", "{ x, y, n }"), ("Stretch(row.w, row.x)", "Stretch(row.x, row.w)"), ("Stretch(row.w, row.x)", "Stretch(row.w, row.y)"),
                     ("#ifdef WIDE\n\tfloat w;\n#endif\n", "\tfloat w;\n"), ("#ifdef WIDE\n\tfloat w;", "#ifndef WIDE\n\tfloat w;"), ("#ifdef WIDE\n\tfloat w;", "#ifdef OTHER\n\tfloat w;"),
                     ("#ifdef WIDE\n\tStretch(row", "#ifndef WIDE\n\tStretch(row"), ("#ifdef WIDE\n\tStretch(row.w, row.x);\n#endif\n", ""), ("#ifdef WIDE\n\tDrawRow", "#ifndef WIDE\n\tDrawRow"),
                     ("\tfloat w;\n#endif\n\tint n;", "\tfloat &w;\n#endif\n\tint n;"), ("\tfloat w;\n#endif\n\tint n;", "\tfloat w[2];\n#endif\n\tint n;"), ("#ifdef WIDE\n\tfloat w;\n#endif\n\tint n;", "#ifdef WIDE\n\tfloat w;\n#endif\n\tfloat n;"),
                     ("\tfloat w;\n#endif\n\tint n;", "\tint w;\n#endif\n\tint n;"), ("Show(row.n, row.y)", "Show(row.n, row.x)"), ("const MenuRow &row", "MenuRow &row"), ("\tDone();\n", ""),
                     ("\tint n;\n};", "\tint n;\n\tMenuRow() { Done(); }\n};"), ("\tfloat w;\n#endif\n", "\tfloat w;\n#else\n\tfloat v;\n#endif\n")):
            self.assertIn(a, NEW)
            self.assertTrue(ask(NEW.replace(a, b, 1)), (a, b))

    def test_enough_fields_in_one_setting(self):
        few = lambda t: t.replace("\tint n;\n};", "};").replace("row.n", "2").replace(", n }", " }")  # noqa: E731
        old = OLD.replace("Show(n, y)", "Show(2, y)")
        self.assertEqual(ask(few(NEW).replace("Show(n, y)", "Show(2, y)"), old), [])  # three with WIDE, two without
        fewer = few(NEW).replace("\tfloat x;\n\tfloat y;\n#ifdef", "\tfloat y;\n#ifdef")
        self.assertTrue(ask(fewer, old))

    def test_a_new_line_outside(self):
        self.assertTrue(ask(NEW.replace("struct MenuRow", "int gNew;\n\nstruct MenuRow")))

    def test_it_can_be_off(self):
        with mock.patch.object(taken, "SETTINGS", False):
            self.assertTrue(ask(NEW))

    def test_the_conditions_of_the_struct_count(self):
        """also one that no function has"""
        odd = NEW.replace("\tint n;\n};", "\tint n;\n#ifdef OTHER\n\tint extra;\n#endif\n};")
        self.assertTrue(ask(odd))
        self.assertLessEqual(2, everybranch.MOST)


HEADER = """#ifdef PS2
#include "Other.h"
#endif

%s#ifdef PS2
%s#else
class CMenu
{
	void Draw(int from);
%s};
#endif
"""


class ForwardWhereNothingIsBuilt(unittest.TestCase):
    """The struct is named by a method, and with PS2 the .cpp file is empty: only `struct MenuRow;` is left there"""
    def ask(self, top="struct MenuRow;\n\n", ps2="", method="\tvoid DrawRow(const MenuRow &row);\n", new=NEW, around="#ifndef PS2\n%s#endif\n", old=OLD):
        new = new.replace("static void\nDrawRow(", "void\nCMenu::DrawRow(")
        texts = {"src/core/Menu.cpp": (around % old, around % new), "src/core/Menu.h": (HEADER % ("", "", ""), HEADER % (top, ps2, method))}
        with mock.patch.object(trial, "texts", lambda f, base, tip: texts[f]):
            return own.fields_followed("V", sorted(texts), "HEAD", None)[0]

    def test_it_is_the_same(self):
        self.assertEqual(self.ask(), [])

    def test_faults(self):
        for a in (dict(top="struct MenuRow;\nstruct MenuRow;\n\n"), dict(top="struct MenuRow { int n; };\n\n"), dict(top="struct MenuRow *gRow;\n\n"), dict(top="class MenuRow;\n\n"),
                  dict(ps2="void Take(const MenuRow &row);\n"), dict(ps2="extern MenuRow gRow;\n"),
                  dict(around="#ifndef PS2\n%s#else\nint gOther;\n#endif\n"), dict(around="int gFirst;\n#ifndef PS2\n%s#endif\n"),
                  dict(new=NEW.replace("{ x, y, w, n }", "{ y, x, w, n }")), dict(new=NEW.replace("{ x, y, n }", "{ y, x, n }")), dict(new=NEW.replace("Show(row.n, row.y)", "Show(row.n, row.x)")),
                  dict(new=NEW.replace("\tDone();\n", "")), dict(new=NEW.replace("Stretch(row.w, row.x)", "Stretch(row.x, row.w)"))):
            with self.subTest(str(a)[:90]):
                self.assertTrue(self.ask(**a))


if __name__ == "__main__":
    unittest.main()
