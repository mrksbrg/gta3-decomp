"""Tests of two repairs of logic.py: the index of an element that a reference names, and a start value that nothing reads on its way.

   python -m unittest discover -s tools/refactoring -p "test_latestart.py"
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic  # noqa: E402

F = "src/a.cpp"
OLD = """
void
CMenu::DrawRows(int first)
{
	for(int i = first; i < first + ROWS && i < ALL; ++i){
		COption &option = aScreens[m_nScreen].m_aEntries[i];
		bool off = false;
		if(option.m_nAction == ACTION_LABEL){
			PrintLabel(option.m_aName);
			continue;
		}
		if(option.m_pSelect)
			off = option.m_pSelect->m_bOff;
		else if(option.m_pDynamic)
			option.m_pDynamic->drawFunc(&off, i);
		if(i == ALL - 1)
			break;
		SetColor(off ? GREY : WHITE);
		Print(option.m_aName);
	}
}
"""
NEW = """
static void
ReadState(COption &option, int i, bool &off)
{
	if(option.m_pSelect)
		off = option.m_pSelect->m_bOff;
	else if(option.m_pDynamic)
		option.m_pDynamic->drawFunc(&off, i);
}

void
CMenu::DrawRows(int first)
{
	for(int i = first; i < first + ROWS && i < ALL; ++i){
		COption &option = aScreens[m_nScreen].m_aEntries[i];
		if(option.m_nAction == ACTION_LABEL){
			PrintLabel(option.m_aName);
			continue;
		}
		bool off = false;
		ReadState(option, i, off);
		if(i == ALL - 1)
			break;
		SetColor(off ? GREY : WHITE);
		Print(option.m_aName);
	}
}
"""
ROW = """
static void
DrawRow(int i, int first)
{
	COption &option = aEntries[i];
	Print(option.m_aName, first);
}

void
CMenu::DrawRows(int first)
{
	for(int i = first; i < first + ROWS; ++i)
		DrawRow(i, first);
}
"""
PLAIN = """
void
CMenu::DrawRows(int first)
{
	for(int i = first; i < first + ROWS; ++i){
		COption &option = aEntries[i];
		Print(option.m_aName, first);
	}
}
"""


def said(old, new, more=""):
    return logic.check([F], texts_of={F: (more + old, more + new)})


class LateStart(unittest.TestCase):
    def swap(self, text, *pairs):
        for a, b in pairs:
            self.assertEqual(text.count(a), 1, a)
            text = text.replace(a, b)
        return text

    def test_a_start_value_that_nothing_reads_on_its_way(self):
        self.assertEqual(said(OLD, NEW), [])
        self.assertEqual(said(NEW, OLD), [])

    def test_faults_with_the_start_value(self):
        late, print_it = "\t\tbool off = false;\n", "\t\t\tPrintLabel(option.m_aName);\n"
        for name, old, new in (
                ("another value", OLD, self.swap(NEW, (late, late.replace("false", "true")))),
                ("no value", OLD, self.swap(NEW, (late, "\t\tbool off;\n"))),
                ("read on the way", self.swap(OLD, (print_it, "\t\t\tPrintLabel(off);\n")), self.swap(NEW, (late, ""), ("\t\tCOption &option", late + "\t\tCOption &option"), (print_it, "\t\t\tPrintLabel(true);\n"))),
                ("read behind a continue", self.swap(OLD, (late, ""), ("\tfor(int", "\tbool off = false;\n\tfor(int")), NEW),  # the last row's value is still there
                ("outside of the loop now", OLD, self.swap(NEW, (late, ""), ("\tfor(int", "\tbool off = false;\n\tfor(int"))),
                ("a call as a start value", self.swap(OLD, (late, "\t\tbool off = IsOff();\n")), self.swap(NEW, (late, "\t\tbool off = IsOff();\n"))),
                ("a member as a start value", self.swap(OLD, (late, "\t\tbool off = m_bOff;\n")), self.swap(NEW, (late, "\t\tbool off = m_bOff;\n"))),
                ("static", self.swap(OLD, (late, "\t\tstatic bool off = false;\n")), self.swap(NEW, (late, "\t\tstatic bool off = false;\n"))),
                ("set again, not declared, and the address is kept", self.swap(OLD, (late, "\t\toff = false;\n"), ("\tfor(int", "\tbool off;\n\tfor(int")), self.swap(NEW, (late, "\t\toff = false;\n"), ("\tfor(int", "\tbool off;\n\tfor(int"))),
                ("a label in front of the use", self.swap(OLD, ("\t\tif(option.m_pSelect)", "again:\n\t\tif(option.m_pSelect)"), ("\t\t\tbreak;", "\t\t\tgoto again;")), self.swap(NEW, ("\t\tReadState(", "again:\n\t\tReadState("), ("\t\t\tbreak;", "\t\t\tgoto again;")))):
            self.assertTrue(said(old, new), name)

    def test_how_long_it_lives(self):
        """Something may keep the address of the variable: then nothing may run between its new end and its old one."""
        said = lambda old, new: globals()["said"](old, new, "void\nKeep(CPed *ped, bool &x)\n{\n\tped->m_kept = &x;\n}\n")  # noqa: E731
        old = "\nvoid\nF(CPed *ped)\n{\n\tfor(int i = 0; i < 3; i++){\n\t\tbool go = false;\n\t\tSay(ped);\n\t\tif(ped->m_a){\n\t\t\tUSE;\n\t\t\tif(go) Step(ped);\n\t\t}\n\t}\n\tLast(ped);\n}\n"
        new = "\nstatic void\nMove(CPed *ped)\n{\n\tbool go = false;\n\tif(ped->m_a){\n\t\tUSE;\n\t\tif(go) Step(ped);\n\t}\n}\n" \
              "\nvoid\nF(CPed *ped)\n{\n\tfor(int i = 0; i < 3; i++){\n\t\tSay(ped);\n\t\tMove(ped);\n\t}\n\tLast(ped);\n}\n"
        for use in "ped->m_kept = &go", "go = ped->Is(); ped->m_kept = &go", "go = true; Keep(ped, go)", "Keep(ped, go)", "Keep(&go)", "bool *p = &go; *p = true", "bool &same = go; ped->Use(same)", "ped->Draw(&go, 1)":
            a, b = old.replace("USE", use), new.replace("USE", use)
            self.assertEqual(said(a, b), [], use)
            self.assertEqual(said(b, a), [], use)
            for at in "\t\t}\n\t}\n\tLast", "\t\t\tif(go) Step(ped);\n":  # in the row, behind the block; and inside of the block, behind the helper
                self.assertEqual(old.count(at), 1)
            longer = self.swap(a, ("\t\t}\n\t}\n\tLast", "\t\t}\n\t\tEnd(ped);\n\t}\n\tLast"))
            self.assertTrue(said(longer, self.swap(b, ("\t\tMove(ped);\n", "\t\tMove(ped);\n\t\tEnd(ped);\n"))), "something runs behind the helper: " + use)
            self.assertTrue(said(self.swap(b, ("\t\tMove(ped);\n", "\t\tMove(ped);\n\t\tEnd(ped);\n")), longer), "and the other way round: " + use)
            self.assertTrue(said(longer, self.swap(longer, ("\t\tbool go = false;\n", ""), ("\t\tif(ped->m_a){\n", "\t\t{ bool go = false;\n\t\tif(ped->m_a){\n"), ("\t\tEnd(ped);\n", "\t\t}\n\t\tEnd(ped);\n"))), "brackets of their own: " + use)
            for text in a, b:
                out = self.swap(text, ("\tfor(", "\tbool go = false;\n\tfor(")) if text is a else None
                if out:
                    self.assertTrue(said(self.swap(out, ("\t\tbool go = false;\n", "")), b), "it lived through all rows: " + use)
        # nobody can keep it: then it may live shorter
        a, b = [t.replace("USE", "go = ped->m_b") for t in (old, new)]
        self.assertEqual(said(self.swap(a, ("\t\t}\n\t}\n\tLast", "\t\t}\n\t\tEnd(ped);\n\t}\n\tLast")), self.swap(b, ("\t\tMove(ped);\n", "\t\tMove(ped);\n\t\tEnd(ped);\n"))), [])
        # a lambda that takes all by reference
        a, b = [t.replace("USE", "go = ped->m_b; Later([&]{ Punch(ped); })") for t in (old, new)]
        self.assertTrue(said(self.swap(a, ("\t\t}\n\t}\n\tLast", "\t\t}\n\t\tEnd(ped);\n\t}\n\tLast")), self.swap(b, ("\t\tMove(ped);\n", "\t\tMove(ped);\n\t\tEnd(ped);\n"))))

    def test_read_through_a_pointer(self):
        old = "\nvoid\nF(CPed *ped)\n{\n\tint n = 0;\n\tint *p = &n;\n\tif(ped->bGone)\n\t\tTell(*p);\n\tn = ped->m_n;\n\tTell(n);\n}\n"
        self.assertEqual(said(old, old.replace("Tell(n)", "(Tell)(n)")) != [], True)
        self.assertTrue(said(old, old.replace("\tint n = 0;\n", "\tint n;\n").replace("\tn = ped->m_n;", "\tn = 0;\n\tn = ped->m_n;")))

    def test_a_macro_may_name_it(self):
        old = "\n#define SHOW(x) Tell(x, off)\nvoid\nF(CPed *ped)\n{\n\tbool off = false;\n\tSHOW(ped);\n\tif(ped->bGone)\n\t\toff = true;\n\tTell(ped, off);\n}\n"
        new = "\n#define SHOW(x) Tell(x, off)\nvoid\nF(CPed *ped)\n{\n\tSHOW(ped);\n\tbool off = false;\n\tif(ped->bGone)\n\t\toff = true;\n\tTell(ped, off);\n}\n"
        self.assertTrue(said(old, new))

    def test_the_index_of_a_reference(self):
        self.assertEqual(said(PLAIN, ROW), [])
        for name, old, new in (
                ("another index", PLAIN, self.swap(ROW, ("aEntries[i]", "aEntries[first]"))),
                ("another start", PLAIN, self.swap(ROW, ("int i = first;", "int i = 0;"))),
                ("the index is held", self.swap(PLAIN, ("\t\tCOption &", "\t\tKeep(&i);\n\t\tCOption &"), ("int i = first;", "int i = first, k = first;")),
                 self.swap(ROW, ("\tCOption &", "\tKeep(&i);\n\tCOption &"), ("int i = first;", "int i = first, k = first;")))):
            self.assertTrue(said(old, new), name)

    def test_what_a_reference_may_hold(self):
        def held(text, by_value=True, kind="int"):
            import splits
            t = "void\nF(int n)\n{\n\t%s i = n;\n\tCOption &option = %s;\n\tPrint(option, i);\n}\n" % (kind, text)
            g = splits.functions(t)[0]
            graph = logic.Graph(logic.read(g, g.text), {}, lambda o: o, by_value=by_value)
            return "i" in {x.split("#")[0] for x in graph.kept_places}
        for text, kept in (("aEntries[i]", False), ("aScreens[m_n].m_aEntries[i]", False), ("aEntries[i + 1]", False), ("aEntries[aFirst[i]]", False),
                           ("i", True), ("Find(i)", True), ("aEntries[Find(i)]", True), ("aEntries[*Keep(&i)]", True), ("b ? i : j", True)):
            self.assertEqual(held(text), kept, text)
        self.assertTrue(held("aEntries[i]", by_value=False))
        self.assertTrue(held("aEntries[i]", kind="CIndex"))
        for text, by_reference in (("T& operator[](std::string key)", False), ("T &operator[](int i) const {", False), ("T &operator [] (const int &i)", True), ("T &operator[](\n", True), ("int a[3];", False)):
            self.assertEqual(logic.index_by_reference(text), by_reference, text)

    def test_a_class_with_such_an_operator(self):
        more = "struct CTable { const int *last; COption &operator[](const int &i) { last = &i; return all[i]; } };\n"
        self.assertTrue(said(PLAIN, ROW, more))


if __name__ == "__main__":
    unittest.main()
