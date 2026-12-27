"""Tests of unplayed.py: python -m unittest test_unplayed. No game."""

import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import replayed  # noqa: E402
import splits  # noqa: E402
import unplayed  # noqa: E402
import unproven  # noqa: E402

PAD = "void\nCapture(int a)\n{\n\tif(a) Move();\n}\n\n"
KEYS = "void\nCPad::Keys(int a)\n{\n\tif(a) Press();\n}\n"
FILE = "src/skel/pad.cpp"


class LeftOut(unittest.TestCase):
    def of(self, old, new, regions, measured=None, file=FILE, home=None):
        """`measured`: the text that the map was made of, `home`: under which name"""
        texts = {("map", home or file): measured or old, ("old", file): old, ("new", file): new}
        with mock.patch.object(unplayed, "measured", lambda tip: ("map", regions)), mock.patch.object(replayed, "show", lambda c, f: texts.get((c, f))), \
                mock.patch.object(guard, "git", lambda *a: "x"), mock.patch.object(splits, "root", lambda f, t: home or f):
            return unplayed.of([file], "old", "new")

    def test_a_function(self):
        both, there = PAD + KEYS, {FILE: {"rw::CPad::Keys@7": [], "Else@90": []}}
        self.assertEqual([FILE + ": Capture"], self.of(both, both.replace("Move()", "Go()"), there))
        self.assertEqual([], self.of(both, both.replace("Press()", "Go()"), there))
        self.assertEqual([], self.of(both, both.replace("\n\n", "\n\n// words\n\n"), there))
        self.assertEqual([FILE + ": Capture"], self.of(both, KEYS, there))  # taken away

    def test_a_whole_file(self):
        helper = "static void\nGo(int a)\n{\n\tMove();\n}\n\n"
        for regions in ({}, {FILE: {}}, {"src/other.cpp": {"Capture@2": []}}):  # another file may have a function of that name
            self.assertEqual([FILE + ": Capture", FILE + ": Go"], self.of(PAD, helper + PAD.replace("Move()", "Go(a)"), regions))

    def test_what_the_map_does_not_know(self):
        helper = "static void\nGo(int a)\n{\n\tMove();\n}\n\n"
        there = {FILE: {"Capture@2": []}}
        self.assertEqual([], self.of(PAD, helper + PAD.replace("Move()", "Go(a)"), there))  # newer than the map, in a file that is built
        self.assertEqual([], self.of(PAD, PAD.replace("Move()", "Go()"), {"src/whole.cpp": {"Capture@2": []}}, home="src/whole.cpp"))
        self.assertEqual([FILE + ": Capture"], self.of(PAD, PAD.replace("Move()", "Go()"), {"src/whole.cpp": {"Keys@2": []}}, home="src/whole.cpp"))

    def test_two_versions_of_a_function(self):
        """As CRadar::ClipRadarPoly: the map has the one behind #else, at line 11."""
        one = "int\nCRadar::Clip(int a)\n{\n\tif(a) %s();\n\treturn 0;\n}\n"
        old = "#ifdef STUPID\n" + one % "Turn" + "#else\n\n\n" + one % "Move" + "#endif\n"
        there = {FILE: {"CRadar::Clip@11": []}}
        self.assertEqual([FILE + ": CRadar::Clip"], self.of(old, old.replace("Turn()", "Go()"), there))
        self.assertEqual([], self.of(old, old.replace("Move()", "Go()"), there))
        helper = "static void\nTwice(void)\n{\n\tTurn();\n}\n\n"
        behind = lambda word: old.replace(word, word + helper)  # noqa: E731
        self.assertEqual([FILE + ": Twice"], self.of(old, behind("#ifdef STUPID\n"), there))
        self.assertEqual([], self.of(old, behind("#else\n"), there))
        self.assertEqual([], self.of(old, helper + old, there), "under no #if")

    def test_operators(self):
        """The map names none, also where they are compiled."""
        same = "bool\nCDate::operator==(const CDate &right)\n{\n\treturn m_a == right.m_a;\n}\n"
        self.assertEqual([], self.of(PAD + same, PAD + same.replace("m_a", "m_b"), {FILE: {"Capture@2": []}}))
        self.assertEqual([], self.of(same, same.replace("m_a", "m_b"), {}))
        self.assertEqual([FILE + ": Capture"], self.of(PAD + same, PAD.replace("Move()", "Go()") + same.replace("m_a", "m_b"), {}))

    def test_files_with_settings_of_their_own(self):
        for f in ("src/audio/sampman_miles.cpp", "src/control/Script5Collective.cpp"):
            self.assertEqual([], self.of(PAD, PAD.replace("Move()", "Go()"), {}, file=f))
        self.assertEqual([], self.of(PAD, PAD.replace("Move()", "Go()"), {}, file="src/pad.h"))

    def test_the_real_map(self):
        start, regions = unplayed.measured(guard.git("rev-parse", "HEAD").strip())
        for f, has in (("src/skel/glfw/glfw.cpp", False), ("src/extras/custompipes_gl.cpp", False), ("src/core/CdStream_posix.cpp", False), ("src/core/World.cpp", True)):
            names, have = unplayed.compiled(f, replayed.show(start, f), regions)
            self.assertTrue(len(names) > 9 and bool(have) == has, f)


class InARound(unittest.TestCase):
    def go(self, message, left, differ=(), judged=""):
        """-> ([why refused], [what is noted])"""
        noted, c = [], "c" * 40
        with mock.patch.object(gate, "known", lambda lane: {}), mock.patch.object(identical, "message", lambda x: message), mock.patch.object(gate.members, "of", lambda *a: []), \
                mock.patch.object(identical, "Compiler", mock.MagicMock()), mock.patch.object(gate.wrapped, "in_commit", lambda *a: ""), \
                mock.patch.object(gate.guard, "git", lambda *a: "src/a.cpp"), mock.patch.object(identical, "check_commits", lambda cc, cs: [(x, "differs") for x in cs if differ]), \
                mock.patch.object(gate, "other_proofs", lambda cs: {x: None for x in cs}), mock.patch.object(unproven, "found", lambda x: ""), \
                mock.patch.object(unproven, "refused", lambda x: judged), mock.patch.object(unplayed, "of_commit", lambda x: left), mock.patch.object(gate.splits, "recheck", lambda x: ""), \
                mock.patch.object(gate.splits, "new_header", lambda x: False), mock.patch.object(gate.unset, "of_commit", lambda c: ""), mock.patch.object(gate.callorder, "of_commits", lambda cs: []), mock.patch.object(gate, "one_line", lambda x: "c a step"), mock.patch.object(gate, "note", lambda *a: noted.append(a[3])):
            return [w for _, w in gate.check_texts("mac", [c])], noted

    def test_it(self):
        left, mac = [FILE + ": Capture"], "x\n\nRecipe: E\n%s\nLane: mac\n" % unplayed.TRAILER
        same = "x\n\nRecipe: E\nEvidence: identical code, pending\nLane: mac\n"
        self.assertIn("is not in the played build", self.go(same, left)[0][0])
        bare = same + "Not-proven: 3 of 3 lines executed by no known run\n"
        self.assertEqual(["other words"], self.go(bare, left, judged="other words")[0])
        self.assertEqual([], self.go(bare, left)[0])  # the same in every branch
        self.assertEqual(([], ["identical code"]), self.go(same, []))
        self.assertEqual(([], []), self.go(same.replace("Recipe: E", "Recipe: S"), left)[:1] + ([],))  # compared as text
        self.assertEqual(([], ["not played here: identical code with the compiler of the Mac build"]), self.go(mac, left))
        self.assertIn("needs evidence from here", self.go(mac, [])[0][0])
        self.assertEqual(["differs"], self.go(mac, left, differ=(1,))[0])  # it changes played code too
        self.assertFalse(unplayed.rests_on_it(mac.replace("Mac build)", "Mac build), pending")))

    def test_a_step_that_nothing_proves(self):
        import everybranch
        with mock.patch.object(unplayed, "of", lambda *a: [FILE + ": Capture"]), mock.patch.object(identical, "other_home", lambda *a: None), \
                mock.patch.object(everybranch, "check", lambda *a: (["other words"], "")):
            self.assertIn("is not in the played build", unproven.judge([FILE], "a", "b")[0][0])


class OlderMap(unittest.TestCase):
    """A step made before its lane had the newest map starts from the map before that one."""
    def test_start_of(self):
        maps = {None: ("new", {"a": 1}, {"a": 2}), replayed.BEFORE: ("old", {"b": 1}, {"b": 2})}
        for inside, start in (({"new", "old"}, "new"), ({"new"}, "new"), ({"old"}, "old"), ((), replayed.tested.SOURCE)):
            replayed.start_of.cache_clear()
            self.addCleanup(replayed.start_of.cache_clear)
            with mock.patch.object(replayed, "newer", lambda paths=None: maps[paths]), mock.patch.object(guard, "git", lambda *a: "" if a[2] in inside else None):
                self.assertEqual(start, replayed.start_of("tip"))
                self.assertIn(replayed.map_of(start)[0], (start, "old"))

    def test_the_three_files_belong_together(self):
        commit, files, regions = replayed.newer(replayed.BEFORE)
        self.assertTrue(commit and commit != replayed.newer()[0] and files and regions and replayed.ways.load(commit))


class TwoHalves(unittest.TestCase):
    """gate.both_ways: runs execute every line, and the code is the same with the helper put back"""
    def go(self, lines, back, recipe="P"):
        import putback
        asked = []

        def by_lines(c, warned=True):
            asked.append(warned)
            return lines
        with mock.patch.object(identical, "message", lambda c: "x\n\nRecipe: %s\n" % recipe), mock.patch.object(gate, "by_lines", by_lines), mock.patch.object(identical, "Compiler", mock.MagicMock()), \
                mock.patch.object(putback, "check", mock.MagicMock(side_effect=None if back else identical.Refused("x"), return_value=back)):
            out = gate.both_ways("c")
        self.assertNotIn(True, asked)
        return out

    def test_it(self):
        self.assertEqual("lines, and put back", self.go("lines", "put back"))
        for bad in ((None, "put back"), ("lines", None), ("lines", "put back", "M"), ("lines", "put back", "C")):
            self.assertIsNone(self.go(*bad), bad)


class Collective(unittest.TestCase):
    """The old PS2 version has this file, and the Windows compiler can be told to."""
    OLD = "#ifdef GTA_SCRIPT_COLLECTIVE\nint gTotal;\nint Load(int a, int b)\n{\n\tif(a > 1 && b > 2)\n\t\tgTotal += a - b;\n\treturn gTotal;\n}\n#endif\n"

    def setUp(self):
        import test_tools
        if not test_tools.compiler():
            self.skipTest("no Windows build here")
        self.case = next(c for c in vars(test_tools).values() if isinstance(c, type) and "compared" in vars(c) and "MILES" in vars(c))()

    def test_it(self):
        f, new = "src/control/Script5Collective.cpp", self.OLD.replace("a > 1 && b > 2", "!(a <= 1 || b <= 2)")
        self.assertIn("compiled with GTA_SCRIPT_COLLECTIVE", self.case.compared({f: self.OLD}, {f: new}))
        with self.assertRaisesRegex(identical.Refused, "not the same code"):
            self.case.compared({f: self.OLD}, {f: new.replace("b <= 2", "b < 2")})


if __name__ == "__main__":
    unittest.main()
