#!/usr/bin/env python
"""Tests of unset.py that need no compiler: a variable that a step begins to copy into a struct written in the call."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unset  # noqa: E402

BEFORE = """void
Add(int kind)
{
	int model;
	int amount;
	if(kind == 1)
		model = 3;
	amount = 2;
	for(int i = 0; i < amount; i++){
		if(kind != 1)
			model = Choose(i);
		Place(i);
	}
}
"""
CALL = """struct CGroup
{
	int model;
	int amount;
};

static void
AddGroup(int kind, CGroup group)
{
	for(int i = 0; i < group.amount; i++){
		if(kind != 1)
			group.model = Choose(i);
		Place(i);
	}
}

void
Add(int kind)
{
	int model;
	int amount;
	if(kind == 1)
		model = 3;
	amount = 2;
	AddGroup(kind, %s);
}
"""


def found(after, unsure):
    return [(f, v) for f, v, _ in unset.begins_to_hand(BEFORE, after, "src/x.cpp", lambda: {"Add": unsure})]


class ThreeValues(unittest.TestCase):
    """A helper of Recipe E gives back three values: the one that it returns has to be set on every path, or the old code read it there, too"""
    OLD = "void\nF(int n)\n{\n\tint a, b, c;\n\ta = 1;\n\tb = 2;\n\tif(n)\n\t\tc = 3;\n%s}\n"
    NEW = "static int\nH(int n, int &a, int &b)\n{\n\tint c;\n\ta = 1;\n\tb = 2;\n\tif(n)\n\t\tc = 3;\n%s\treturn c;\n}\n\nvoid\nF(int n)\n{\n\tint a, b;\n\tint c = H(n, a, b);\n%s}\n"
    SOMETIMES, ALWAYS = "\tif(n)\n\t\tG(a, b, c);\n", "\tG(a, b, c);\n"

    def ask(self, tail, more="", old_more="", unsure=("c",)):
        return [(f, v) for f, v, _ in unset.begins_to_hand(self.OLD % (old_more + tail), self.NEW % (more, tail), "src/x.cpp", lambda: {"H": unsure})]

    def test_returned_where_a_path_leaves_it_unset(self):
        self.assertEqual(self.ask(self.SOMETIMES), [("H", "c")])
        self.assertEqual(self.ask(self.ALWAYS), [], "the old code read it on every path, too")
        self.assertEqual(self.ask(self.SOMETIMES, "\telse\n\t\tc = 4;\n", "\telse\n\t\tc = 4;\n", ()), [], "it is always set")

    def test_handed_on_by_value(self):
        old = self.OLD % self.SOMETIMES
        new = "static void\nShow(int n, int a, int b, int c)\n{\n\tif(n)\n\t\tG(a, b, c);\n}\n\n" + self.OLD % "\tShow(n, a, b, c);\n"
        self.assertEqual([(f, v) for f, v, _ in unset.begins_to_hand(old, new, "src/x.cpp", lambda: {"F": ("c",)})], [("F", "c")])


class StructInTheCall(unittest.TestCase):
    def test_a_copied_value_counts(self):
        self.assertEqual(found(CALL % "{ model, amount }", ["model"]), [("Add", "model")])

    def test_with_the_name_of_the_struct_or_a_cast(self):
        self.assertEqual(unset.by_value("void f() { g(1, { (int)model, 2 }); }", "model", {})["g"], 1)

    def test_what_the_compiler_knows_to_be_set_does_not(self):
        self.assertEqual(found(CALL % "{ model, amount }", []), [])

    def test_a_value_made_from_it_or_a_field_of_that_name_is_not_a_copy(self):
        self.assertEqual(unset.by_value("void f() { g({ other.model, 2 }); }", "model", {})["g"], 0)


LIST = """void
CMenu::DrawKeys(int column)
{
	float height;
	switch(m_method){
	case 0: height = 5.0f; break;
	case 1: height = 7.0f; break;
	default: break;
	}
	for(int i = 0; i < Count(); i++){
		int action = 0;
		if(column == 0){
			switch(i){
			case 0:
#ifdef MORE_KEYS
				action = 4;
#else
				action = 3;
#endif
				break;
			default: action = 1; break;
			}
		}
#ifdef FIX_BUGS
		for(int k = 0; k < 4 && action >= 0; k++){
#else
		for(int k = 0; k < 4 && action != -1; k++){
#endif
			Print(action, k);
		}
		if(action == m_chosen){
			Box(i * height);
			SMALL_FONT
		}
	}
}
"""


class WhatWasRead(unittest.TestCase):
    """skeleton() of a function whose #if both open the same block, with a macro at the end of a block and an #if that decides nothing."""

    def read(self, text, name="height"):
        return unset.skeleton(unset.cppscan.functions(text), "CMenu::DrawKeys", name, "CMenu::DrawKeys")

    def test_it_can_be_read(self):
        was = self.read(LIST)
        self.assertTrue(was)
        case = LIST[LIST.index("\t\t\tswitch(i){"):LIST.index("\t\t}\n#ifdef FIX")]
        same = {"the inner switch moves away": LIST.replace(case, "\t\t\taction = FindAction(i);\n"),
                "what the #if says": LIST.replace("action = 4", "action = 5"),
                "the macro moves away": LIST.replace("\t\t\tSMALL_FONT\n", "\t\t\tSmallFont();\n")}
        for what, new in same.items():
            self.assertNotEqual(LIST, new, what)
            self.assertEqual(was, self.read(new), what)

    def test_what_decides_is_seen(self):
        was = self.read(LIST)
        first = "\t\t\t\taction = 4;\n"
        for what, a, b in (("a value that is not set", "height = 7.0f; ", ""), ("another case", "case 1: height", "case 2: height"),
                           ("read at another place", "Print(action, k);", "Print(action, height);"), ("another number of rows", "i < Count()", "i <= Count()"),
                           ("read under another condition", "action == m_chosen", "action != m_chosen"),
                           ("a way out under the #if", first, first + "\t\t\t\treturn;\n"), ("a jump there", first, first + "\t\t\t\tgoto done;\n"),
                           ("the next turn there", first, first + "\t\t\t\tcontinue;\n"), ("a label there", first, first + "done:\n"),
                           ("set under the #if", first, first + "\t\t\t\theight = 1.0f;\n"), ("handed on under the #if", first, first + "\t\t\t\tFind(height);\n"),
                           ("in one of two heads", "action >= 0;", "height >= 0;"), ("in the other head", "action != -1;", "height != -1;")):
            self.assertEqual(1, LIST.count(a), what)
            self.assertNotEqual(was, self.read(LIST.replace(a, b)), what)

    def test_only_heads_that_open_one_block(self):
        for a, b in (("action >= 0; k++){", "action >= 0; k++){ {"), ("\t\tfor(int k = 0; k < 4 && action != -1; k++){\n", "\t\twhile(action != -1){\n"),
                     ("\t\tfor(int k = 0; k < 4 && action != -1; k++){\n", "\t\tfor(int k = 0; k < 4 && action != -1; k++)\n")):
            self.assertEqual(1, LIST.count(a), a)
            self.assertIsNone(self.read(LIST.replace(a, b)), b)

    def test_lines_stay(self):
        whole, heads = unset.readable(LIST)
        self.assertEqual(LIST.count("\n"), whole.count("\n"))
        self.assertEqual(1, len(heads))
        rows = whole.split("\n")
        for n, l in enumerate(LIST.split("\n")):
            if "Print(" in l or "Box(" in l:
                self.assertEqual(l, rows[n])


if __name__ == "__main__":
    unittest.main()
