#!/usr/bin/env python
"""python tools/refactoring/test_splitswitch.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import splitswitch  # noqa: E402

OLD = """#include "common.h"

static int other;

void
CMenu::Act(int option, bool &back)
{
	int count = 0;
	int late;
	static int last = 0;
	switch (option) {
		case A:
			m_a = 1;
			break;
		case B:
			back = true;
			break;
#ifdef EXTRA
		case C:
#endif
		case D:
			Set(count);
			late = 2;
			last = 3;
			break;
		default:
			m_b = 4;
			break;
	}
	Show();
}

static bool
IsIt(CPed *ped, int what)
{
	switch (what) {
		case A:
			if (ped->a)
				return true;
			break;
		case B:
			ped->b = 1;
			// fall through
		case C:
			return true;
	}
	return false;
}
"""
ACT = OLD.replace("""#ifdef EXTRA
		case C:
#endif
		case D:
			Set(count);
			late = 2;
			last = 3;
			break;
		default:
			m_b = 4;
			break;
""", """		default:
			ActMore(this, option, late, last, count);
			break;
""").replace("void\nCMenu::Act", """static void
ActMore(CMenu *menu, int option, int &late, int &last, int count)
{
	switch (option) {
#ifdef EXTRA
		case C:
#endif
		case D:
			menu->Set(count);
			late = 2;
			last = 3;
			break;
		default:
			menu->m_b = 4;
			break;
	}
}

void
CMenu::Act""")
ISIT = OLD.replace("""		case B:
			ped->b = 1;
			// fall through
		case C:
			return true;
	}
	return false;
}
""", """		default:
			return IsOther(ped, what);
	}
	return false;
}
""").replace("static bool\nIsIt", """static bool
IsOther(CPed *ped, int what)
{
	switch (what) {
		case B:
			ped->b = 1;
			// fall through
		case C:
			return true;
	}
	return false;
}

static bool
IsIt""")


def said(new, old=OLD):
    try:
        splitswitch.check_texts(old, new, lambda cls: {"m_a", "m_b", "Set", "Show"}, lambda function, k: function == "Set")
        return ""
    except splitswitch.Refused as e:
        return str(e)


class Test(unittest.TestCase):
    def wrong(self, new, why, old=OLD):
        self.assertNotIn(new, (ACT, ISIT, old))
        self.assertIn(why, said(new, old))

    def test_both_forms(self):
        self.assertEqual(said(ACT), "")
        self.assertEqual(said(ISIT), "")

    def test_a_case(self):
        self.wrong(ACT.replace("late = 2", "late = 5"), "a case is not the old one")
        self.wrong(ISIT.replace("			ped->b = 1;\n", ""), "a case is not the old one")
        self.wrong(ISIT.replace("			ped->b = 1;\n", "			ped->b = 1;\n			break;\n"), "a case is not the old one")
        self.wrong(ACT.replace("		case D:", "		case A:"), "a value has two cases")

    def test_default(self):
        self.wrong(ACT.replace("menu->m_b = 4", "menu->m_b = 5"), "every other value")
        self.wrong(ACT.replace("ActMore(this, option, late, last, count);\n			break;", "ActMore(this, option, late, last, count);\n			return;"), "does more than to call")
        self.wrong(ISIT.replace("			return IsOther(ped, what);", "			ped->b = 1;\n			return IsOther(ped, what);"), "nothing calls IsOther")

    def test_what_follows(self):
        self.wrong(ISIT.replace("	return false;\n}\n\nstatic bool\nIsIt", "	return true;\n}\n\nstatic bool\nIsIt"), "does not end with the same return")
        self.wrong(ACT.replace("last = 3;\n			break", "last = 3;\n			return"), "but the function goes on")
        self.wrong(ACT.replace("	Show();", "	Show(1);"), "something else in the function has changed")

    def test_variables(self):
        self.wrong(ACT.replace("int &last", "int last"), "last could change here")
        self.wrong(ACT.replace("int &late", "int late"), "late may have no value yet")
        self.wrong(ACT.replace("this, option", "this, count"), "another name or type")
        self.wrong(ACT.replace("int count)\n", "float count)\n"), "another name or type")
        self.wrong(ACT.replace(", late, last, count)", ", late, last)").replace("int &last, int count)", "int &last)"), "count is a variable of the function")
        self.wrong(ACT.replace("CMenu *menu", "CPed *menu"), "`this` arrives as something else")

    def test_a_reference(self):
        old = OLD.replace("			late = 2;\n", "			back = false;\n")
        new = ACT.replace("			late = 2;\n", "			back = false;\n").replace("int &late", "bool &back").replace("late, last", "back, last")
        self.assertEqual(said(new, old), "")
        self.wrong(new.replace("bool &back, int &last", "bool back, int &last"), "back could change here", old)

    def test_three_functions(self):
        """The one in the middle only hands `back` on: a copy would lose what the last one writes"""
        old = OLD.replace("			late = 2;\n", "			back = false;\n")
        new = ACT.replace("			late = 2;\n", "			back = false;\n").replace("int &late", "bool &back").replace("late, last", "back, last")
        middle = """static void
ActFirst(CMenu *menu, int option, bool &back, int &last, int count)
{
	switch (option) {
		case B:
			back = true;
			break;
		default:
			ActMore(menu, option, back, last, count);
			break;
	}
}

"""
        new = new.replace("		case B:\n			back = true;\n			break;\n		default:\n			ActMore(this", "		default:\n			ActFirst(this").replace("void\nCMenu::Act", middle + "void\nCMenu::Act")
        self.assertEqual(said(new, old), "")
        self.wrong(new.replace("option, bool &back, int &last, int count)\n{\n	switch (option) {\n		case B", "option, bool back, int &last, int count)\n{\n	switch (option) {\n		case B"), "back could change", old)
        a, b = (t.replace("			back = true;\n", "			Show();\n") for t in (old, new))
        b = b.replace("ActFirst(CMenu *menu, int option, bool &back", "ActFirst(CMenu *menu, int option, bool back").replace("		case B:\n			Show();", "		case B:\n			menu->Show();")
        self.wrong(b, "further on", a)

    def test_members(self):
        self.wrong(ACT.replace("menu->m_b", "m_b"), "m_b is a member")
        self.wrong(ACT.replace("menu->m_b", "menu->count"), "no member")

    def test_a_type_behind_const(self):
        """In `const CVector &at = ...` CVector is no variable, so a case may name it. In `float * const at` the last word is one."""
        front = "	const CVector &at = GetPosition();\n	int count = 0;"
        old = OLD.replace("	int count = 0;", front).replace("m_b = 4;", "{ CVector here(1); Go(here); }")
        new = ACT.replace("	int count = 0;", front).replace("menu->m_b = 4;", "{ CVector here(1); Go(here); }")
        self.assertEqual("", said(new, old))
        for front in ("	float * const limit = g_limit;\n	int count = 0;", "	float const limit = g_limit;\n	int count = 0;", "	const float limit = 3;\n	int count = 0;", "	const tLimit limit(3);\n	int count = 0;",
                      "	float * const limit = g_limit, other;\n	int count = 0;"):
            old = OLD.replace("	int count = 0;", front).replace("m_b = 4;", "Go(limit);")
            new = ACT.replace("	int count = 0;", front).replace("menu->m_b = 4;", "Go(limit);")
            self.assertIn("limit is a variable of the function", said(new, old), front)

    def test_a_static_member(self):
        """`Set(1)` in a member function of CMenu is `CMenu::Set(1)` in the static function"""
        old = OLD.replace("m_b = 4;", "Set(4);")
        new = ACT.replace("menu->m_b = 4;", "CMenu::Set(4);")
        self.assertEqual("", said(new, old))
        for worse, why in (("Set(4);", "stands without its object"), ("CPed::Set(4);", "every other value"), ("CMenu::Show(4);", "every other value"), ("CMenu::Set(5);", "every other value"),
                           ("CMenu::Other(4);", "every other value"), ("::CMenu::Set(4);", "every other value"), ("CPed::CMenu::Set(4);", "every other value"),
                           ("menu->CMenu::Set(4);", "no member"), ("CMenu::Set = 4;", "every other value"), ("&CMenu::Set(4);", "every other value")):
            self.assertIn(why, said(new.replace("CMenu::Set(4);", worse), old), worse)
        # the function itself names the class: the case has to do it, too
        named = old.replace("Set(4);", "CMenu::Set(4);")
        self.assertEqual("", said(new, named))
        self.assertIn("every other value", said(new.replace("CMenu::Set(4);", "menu->Set(4);"), named))
        # `Set` is a variable of the function there
        self.assertNotEqual("", said(new.replace("int count = 0;", "int count = 0;\n	void (*Set)(int) = g_set;"), old.replace("int count = 0;", "int count = 0;\n	void (*Set)(int) = g_set;")))
        for hides in ("tCall Set(g_set);", "tCall *Set = &g_set;", "tList<int> Set(g_set);", "void Set(int);", "tCall &Set(g_set);", "auto Set = g_set;", "void (*Other)(int), (*Set)(int);"):
            self.assertNotEqual("", said(new.replace("int count = 0;", "int count = 0;\n	" + hides), old.replace("int count = 0;", "int count = 0;\n	" + hides)), hides)
        # or a parameter
        self.assertNotEqual("", said(new.replace("bool &back)", "bool &back, tCall Set)"), old.replace("bool &back)", "bool &back, tCall Set)")))
        # a function that belongs to no class has no such short form
        self.assertIn("a case is not the old one", said(ISIT.replace("			ped->b = 1;", "			CPed::Set(1);"), OLD.replace("			ped->b = 1;", "			Set(1);")))

    def test_the_value(self):
        self.wrong(ISIT.replace("switch (what) {\n		case B", "switch (other) {\n		case B"), "looks at another value")
        a, b = OLD.replace("switch (what)", "switch (Next(what))"), ISIT.replace("switch (what)", "switch (Next(what))")
        self.wrong(b, "no plain name or field", a)

    def test_the_rest_of_the_file(self):
        self.wrong(ACT.replace("static int other;", "static int other = 1;"), "something else in the file")
        self.wrong(ACT.replace("static void\nActMore", "void\nActMore"), "is not static")
        self.wrong(ACT.replace("ActMore", "Show"), "was there already")

    def test_conditions(self):
        self.wrong(ACT.replace("#ifdef EXTRA\n		case C:\n#endif\n", "		case C:\n"), "other #if conditions")
        self.wrong(ACT.replace("#ifdef EXTRA\n		case C:\n#endif\n		case D:", "		case C:\n#ifdef EXTRA\n		case D:\n#endif"), "a case is not the old one")
        self.wrong(ACT.replace("static void\nActMore", "#ifdef OTHER\nstatic void\nActMore").replace("}\n\nvoid\nCMenu", "}\n#endif\n\nvoid\nCMenu"), "same #if lines")

    def test_a_new_member_function(self):
        """ActMore as a member of CMenu: the cases stand there as they did"""
        new = ACT.replace("static void\nActMore(CMenu *menu, int option", "void\nCMenu::ActMore(int option").replace("ActMore(this, ", "ActMore(").replace("menu->", "")
        self.assertEqual("", said(new))
        for a, b, why in (("m_b = 4", "m_b = 5", "every other value"), ("void\nCMenu::ActMore", "bool\nCMenu::ActMore", "another type"), ("CMenu::ActMore", "CPed::ActMore", "nothing calls|is not static|does not call"),
                          ("int count)\n{\n	switch", "int count) const\n{\n	switch", "is const"), ("Set(count);", "Set(option);", "not the old one"), ("m_b = 4", "this->m_b = 4", "every other value"),
                          ("int &last, int count)", "int last, int count)", "last could change"), ("int &late", "int late", "no value yet"), ("ActMore(option", "ActMore(this, option", ""),
                          ("CMenu::ActMore", "CMenu::Set", "was there already"), ("			ActMore(option, late, last, count);\n			break;", "			ActMore(option, late, last, count);\n			return;", "more than to call")):
            self.assertIn(a, new)
            worse = said(new.replace(a, b, 1 if a != "CMenu::ActMore" else -1))
            self.assertTrue(worse and any(w in worse for w in why.split("|")), (a, b, worse))
        const = lambda t: t.replace("bool &back)", "bool &back) const")  # noqa: E731
        self.assertIn("is const", said(const(new), const(OLD)))
        self.assertEqual("", said(const(new).replace("int count)\n{\n	switch", "int count) const\n{\n	switch"), const(OLD)))

    def test_a_value_that_a_call_reads(self):
        """`switch (ped->GetKind())`: looked at twice, so the function may only read"""
        a, b = (t.replace("switch (what)", "switch (ped->GetKind())") for t in (OLD, ISIT))
        ask = lambda old, new, pure=("GetKind",): self.answer(old, new, pure)  # noqa: E731
        self.assertEqual("", ask(a, b))
        self.assertIn("only reads", ask(a, b, ()))
        for worse in ("Next()->GetKind()", "ped->GetKind(1)", "ped->GetKind() + 1", "ped->list[0].GetKind()", "ped->GetKind()->GetKind()", "ped->GetKind", "GetKind(ped)", "++ped->GetKind()", "(ped)->GetKind()"):
            old, new = (t.replace("ped->GetKind()", worse) for t in (a, b))
            self.assertEqual(worse == "ped->GetKind", ask(old, new) == "", worse)
        self.assertIn("another value", ask(a, b.replace("ped->GetKind()", "ped->GetOther()", 1), ("GetKind", "GetOther")))
        self.assertIn("begins with something else", ask(a, b.replace("	switch (ped", "	ped->Change();\n	switch (ped", 1)))

    def answer(self, old, new, pure):
        try:
            splitswitch.check_texts(old, new, lambda cls: {"m_a", "m_b", "Set", "Show"}, lambda function, k: function == "Set", pure=lambda f: f in pure)
            return ""
        except splitswitch.Refused as e:
            return str(e)

    def test_goto(self):
        self.wrong(ACT.replace("			last = 3;\n", "			goto out;\n"), "goto", OLD.replace("			last = 3;\n", "			goto out;\n"))


KEPT = ACT.replace("int &late, int &last, int count)\n{\n", "int &late, int count)\n{\n\tstatic int last = 0;\n").replace("late, last, count", "late, count").replace("\tint late;\n\tstatic int last = 0;\n", "\tint late;\n")


class Statics(unittest.TestCase):
    """A static variable goes along with the cases that use it"""
    def setUp(self):
        self.was, splitswitch.STATICS = splitswitch.STATICS, True

    def tearDown(self):
        splitswitch.STATICS = self.was

    def test_off(self):
        self.assertTrue(self.was)  # on since 31 December 2026
        splitswitch.STATICS = False
        self.assertNotEqual(said(KEPT), "")
        self.assertEqual(said(ACT), "")

    def test_it_may_go(self):
        self.assertEqual(said(KEPT), "")
        self.assertEqual(said(ACT), "")
        self.assertEqual(said(KEPT.replace("static int other;", "static int last;"), OLD.replace("static int other;", "static int last;")), "")  # each function has its own
        self.assertEqual(said(KEPT.replace("last = 0;", "last = NONE;"), OLD.replace("last = 0;", "last = NONE;")), "")

    def test_planted_faults(self):
        line = "\tstatic int last = 0;\n"
        for a, b in ((line, "\tint last = 0;\n"), (line, "\tstatic int last = 1;\n"), (line, "\tstatic short last = 0;\n"), (line, ""), (line, "#ifdef EXTRA\n" + line + "#endif\n"), (line, "\tint x = 0;\n" + line), (line, line + "\tint last2 = 0;\n"),
                     ("\t\t\tlast = 3;\n", ""), ("\t\t\tlast = 3;\n", "\t\t\tlast = 2;\n"), ("\tShow();\n", "\tShow();\n\tlast = 0;\n"), ("static int other;", "static int last;"),
                     ("\tShow();\n", "\tShow();\n\tActMore(this, option, late, count);\n")):
            self.assertEqual(KEPT.count(a), 1, a)
            self.assertNotEqual(said(KEPT.replace(a, b)), "", b)

    def test_old_code_that_is_refused(self):
        line = "\tstatic int last = 0;\n"
        for a, b in ((line, "\tstatic int last = Ask();\n"), (line, "\tstatic int last = count;\n"), (line, "\tstatic CThing last = 0;\n"), (line, "#ifdef EXTRA\n" + line + "#endif\n"), ("\tShow();\n", "\tShow();\n\tif (last)\n\t\tShow();\n")):
            new = KEPT.replace(line, b) if a == line else KEPT.replace(a, b)
            self.assertNotEqual(said(new, OLD.replace(a, b)), "", b)


if __name__ == "__main__":
    unittest.main()
