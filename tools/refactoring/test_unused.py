"""Tests of unused.py: python -m unittest test_unused. No game, no compiler."""

import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import leftout  # noqa: E402
import replayed  # noqa: E402
import splits  # noqa: E402
import unproven  # noqa: E402
import unused  # noqa: E402


class Unused(unittest.TestCase):
    TEXT = "int far;\n\nvoid\nF(int a)\n{\n%s\tMove(a);\n#ifdef OFF\n%s#endif\n}\n\nvoid\nG(void)\n{\n\tint far = 1;\n\tMove(far);\n}\n"

    def ask(self, line, other=""):
        return unused.removed(self.TEXT % (line, other), self.TEXT % ("", other))

    def test_taken_out(self):
        for line in ("\tfloat far;\n", "\tfloat far; // the distance\n", "\tuint8 far = a * 2;\n", "\tCPed *far = nil;\n", "\tconst float far = m_x;\n", "\tbool far = a == 1;\n"):
            self.assertEqual([("F", "far")], self.ask(line), line)

    def test_refused(self):
        for line in ("\tfloat far = Next(a);\n", "\tint far = a++;\n", "\tint far = (a = 2);\n", "\tint far = a = 2;\n", "\tCVector far;\n", "\tStop(a);\n", "\ta = 2;\n", "\tstatic int far;\n", "\treturn a;\n",
                     "\tint far, near;\n", "\tint far = 1; Stop(a);\n", "\tfloat far;\n\tStop(a);\n", "\tdelete far;\n"):
            self.assertEqual([], self.ask(line), line)

    def test_used_with_another_setting(self):
        """`vol` in cAudioManager::ProcessActiveQueues"""
        self.assertEqual([], self.ask("\tuint8 far;\n", "\tfar = a;\n"))

    def test_only_this_and_nothing_else(self):
        old = self.TEXT % ("\tfloat far;\n", "")
        new = self.TEXT % ("", "")
        self.assertEqual([], unused.removed(old, new.replace("Move(a)", "Move(-a)")))
        self.assertEqual([], unused.removed(old, new + "int x;\n"))
        self.assertEqual([], unused.removed(new, new))
        self.assertEqual([], unused.removed(new, new.replace("int far;\n\nvoid\nF", "\nvoid\nF")))  # not a local one

    def test_only_the_same_code_proves_it(self):
        old, new = self.TEXT % ("\tfloat far;\n", ""), self.TEXT % ("", "")
        with mock.patch.object(replayed, "show", lambda c, f: old), mock.patch.object(splits, "text_of", lambda f, t: new), mock.patch.object(leftout, "of", lambda *a: []):
            self.assertEqual(1, len(unused.of(["src/a.cpp"], "old", "new")))
            self.assertEqual([], unused.of(["src/a.cpp", "src/a.h"], "old", "new"))
            import identical
            import unplayed
            with mock.patch.object(identical, "other_home", lambda *a: ""), mock.patch.object(unplayed, "of", lambda *a: []):
                for later in (False, True):
                    self.assertIn(unused.SAID, unproven.judge(["src/a.cpp"], "old", "new", later=later)[0][0])


if __name__ == "__main__":
    unittest.main()
