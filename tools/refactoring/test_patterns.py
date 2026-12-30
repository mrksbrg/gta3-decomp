"""Patterns for git: it has to find the same on every computer. git on a Mac takes `\\s`, `\\b`, `\\w` and `\\d` for the letters s, b, w and d."""
import ast
import glob
import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import guard  # noqa: E402
import replayed  # noqa: E402
import splits  # noqa: E402


def patterns(text):
    """[(line, a text that a call with "grep" among its arguments holds)]"""
    out = []
    for call in ast.walk(ast.parse(text)):
        if isinstance(call, (ast.Call, ast.List)):
            parts = call.args if isinstance(call, ast.Call) else call.elts
            if any(isinstance(a, ast.Str) and a.s == "grep" for a in parts):
                out += [(s.lineno, s.s) for a in parts for s in ast.walk(a) if isinstance(s, ast.Str)]
    return out


class Patterns(unittest.TestCase):
    def test_every_computer_reads_them_alike(self):
        seen = 0
        for f in glob.glob(os.path.join(HERE, "*.py")):
            with open(f, encoding="utf-8") as h:
                found = patterns(h.read())
            seen += len(found)
            for line, s in found:
                self.assertIsNone(re.search(r"\\[sSbBwWdD]", s), "%s:%d %s" % (os.path.basename(f), line, s))
        self.assertGreater(seen, 40)

    def test_the_search_notices_one(self):
        self.assertEqual([s for _, s in patterns('guard.git("grep", "-E", r"^\\s*enum %s" % n)') if "\\s" in s], [r"^\s*enum %s"])

    def test_they_find_what_is_there(self):
        self.assertTrue(replayed.is_enum("eWeaponType", "HEAD"))
        self.assertFalse(replayed.is_enum("eWeaponTyp", "HEAD"))  # only the beginning of a name
        self.assertFalse(replayed.is_enum("CVector", "HEAD"))
        self.assertTrue(splits.class_text("CPad"))
        self.assertFalse(splits.class_text("CPa"))
        self.assertIsNotNone(guard.git("rev-parse", "HEAD"))


if __name__ == "__main__":
    unittest.main()
