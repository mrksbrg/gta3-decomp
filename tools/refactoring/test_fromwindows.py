import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fromwindows  # noqa: E402
import replayed  # noqa: E402
import splits  # noqa: E402

F = "src/core/Tidy.cpp"
READS = "void\nCGen::Park(void)\n{\n\tCCar *pCar;\n\tif(a)\n\t\tpCar = Make();\n\tFirst();\n\tpCar->Go();\n}\n"
HELPER = "#ifdef USE_POOL\nstatic void\nFlush(void)\n{\n\tOne();\n\tTwo();\n}\n#endif\n\n"
TIDY = "void\nTidy(void)\n{\n#ifdef USE_POOL\n%s#endif\n\tThree();\n}\n"
SEEN = [("file", F, "", "")]


class FromWindows(unittest.TestCase):
    def ask(self, before, after, known, recipe="E", rel=F, rows=None):
        with mock.patch.object(replayed, "show", lambda c, f: before), mock.patch.object(splits, "text_of", lambda f, tip=None: after), \
                mock.patch.object(splits, "load", lambda tip=None: rows or {}):
            return fromwindows.refused([rel], recipe=recipe, known=known)[:2]

    def test_a_function_that_may_read_an_unset_variable_needs_identical_code(self):
        known = SEEN + [("unset", F, "CGen::Park", "pCar")]
        after = READS.replace("\tFirst();\n", "\tSecond();\n")
        self.assertEqual(self.ask(READS, after, known), (["%s CGen::Park: `pCar` may be read before it is set, so it needs identical code" % F], []))
        self.assertEqual(self.ask(READS, after, known, rel="src/core/Other.cpp")[0][0][:30], "src/core/Other.cpp CGen::Park:"[:30])  # wherever it stands
        self.assertEqual(self.ask(READS, READS + "\nvoid\nNew(void)\n{\n}\n", known), ([], []))  # the function itself did not change
        self.assertEqual(self.ask(READS, after, known, recipe="S"), ([], []))  # each split is compared anyway
        self.assertEqual(self.ask(READS, after, SEEN), ([], []))

    def test_a_checked_variable_or_one_that_is_gone_is_no_reason(self):
        import unset
        known = SEEN + [("unset", F, "CGen::Park", "pCar")]
        gone = "void\nCGen::Park(void)\n{\n\tFirst(); // pCar\n}\n"
        self.assertEqual(self.ask(READS, gone, known), ([], []))
        with mock.patch.object(unset, "listed", lambda *a: True):
            self.assertEqual(self.ask(READS, READS.replace("First", "Second"), known), ([], []))

    def test_a_function_that_is_known_to_do_so_is_refused_without_a_list(self):
        import unset
        with mock.patch.object(unset, "KNOWN", {"CGen::Park": "pCar"}):
            self.assertEqual(len(self.ask(READS, READS.replace("First", "Second"), [])[0]), 1)

    def test_a_helper_that_nobody_can_compile(self):
        import leftout
        before, after = TIDY % "\tOne();\n\tTwo();\n", HELPER + TIDY % "\tFlush();\n"
        known = SEEN + [("switch", F, "", "USE_POOL")]
        with mock.patch.object(leftout, "table", lambda: {("", "defined(USE_POOL)"): False, ("", "defined USE_POOL"): False}):
            soft, hard = self.ask(before, after, known)
            self.assertEqual((soft, len(hard)), ([], 1))
            self.assertIn("Flush: a new helper inside an #if that the played build leaves out, and the file does not compile with USE_POOL", hard[0])
            self.assertEqual(self.ask(before, after, SEEN), ([], []))  # Windows can compile it
            self.assertEqual(self.ask(before, after, SEEN + [("switch", F, "", "OTHER")]), ([], []))  # the switch has nothing to do with it
            # a file that is newer than the list has the rows of the one it was split off
            self.assertEqual(len(self.ask(before, after, known, rel="src/core/New.cpp", rows={"src/core/New.cpp": {"original": F}})[1]), 1)
        with mock.patch.object(leftout, "table", lambda: {("", "defined(USE_POOL)"): True, ("", "defined USE_POOL"): True}):
            self.assertEqual(self.ask(before, after, known), ([], []))  # the played build compiles the helper

    def test_passing_on_an_unset_variable_is_refused_even_with_identical_code(self):
        import unset
        before = "void\nEnter(int a)\n{\n\tint door;\n\tif(a)\n\t\tdoor = Find();\n\tif(a && door)\n\t\tGo();\n}\n"
        after = "static bool\nMay(int a, int door)\n{\n\treturn a && door;\n}\n\nvoid\nEnter(int a)\n{\n\tint door;\n\tif(a)\n\t\tdoor = Find();\n\tif(May(a, door))\n\t\tGo();\n}\n"
        by_reference = after.replace("int door)", "int &door)")
        said = "`door` may be unset where May() gets it"
        self.assertIn(said, self.ask(before, after, SEEN + [("unset", F, "Enter", "door")])[1][0])
        self.assertEqual(self.ask(before, by_reference, SEEN)[1], [])
        no, read = fromwindows.handed_on(F, before, after, SEEN)  # the compiler did not warn of it: a person looks
        self.assertEqual((no, len(read)), ([], 1))
        self.assertIn(said, read[0])
        with mock.patch.object(unset, "KNOWN", {"Enter": "door"}):  # a person has read that it may be unset
            self.assertEqual(len(fromwindows.handed_on(F, before, after, SEEN)[0]), 1)

    def test_the_list_can_be_read_back(self):
        import tempfile
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "x.csv")
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(fromwindows.as_csv(SEEN + [("unset", F, "A::B", "x")]))
            self.assertEqual(fromwindows.as_rows(path), SEEN + [("unset", F, "A::B", "x")])


if __name__ == "__main__":
    unittest.main()
