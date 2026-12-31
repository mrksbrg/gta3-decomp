"""Tests of unproven.py: python -m unittest test_unproven. No compiler and no game."""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import guard  # noqa: E402
import replayed  # noqa: E402
import unproven  # noqa: E402

OLD = """void
CPed::Go(void)
{
	if(m_a){
		m_b = 1;
		m_c = 2;
	}
	Stop();
}
"""
HELPER = "static void\nSetBoth(CPed *ped)\n{\n\tped->m_b = 1;\n\tped->m_c = 2;\n}\n\n"
NEW = HELPER + OLD.replace("\t\tm_b = 1;\n\t\tm_c = 2;\n", "\t\tSetBoth(this);\n")
FILE = "src/peds/PedKillObjective.cpp"


def message(recipe="E", why="1 of 3 lines executed by no known run", more=""):
    return "a step\n\nRecipe: %s\nNot-proven: %s\n%sLane: win\n" % (recipe, why, more)


class Repository(unittest.TestCase):
    """A repository of its own with one file"""
    def setUp(self):
        self.repo = tempfile.mkdtemp()

        def writable(remove, path, _):  # git's own files are read-only
            os.chmod(path, 0o700)
            remove(path)
        self.addCleanup(shutil.rmtree, self.repo, onerror=writable)
        for p in (mock.patch.object(guard, "REPO", self.repo), mock.patch.object(unproven, "LIST", os.path.join(self.repo, "list.csv")),
                  mock.patch.object(unproven, "GUIDE", os.path.join(self.repo, "guide.md")), mock.patch.object(unproven, "FOUND", os.path.join(self.repo, "found.csv")),
                  mock.patch.object(unproven, "REPLAYED", os.path.join(self.repo, "replayed.csv")), mock.patch.object(unproven, "DOCS", self.repo)):
            p.start()
            self.addCleanup(p.stop)
        self.scores((FILE, 10, 9))
        self.addCleanup(self.forget)
        self.git("init", "-q")
        self.commit(OLD, "start")

    def forget(self):
        for f in (unproven.weak_files, unproven.is_weak, unproven.parents):
            f.cache_clear()

    def scores(self, *rows):
        """file-scores.md: file, planted faults that ran, those noticed"""
        with open(os.path.join(self.repo, "file-scores.md"), "w") as f:
            f.write("| file | ran | noticed |\n|---|---|---|\n" + "".join("| %s | %d | %d | |\n" % r for r in rows))
        self.forget()

    def git(self, *args):
        return subprocess.run(["git", "-c", "user.name=a", "-c", "user.email=a@b.c", "-c", "core.autocrlf=false"] + list(args), cwd=self.repo, check=True,
                              stdout=subprocess.PIPE, universal_newlines=True).stdout.strip()

    def commit(self, text, said, file=FILE):
        path = os.path.join(self.repo, file)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", newline="\n") as f:
            f.write(text)
        self.git("add", "-A", "src")
        self.git("commit", "-q", "-m", said)
        return self.git("rev-parse", "HEAD")


class TheList(Repository):
    def test_a_step_is_found_and_leaves_with_its_revert(self):
        c = self.commit(NEW, message(more="Read-by-eye: two plain lines\n"))
        (row,) = unproven.collect(["HEAD"])
        self.assertEqual((c, "E", "win", FILE, "3", "1", "two plain lines", "git revert"),
                         tuple(row[k] for k in ("commit", "recipe", "lane", "file", "lines", "without_a_run", "read_by_eye", "undo")))
        self.assertEqual({"SetBoth", "CPed::Go"}, set(row["functions"].split()))
        self.git("revert", "--no-edit", c)
        self.assertEqual([], unproven.collect(["HEAD"]))

    def test_a_step_that_a_round_has_proven_since(self):
        c = self.commit(NEW, message())
        for by, result, there in (("identical code", "passed", False), ("not identical, but SetBoth put back, with /Ob1, not the played build", "passed, if its replay does", False),
                                  ("not identical, but nothing has to prove it (unproven.py)", "passed, if its replay does", True),
                                  ("text and compiled code", "passed, kept by the owner", True), ("identical code", "refused: it calls in another order", True)):
            with open(os.path.join(self.repo, "mac-results.md"), "w") as f:
                f.write("# Results\n\n| `%s` | a step | %s | %s |\n" % (c, by, result))
            self.assertEqual([c] if there else [], [r["commit"] for r in unproven.collect(["HEAD"])], (by, result))

    def test_other_evidence_is_not_on_it(self):
        self.commit(NEW, "a step\n\nRecipe: E\nEvidence: replayed lines, 3 changed\nNot proven: x\n")
        self.assertEqual([], unproven.collect(["HEAD"]))

    def test_a_step_whose_lane_could_not_know(self):
        """It promised the same machine code, and a round found another one."""
        pending = "a step\n\nRecipe: E\nEvidence: identical code, pending\nLane: mac\n"
        c = self.commit(NEW, pending)
        self.assertEqual([], unproven.collect(["HEAD"]))
        fine = ([], "1 of 3 lines executed by no known run", [])
        for switch, judged in ((False, fine), (True, (["an unset variable"], "", [])), (True, ([], "why", ["logic.py cannot follow it"]))):
            with mock.patch.object(unproven, "SWITCH", switch), mock.patch.object(unproven, "judge", lambda *a: judged):
                self.assertEqual("", unproven.found(c))
        self.assertEqual({}, unproven.of_rounds())
        with mock.patch.object(unproven, "judge", lambda *a: fine):
            self.assertEqual([fine[1]] * 2, [unproven.found(c), unproven.found(c)])
        (row,) = unproven.collect(["HEAD"])
        self.assertEqual((c, "mac", fine[1], "1"), tuple(row[k] for k in ("commit", "lane", "why", "without_a_run")))
        self.assertEqual([], unproven.collect(["HEAD^"]))
        self.git("revert", "--no-edit", c)
        self.assertEqual([], unproven.collect(["HEAD"]))
        for more in ("Evidence: identical code\n", "Evidence: replayed lines, 3 changed\n"):  # its lane had the compiler
            other = self.commit(NEW, "a step\n\nRecipe: E\n" + more)
            with mock.patch.object(unproven, "judge", lambda *a: fine):
                self.assertEqual("", unproven.found(other), more)
            self.git("revert", "--no-edit", other)

    def test_newer_runs_prove_it(self):
        c = self.commit(NEW, message())
        for problems, left in ((["no run is known to execute it"], 1), ([], 0)):
            with mock.patch.object(replayed, "check", lambda *a: (problems, [], [])):
                self.assertEqual([] if left else [c], unproven.replay_again(unproven.collect(["HEAD"])))
            self.assertEqual(left, len(unproven.collect(["HEAD"])))

    def test_a_later_step_in_the_way(self):
        self.commit(NEW, message())
        self.commit(NEW.replace("ped->m_c = 2", "ped->m_c = 3"), "a later step\n\nRecipe: E\n")
        self.assertIn("later steps are in the way in " + FILE, unproven.collect(["HEAD"])[0]["undo"])

    def test_files_that_the_games_see_badly_come_first(self):
        weak = "src/render/Shadows.cpp"
        self.commit(OLD, "another file", weak)
        c = self.commit(NEW, message(), weak)
        self.commit(NEW, message("M", "3 of 3 lines executed by no known run", "Read-by-eye: x\n"))
        self.assertNotEqual(c, unproven.collect(["HEAD"])[0]["commit"])
        self.scores((FILE, 10, 5), (weak, 10, 4))
        self.assertEqual(c, unproven.collect(["HEAD"])[0]["commit"])

    def test_the_riskiest_first(self):
        self.commit(NEW, message())
        worse = self.commit(NEW + "\nvoid\nCPed::Arrest(void)\n{\n}\n", message("M", "2 of 9 lines executed by no known run; 1 of 9 lines in weak-lines.csv"))
        self.assertEqual([worse], [r["commit"] for r in unproven.collect(["HEAD"])][:1])
        rows = unproven.write(["HEAD"])
        text = open(unproven.GUIDE, encoding="utf-8").read()
        self.assertEqual(2, len(rows))
        self.assertLess(text.index("Being arrested"), text.index("People who attack"))
        self.assertIn(worse[:10], text)
        self.assertEqual(3, len(open(unproven.LIST, encoding="utf-8").read().strip().split("\n")))

    def test_a_file_that_windows_does_not_build(self):
        row = dict(dict.fromkeys(unproven.COLUMNS, ""), risk=3, functions="WinMain", commit="1" * 40)
        texts = [unproven.guide([dict(row, file=f), dict(row, file=f)], unproven.places(), {}) for f in ("src/skel/glfw/glfw.cpp", "src/skel/win/win.cpp")]
        self.assertEqual([1, 0], [t.count("play these on a Mac") for t in texts])

    def test_nothing_at_the_moment(self):
        self.assertEqual([], unproven.write(["HEAD"]))
        self.assertIn("Nothing at the moment", open(unproven.GUIDE, encoding="utf-8").read())


class Judge(unittest.TestCase):
    LINES = [replayed.Line(FILE, n, "SetBoth", frozenset(r), w, "x") for n, r, w in ((1, ["r1"], ""), (2, [], "no run is known to execute it"), (3, [], replayed.ON_THE_LIST % "weak"))]

    def ask(self, new=NEW, lines=LINES, problems=(), odd=(), old=OLD, **more):
        import drawn
        import logic
        import splits
        import unplayed
        kinds = []

        def check(files, base, tip, executed=True, put_back=None, away=False, followed=(), branches=False, twins=False):
            kinds.append((executed, put_back))
            return (["not executed"] if executed else list(problems)), list(lines), []
        real = logic.check
        texts = {FILE: (old, new)}
        with mock.patch.object(replayed, "check", check), mock.patch.object(replayed, "show", lambda c, f: old), mock.patch.object(splits, "text_of", lambda f, t: new), \
                mock.patch.object(unplayed, "of", lambda *a: []), \
                mock.patch.object(drawn, "problems", lambda *a: list(odd)), mock.patch.object(logic, "check", lambda files, b, t: real(files, texts_of=texts)):
            out = unproven.judge([FILE], "a", "b", **more)
        self.assertTrue(not kinds or kinds[0] == (False, False))  # the questions besides the runs, without the promise of putback.py
        return out

    def test_a_right_step(self):
        self.assertEqual(([], "1 of 3 lines executed by no known run; 1 of 3 lines in weak-lines.csv", []), self.ask())
        self.assertEqual("other machine code", self.ask(lines=self.LINES[:1])[1])

    def test_planted_faults_have_to_be_read(self):
        for was, now in (("m_c = 2;\n}\n\nvoid", "m_c = 3;\n}\n\nvoid"), ("ped->m_b = 1;\n\tped->m_c = 2;", "ped->m_c = 2;"), ("if(m_a)", "if(!m_a)"), ("\t\tSetBoth(this);\n", ""),
                         ("SetBoth(this);\n\t}\n\tStop();", "SetBoth(this);\n\t\tStop();\n\t}")):
            self.assertIn(was, NEW)
            no, _, read = self.ask(NEW.replace(was, now, 1))
            self.assertTrue(no or read, (was, now))

    def test_a_struct_whose_fields_were_followed(self):
        """Recipe V and R: what own.py has compared field by field needs no second look at the words, and what it refuses stays refused"""
        import own
        wrong = NEW.replace("if(m_a)", "if(!m_a)")
        self.assertTrue(any(self.ask(wrong)[::2]))
        for recipe in own.ALSO:
            with mock.patch.object(own, "proof", lambda *a: ([], "every field followed")):
                no, why, read = self.ask(wrong, recipe=recipe)
                self.assertEqual(([], []), (no, read))
                self.assertIn("every field followed", why)
            with mock.patch.object(own, "proof", lambda *a: (["another value"], "")):
                self.assertEqual((["another value"], "", []), self.ask(recipe=recipe))
            self.assertTrue(self.ask(wrong, recipe=recipe)[0])  # the real one finds no struct

    def test_a_jump_that_became_something_else(self):
        old = OLD.replace("m_c = 2;", "goto end;").replace("Stop();", "Stop();\nend:\n\tm_d = 1;")
        said = ["%s: `goto end` became something else, so it needs identical code" % FILE]
        no, _, read = self.ask(old.replace("goto end;", "return;"), old=old, problems=said)
        self.assertEqual([], no)
        self.assertIn("became something else", read[0])
        self.assertEqual(["unset"], self.ask(old.replace("goto end;", "return;"), old=old, problems=said + ["unset"])[0])

    def test_packed_arguments(self):
        import argmap
        for said, no, read in ((([], []), [], []), ((["swapped"], []), ["swapped"], []), (([], ["x, y are all float"]), [], ["x, y are all float"])):
            with mock.patch.object(argmap, "check", lambda *a: said):
                out = self.ask(recipe="A")
            self.assertEqual((no, read), (out[0], out[2]))

    def test_what_stays_refused(self):
        self.assertEqual(["unset"], self.ask(problems=["unset"])[0])
        self.assertEqual(["order"], self.ask(odd=["order"])[0])
        for recipe in ("H", "N"):
            self.assertTrue(self.ask(recipe=recipe)[0], recipe)
        import identical
        import everybranch
        with mock.patch.object(identical, "other_home", lambda f, t: "x"), mock.patch.object(everybranch, "check", lambda *a: (["other words"], "")):
            self.assertIn("empty in the played build", self.ask()[0][0])
            self.assertIn("other words", self.ask()[0])

    def test_what_the_played_build_leaves_out(self):
        """An empty file, a function without code and a line behind an #if: only what is the same in every branch"""
        import everybranch
        import identical
        import leftout
        import unplayed
        places = ((identical, "other_home", lambda f, t: "x"), (unplayed, "of", lambda *a: [FILE + ": Go"]), (leftout, "of", lambda *a: ["left out"]))
        for where, name, says in places:
            for later in (False, True):
                with mock.patch.object(where, name, says), mock.patch.object(everybranch, "check", lambda *a: (["other words"], "")):
                    if where is not unplayed:  # ask() puts its own answer there
                        self.assertEqual(where is leftout and later, not self.ask(later=later)[0], name)
                with mock.patch.object(where, name, says), mock.patch.object(everybranch, "check", lambda *a: ([], "samewords.py")):
                    no, why, _ = self.ask(later=later)
                    self.assertEqual([], no)
                    if where is not unplayed:
                        self.assertTrue(why.endswith(everybranch.SAYS + " (samewords.py)"), why)
                    self.assertEqual(["unset"], self.ask(problems=["unset"], later=later)[0])  # every other check stays


class TheSwitch(unittest.TestCase):
    def test_as_the_owner_left_it(self):
        self.assertTrue(unproven.SWITCH)  # only the owner changes it, and this line with it


class InParts(unittest.TestCase):
    def test_a_long_list_of_commits_is_asked_in_parts_and_none_is_left_out(self):
        asked = []

        def git(*args):
            asked.append(args[2:])
            return str(min(map(int, args[2:]))) + "\n"
        commits = [str(n) for n in range(1000, 100, -1)]
        with mock.patch.object(guard, "git", git):
            self.assertEqual(unproven.common(commits), "101")
            self.assertEqual({c for a in asked for c in a}, set(commits))
            self.assertLess(max(map(len, asked)), 402)
            self.assertEqual(unproven.common([]), "")


class Places(unittest.TestCase):
    def test_every_file_has_a_place(self):
        rows = unproven.places()
        for r in rows:
            re.compile(r["files"]), re.compile(r["functions"])
            self.assertTrue(r["place"] and r["do"].endswith("."))
        import splits
        src, parents = os.path.join(guard.REPO, "src"), splits.load()
        for d, _, names in os.walk(src):
            for n in names:
                if n.endswith(".cpp"):
                    f = "src/" + os.path.relpath(os.path.join(d, n), src).replace("\\", "/")
                    self.assertIsNotNone(unproven.place(f, "X::Y", rows, parents), f)

    def test_a_split_off_file_has_the_place_of_its_parent(self):
        rows = [dict(files="a/Old.cpp", functions="", place="old", do="."), dict(files="a/Mine.cpp", functions="", place="mine", do=".")]
        came = {"src/a/%s.cpp" % n: {"original": "src/a/%s.cpp" % o} for n, o in (("New", "Old"), ("Newer", "New"), ("Mine", "Old"), ("X", "Y"), ("Y", "X"), ("Lost", "Gone"))}
        for name, where in (("Old", "old"), ("New", "old"), ("Newer", "old"), ("Mine", "mine")):
            self.assertEqual(where, unproven.place("src/a/%s.cpp" % name, "F", rows, came)["place"])
        for name in ("X", "Lost", "Other"):  # in a circle, or nothing is known of the parent
            self.assertIsNone(unproven.place("src/a/%s.cpp" % name, "F", rows, came))


if __name__ == "__main__":
    unittest.main()
