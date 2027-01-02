"""Rules that wait for the owner: off in the files, and what they would take if they were on"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import filetable  # noqa: E402
import groupfirst  # noqa: E402
import unset  # noqa: E402

TABLE = '\tchar *files[] =\n\t{\n\t\t"A.IMG",\n#ifdef GTA_PAL\n\t\t"B.GXT",\n#else\n\t\t"C.GXT",\n#endif\n\t\t"D.DAT"\n\t};\n'
REST = "\tfor(int i = 0; i < ARRAY_SIZE(files); i++)\n\t\tGo(i);\n}\n"
HEAD = "static void\nRegister(void)\n{\n"
OLD = '#include "common.h"\n\n' + HEAD + TABLE + "\n" + REST
NEW = '#include "common.h"\n\n' + TABLE.replace("\n\t", "\n")[1:].replace("char", "static char", 1) + "\n" + HEAD + "\n" + REST


class LocalTable(unittest.TestCase):
    def go(self, a, b):
        return filetable.check({"src/core/Disc.cpp": (a, b)}, None, lambda name, tip=None: {}, lambda *x: "")[0][1]

    def test_off(self):
        self.assertTrue(filetable.LOCAL)
        with mock.patch.object(filetable, "LOCAL", False):
            self.assertTrue(self.go(OLD, NEW))

    def test_on(self):
        with mock.patch.object(filetable, "LOCAL", True):
            self.assertEqual(self.go(OLD, NEW), "")
            for a, b in (("A.IMG", "X.IMG"), ("static char", "char"), ("static char", "static const char"), ("static char", "static int"), ("#ifdef", "#ifndef"), ('\t"D.DAT"\n', "")):
                self.assertIn(a, NEW)
                self.assertTrue(self.go(OLD, NEW.replace(a, b, 1)), a)

    def test_nothing_may_write_it(self):
        with mock.patch.object(filetable, "LOCAL", True):
            for line, fine in (("files[i] = 0;", False), ("files[0]++;", False), ("Use(files);", False), ("char **p = files;", False), ("Use(&files[0]);", False), ("Use(files[i]);", False), ("char *p = files[i];", True)):
                a, b = [t.replace("\t\tGo(i);", "\t{\n\t\t%s\n\t}" % line) for t in (OLD, NEW)]
                self.assertEqual(self.go(a, b) == "", fine, line)

    def test_a_constant_one_as_before(self):
        a, b = OLD.replace("char *files", "static const char *files"), NEW.replace("static char", "static const char")
        for on in (False, True):
            with mock.patch.object(filetable, "LOCAL", on):
                self.assertEqual(self.go(a, b), "")


class Cast(unittest.TestCase):
    def other(self, line):
        return unset.has_another_name("{ int a; %s }" % line, "a")

    def test_it(self):
        fine = ("Read(f, (char*)&a, 5);", "Read((char *)&a);", "if(strncmp((char*)&a, T, 4) != 0) b = 1;", "memcpy(d, (const char*)&a, 4);")
        self.assertTrue(unset.CAST)
        with mock.patch.object(unset, "CAST", False):
            for line in fine:
                self.assertTrue(self.other(line), line)
        with mock.patch.object(unset, "CAST", True):
            for line in fine:
                self.assertFalse(self.other(line), line)
            for line in ("p = (char*)&a;", "int *p = (int*)&a;", "Place p((char*)&a);", "return (char*)&a;", "p = Find((char*)&a);", "Find((char*)&a + 1);", "Find(b ? (char*)&a : 0);", "Find((char*)(int*)&a);", "q = { (char*)&a };"):
                self.assertTrue(self.other(line), line)


class Reader(unittest.TestCase):
    def test_who_reads(self):
        import unproven
        self.assertEqual(len(unproven.to_read("DD", "same")), 1)
        self.assertEqual(unproven.to_read("GG", "same"), [])
        self.assertEqual(unproven.to_read("EE", "fine; to read: Foo() stands between; x"), ["Foo() stands between"])


class Group(unittest.TestCase):
    def test_on(self):
        self.assertTrue(groupfirst.MORE)
        self.assertEqual(len(groupfirst.FILES), 9)


if __name__ == "__main__":
    unittest.main()
