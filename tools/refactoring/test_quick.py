"""Tests of quick.py:  python -m unittest tools.refactoring.test_quick"""

import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import quick  # noqa: E402

CODE = "#include \"common.h\"\n\nint32 gCount;\n\nvoid\nCar::Drive(void)\n{\n\tgCount++;\n}\n\nvoid\nCar::Stop(void)\n{\n\tgCount = 0;\n}\n"
HELPER = "static void\nCountUp(void)\n{\n\tgCount++;\n}\n\n"
COV = {"runs": {"s1_seed1": "a", "s2_seed1": "b", "s10_seed1": "c"}, "files": {"src/Car.cpp": {
    "Car::Drive@5": {"regions": 2, "runs": {"s1_seed1": "1", "s2_seed1": "3"}},
    "Car::Stop@11": {"regions": 1, "runs": {"s10_seed1": "1"}}}}}


class Place(unittest.TestCase):
    def place(self, after, before=CODE, file="src/Car.cpp"):
        entries, why = quick.place(file, before, after, COV, file)
        return (sorted(entries) if entries is not None else None), why

    def test_a_changed_function(self):
        self.assertEqual((["Car::Stop@11"], None), self.place(CODE.replace("= 0", "= 1")))

    def test_a_new_helper_runs_where_its_caller_runs(self):
        after = CODE.replace("void\nCar::Drive", HELPER + "void\nCar::Drive").replace("{\n\tgCount++;\n}\n\nvoid\nCar::Stop", "{\n\tCountUp();\n}\n\nvoid\nCar::Stop")
        self.assertEqual((["Car::Drive@5"], None), self.place(after))
        self.assertEqual((["Car::Drive@5", "Car::Stop@11"], None), self.place(after.replace("= 0", "= 1")))
        # changed again in a later batch: the map is older than the helper, so the whole file counts
        self.assertEqual((["Car::Drive@5", "Car::Stop@11"], None), self.place(after.replace("gCount++", "gCount += 1"), before=after))

    def test_what_the_map_cannot_place(self):
        for after, word in ((CODE.replace("int32 gCount;", "int16 gCount;"), "outside"), ("", "new or a deleted"),
                            (CODE + "static int32 table[] = { 1 };\n", "outside"), (CODE + "#define A 1\n", "outside"),
                            (CODE.replace('#include "common.h"\n', '#pragma pack(1)\n#include "common.h"\n'), "outside")):
            entries, why = self.place(after)
            self.assertIsNone(entries)
            self.assertIn(word, why)
        self.assertIn("not in the map", self.place(CODE.replace("= 0", "= 1"), file="src/Bus.cpp")[1])

    def test_an_if_around_a_function_changes_it(self):
        self.assertEqual((["Car::Stop@11"], None), self.place(CODE.replace("void\nCar::Stop", "#ifdef X\nvoid\nCar::Stop") + "#endif\n"))
        two = "#ifdef X\n" + HELPER + "#else\n" + HELPER + "#endif\n"  # one of two copies goes
        self.assertEqual((["Car::Drive@5", "Car::Stop@11"], None), self.place(CODE + HELPER, before=CODE + two))

    def test_an_if_around_a_new_helper(self):
        after = CODE.replace("void\nCar::Drive", "#ifdef X\n" + HELPER + "#endif\nvoid\nCar::Drive").replace("= 0", "= 1")
        self.assertEqual((["Car::Stop@11"], None), self.place(after))

    def test_a_header(self):
        head = "class Car\n{\npublic:\n\tint32 m_n;\n\tvoid Stop(void);\n\tint32 Get(void) { return m_n; }\n};\n"
        def of(after):
            return quick.place("src/Car.h", head, after, COV, "src/Car.h")
        self.assertEqual(({}, None), of(head.replace("\tvoid Stop(void);\n", "\tvoid Stop(void);\n\tstatic bool IsNear(CPed *ped, float dist);\n")))
        self.assertEqual(({}, None), of("class CPed;\n" + head))
        for after in (head.replace("m_n;\n\tvoid", "m_n, m_k;\n\tvoid"), head.replace("return m_n", "return -m_n"), head.replace("\tvoid Stop", "\tvirtual void Stop"),
                      head.replace("\tvoid Stop(void);\n", "\tvoid Stop(int32 how = 1);\n"), head.replace("\tint32 m_n;\n", "")):
            self.assertIsNone(of(after)[0], after)

    def test_comments_and_spaces(self):
        self.assertEqual(([], None), self.place("// a car\n" + CODE.replace("int32 gCount;", "int32 gCount;   // all")))


class Plan(unittest.TestCase):
    def plan(self, texts):
        def git(*a):
            return "\n".join(texts) if a[0] == "diff" else texts[a[1].split(":")[1]][a[1].startswith("tip")]
        with mock.patch.object(quick.guard, "git", git), mock.patch.object(quick.splits, "load", lambda tip: {}), mock.patch.object(quick, "FIXED", 1), \
                mock.patch.object(quick, "fixed_set", lambda cov: ["s2_seed1"]):
            return quick.plan("base", "tip", COV)

    def test_only_what_reaches_it_and_the_fixed_few(self):
        self.assertEqual((["s2_seed1", "s10_seed1"], ""), self.plan({"src/Car.cpp": (CODE, CODE.replace("= 0", "= 1")), "docs/x.csv": ("", "a")}))
        self.assertEqual((["s2_seed1"], ""), self.plan({"src/extras/HarnessBoats.cpp": ("", "a")}))

    def test_all_games(self):
        for other in ({"gamefiles/x.txt": ("", "a")}, {"premake5.lua": ("", "a")}, {"src/Bus.cpp": ("", CODE)}):
            runs, why = self.plan(dict({"src/Car.cpp": (CODE, CODE.replace("= 0", "= 1"))}, **other))
            self.assertEqual(["s1_seed1", "s2_seed1", "s10_seed1"], runs)
            self.assertTrue(why)

    def split(self, new, old=CODE, rows=None, header=None):
        """What a batch plays that leaves `old` in Car.cpp and `new` in CarStop.cpp"""
        texts = {"src/Car.cpp": (CODE, old), "src/CarStop.cpp": ("", new)}
        if header:
            texts["src/CarStop.h"] = ("", header)
        family = {f: {"original": "src/Car.cpp"} for f in texts if f != "src/Car.cpp"} if rows is None else rows

        def git(*a):
            return "\n".join(texts) if a[0] == "diff" else texts[a[1].split(":")[1]][a[1].startswith("tip")]
        with mock.patch.object(quick.guard, "git", git), mock.patch.object(quick.splits, "load", lambda tip: family), \
                mock.patch.object(quick, "fixed_set", lambda cov: ["s2_seed1"]):
            return quick.plan("base", "tip", COV)

    def test_a_split_and_what_changed_in_it(self):
        stop = CODE.index("void\nCar::Stop")
        rest, moved = CODE[:stop], '#include "common.h"\n\nextern int32 gCount;\n\n' + CODE[stop:]
        self.assertEqual((["s2_seed1"], ""), self.split(moved, rest))
        self.assertEqual((["s2_seed1", "s10_seed1"], ""), self.split(moved.replace("= 0", "= 1"), rest))
        self.assertEqual((["s2_seed1"], ""), self.split(moved, rest, header="#pragma once\n\nextern int32 gCount;\n"))
        self.assertEqual((["s2_seed1"], ""), self.split(moved, rest.replace("int32 gCount;", "int32 gCount;")))
        for new, old, more in ((moved, CODE.replace("int32 gCount;", "int16 gCount;")[:stop], {}), (moved + "int32 table[] = { 1 };\n", rest, {}),
                               (moved, rest, {"rows": {}}), (moved, rest, {"header": "#pragma once\ninline int32 Get(void)\n{\n\treturn 1;\n}\n"})):
            runs, why = self.split(new, old, **more)
            self.assertEqual(["s1_seed1", "s2_seed1", "s10_seed1"], runs)
            self.assertTrue(why)

    def test_static_goes_when_two_files_share(self):
        self.assertEqual("int32 gCount;\nvoid\nStop(void)\n{\n\tstatic int32 n;\n}\n\n\nint32 k;", quick.one_text(
            ["static int32 gCount;\r\nstatic void\r\nStop(void)\r\n{\r\n\tstatic int32 n;\r\n}\r\n", "#pragma once\nint32 k;"]))

    def test_a_file_that_the_played_build_leaves_out(self):
        for text in ("float fScale = 1.0f;\n", "void*\nCNode::operator new(size_t n)\n{\n\treturn Get(n);\n}\n"):
            with mock.patch.object(quick.guard, "git", lambda *a: text):
                self.assertTrue(quick.in_the_build("src/Lists.cpp", COV))
        with mock.patch.object(quick.guard, "git", lambda *a: CODE):
            self.assertFalse(quick.in_the_build("src/Miles.cpp", COV))
            changed = {"src/Miles.cpp": CODE.replace("= 0", "= 1")}
            self.assertEqual(({}, None), quick.place_family("src/Miles.cpp", {"src/Miles.cpp": CODE}, changed, COV))
            changed = {"src/Miles.cpp": CODE.replace("int32 gCount;", "int32 gCount = 2;")}
            self.assertIsNone(quick.place_family("src/Miles.cpp", {"src/Miles.cpp": CODE}, changed, COV)[0])
            self.assertTrue(quick.in_the_build("src/Miles.h", COV))
            self.assertTrue(quick.in_the_build("src/Car.cpp", COV))
        with mock.patch.object(quick.guard, "git", lambda *a: ""):
            self.assertTrue(quick.in_the_build("src/New.cpp", COV))

    def test_the_fixed_set(self):
        self.assertEqual(["s2_seed1", "s10_seed1"], quick.fixed_set(COV, 5))


if __name__ == "__main__":
    unittest.main()
