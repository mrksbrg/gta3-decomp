"""Tests of leftout.py: python -m unittest test_leftout. No game, no compiler."""

import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import guard  # noqa: E402
import leftout  # noqa: E402
import replayed  # noqa: E402
import splits  # noqa: E402
import unproven  # noqa: E402

FILE = "src/core/a.cpp"
KNOWN = {("", "defined ON"): True, ("", "defined OFF"): False, ("", "VERSION > 1"): True, ("", "defined ON && defined OFF"): False, (FILE, "defined HERE"): True, ("", "defined HERE"): False}


def left(text, rel=FILE):
    return sorted(leftout.lines(rel, text, KNOWN))


class Lines(unittest.TestCase):
    def test_branches(self):
        self.assertEqual([2], left("#ifdef OFF\na;\n#else\nb;\n#endif\nc;\n"))
        self.assertEqual([4], left("#ifndef OFF\na;\n#else\nb;\n#endif\n"))
        self.assertEqual([2, 6], left("#if 0\na;\n#elif VERSION > 1\nb;\n#else\nc;\n#endif\n"))
        self.assertEqual([3, 5], left("#ifdef OFF\n#ifdef ON\na;\n#endif\nb;\n#endif\n"))
        self.assertEqual([], left("#if defined(ON) && !defined OFF\na;\n#endif\n"))
        self.assertEqual([3], left("#if defined ON && \\\n\tdefined(OFF)\na;\n#endif\n"))
        self.assertEqual([2], left("#ifdef OFF // ON\na;\n#endif\n/*\n#ifdef OFF\n*/\nb;\n"))

    def test_what_the_file_says_itself(self):
        self.assertEqual([3], left("#undef ON\n#ifdef ON\na;\n#endif\n"))
        self.assertEqual([], left("#define OFF\n#ifdef OFF\na;\n#endif\n"))
        self.assertEqual([5], left("#ifdef OFF\n#define NEW\n#endif\n#ifdef NEW\na;\n#endif\n"))
        self.assertEqual([], left("#ifdef HERE\na;\n#endif\n"))
        self.assertEqual([2], left("#ifdef HERE\na;\n#endif\n", "src/core/b.cpp"))
        self.assertEqual([], left("#ifndef GUARD_H\n#define GUARD_H\na;\n#endif\n", "src/core/a.h"))

    def test_unknown_counts_as_left_out(self):
        self.assertEqual([2], left("#ifdef NOBODY_KNOWS\na;\n#endif\n"))
        self.assertIn("not in the table", leftout.lines(FILE, "#ifdef NOBODY_KNOWS\na;\n#endif\n", KNOWN)[2])
        for word in ("#else", "#elif 1"):  # nor does anybody know that this one is played
            self.assertIn(4, leftout.lines(FILE, "#ifndef NOBODY_KNOWS\na;\n%s\nb;\n#endif\n" % word, KNOWN), word)

    def test_the_table_of_this_repository(self):
        """Some conditions whose answer is known, and no name of a file that has gone"""
        known = leftout.table()
        for c, v in (("defined FIX_BUGS", True), ("defined GTA_PS2", False), ("defined GTA_SCRIPT_COLLECTIVE", False), ("defined VC_PED_PORTS", False), ("defined THIS_IS_STUPID", False)):
            self.assertIs(known.get(("", c)), v, c)


class Steps(unittest.TestCase):
    OLD = "void\nF(int a)\n{\n\tMove(a);\n#ifdef OFF\n\tTurn(a);\n#endif\n\tStop(a);\n}\n"

    def test_repairs(self):
        """Rule W: a named repair of one of the two files may differ where nothing is compiled; no other file, no row without a reader, no other evidence than the same machine code"""
        import tempfile
        import unproven
        f = "src/audio/AudioLogicVehicle.cpp"
        good = "c1,a1,%s,a second reader" % f
        for row, files, fine in ((good, f, True), (good, f + "\nsrc/core/a.cpp", False), (good.replace("c1", "c2"), f, False), ("c1,,%s,a second reader" % f, f, False),
                                 ("c1,a1,%s," % f, f, False), ("c1,a1,src/core/a.cpp,a second reader", "src/core/a.cpp", False)):
            with tempfile.TemporaryDirectory() as d:
                path = os.path.join(d, "r.csv")
                with open(path, "w", encoding="utf-8") as h:
                    h.write("commit,repairs,file,read\n" + row + "\n")
                with mock.patch.object(leftout, "REPAIRS", path), mock.patch.object(leftout, "waiting", lambda: {}), \
                        mock.patch.object(leftout.guard, "git", lambda *a: "c1\n" if a[0] == "rev-parse" else files):
                    self.assertEqual((leftout.is_repair("new"), leftout.is_kept("new")), (fine, fine), row)
                    if fine:
                        self.assertIn("only with the same machine code", unproven.judge([f], "old", "new")[0][0])

    def test_the_machine_code_of_a_repair(self):
        """The round asks for it: the other checks see nothing of such a step, and leave it alone"""
        import gate
        import identical
        row = {"c1": {"file": "src/audio/AudioLogicVehicle.cpp"}}
        for found, fine in (([], True), (["F differs"], False), (identical.Refused("no build"), False)):
            differences = mock.Mock(side_effect=found) if isinstance(found, Exception) else mock.Mock(return_value=found)
            with mock.patch.object(leftout, "repairs", lambda: row), mock.patch.object(leftout.guard, "git", lambda *a: "c1\n"), mock.patch.object(identical, "snapshot", lambda c: c), \
                    mock.patch.multiple(identical, preprocess=mock.DEFAULT, neutral=mock.DEFAULT, compile_text=mock.DEFAULT, differences=differences):
                self.assertEqual(fine, not leftout.repair_problem("c1", "compiler"))
        for why in ("", "other code"):
            with mock.patch.object(leftout, "is_repair", lambda c: c == "c1"), mock.patch.object(leftout, "repair_problem", lambda c: why), mock.patch.object(gate, "known", lambda lane: {}), \
                    mock.patch.object(gate, "left_out", lambda c: ""), mock.patch.object(gate, "one_line", lambda c: "c1 repair"), mock.patch.object(gate, "note") as note, \
                    mock.patch.object(gate, "each_alone", lambda how, commits: {}), mock.patch.object(gate.guard, "git", lambda *a: ""), mock.patch.object(identical, "message", lambda c: "refactor: repair\n"):
                bad = gate.check_texts("win", ["c1"])
            self.assertEqual([("c1", why)] if why else [], [(c, w) for c, w in (bad.items() if isinstance(bad, dict) else bad)])
            self.assertEqual(not why, note.called)

    def of(self, new, old=OLD, tip="new", waiting=()):
        with mock.patch.object(leftout, "table", lambda: KNOWN), mock.patch.object(leftout, "waiting", lambda: dict.fromkeys(waiting)), \
                mock.patch.object(replayed, "show", lambda c, f: old), mock.patch.object(splits, "text_of", lambda f, t: new), \
                mock.patch.object(splits, "root", lambda f, t: f), mock.patch.object(guard, "git", lambda *a: a[-1]):
            return leftout.of([FILE], "old", tip)

    def test_a_changed_line(self):
        self.assertIn(FILE + ":6 F: `#ifdef OFF` is left out", self.of(self.OLD.replace("Turn(a)", "Turn(-a)"))[0])
        self.assertTrue(self.of(self.OLD.replace("\tTurn(a);\n", "")))  # taken away
        self.assertEqual([], self.of(self.OLD.replace("Stop(a)", "Stop(-a)")))
        self.assertEqual([], self.of(self.OLD.replace("\tTurn(a);", "\t\tTurn(a);")))
        self.assertEqual([], self.of(self.OLD.replace("Turn(a)", "Turn(-a)"), waiting=["new"]))

    def test_it_stays_in_place_and_is_in_a_new_function(self):
        """The diff shows only the lines around it."""
        new = "static void\nTurnOrStop(int a)\n{\n#ifdef OFF\n\tTurn(a);\n#endif\n\tStop(a);\n}\n\nvoid\nF(int a)\n{\n\tMove(a);\n\tTurnOrStop(a);\n}\n"
        self.assertTrue(self.of(new))
        split = self.OLD.replace("\tMove(a);\n", "\tMove(a);\n\tG(a);\n}\n\nvoid\nG(int a)\n{\n")
        self.assertIn(" G: ", "".join(self.of(split)))

    def test_it_comes_under_another_if(self):
        self.assertTrue(self.of(self.OLD.replace("\tStop(a);\n", "#ifdef OFF\n\tStop(a);\n#endif\n")))
        self.assertTrue(self.of(self.OLD.replace("#ifdef OFF", "#ifdef ON")))

    def test_no_proof_but_equal_code_counts(self):
        new = self.OLD.replace("Turn(a)", "Turn(-a)")
        with mock.patch.object(leftout, "of", lambda *a: ["left out"]), mock.patch.object(unproven, "judge", unproven.judge):
            import everybranch
            import identical
            import unplayed
            with mock.patch.object(identical, "other_home", lambda *a: ""), mock.patch.object(unplayed, "of", lambda *a: []), mock.patch.object(everybranch, "check", lambda *a: (["other words"], "")):
                self.assertEqual((["left out", "other words"], "", []), unproven.judge([FILE], "old", new))
                self.assertNotIn("left out", unproven.judge([], "HEAD", None, later=True)[0])
            self.assertIn("left out", replayed.check([], "HEAD")[0])
            self.assertNotIn("left out", replayed.check([], "HEAD", executed=False)[0])


class IndentedInclude(unittest.TestCase):
    def test_the_line_of_a_moved_in_include(self):
        """screendroplets.cpp: the header's lines were taken for lines of the file."""
        import identical
        raw = b'#line 18 "C:\\\\t\\\\src\\\\a.cpp"\nint a;\n\t#line 1 "C:\\\\t\\\\src\\\\b.h"\nint b;\nint c;\n#line 20 "C:\\\\t\\\\src\\\\a.cpp"\nint d;\n'

        class Fake:
            def options(self, *a):
                return ""

            def run(self, args, cwd, priority=0):
                with open(args.split('/Fi"')[1].split('"')[0], "wb") as f:
                    f.write(raw)
        root = os.path.join(identical.WORK, "tmp")
        self.assertEqual({18, 20}, identical.visible(identical.preprocess(Fake(), root, "src/a.cpp"), "C:\\t")["SRC/A.CPP"])


if __name__ == "__main__":
    unittest.main()
