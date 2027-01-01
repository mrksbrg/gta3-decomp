"""Tests of everybranch.with_the_twin (Recipe D: one static helper goes, its twin stays) and of a head whose return type stands in the line above."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import everybranch  # noqa: E402
import replayed  # noqa: E402

TWIN = """static void
DrawPage(CMenu *menu)
{
	switch (menu->m_nScreen) {
		case PAGE_SKIN:
			menu->DrawSetup(menu->m_x, 2);
			break;
		default:
			menu->Draw();
			break;
	}
}

"""
GONE = TWIN.replace("DrawPage", "DrawCurrent").replace("*menu)", "*manager)").replace("menu->", "manager->")
A = "#ifdef PS2_LIKE_MENU\n"
OLD = A + TWIN + "void\nCMenu::DrawAll()\n{\n\tFade(1);\n\tDrawPage(this);\n}\n#else\n" + GONE + "void\nCMenu::DrawAll()\n{\n\tClear(3);\n\tDrawCurrent(this);\n\tFlush();\n}\n#endif\n"
NEW = TWIN + (A + OLD[len(A):]).replace(TWIN, "").replace(GONE, "").replace("DrawCurrent", "DrawPage")


class Twins(unittest.TestCase):
    def ask(self, old, new):
        return everybranch.by_logic({"src/m.cpp": (old, new)}, "HEAD", None)

    def test_a_right_step(self):
        self.assertEqual([], self.ask(OLD, NEW))
        self.assertNotIn("DrawCurrent", NEW)

    def test_both_in_one_build(self):
        one, two = OLD.replace(A, "").replace("#else\n", "").replace("#endif\n", ""), NEW.replace(A, "").replace("#else\n", "").replace("#endif\n", "")
        one, two = [t.replace("::DrawAll()\n{\n\tClear", "::DrawRest()\n{\n\tClear") for t in (one, two)]
        self.assertEqual([], self.ask(one, two))

    def test_planted_in_the_copy_that_goes(self):
        for a, b in (("manager->Draw()", "manager->Drew()"), ("m_x, 2", "m_x, 3"), ("m_x, 2", "m_y, 2"), ("case PAGE_SKIN", "case PAGE_KEYS"), ("(CMenu *manager)", "(CBase *manager)"),
                     ("static void\nDrawCurrent", "static bool\nDrawCurrent"), ("\t\t\tbreak;\n\t\tdefault", "\t\tdefault"), ("{\n\tswitch (manager", "{\n\tstatic int n;\n\tswitch (manager"),
                     ("manager->Draw()", "menu->Draw()"), ("\t}\n}\n\nvoid\nCMenu::DrawAll()\n{\n\tClear", "\t}\n\tFlush();\n}\n\nvoid\nCMenu::DrawAll()\n{\n\tClear")):
            at = OLD.index("#else")
            self.assertIn(a, OLD[at:], a)
            with self.subTest(a + " -> " + b):
                self.assertTrue(self.ask(OLD[:at] + OLD[at:].replace(a, b, 1), NEW))

    def test_planted_in_the_twin(self):
        for a, b in (("menu->Draw()", "menu->Drew()"), ("m_x, 2", "m_x, 3"), ("case PAGE_SKIN", "case PAGE_KEYS")):
            self.assertTrue(self.ask(OLD, NEW.replace(a, b, 1)), a)

    def test_planted_at_the_call(self):
        for a, b in (("\tDrawPage(this);\n\tFlush();", "\tFlush();\n\tDrawPage(this);"), ("\tDrawPage(this);\n\tFlush();", "\tFlush();"), ("\tDrawPage(this);\n\tFlush", "\tDrawPage(other);\n\tFlush"),
                     ("\tDrawPage(this);\n\tFlush();", "\tDrawPage(this);\n\tDrawPage(this);\n\tFlush();")):
            self.assertIn(a, NEW)
            self.assertTrue(self.ask(OLD, NEW.replace(a, b)), b)

    def test_a_static_variable_is_not_shared(self):
        """Two helpers that each count their calls are not one that counts them all"""
        count = lambda t: t.replace("{\n\tswitch", "{\n\tstatic int n = 0;\n\tn++;\n\tswitch")  # noqa: E731
        self.assertTrue(self.ask(count(OLD), count(NEW)))

    def test_more_than_a_call(self):
        """Its address, a macro that names it, or two twins to choose from"""
        keep = lambda old: everybranch.with_the_twin(old, NEW)  # noqa: E731
        one = OLD.replace(A, "").replace("#else\n", "").replace("#endif\n", "")
        self.assertNotIn("DrawCurrent", keep(one))
        for more in ("Draw *d = &DrawCurrent;\n", "Draw *d = DrawCurrent;\n", "#define DRAW(x) DrawCurrent(x)\n", "int n = m.DrawCurrent(1);\n"):
            self.assertEqual(one + more, keep(one + more), more)
        two = NEW + TWIN.replace("DrawPage", "DrawOther")
        self.assertEqual(one, everybranch.with_the_twin(one, two))


class OtherIfs(unittest.TestCase):
    """The question whether a line stands under other #ifs, without the two equal helpers"""

    def ask(self, old, new):
        return replayed.other_ifs(*everybranch.without_twins(old, new))

    def test_a_right_step(self):
        self.assertIn("DrawPage", replayed.other_ifs(OLD, NEW))
        self.assertEqual("", self.ask(OLD, NEW))

    def test_any_other_line_is_still_seen(self):
        self.assertIn("Fade", self.ask(OLD, NEW.replace("\tFade(1);\n", "").replace("\tFlush();\n", "\tFlush();\n\tFade(1);\n")))
        more = "static void\nOther(int a)\n{\n\tGo(a);\n}\n\n"
        self.assertIn("Other", self.ask(OLD.replace(A, A + more), more + NEW))

    def test_a_copy_with_a_fault_is_no_twin(self):
        for a, b in (("m_x, 2", "m_x, 3"), ("(CMenu *manager)", "(CBase *manager)"), ("static void\nDrawCurrent", "static bool\nDrawCurrent")):
            at = OLD.index("#else")
            self.assertIn("DrawPage", self.ask(OLD[:at] + OLD[at:].replace(a, b, 1), NEW), a)


class TypeAbove(unittest.TestCase):
    def heads(self, text):
        return [(f.name, f.start, f.text.split("\n")[0]) for f in cppscan.functions(text)]

    def test_it_belongs_to_the_function(self):
        for kind in ("CVector", "const CVector &", "static CPed *", "unsigned int", "std::vector<int>"):
            self.assertEqual([("Find", 2, kind)], self.heads("\n%s\nFind(int a) {\n\treturn a;\n}\n" % kind), kind)
        self.assertEqual([("CPed::Find", 1, "CVector")], self.heads("CVector\nCPed::Find(int a) {\n\treturn a;\n}\n"))

    def test_what_does_not(self):
        for above in ("int a;", "}", "#endif", "public:", "\tint a", "", "FOO(3)", "int a[2] =", "// CVector", "a, b,"):
            self.assertEqual("Find(int a) {", self.heads("%s\nFind(int a) {\n\treturn a;\n}\n" % above)[-1][2], above)
        self.assertEqual("int Find(int a) {", self.heads("CVector\nint Find(int a) {\n\treturn a;\n}\n")[0][2])


if __name__ == "__main__":
    unittest.main()
