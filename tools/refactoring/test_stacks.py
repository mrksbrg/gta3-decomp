import os
import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate  # noqa: E402
import stacks  # noqa: E402

SLEEPER = [sys.executable, "-c", "import time; time.sleep(60)"]


@unittest.skipUnless(sys.platform == "win32", "needs Windows")
class Stacks(unittest.TestCase):
    def test_a_waiting_program(self):
        p = subprocess.Popen(SLEEPER)
        try:
            time.sleep(0.5)
            text = stacks.report(p.pid)
            self.assertIsNone(p.poll())  # looking at it does not end it
        finally:
            p.kill()
            p.wait()
        self.assertIn("look 2, thread", text)
        self.assertRegex(text, "WaitFor(Single|Multiple)Object")  # newer Pythons sleep with the second

    def test_no_such_program(self):
        self.assertEqual([], stacks.stacks(3))

    def test_the_gate_notes_a_hang_and_ends_the_game(self):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(gate.machine, "STATE", d), mock.patch.object(gate.machine, "GAME_DIR", d):
            trace = os.path.join(d, "s1_seed1.csv")
            with open(trace, "w") as f:
                f.write("1,2\n741,14860,8aa5\n")
            started, real = [], subprocess.Popen

            def popen(*a, **k):
                started.append(real(*a, **k))
                return started[-1]
            with mock.patch.object(gate.subprocess, "Popen", popen):
                self.assertIsNone(gate.run_or_note_the_hang(SLEEPER, 0.5, trace))
            self.assertIsNotNone(started[0].poll())
            notes = os.listdir(os.path.join(d, "hangs"))
            self.assertEqual(1, len(notes))
            with open(os.path.join(d, "hangs", notes[0]), encoding="utf-8") as f:
                text = f.read()
            self.assertIn("the trace ends with 741,14860,8aa5", text)
            self.assertIn("look 1, thread", text)
            self.assertEqual(7, gate.run_or_note_the_hang([sys.executable, "-c", "raise SystemExit(7)"], 30, trace))
            self.assertEqual(1, len(os.listdir(os.path.join(d, "hangs"))))


if __name__ == "__main__":
    unittest.main()
