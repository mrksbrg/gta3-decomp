#!/usr/bin/env python
"""Tests of run.py's worker without a compiler or a game: python tools/mutation/test_run.py"""

import argparse
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import run  # noqa: E402


class Worker(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.tree = self.tmp.name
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

    def tearDown(self):
        run.msbuild, run.run_game, run.time.sleep = self.saved
        self.tmp.cleanup()

    def work(self, builds, trace):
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
        args = argparse.Namespace(game_dir=self.tree, lane=None, hours=0, only_survivors_of=None, frames=1)
        rc = run.worker(args, self.tree, ["src/a.cpp"], self.plan, {"src/a.cpp": {1: [(1, 1)]}}, {"1": "newgame"},
                        0, 6, self.tree, {(1, 1): 1.0}, self.tree, "")
        p = os.path.join(self.tree, "results.jsonl")
        rows = [json.loads(l) for l in open(p)] if os.path.exists(p) else []
        self.assertNotIn("-", open(self.path).read())  # always restored
        return rc, [r["status"] for r in rows]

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
        rc, st = self.work(lambda mut, n: True, lambda g: None if g == 2 else self.SAME)
        self.assertEqual((rc, sorted(st)), (0, ["killed", "no_coverage"] + ["survived"] * 10))

    def test_single_silent_games_are_kills(self):
        rc, st = self.work(lambda mut, n: True, lambda g: None if g in (2, 12) else self.SAME)
        self.assertEqual((rc, sorted(st)), (0, ["killed"] * 2 + ["survived"] * 10))


if __name__ == "__main__":
    unittest.main(warnings="ignore")
