"""python -m unittest tools.refactoring.test_refusals"""
import io
import json
import os
import shutil
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import refusals  # noqa: E402

GOOD = "scope   ok, src/core/Pad.cpp  [0s]\nguard   ok  [1s]\nscore   UP Pad.cpp 8.00 -> 9.00  [3s]\ncommit  abc123  [9s]\n"
BAD = "scope   ok, src/core/Pad.cpp  [0s]\nscore   FAIL: Pad.cpp 8.00 -> 7.90 (C:\\Users\\somebody\\x.cpp)  [2s]\n"


class Refusals(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.dir)

        known = mock.patch.object(refusals, "known", lambda: ({"scope", "guard", "score", "commit"}, {"src/core/Pad.cpp"}, ["c:/work/game"]))
        known.start()
        self.addCleanup(known.stop)

    def log(self, name, *said, **more):
        with open(os.path.join(self.dir, name), "w", encoding="utf-8") as f:
            for when, kind, text in said:
                f.write(json.dumps({"timestamp": when, "cwd": more.get("cwd", "C:\\Work\\game\\src"), "message": {"content": [{"type": kind, "content": [{"type": "text", "text": text}]}]}}) + "\n")
            f.write("no json, \"tool_result\" scope \n")

    def test_what_is_counted(self):
        self.log("a.jsonl", ("2026-12-26T10:00:00Z", "tool_result", GOOD + BAD), ("2026-12-26T11:00:00Z", "tool_result", BAD),  # printed again
                 ("2026-12-25T10:00:00Z", "tool_result", BAD.replace("7.90", "7.80")),  # too old
                 ("2026-12-26T12:00:00Z", "text", BAD.replace("7.90", "7.70")))  # somebody writes about it
        rows, times = refusals.read(self.dir, "2026-12-26")
        self.assertEqual([("passed", ""), ("refused", "score")], [(r["result"], r["check"]) for r in rows])
        self.assertEqual(["src/core/Pad.cpp"] * 2, [r["files"] for r in rows])
        self.assertEqual({"scope": [0, 0], "guard": [1], "score": [2, 2], "commit": [6]}, dict(times))

    def test_nothing_private_gets_out(self):
        """planted: names, paths and words of a log in every place that a line of step.py has"""
        self.log("a.jsonl", ("2026-12-26T10:00:00Z", "tool_result", "scope   ok, src/core/Pad.cpp, src/secret/Somebody.cpp of Somebody  [0s]\nsecret  Somebody  [1s]\n"
                                                                    "score   FAIL: not better, says Somebody in C:\\Users\\Somebody\\x.cpp  [2s]\n"),
                 ("2026-12-26T10:00:00Z", "tool_result", BAD.replace("8.00 -> 7.90", "Somebody's password")))
        self.log("b.jsonl", ("2026-12-26T10:00:00Z", "tool_result", GOOD), cwd="C:\\Work\\game-of-somebody")  # another project
        out, table = io.StringIO(), os.path.join(self.dir, "out.csv")
        with mock.patch.object(sys, "stdout", out):
            refusals.main([self.dir, "--out", table])
        with open(table, encoding="utf-8") as f:
            text = f.read()
        self.assertEqual(3, len(text.splitlines()))
        for word in ("omebody", "ecret", "Users", "password", "C:"):
            self.assertNotIn(word, text + out.getvalue())
        self.assertIn("score does not rise", text)

    def test_no_table_in_a_repository(self):
        os.makedirs(os.path.join(self.dir, "repo", ".git"))
        os.makedirs(os.path.join(self.dir, "repo", "docs"))
        for place, code in (("repo/docs/a.csv", 1), ("repo/a.csv", 1), ("a.csv", 0)):
            with mock.patch.object(sys, "stdout", io.StringIO()):
                self.assertEqual(code, refusals.main([self.dir, "--out", os.path.join(self.dir, place)]), place)
            self.assertEqual(not code, os.path.exists(os.path.join(self.dir, place)))

    def test_kinds_are_fixed(self):
        self.assertEqual("other", refusals.kind("FAIL: Somebody's own words"))
        self.assertEqual("other machine code", refusals.kind("FAIL: not the same code in x"))


if __name__ == "__main__":
    unittest.main()
