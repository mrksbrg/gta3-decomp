"""A function of a split-off file of which no line is as it was in the original (splits.py, was_known)"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import splits  # noqa: E402
from unittest import mock  # noqa: E402

SOURCE = "int\nCFoo::Half(int a)\n{\n\treturn a / 2;\n}\n\nvoid\nCFoo::Go()\n{\n\tRun(Half(4));\n}\n"
MOVED = "int\nCFoo::Half(int a)\n{\n\treturn a / 2;\n}\n"
ANEW = "int32 CFoo::Half(int32 a) {\n\treturn Part(a, 2);\n}\n"


def ask(texts, before=ANEW, rows=None, original=SOURCE):
    """mapping() where git knows these versions of src/FooHalf.cpp, the newest first"""
    def git(*a):
        if a[0] == "log":
            return "\n".join("c%d" % i for i in range(len(texts))) if a[-1] == "src/FooHalf.cpp" else ""
        commit, rel = a[1].split(":")
        return texts[int(commit[1:])] if rel == "src/FooHalf.cpp" else original
    rows = {"src/FooHalf.cpp": {"original": "src/Foo.cpp", "before": "b0"}} if rows is None else rows
    with mock.patch.object(splits.guard, "git", git), mock.patch.object(splits, "load", lambda tip=None: rows):
        return splits.mapping("src/FooHalf.cpp", before, SOURCE)


class Rewritten(unittest.TestCase):
    def test_its_commits_show_it(self):
        self.assertEqual({n for n in ask([ANEW, MOVED]) if n < 3}, set())  # nothing of it has a place in the original

    def test_nobody_knows_it(self):
        other = "int32 CFoo::Half(int32 a) {\n\treturn Part(a, 3);\n}\n"
        with self.assertRaises(splits.Unmatched):
            ask([ANEW, other], original="void\nCFoo::Go()\n{\n}\n")
        with self.assertRaises(splits.Unmatched):
            ask([ANEW, MOVED], rows={})  # not in the list of splits
        with self.assertRaises(splits.Unmatched):
            ask([ANEW, MOVED.replace("Half", "Third")], original=SOURCE.replace("Half", "Third"))  # the lines were those of another function

    def test_only_the_same_name_or_a_bracket(self):
        with self.assertRaises(splits.Unmatched):
            ask([ANEW, "int\nCFoo::Half(int a)\n{\n\treturn Part(a, 2);\n}\n"])

    def test_a_new_function_under_an_old_name(self):
        with self.assertRaises(splits.Unmatched):
            ask([ANEW, ANEW])  # the original still has its own, this one came later and never had its lines

    def test_rewritten_before_the_split(self):
        between = SOURCE.replace("return a / 2;", "return a / 2;\n\tDone(a);")
        self.assertTrue(ask([ANEW, "int\nCFoo::Half(int a)\n{\n\tDone(a);\n}\n"], original=between) is not None)

    def test_its_head_shows_nothing(self):
        for head in ("int\nCFoo::Half(int a)\n{\n", "int\nCFoo::Half(int a) {\n"):
            with self.assertRaises(splits.Unmatched):
                ask([], head + "\treturn Other(a);\n}\n")
            self.assertIn(4 if "\n{" in head else 3, ask([], head + "\treturn a / 2;\n}\n"))

    def test_rewritten_in_the_original_first(self):
        self.assertIsNotNone(ask([ANEW, ANEW], original=SOURCE.replace(MOVED, ANEW)))

    def test_it_can_be_off(self):
        with mock.patch.object(splits, "REWRITTEN", False), self.assertRaises(splits.Unmatched):
            ask([ANEW, MOVED])


if __name__ == "__main__":
    unittest.main()
