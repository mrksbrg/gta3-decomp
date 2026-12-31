"""Tests of taken.py where both ways of an #if open the same loop, one of them behind a line of its own (CMenuManager::Draw)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import cppscan  # noqa: E402
import logic  # noqa: E402
import taken  # noqa: E402

F = "src/a.cpp"
LOOP = """#ifdef PAGES
	int first = more ? m_nFirst : 0;
	for (int i = first; i < first + 12; ++i) {
#else
	for (int i = 0; i < 12; ++i) {
#endif
"""
OLD = """
void
Draw(CMenu *menu, bool more)
{
""" + LOOP + """		float left = menu->Left(i);
		float right = menu->Right(i);
		float y = i * 10.0f;
		Print(left, y);
		Print(right, y);
	}
}

void
After(CMenu *menu)
{
	menu->Go();
}
"""
STRUCT = """
struct Row
{
	float left;
	float right;
	float y;
};

static void
PrintRow(const Row &row)
{
	Print(row.left, row.y);
	Print(row.right, row.y);
}
"""
NEW = STRUCT + OLD.replace("		Print(left, y);\n		Print(right, y);\n", "		PrintRow({ left, right, y });\n")


def ask(new, old=OLD):
    """taken.py for the whole text, then logic.py for each way to choose the #if lines, as own.py asks them"""
    out = taken.problems("V", {F: (old, new)})
    for pages in (True, False) if not out else ():
        out = out or logic.check([F], texts_of={F: tuple(commandtable.chosen(t, {c: pages for c in commandtable.conditions(t)}) for t in (old, new))}, structs=True)
    return out


class TwoHeads(unittest.TestCase):
    def test_a_line_in_front_of_the_loop(self):
        self.assertIn("PrintRow({", NEW)
        self.assertEqual(ask(NEW), [])

    def test_planted(self):
        for a, b in (("{ left, right, y }", "{ right, left, y }"), ("{ left, right, y }", "{ left, right, left }"), ("Print(row.right, row.y)", "Print(row.left, row.y)"),
                     ("	Print(row.right, row.y);\n", ""), ("i = first;", "i = 0;"), ("i = 0; i < 12", "i = 1; i < 12"), ("m_nFirst : 0", "m_nFirst : 1"), ("menu->Right(i)", "menu->Left(i)"),
                     ("const Row &row", "Row &row"), ("menu->Go()", "menu->Stop()"), ("i * 10.0f", "i * 11.0f")):
            self.assertIn(a, NEW)
            self.assertNotEqual(ask(NEW.replace(a, b, 1)), [], (a, b))

    def test_only_the_same_loop_is_opened_once(self):
        count = lambda t: taken.seen_as(t).count("{") - taken.seen_as(t).count("}")  # noqa: E731
        self.assertEqual(count(OLD), 0)
        self.assertEqual(len(taken.seen_as(OLD)), len(cppscan.blank(OLD)))
        for a, b in (("	for (int i = 0;", "	while (int i = 0;"), ("#else\n", "	}\n#else\n"), ("	int first = more ? m_nFirst : 0;\n", "	{ int first = 0;\n"), ("#else\n", "#else\n#ifdef Q\n#endif\n")):
            self.assertIn(a, OLD)
            other = OLD.replace(a, b, 1)
            self.assertEqual(taken.seen_as(other), cppscan.blank(other), b)


if __name__ == "__main__":
    unittest.main()
