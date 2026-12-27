"""python -m unittest tools.refactoring.test_refusals"""
import json
import os
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import refusals  # noqa: E402

GOOD = "scope   ok, src/core/Pad.cpp  [0s]\nguard   ok  [1s]\nscore   UP Pad.cpp 8.00 -> 9.00  [3s]\ncommit  abc123  [9s]\n"
BAD = "scope   ok, src/core/Pad.cpp  [0s]\nscore   FAIL: Pad.cpp 8.00 -> 7.90 (C:\\Users\\somebody\\x.cpp)  [2s]\n"


class Refusals(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.dir)

    def log(self, name, *said):
        with open(os.path.join(self.dir, name), "w", encoding="utf-8") as f:
            for when, kind, text in said:
                f.write(json.dumps({"timestamp": when, "message": {"content": [{"type": kind, "content": [{"type": "text", "text": text}]}]}}) + "\n")
            f.write("no json, \"tool_result\" scope \n")

    def test_what_is_counted(self):
        self.log("a.jsonl", ("2026-12-26T10:00:00Z", "tool_result", GOOD + BAD), ("2026-12-26T11:00:00Z", "tool_result", BAD),  # printed again
                 ("2026-12-25T10:00:00Z", "tool_result", BAD.replace("7.90", "7.80")),  # too old
                 ("2026-12-26T12:00:00Z", "text", BAD.replace("7.90", "7.70")))  # somebody writes about it
        rows, times = refusals.read(self.dir, "2026-12-26")
        self.assertEqual([("passed", ""), ("refused", "score")], [(r["result"], r["check"]) for r in rows])
        self.assertEqual(["src/core/Pad.cpp"] * 2, [r["files"] for r in rows])
        self.assertEqual({"scope": [0, 0], "guard": [1], "score": [2, 2], "commit": [6]}, dict(times))

    def test_no_path_of_this_computer(self):
        for text in ("C:\\Users\\somebody\\x.cpp", "/Users/somebody/x.cpp", "F:/Code/x.cpp", "/home/somebody/x"):
            self.assertEqual("see PATH now", refusals.public("see %s now" % text))
        self.assertEqual("src/core/Pad.cpp:12 is new", refusals.public("src/core/Pad.cpp:12 is new"))


if __name__ == "__main__":
    unittest.main()
