"""Tests of early.py: an argument that the new function puts into an ordinary variable is safe there, as in GetNextFileOnCd"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import everybranch  # noqa: E402

HEAD = "static void\nFirst(int id, int &first)\n{\n\tif(id < first)\n\t\tfirst = id;\n}\n\n"
LOOP = "int\nFind(Info *p)\n{\n\tint id;\n\tint first = -1;\n\tint next = -1;\n\n\tfor(; p; p = p->next){\n\t\tid = p - aInfo;\n\t\tif(Skip(id))\n\t\t\tcontinue;\n%s\t\tid++;\n\t}\n\tWrap(next, first);\n\treturn next;\n}\n"
OLD = HEAD + LOOP % "\t\tFirst(id, first);\n\t\tif(IsNext(id, next)){\n\t\t\tnext = id;\n\t\t}\n"
NOTE = "static void\nNote(int id, int &first, int &next)\n{\n\tFirst(id, first);\n\tif(IsNext(id, next)){\n\t\tnext = id;\n\t}\n}\n\n"
NEW = HEAD + NOTE + LOOP % "\t\tNote(id, first, next);\n"


def ask(new, old=OLD):
    return everybranch.by_logic({"src/a.cpp": (old, new)}, "HEAD", None)


class KeptValue(unittest.TestCase):
    def test_a_right_step(self):
        self.assertEqual([], ask(NEW))

    def test_planted(self):
        for a, b in (("\t\tnext = id;\n\t}\n}", "\t\tnext = first;\n\t}\n}"), ("\t\tNote(id, first, next);\n\t\tid++;", "\t\tid++;\n\t\tNote(id, first, next);"), ("\t\tNote(id, first, next);", "\t\tNote(id, next, first);"),
                     ("Note(int id, int &first, int &next)", "Note(int id, int &first, int next)"), ("Note(int id,", "Note(int &id,"), ("\tif(IsNext(id, next)){\n\t\tnext = id;\n\t}\n}", "\tid++;\n\tif(IsNext(id, next)){\n\t\tnext = id;\n\t}\n}"),
                     ("\t\tnext = id;\n\t}\n}", "\t\tid++;\n\t\tnext = id;\n\t}\n}"), ("\t\tnext = id;\n\t}\n}", "\t\tnext = id + 1;\n\t}\n}"), ("Note(id, first, next)", "Note(id + 1, first, next)")):
            with self.subTest(a=a, b=b):
                self.assertEqual(1, NEW.count(a))
                if b != "Note(int &id,":  # the helper never writes to it, so that one is right
                    self.assertTrue(ask(NEW.replace(a, b)))

    def test_a_value_from_before_the_change(self):
        """The old text reads the variable itself after it has changed, the new one what was kept in front of it"""
        keep = HEAD + "static void\nKeep(int id, int &kept)\n{\n\tkept = id;\n}\n\n"
        old = HEAD + "void\nGo(int id, int n)\n{\n\tint kept;\n\tkept = id;\n\tid = n;\n\tUse(%s);\n}\n"
        new = keep + "void\nGo(int id, int n)\n{\n\tint kept;\n\tKeep(id, kept);\n\tid = n;\n\tUse(%s);\n}\n"
        self.assertEqual([], ask(new % "kept", old % "kept"))
        self.assertEqual([], ask(new % "id", old % "id"))
        self.assertTrue(ask(new % "kept", old % "id"))
        self.assertTrue(ask(new % "id", old % "kept"))

    def test_a_change_inside_the_new_function(self):
        """`id` changes behind the back of the parameter that holds it"""
        for body, right in (("\tnext = id;\n\tother = 0;\n", True), ("\tother = 0;\n\tnext = id;\n", False)):
            old = "void\nGo(int id, int next)\n{\n%s\tUse(id, next);\n}\n" % body.replace("other", "id")
            new = "static void\nSet(int id, int &other, int &next)\n{\n%s}\n\nvoid\nGo(int id, int next)\n{\n\tSet(id, id, next);\n\tUse(id, next);\n}\n" % body
            with self.subTest(body=body):
                self.assertEqual(right, not ask(new, old))

    def test_what_is_no_local_variable(self):
        """A member or a global that is read at the call, and written by something in between"""
        for name in ("gId", "p->id", "aId[n]"):
            old = "void\nGo(Info *p, int n)\n{\n\tint kept;\n\tChange();\n\tkept = %s;\n\tUse(kept);\n}\n" % name
            new = "static void\nSet(int id, int &kept)\n{\n\tChange();\n\tkept = id;\n}\n\nvoid\nGo(Info *p, int n)\n{\n\tint kept;\n\tSet(%s, kept);\n\tUse(kept);\n}\n" % name
            self.assertTrue(ask(new, old), name)


if __name__ == "__main__":
    unittest.main()
