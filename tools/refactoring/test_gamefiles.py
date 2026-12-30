#!/usr/bin/env python
"""Tests of gamefiles.py and of the tools that rely on it: python tools/refactoring/test_gamefiles.py"""

import os
import shutil
import sys
import tempfile
import types
import unittest
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "..", "mutation"), os.path.join(HERE, "..", "replay_harness")]
import gamefiles  # noqa: E402
import gate  # noqa: E402
import new_runs  # noqa: E402
import run as mutation  # noqa: E402

WATER = "data/waterpro.dat"
# plays as a game with the fault of 2026-12-25: writes its own data, with the same size
GAME = """import sys
for name in %r:
    open(name, "w").write("wrong")
trace = [a[15:] for a in sys.argv if a.startswith("-harness-trace=")][0]
open(trace, "w").write("frame\\n# end frames=3000\\n")
"""


def put(folder, name, text):
    path = os.path.join(folder, name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(text)
    os.utime(path, (1019836098, 1019836098))


def read(folder, name):
    with open(os.path.join(folder, name)) as f:
        return f.read()


class Folder(unittest.TestCase):
    def setUp(self):
        self.top = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.top)
        self.game, self.keep, self.own = (os.path.join(self.top, n) for n in ("game", "keep", "own"))
        for name in (WATER, "models/txd.img", "audio/sound.cache", "re3.ini", "gta3.exe", "re3_gate_slot0.exe", "Icons/a.ico"):
            put(self.game, name, "right")
        gamefiles.accept(self.game, self.keep)


class Check(Folder):
    def odd(self):
        with self.assertRaises(gamefiles.Changed) as e:
            gamefiles.check(self.game)
        return str(e.exception)

    def test_the_same(self):
        gamefiles.check(self.game)
        self.assertEqual(read(self.keep, WATER), "right")

    def test_other_contents_of_the_same_size(self):
        put(self.game, WATER, "wrong")
        os.utime(os.path.join(self.game, WATER))
        self.assertIn(WATER + " has other contents", self.odd())

    def test_other_size_with_the_same_time(self):
        put(self.game, WATER, "longer than it was")
        self.assertIn("other contents", self.odd())

    def test_only_another_time_is_no_change(self):
        os.utime(os.path.join(self.game, WATER))
        gamefiles.check(self.game)

    def test_gone_and_new(self):
        os.remove(os.path.join(self.game, WATER))
        put(self.game, "data/cullzone.tmp", "x")
        self.assertRegex(self.odd(), "cullzone.tmp is new; data/waterpro.dat is gone")

    def test_what_our_tools_and_a_crash_write(self):
        for name in ("harness_out/a.csv", "re3_mutant0.exe", "screen_1.png", "harness_crash.txt", "data/harness_crash.txt", "userfiles/gta3.set"):
            put(self.game, name, "x")
        gamefiles.check(self.game)

    def test_nothing_is_known_without_notes(self):
        os.remove(os.path.join(self.game, gamefiles.NOTES))
        put(self.game, WATER, "wrong")
        gamefiles.check(self.game)


class Private(Folder):
    def setUp(self):
        super().setUp()
        gamefiles.private(self.game, self.own)

    def test_all_that_the_game_needs(self):
        self.assertEqual(sorted(gamefiles.files(self.own)), ["audio/sound.cache", WATER, "models/txd.img", "re3.ini"])

    def test_a_write_stays_there_and_is_put_right(self):
        names = [WATER, "models/txd.img", "audio/sound.cache"]
        for name in names:
            with open(os.path.join(self.own, name), "w") as f:
                f.write("wrong")
        put(self.own, "data/cullzone.tmp", "x")
        gamefiles.check(self.game)
        self.assertEqual(gamefiles.refresh(self.game, self.own), sorted(names + ["data/cullzone.tmp"]))
        self.assertEqual([read(self.own, n) for n in names], ["right"] * 3)
        self.assertEqual(gamefiles.refresh(self.game, self.own), [])

    def test_a_file_that_is_gone_or_read_only(self):
        os.remove(os.path.join(self.own, WATER))
        os.chmod(os.path.join(self.game, "models/txd.img"), 0o444)
        self.addCleanup(os.chmod, os.path.join(self.game, "models/txd.img"), 0o666)
        os.remove(os.path.join(self.own, "models/txd.img"))
        self.assertEqual(len(gamefiles.refresh(self.game, self.own)), 2)
        self.assertTrue(os.access(os.path.join(self.own, "models/txd.img"), os.W_OK))

    def test_neither_folder_holds_the_other(self):
        for folder in (self.game, os.path.join(self.game, "a"), self.top):
            with self.assertRaisesRegex(RuntimeError, "holds the other"):
                gamefiles.private(self.game, folder)

    def test_no_room(self):
        with mock.patch.object(gamefiles.shutil, "disk_usage", return_value=types.SimpleNamespace(free=1 << 30)):
            with self.assertRaisesRegex(RuntimeError, "no room"):
                gamefiles.private(self.game, self.own + "2")


class Tools(Folder):
    """Each tool that starts a game, with a game that writes over the water."""

    def setUp(self):
        super().setUp()
        self.script = os.path.join(self.top, "game.py")
        with open(self.script, "w") as f:
            f.write(GAME % ([WATER],))
        self.trace = os.path.join(self.top, "trace.csv")
        real = gate.subprocess.run

        def run(cmd, **k):
            return real([sys.executable, self.script] + cmd[1:], **k)
        started = gate.subprocess.Popen

        def start(cmd, *a, **k):  # the gate starts its games with Popen, the others with run()
            return started([sys.executable, self.script] + cmd[1:] if cmd[0].endswith(".exe") and os.path.dirname(cmd[0]) == self.game else cmd, *a, **k)
        for p in (mock.patch.object(gate.machine, "GAME_DIR", self.game), mock.patch.object(gate.machine, "STATE", self.top),
                  mock.patch.object(gate.subprocess, "run", run), mock.patch.object(gate.subprocess, "Popen", start)):
            p.start()
            self.addCleanup(p.stop)
        self.exe = os.path.join(self.game, "gta3.exe")

    def test_the_gate_stops(self):
        with self.assertRaises(gamefiles.Changed):
            gate.play(self.exe, "newgame", 1, self.trace)
        os.remove(self.trace)
        with self.assertRaises(gamefiles.Changed):  # and does not start again
            gate.play(self.exe, "newgame", 1, self.trace)
        self.assertFalse(os.path.exists(self.trace))

    def test_new_runs_stops(self):
        with self.assertRaises(gamefiles.Changed):
            new_runs.play(self.exe, "s1_seed1", "x", self.trace)

    def test_a_game_that_writes_nothing_plays(self):
        with open(self.script, "w") as f:
            f.write(GAME % ([],))
        self.assertEqual(gate.play(self.exe, "newgame", 1, self.trace), "same")


class Worker(Folder):
    def test_a_planted_fault_cannot_reach_the_game(self):
        """The loop of run.py itself, with the build and the game replaced."""
        out, tree = os.path.join(self.top, "out"), os.path.join(self.top, "tree")
        os.makedirs(out), os.makedirs(tree)
        put(self.top, "clean.exe", "x")
        played = []

        def game(exe, game_dir, args, timeout):
            played.append((game_dir, read(game_dir, WATER)))
            with open(os.path.join(game_dir, WATER), "w") as f:
                f.write("wrong")
            with open(os.path.join(out, "last_mutantL.csv"), "w") as f:
                f.write("frame\n# end frames=3000\n")
            return False, 1.0
        ms = [{"id": "m%d" % i, "file": "src/a.cpp", "line": 1, "op": "x"} for i in (1, 2)]
        args = types.SimpleNamespace(game_dir=self.game, lane=None, until=None, hours=None, only_survivors_of=None, frames=3000)
        with mock.patch.multiple(mutation, run_game=game, msbuild=lambda *a: (True, []), exe_of=lambda t: os.path.join(self.top, "clean.exe"),
                                 apply_mutant=lambda *a: ("p", "o"), restore=lambda *a: None, wait_while_paused=lambda t: 0,
                                 nearly_full=lambda *a: None, private_folder=lambda t: self.own):
            mutation.worker(args, out, ["src/a.cpp"], ms, {"src/a.cpp": {1: [(1, 1)]}}, {"1": "newgame"}, 0, 6, out, {(1, 1): 1.0}, tree, "L")
        self.assertEqual(played, [(self.own, "right")] * 2)
        self.assertEqual(read(self.game, WATER), "right")
        self.assertEqual([r["wrote"] for r in mutation.load_results(out)], [[WATER]] * 2)


class Drift(unittest.TestCase):
    def test_many_baselines_that_drift_are_no_pass(self):
        top = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, top)

        def play(exe, scenario, seed, trace, expect=None, timeout=120, state=None):
            with open(trace, "w") as f:
                f.write("new")
            return "same" if expect is None or read(top, os.path.basename(expect)) == "new" else "diverged:3"
        with mock.patch.object(gate, "BASE_DIR", top), mock.patch.object(gate, "STATE_DIR", top), mock.patch.object(gate, "play", play), mock.patch.object(gate, "DRIFTED", set()):
            got = []
            for k in range(1, 6):
                key = gate.hashlib.sha1(b"x").hexdigest()[:8]
                base = "s%d_seed1_%s_f%d.csv" % (k, key, gate.FRAMES)
                put(top, base, "old")
                got.append((gate.check_run("s%d_seed1" % k, "x", "exe", top)[1], read(top, base)))
        self.assertEqual(got, [("ok", "new")] * 3 + [("ERROR", "old")] * 2)
        self.assertEqual(read(top, "s1_seed1_%s_f%d.csv.before" % (key, gate.FRAMES)), "old")


if __name__ == "__main__":
    unittest.main()
