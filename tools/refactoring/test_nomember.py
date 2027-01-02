"""nomember.py: a name behind `->` that is a member of no class"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import guard  # noqa: E402
import nomember  # noqa: E402

HEADER = "class CCard\n{\npublic:\n\tint32 nError;\n\tstruct tTable\n\t{\n\t\tint32 size;\n\t} table[3];\n\tint32 CreateIcons(int32 id, char *icon_one);\n\tbool IsFull(void) { return Free(nMin) < 5; }\n};\n"
OLD = "extern char icon_one[16];\n\nvoid\nCCard::Make(void)\n{\n\tPut(icon_one, nError);\n}\n"
NEW = "extern char icon_one[16];\n\nstatic void\nPutIcon(CCard *card)\n{\n\tPut(%s, card->nError);\n}\n\nvoid\nCCard::Make(void)\n{\n\tPutIcon(this);\n}\n"


class NoMember(unittest.TestCase):
    def test_members(self):
        names = {"nError", "size", "table", "CreateIcons", "icon_one", "IsFull", "id", "nMin"}
        self.assertEqual(nomember.members(HEADER, names), {"nError", "size", "table", "CreateIcons", "IsFull"})
        self.assertEqual(nomember.members("struct A { int a; };\nint icon_one;\nvoid F(struct A *p) { icon_one = 1; }\n", {"a", "icon_one"}), {"a"})
        self.assertEqual(nomember.members(HEADER.replace("\n", "\r\n").replace("int32 nError;", "// nError"), {"nError"}), set())

    def test_a_pointer_to_a_function(self):
        text = "struct A {\n\tvoid (*cheat)();\n\tvoid (A::*run)(int n);\n\tvoid Set(void (*later)(int));\n};\n"
        self.assertEqual(nomember.members(text, {"cheat", "run", "later", "n"}), {"cheat", "run"})

    def test_behind(self):
        self.assertEqual(set(nomember.behind('#include "Card.h"\nx = 1.f + 2.0f + a.b + c[1].d + e()->f + v1.g + F(...); // h->i\ns = "j.k";\n')), {"b", "d", "f", "g"})

    def ask(self, new, old=OLD):
        def git(*a):
            if a[0] == "grep":
                return "HEAD:src/Card.h\n" if a[1] == "-lwE" else ""
            return HEADER
        with mock.patch.object(guard, "git", git):
            return nomember.of_step({"src/Card.cpp": (old, new)})

    def test_a_global_becomes_a_member(self):
        self.assertEqual(self.ask(NEW % "icon_one"), [])
        found = self.ask(NEW % "card->icon_one")
        self.assertEqual(len(found), 1)
        self.assertIn("`icon_one`", found[0])
        self.assertTrue(self.ask(NEW % "(*card).icon_one"))

    def test_a_new_struct(self):
        new = "struct tIcon\n{\n\tchar *icon_one;\n};\n\n" + NEW % "icon.icon_one"
        self.assertEqual(self.ask(new), [])

    def test_what_was_there(self):
        self.assertEqual(self.ask((NEW % "lib->field").replace("Put(", "Get("), OLD + "void F(Lib *lib)\n{\n\tPut(lib->field);\n}\n"), [])


if __name__ == "__main__":
    unittest.main()
