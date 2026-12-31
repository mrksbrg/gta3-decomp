"""Tests of argmap.py with an #if between the arguments of a call, as in CarCtrlPath.cpp."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402

HEAD = "class CPath\n{\npublic:\n\tvoid Search(uint8 type, CVector start, int32 node, CVector target, float limit, int32 last);\n};\n"
BODY = "void\nCPath::Search(uint8 type, CVector start, int32 node, CVector target, float limit, int32 last)\n{\n\tGo(type, start, node, target, limit, last);\n}\n"
CALLS = """void
Follow(int n)
{
	if (n){
		ThePaths.Search(0, gPos, n,
#ifdef FIX_BUG
			CVector(gX, gY, gZ),
#else
			CVector(gX, gY, 0.0f),
#endif
			999.0f, n + 1);
	}else
		ThePaths.Search(0, gPos, -1, gTarget, 50.0f, -1);
#ifdef MORE
	Show();
#endif
}
"""
STRUCT = "struct Way\n{\n\tCVector start;\n\tint32 node;\n\tCVector target;\n\tfloat limit;\n\tint32 last;\n};\n\n"
OLD = {"src/p.h": HEAD, "src/p.cpp": BODY, "src/c.cpp": CALLS}
NEW = {"src/p.h": STRUCT + HEAD.replace("CVector start, int32 node, CVector target, float limit, int32 last", "const Way &way"),
       "src/p.cpp": BODY.replace("CVector start, int32 node, CVector target, float limit, int32 last", "const Way &way").replace("start, node, target, limit, last", "way.start, way.node, way.target, way.limit, way.last"),
       "src/c.cpp": CALLS.replace("Search(0, ", "Search(0, { ").replace("n + 1)", "n + 1 })").replace("50.0f, -1)", "50.0f, -1 })")}


def ask(new=None, old=None):
    return argmap.compare(dict(OLD, **(old or {})), dict(NEW, **(new or {})), {}, mock.Mock(bodies={}))[0]


class ArgumentIf(unittest.TestCase):
    def wrong(self, a, b, count=1):
        text = NEW["src/c.cpp"]
        self.assertGreaterEqual(text.count(a), count, a)
        self.assertNotEqual(ask({"src/c.cpp": text.replace(a, b)}), [], (a, b))

    def test_the_form(self):
        self.assertEqual(ask(), [])
        self.assertNotEqual(argmap.compare_one(OLD, NEW, {}, mock.Mock(bodies={}), lambda name, var: False)[0], [], "it needs the new reading")

    def test_planted(self):
        for a, b in (("gX, gY, gZ", "gX, gY, 0.0f"), ("gX, gY, 0.0f", "gX, gY, gZ"), ("#ifdef FIX_BUG", "#ifndef FIX_BUG"), ("#ifdef FIX_BUG", "#ifdef FIX_BUGS"), ("{ gPos, n,", "{ gPos, n + 1,"),
                     ("999.0f, n + 1", "n + 1, 999.0f"), ("999.0f", "99.0f"), ("50.0f", "999.0f"), ("gTarget", "gPos"), ("#ifdef MORE", "#ifndef MORE"), ("Show();", "Hide();"),
                     ("#else\n			CVector(gX, gY, 0.0f),\n", ""), ("#else\n", "#elif defined FIX_MORE\n"), ("Search(0, { gPos, -1, gTarget, 50.0f, -1 })", "Search(0, gPos, -1, gTarget, 50.0f, -1)")):
            self.wrong(a, b)

    def test_only_one_branch_is_wrong(self):
        for a, b in (("			CVector(gX, gY, gZ),\n", "			CVector(gX, gY, gZ), 999.0f,\n"), ("			CVector(gX, gY, 0.0f),\n", "			CVector(gX, gY, 0.0f)\n"), ("			CVector(gX, gY, 0.0f),\n", "")):
            self.wrong(a, b)

    def test_what_it_cannot_take_apart(self):
        inner = lambda t: t.replace("			CVector(gX, gY, gZ),\n", "#ifdef DEEP\n			CVector(gX, gY, gZ),\n#else\n			gPos,\n#endif\n")  # noqa: E731
        self.assertIn("an #if in an #if", " ".join(ask({"src/c.cpp": inner(NEW["src/c.cpp"])}, {"src/c.cpp": inner(CALLS)})))
        shut = lambda t: t.replace("			CVector(gX, gY, 0.0f),\n#endif\n			999.0f, n + 1", "			gPos, 1.0f, 2);\n		Go(gPos,\n#endif\n			999.0f, n + 1")  # noqa: E731
        self.assertNotEqual(ask({"src/c.cpp": shut(NEW["src/c.cpp"])}, {"src/c.cpp": shut(CALLS)}), [])

    def test_lines_keep_their_numbers(self):
        for on in (True, False):
            one = argmap.in_one_way(CALLS, {"defined FIX_BUG": on})
            self.assertEqual(one.count("\n"), CALLS.count("\n"))
            self.assertEqual("gZ" in one, on)
            self.assertIn("#ifdef MORE", one)
        self.assertEqual(len(argmap.between_arguments(CALLS)), 1)


if __name__ == "__main__":
    unittest.main()
