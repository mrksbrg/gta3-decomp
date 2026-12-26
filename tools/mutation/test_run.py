#!/usr/bin/env python
"""Tests of run.py's worker without a compiler or a game: python tools/mutation/test_run.py"""

import argparse
import concurrent.futures
import glob
import json
import os
import re
import subprocess
import sys
import tempfile
import types
import unittest
import zipfile
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import run  # noqa: E402

REPLAYING = run.replaying  # looks at the real computer, where a round may be on


class Worker(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.tree = self.tmp.name
        self.game = tempfile.TemporaryDirectory()
        self.addCleanup(self.game.cleanup)
        os.makedirs(os.path.join(self.tree, "src"))
        self.path = os.path.join(self.tree, "src", "a.cpp")
        with open(self.path, "w") as f:
            f.write("a+b;" * 20)
        exe = run.exe_of(self.tree)
        os.makedirs(os.path.dirname(exe))
        open(exe, "w").close()
        self.plan = [{"id": "m%d" % i, "file": "src/a.cpp", "line": 1, "offset": 4 * i + 1, "length": 1,
                      "original": "+", "replacement": "-", "op": "x"} for i in range(12)]
        self.saved = run.msbuild, run.run_game, run.time.sleep
        run.time.sleep = lambda s: None
        for p in (mock.patch.object(run, "replaying", lambda: False),
                  mock.patch.object(run, "private_folder", lambda tree: self.game.name)):
            p.start()
            self.addCleanup(p.stop)

    def tearDown(self):
        run.msbuild, run.run_game, run.time.sleep = self.saved
        self.tmp.cleanup()

    def work(self, builds, trace, lane=None):
        """builds(mutated source?, number of builds so far) -> ok; trace(game number) -> text or None"""
        n = {"b": 0, "g": 0}

        def msbuild(tree):
            n["b"] += 1
            return builds("-" in open(self.path).read(), n["b"]), []

        def run_game(exe, game_dir, args, timeout):
            n["g"] += 1
            text = trace(n["g"])
            if text is not None:
                with open(os.path.join(self.tree, "last_mutant.csv"), "w") as f:
                    f.write(text)
            return False, 1.0
        run.msbuild, run.run_game = msbuild, run_game
        args = argparse.Namespace(game_dir=self.tree, lane=lane, hours=0, until=0, only_survivors_of=None, frames=1)
        rc = run.worker(args, self.tree, ["src/a.cpp"], self.plan, {"src/a.cpp": {1: [(1, 1)]}}, {"1": "newgame"},
                        0, 6, self.tree, {(1, 1): 1.0}, self.tree, "")
        p = os.path.join(self.tree, "results.jsonl")
        rows = [json.loads(l) for l in open(p)] if os.path.exists(p) else []
        self.assertNotIn("-", open(self.path).read())  # always restored
        return rc, [r["status"] for r in rows]

    def test_a_lane_that_is_done_helps_the_others(self):
        """2026-12-26: two of four lanes had nothing left for an hour. Each mutant is tested by one lane only."""
        plan = [{"id": "src/a.cpp:%d" % n} for n in range(41)]
        parts = [run.share(plan, k, 4) for k in range(4)]
        for k, part in enumerate(parts):
            self.assertEqual(part[:len(plan[k::4])], plan[k::4])
            self.assertEqual(sorted(m["id"] for m in part), sorted(m["id"] for m in plan))
        with concurrent.futures.ThreadPoolExecutor(4) as pool:
            took = list(pool.map(lambda part: [m["id"] for m in part if run.claim(self.tree, m)], parts))
        self.assertEqual(sorted(sum(took, [])), sorted(m["id"] for m in plan))
        # the worker leaves out what another one has
        taken, check = run.claim, run.reproduces
        try:
            run.reproduces = lambda *a: True
            run.claim = lambda out, m: False
            self.assertEqual((0, []), self.work(lambda mutated, n: True, lambda n: "", lane=0))
            run.claim = lambda out, m: True
            self.assertNotEqual([], self.work(lambda mutated, n: True, lambda n: "", lane=0)[1])
        finally:
            run.claim, run.reproduces = taken, check

    def test_a_nearly_full_drive_stops_the_run_and_loses_nothing(self):
        saved, run.LEAST_SPACE = run.LEAST_SPACE, 10.0 ** 9
        try:
            self.assertEqual((5, []), self.work(lambda mutated, n: True, lambda n: ""))
        finally:
            run.LEAST_SPACE = saved

    def test_only_its_own_game_is_stopped(self):
        """Another program of the same name goes on. On 2026-12-24 a kill by name ended every python.exe."""
        other = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"])
        try:
            self.assertTrue(run.run_game_once(sys.executable, self.tree, ["-c", "import time; time.sleep(60)"], 1)[0])
            self.saved[2](0.5)  # time.sleep, which setUp() replaced
            self.assertIsNone(other.poll())
        finally:
            other.kill()
            other.wait()

    @unittest.skipIf(os.name != "nt", "a limit of Windows")
    def test_a_game_gets_only_so_much_memory(self):
        saved, run.MEMORY = run.limit_memory.__defaults__, 200 << 20
        run.limit_memory.__defaults__ = (run.MEMORY,)
        try:
            done = os.path.join(self.tree, "done")
            for size, fine in ((50, True), (600, False)):
                run.run_game_once(sys.executable, self.tree, ["-c", "a = bytearray(%d << 20); open(%r, 'w').close()" % (size, done)], 60)
                self.assertEqual(os.path.exists(done), fine)
                if fine:
                    os.remove(done)
            self.assertTrue(run.run_game_once(sys.executable, self.tree, ["-c", "import time; time.sleep(30)"], 1)[0])
        finally:
            run.limit_memory.__defaults__, run.MEMORY = saved, saved[0]

    def test_pause(self):
        """The run stops between two mutants, says so, and goes on without losing one."""
        old, run.PAUSE = run.PAUSE, os.path.join(self.tree, "PAUSE")
        seen = []

        def sleep(s):  # what happens while the lane waits: nothing is built or played
            seen.append(os.path.exists(run.PAUSE + "D"))
            if len(seen) == 3:
                os.remove(run.PAUSE)
        run.time.sleep = sleep
        try:
            open(run.PAUSE, "w").close()
            rc, statuses = self.work(lambda m, n: True, lambda n: self.SAME)
            self.assertEqual((rc, statuses, seen), (0, ["survived"] * 12, [True] * 3))
            self.assertFalse(os.path.exists(run.PAUSE + "D"))
            open(run.PAUSE, "w").close()
            self.assertTrue(run.pause_wanted())
            self.assertFalse(run.pause_wanted(run.time.time() + run.PAUSE_AT_MOST + 1))  # forgotten
        finally:
            run.PAUSE = old

    def test_a_pause_lasts_as_long_as_the_process_that_asked(self):
        """2026-12-25: a pause ended after an hour, while recordings were to be made."""
        late = run.time.time() + 10 * run.PAUSE_AT_MOST
        with mock.patch.object(run, "PAUSE", os.path.join(self.tree, "PAUSE")):
            other = subprocess.Popen([sys.executable, "-c", "input()"], stdin=subprocess.PIPE)
            with open(run.PAUSE, "w") as f:
                f.write(str(other.pid))
            self.assertTrue(run.pause_wanted(late))
            other.communicate(b"\n")
            self.assertFalse(run.pause_wanted())
            self.assertFalse(run.pause_wanted(late))
            os.remove(run.PAUSE)
            self.assertFalse(run.pause_wanted())

    def test_no_pause_ends_while_a_round_plays(self):
        import gate
        import machine
        now, waits = [1000.0], []

        def sleep(s):
            waits.append(s)
            now[0] += s
            if len(waits) == 100:  # the round is over
                slot.__exit__()
        with mock.patch.object(machine, "STATE", self.tree), mock.patch.object(run, "PAUSE", os.path.join(self.tree, "PAUSE")), \
                mock.patch.object(run, "time", types.SimpleNamespace(time=lambda: now[0], sleep=sleep)):
            self.assertFalse(REPLAYING())  # no round was ever here
            slot = gate.Slot()
            slot.__enter__()
            with mock.patch.object(run, "replaying", REPLAYING):
                self.assertTrue(run.replaying())
                run.wait_while_paused("x")  # nobody asked for a pause
                self.assertEqual(run.wait_while_paused("x"), 0)
        self.assertGreaterEqual(now[0] - 1000, 200 + run.QUIET - 2)

    SAME = "x\n# end frames=1\n"
    DIFF = "x\n# diverged at frame 3\n"

    def test_normal(self):
        rc, st = self.work(lambda mut, n: True, lambda g: self.SAME if g % 2 else self.DIFF)
        self.assertEqual((rc, st), (0, ["survived", "killed"] * 6))

    def test_real_compile_errors_are_recorded(self):
        rc, st = self.work(lambda mut, n: not mut, lambda g: self.SAME)
        self.assertEqual((rc, st), (0, ["compile_error"] * 12))

    def test_broken_build_stops_and_records_nothing(self):
        rc, st = self.work(lambda mut, n: n < 5, lambda g: self.SAME)
        self.assertEqual((rc, st), (4, ["survived"] * 3))

    def test_build_that_recovers(self):
        rc, st = self.work(lambda mut, n: n not in (3, 4), lambda g: self.SAME)
        self.assertEqual((rc, len(st)), (0, 12))

    def test_no_game_starts(self):
        rc, st = self.work(lambda mut, n: True, lambda g: self.SAME if g < 4 else None)
        self.assertEqual((rc, st), (4, ["survived"] * 3))

    def test_held_rows_are_written_once(self):
        self.plan[2]["line"] = 99  # no run executes it
        rc, st = self.work(lambda mut, n: True, lambda g: None if g in (2, 3) else self.SAME)
        self.assertEqual((rc, sorted(st)), (0, ["killed", "no_coverage"] + ["survived"] * 10))

    def test_silent_twice_is_a_kill(self):
        rc, st = self.work(lambda mut, n: True, lambda g: None if g in (2, 3, 12, 13) else self.SAME)
        self.assertEqual((rc, sorted(st)), (0, ["killed"] * 2 + ["survived"] * 10))


    def test_one_early_end_is_not_a_kill(self):
        for second, status in ((self.SAME, "survived"), (self.DIFF, "killed"), ("x\n", "killed")):
            rc, st = self.work(lambda mut, n: True, lambda g: "x\n" if g == 1 else second if g == 2 else self.SAME)
            self.assertEqual((rc, st), (0, [status] + ["survived"] * 11))
            os.remove(os.path.join(self.tree, "results.jsonl"))


class CleanCheck(unittest.TestCase):
    """The check of the unmutated build at the start of a lane."""
    def check(self, outcomes):
        left, built, slept = list(outcomes), [], []
        saved = run.clean_outcome, run.msbuild, run.touch_sources, run.time.sleep, run.wait_while_paused
        run.clean_outcome = lambda *a: left.pop(0)
        run.msbuild = lambda tree: (built.append("build") or True, [])
        run.touch_sources = lambda tree: built.append("touch")
        run.time.sleep, run.wait_while_paused = slept.append, lambda tag: 0
        try:
            ok = run.reproduces(None, "tree", "_lane0", "exe", (1, 1), None, None, None, None, None)
        finally:
            run.clean_outcome, run.msbuild, run.touch_sources, run.time.sleep, run.wait_while_paused = saved
        return ok, built, sum(slept), len(left)

    def test_right_at_once(self):
        self.assertEqual(self.check(["same"]), (True, [], 0, 0))

    def test_an_object_file_of_a_mutant_is_left(self):
        self.assertEqual(self.check(["incomplete", "same"]), (True, ["touch", "build"], 0, 0))

    def test_the_computer_was_busy(self):
        self.assertEqual(self.check(["incomplete"] * 2 + ["same"]), (True, ["touch", "build"], run.CHECK_WAIT, 0))

    def test_it_gives_up(self):
        self.assertEqual(self.check(["diverged:3"] * 4), (False, ["touch", "build"], 2 * run.CHECK_WAIT, 0))

    def test_a_changed_file_gets_a_new_date_and_others_keep_theirs(self):
        with tempfile.TemporaryDirectory() as d:
            a, b = os.path.join(d, "a"), os.path.join(d, "b")
            for folder, text in ((a, "x+y"), (b, "x-y")):
                os.makedirs(os.path.join(folder, "sub"))
                for name, t in (("same.cpp", "s"), ("sub/mutant.cpp", text)):
                    with open(os.path.join(folder, name), "w") as f:
                        f.write(t)
                    os.utime(os.path.join(folder, name), (1000, 1000))
            run.replace_folder(a, b)
            with open(os.path.join(b, "sub", "mutant.cpp")) as f:
                self.assertEqual(f.read(), "x+y")
            self.assertGreater(os.path.getmtime(os.path.join(b, "sub", "mutant.cpp")), 2000)
            self.assertEqual(os.path.getmtime(os.path.join(b, "same.cpp")), 1000)
            self.assertEqual(os.path.getmtime(os.path.join(a, "sub", "mutant.cpp")), 1000)
            os.utime(os.path.join(b, "same.cpp"))  # put back after a mutant: its object file may be the mutant's
            put_back = os.path.getmtime(os.path.join(b, "same.cpp"))
            run.replace_folder(a, b)
            self.assertGreaterEqual(os.path.getmtime(os.path.join(b, "same.cpp")), put_back)
            run.replace_folder(a, os.path.join(d, "new"))
            self.assertEqual(os.path.getmtime(os.path.join(d, "new", "same.cpp")), 1000)


class Status(unittest.TestCase):
    def stopped(self, logs, running):
        import night
        with tempfile.TemporaryDirectory() as d:
            for k, text in enumerate(logs):
                with open(os.path.join(d, "lane%d.log" % k), "w") as f:
                    f.write(text)
            commands = None if running is None else ["python x/run.py --out %s --files a --lane %d" % (d.replace("\\", "/"), k) for k in running]
            return [re.sub(" at .*?:..:", ":", t) for t in night.stopped_lanes(d, commands)]

    def test_stopped_lanes_are_named(self):
        old = "lane_lane0: clean build does not reproduce baseline s1 seed 1 (incomplete); stopping\n"
        work = "lane_lane1 [3/9] survived a.cpp:1 x\n"
        self.assertEqual(self.stopped([old, work, work], [1, 2]), ["STOPPED LANE 0: " + old.strip()])
        self.assertEqual(self.stopped([old, work], []), ["STOPPED LANE 0: " + old.strip()])  # the whole run is over
        self.assertEqual(self.stopped([work, work], None), [])
        self.assertEqual(self.stopped([work, work, "lane_lane2: finished\n"], [1]), ["STOPPED LANE 0: " + work.strip()])
        self.assertEqual(self.stopped([old + work, work], [0, 1]), [])  # started again

    def test_no_folder_of_the_computer_is_published(self):
        got = self.stopped(["OSError: no file C:\\Users\\Some One\\x\\a.exe\n", "b\n"], [1])
        self.assertEqual(got, ["STOPPED LANE 0: OSError: no file a.exe"])


class Parts(unittest.TestCase):
    def test_part_of_a_list(self):
        import night
        files = open(os.path.join(night.PLAN, "queue.txt")).read().split()
        self.assertEqual(night.split_name("queue:150/near10+win"), ("queue", 150))
        self.assertEqual(night.split_name("queue/win"), ("queue", 0))
        self.assertEqual(night.split_name("queue:again"), ("queue", night.AGAIN))
        some = night.files_of("queue:150/near10+win", files)
        self.assertIn("src/control/Bridge.cpp", some)
        self.assertNotIn("src/entities/Entity.cpp", some)
        self.assertEqual(some, [f for f in files if f in some])
        self.assertEqual(night.files_of("queue:150", files), files)


class Again(unittest.TestCase):
    def test_only_the_second_result_counts(self):
        r = lambda i, s: {"id": i, "status": s}  # noqa: E731
        first = [r("a", "killed"), r("b", "killed")]
        self.assertEqual(run.settled(first, {"a", "c"}), [r("b", "killed")])
        self.assertEqual(run.settled(first + [r("a", "survived")], {"a"}), [r("b", "killed"), r("a", "survived")])
        self.assertEqual(run.settled(first, ()), first)

    def test_the_list_names_known_mutants(self):
        import night
        ids = run.read_ids(night.again_file("queue"))
        self.assertGreaterEqual(len(ids), 14)
        self.assertEqual(run.read_ids(night.again_file("win")), set())
        with zipfile.ZipFile(night.prepared_zip("queue")) as z:
            for f in {i.split(":")[0] for i in ids}:
                known = {m["id"] for m in json.loads(z.read("mutants_%s.json" % os.path.basename(f)).decode())}
                self.assertFalse({i for i in ids if i.startswith(f + ":")} - known)


class Retest(unittest.TestCase):
    def test_collect_keeps_the_other_results(self):
        import night
        r = lambda i, f, s: json.dumps({"id": i, "file": f, "status": s})  # noqa: E731
        old = [r("a", "x.cpp", "survived"), r("b", "x.cpp", "killed"), r("c", "y.cpp", "killed")]
        got = [json.loads(l) for l in night.with_earlier([r("a", "x.cpp", "killed")], old, ["x.cpp"])]
        self.assertEqual([(g["id"], g["status"]) for g in got], [("b", "killed"), ("a", "killed")])

    def test_collect_knows_moved_mutants(self):
        import night
        r = lambda i, s: json.dumps({"id": i, "file": "x.cpp", "status": s})  # noqa: E731
        got = night.with_earlier([r("new", "survived")], [r("old", "killed"), r("b", "killed")], ["x.cpp"], {"new": "old"})
        self.assertEqual([json.loads(g)["id"] for g in got], ["b", "new"])

    def test_retests_rank_last(self):
        import night
        folders = sorted(["2026-11-22-full", "2026-12-23-pilot", "2026-12-23-retest-cam", "2026-12-23-retest-hangs"])
        self.assertEqual(folders[2:], ["2026-12-23-retest-cam", "2026-12-23-retest-hangs"])
        # measured before these lists began: their own published results have the date of the lists
        measured = set()
        for path in glob.glob(os.path.join(night.HERE, "results", "*", "results.jsonl")):
            if os.path.basename(os.path.dirname(path)) not in [night.DATE + "-" + n for n in ("queue", "calls", "cam", "hangs", "near10", "win", "lap1", "lap2")]:
                with open(path) as f:
                    measured |= {json.loads(l)["file"] for l in f}
        lists = [open(os.path.join(night.PLAN, n + ".txt")).read().split() for n in ("near10", "win", "lap1", "lap2", "all")]
        self.assertEqual(sorted(sum(lists[:4], [])), sorted(lists[4]))  # every file once
        self.assertEqual(len(set(lists[4])), 86)
        for name in ("near10", "win", "lap1", "lap2"):  # these folders sort anywhere: they may not share a file with the others
            self.assertFalse(measured & set(open(os.path.join(night.PLAN, name + ".txt")).read().split()))

    def test_a_begun_list_learns_of_new_files(self):
        import night
        with tempfile.TemporaryDirectory() as d:
            out, new = os.path.join(d, "out"), os.path.join(d, "new")
            os.makedirs(new)
            with open(os.path.join(new, "coverage_map.json"), "w") as f:
                json.dump({"runs": {}, "files": {"a.cpp": {}, "b.cpp": {}}}, f)
            night.refresh(out, new)  # not begun: nothing to do
            self.assertFalse(os.path.exists(out))
            os.makedirs(out)
            with open(os.path.join(out, "coverage_map.json"), "w") as f:
                json.dump({"runs": {}, "files": {"a.cpp": {}}}, f)
            night.refresh(out, new)
            with open(os.path.join(out, "coverage_map.json")) as f:
                self.assertIn("b.cpp", json.load(f)["files"])

    def test_start_commit_has_the_source(self):
        import night
        c = night.start_commit()
        self.assertEqual(night.git("rev-parse", c + ":src").stdout, night.git("rev-parse", night.SOURCE + ":src").stdout)

    def test_lists(self):
        import night
        self.assertEqual(len(night.only_ids("cam")), 522)
        self.assertEqual(len(night.only_ids("hangs")), 175)
        self.assertEqual(len(night.earlier_ids("hangs")), 14)
        self.assertIsNone(night.only_ids("win"))
        self.assertTrue(night.prepared_zip("win").endswith("prepared.zip"))


class Published(unittest.TestCase):
    def test_no_folders_of_this_computer(self):
        import json
        import night
        for path in ("F:\\Some Code\\x\\re3-mutlane2\\src\\a.cpp(5,1): error C2676", "/w /x F:/Some/re3-start-mutlane0/build/re3.vcxproj]"):
            line = json.dumps({"id": "src/a.cpp:5:x", "by": path})
            got = json.loads(night.without_folders(line))
            self.assertEqual(got["id"], "src/a.cpp:5:x")
            self.assertNotRegex(got["by"], "Some|F:")
            self.assertRegex(got["by"], r"re3-\S*mutlane\d[\\\\/](src|build)")
        for line in ('{"original": "a ? b : c/d", "by": "s5_seed1"}', '{"by": "case A::B: x/y"}'):
            self.assertEqual(night.without_folders(line), line)


class PauseFromTheCommandLine(unittest.TestCase):
    """2026-12-26: --pause failed with a NameError, and with a relative path it was "quiet" at once."""

    def test_relative_paths_find_the_lanes(self):
        import night
        with tempfile.TemporaryDirectory() as d:
            here = os.path.abspath(d).replace("\\", "/")
            said = "python %s/tools/mutation/run.py a.cpp --lane 2\npython X:/other/tools/mutation/run.py a.cpp --lane 0\n" % here
            old = os.getcwd()
            try:
                os.chdir(os.path.dirname(here))
                with mock.patch.object(night.subprocess, "run", lambda *a, **k: mock.Mock(returncode=0, stdout=said)):
                    for tree in (here, here.upper(), here.replace("/", "\\"), "./" + os.path.basename(here), "../%s/%s" % (os.path.basename(os.path.dirname(here)), os.path.basename(here))):
                        self.assertEqual({"2"}, night.lanes_running(tree), tree)
            finally:
                os.chdir(old)

    def test_only_what_has_no_result_is_left(self):
        import run
        plan = [{"id": i} for i in "abc"]
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(plan, run.left(plan, d, set()))
            with open(os.path.join(d, "results_lane1.jsonl"), "w") as f:
                f.write("".join('{"id": "%s", "status": "killed"}\n' % i for i in "abc"))
            self.assertEqual([], run.left(plan, d, set()))
            self.assertEqual([{"id": "b"}], run.left(plan, d, {"b"}))  # to be tested once more

    def test_pause_names_its_owner(self):
        import night
        for quiet, code in ((True, 0), (False, 1)):
            asked = []
            with mock.patch.object(night, "pause", lambda tree, **k: asked.append(k) or quiet), mock.patch.object(sys, "argv", ["night.py", "--pause", "--for", "7"]):
                self.assertEqual(code, night.main() or 0)
            self.assertEqual([{"owner": 7}], asked)

    def test_a_pause_from_a_shell_names_the_program_behind_it(self):
        """2026-12-26: without --for a pause ended after an hour, beside the last games of a check."""
        import night
        chain = {9: (8, "python.exe"), 8: (7, "bash.exe"), 7: (6, "cmd.exe"), 6: (5, "editor.exe"), 5: (4, "explorer.exe")}
        self.assertEqual(night.who_asks(chain, 9), 6)
        self.assertIsNone(night.who_asks({**chain, 6: (5, "powershell.exe")}, 9))  # by hand, from a console of its own
        self.assertIsNone(night.who_asks({9: (8, "python.exe"), 8: (9, "bash.exe")}, 9))
        self.assertIsNone(night.who_asks({9: (8, "python.exe")}, 9))  # its shell has ended already
        for found, asks in ((chain, [{"owner": 6}]), ({}, [])):
            asked = []
            with mock.patch.object(night, "pause", lambda tree, **k: asked.append(k) or True), mock.patch.object(sys, "argv", ["night.py", "--pause"]), \
                    mock.patch.object(night, "processes", lambda: found), mock.patch.object(night.os, "getpid", lambda: 9), mock.patch.object(sys, "stderr"):
                if asks:
                    self.assertEqual(0, night.main())
                else:
                    self.assertRaises(SystemExit, night.main)
            self.assertEqual(asks, asked)


if __name__ == "__main__":
    unittest.main(warnings="ignore")
