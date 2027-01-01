"""A new function inside an #if of its own is read the same way in a .c file as in a .cpp file."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import guard  # noqa: E402
import samewords  # noqa: E402
import trial  # noqa: E402
import wrapped  # noqa: E402

OLD = """static int
Read(int n)
{
#ifdef HOSTFS
	if(n > 4)
		n = Direct(n);
	else
		n = Buffered(n);
#endif
	return n;
}
"""
HELPER = """#ifdef HOSTFS
static int
ReadFromFile(int n)
{
	if(n > 4)
		n = Direct(n);
	else
		n = Buffered(n);
	return n;
}
#endif

"""
NEW = HELPER + OLD.replace("	if(n > 4)\n		n = Direct(n);\n	else\n		n = Buffered(n);\n", "	n = ReadFromFile(n);\n")


class CFiles(unittest.TestCase):
    def test_outside(self):
        for name in ("src/a.c", "src/a.cpp"):
            self.assertEqual([], samewords.outside({name: (OLD, NEW)}), name)
            for wrong in ("#define N 4\n" + NEW, NEW.replace("static int\nReadFrom", "static int gLast;\nstatic int\nReadFrom"), NEW.replace("#endif\n\n", "#else\nint gOther;\n#endif\n\n")):
                self.assertTrue(samewords.outside({name: (OLD, wrong)}), name + wrong[:60])

    def test_others(self):
        for name in ("src/a.c", "src/a.cpp"):
            with mock.patch.object(trial, "texts", lambda f, b, t: (OLD, NEW)):
                self.assertTrue(trial.helper_inside(name, "a", "b"), name)
            with mock.patch.object(trial, "texts", lambda f, b, t: (OLD, OLD)):
                self.assertFalse(trial.helper_inside(name, "a", "b"), name)
            there = name.replace("src/", "src/skel/glfw/")
            self.assertEqual(there, wrapped.needs_the_rule([there], lambda f: (OLD, NEW)))
            self.assertEqual("", wrapped.needs_the_rule([name], lambda f: (OLD, NEW)))

    def test_commits_are_asked(self):
        """gate.py asks for the C file of a commit, too, and hears what the compiler says."""
        def git(*a):
            return "+#ifdef HOSTFS\n" if a[0] == "show" and "src/*.c" in a else "src/a.c\n" if a[0] == "diff" else {"c^:src/a.c": OLD, "c:src/a.c": NEW}.get(a[-1], "") if a[0] == "show" else ""
        with mock.patch.object(guard, "git", git), mock.patch("identical.snapshot", lambda c: c), mock.patch.object(wrapped, "excused", lambda c: False), \
                mock.patch.object(wrapped, "compare", lambda *a: "another code with HOSTFS on"):
            self.assertEqual("src/a.c: another code with HOSTFS on", wrapped.in_commit(mock.Mock(), "c"))


if __name__ == "__main__":
    unittest.main()
