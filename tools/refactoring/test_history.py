"""Tests in small repositories of their own: guard.ancestry() against git, and splits.reading().

    python -m unittest discover -s tools/refactoring -p "test_history.py"
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import classes  # noqa: E402
import guard  # noqa: E402
import packed  # noqa: E402
import splits  # noqa: E402


class History(unittest.TestCase):
    def setUp(self):
        self.dir, self.old = tempfile.mkdtemp(), guard.REPO
        guard.REPO = self.dir
        self.git("init", "-q")
        self.git("config", "user.name", "t")
        self.git("config", "user.email", "t@example.com")
        self.git("config", "core.autocrlf", "false")

    def tearDown(self):
        guard.REPO = self.old
        for cache in splits.LOOKED_UP:
            cache.cache_clear()
        shutil.rmtree(self.dir, ignore_errors=True)

    def git(self, *a):
        return subprocess.run(["git"] + list(a), cwd=self.dir, check=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, universal_newlines=True).stdout.strip()

    def commit(self, name, text, message="x"):
        path = os.path.join(self.dir, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", newline="\n") as f:
            f.write(text)
        self.git("add", "-A")
        self.git("commit", "-q", "-m", message)
        return self.git("rev-parse", "HEAD")

    def test_ancestry(self):
        """Two branches from one commit, joined, and one that was not"""
        first = self.commit("src/a.cpp", "1\n")
        left = self.commit("src/a.cpp", "2\n")
        self.git("checkout", "-q", "-b", "other", first)
        right = self.commit("src/b.cpp", "3\n")
        self.git("merge", "-q", "--no-ff", "-m", "both", left)
        both = self.git("rev-parse", "HEAD")
        last = self.commit("src/b.cpp", "4\n")
        self.git("checkout", "-q", "-b", "alone", left)
        alone = self.commit("src/c.cpp", "5\n")
        known = [first, left, right, both, last, alone]
        before = guard.ancestry([last, alone])
        for a in known:
            for b in known:
                said = subprocess.run(["git", "merge-base", "--is-ancestor", a, b], cwd=self.dir).returncode == 0
                self.assertEqual(before(a, b), said, (known.index(a), known.index(b)))
        self.assertFalse(before("0" * 40, last))
        self.assertFalse(guard.ancestry([])(first, last))
        self.assertFalse(guard.ancestry([left])(right, both))  # not in that history

    def test_a_revert_of_a_step_on_another_branch(self):
        """The named commit is no ancestor: the step with that title in this history is meant, not one that came with a merge later"""
        first = self.commit("src/a.cpp", "one\ntwo\n")
        step = self.commit("src/a.cpp", "one\nnew\ntwo\n", "refactor(a): simplify f")
        undone = self.commit("src/a.cpp", "one\ntwo\n", 'Revert "refactor(a): simplify f"\n\nThis reverts commit %s.' % ("4a" * 20))
        self.assertEqual(guard.reverted("HEAD"), {"4a" * 20, step})
        self.assertEqual(guard.reverted(first + ".." + undone), {"4a" * 20, step})

    def test_reading(self):
        """A round stands in a folder with an older version"""
        old = self.commit("src/a.h", "struct Area\n{\n\tint x1;\n};\nclass CBox { float GetSize(void) { return m_s; } };\n")
        new = self.commit("src/a.h", "struct Area\n{\n\tfloat x1;\n};\nstruct More\n{\n\tfloat y;\n};\nclass CBox { float GetSize(void) { return ++m_s; } };\n")
        self.git("checkout", "-q", old)
        kind = lambda: classes.of_value("area.x1", "void f(const Area &area)\n{\n}\n")  # noqa: E731
        self.assertEqual((kind(), packed.plain_getter("GetSize"), splits.class_text("More"), len(splits.grep("More"))), ("int", True, (), 0))
        with splits.reading(new):
            self.assertEqual((kind(), packed.plain_getter("GetSize"), len(splits.class_text("More")), len(splits.grep("More"))), ("float", False, 1, 1))
            with splits.reading(old):
                self.assertEqual((kind(), splits.class_text("More")), ("int", ()))
            self.assertEqual(kind(), "float")
        self.assertEqual((kind(), packed.plain_getter("GetSize"), splits.READ_AT), ("int", True, None))


if __name__ == "__main__":
    unittest.main()
