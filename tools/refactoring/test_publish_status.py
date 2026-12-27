import os
import stat
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import publish_status as ps  # noqa: E402

NONE = {"blocked": []}


def one(**more):
    return dict({"lane": "mac", "since": 100, "what": "Disk is full, free some space"}, **more)


class TheList(unittest.TestCase):
    def test_right_ones(self):
        self.assertEqual(NONE, ps.checked(NONE, NONE, 200))
        two = ps.checked({"blocked": [one(lane="win", what="x" * ps.MOST), one()]}, NONE, 100)
        self.assertEqual(["mac", "win"], [b["lane"] for b in two["blocked"]])

    def test_a_lane_that_stays_blocked_keeps_its_time(self):
        old = {"blocked": [one(since=50)]}
        self.assertEqual([50, 90], [b["since"] for b in ps.checked({"blocked": [one(what="Still full"), one(lane="win", since=90)]}, old, 200)["blocked"]])
        self.assertEqual(100, ps.checked({"blocked": [one()]}, NONE, 200)["blocked"][0]["since"])

    def test_wrong_ones(self):
        for b in (one(lane="lap3"), one(lane=["mac"]), one(since=201), one(since=0), one(since=1.5), one(since=True), one(since="100"), one(what=""), one(what="  "),
                  one(what="x" * (ps.MOST + 1)), one(what="f\u00fcll"), one(what="a\nb"), one(what="full\n"), one(what=3), one(more=1), {"lane": "mac"}, "mac"):
            with self.assertRaises(ps.Refused, msg=repr(b)):
                ps.checked({"blocked": [b]}, NONE, 200)
        for new in ([], {}, {"blocked": {}}, {"blocked": [], "x": 1}, {"blocked": [one(), one()]}):
            with self.assertRaises(ps.Refused, msg=repr(new)):
                ps.checked(new, NONE, 200)


class TheBranch(unittest.TestCase):
    def test_only_changes_are_pushed_on_top_of_each_other(self):
        def writable(d):  # Windows deletes no read-only file, and git's objects are read-only
            for at, _, names in os.walk(d):
                for n in names:
                    os.chmod(os.path.join(at, n), stat.S_IWRITE | stat.S_IREAD)
        with tempfile.TemporaryDirectory() as d:
            here, there = os.path.join(d, "here"), os.path.join(d, "there.git")
            for args in (["init", "-q", "--bare", there], ["init", "-q", here], ["-C", here, "remote", "add", "origin", there],
                         ["-C", here, "config", "user.name", "x"], ["-C", here, "config", "user.email", "x@example.org"]):
                subprocess.run(["git"] + args, check=True)

            def run(text, code=None):
                with mock.patch.object(ps.guard, "REPO", here), mock.patch.object(sys, "argv", ["x"] + text), mock.patch("builtins.print"):
                    self.assertEqual(code, ps.main())
                    return ps.published()
            self.assertEqual((None, NONE), run(["--check", '{"blocked":[]}']))
            first, content = run(['{"blocked":[]}'])
            self.assertEqual(NONE, content)
            self.assertEqual(first, run(['{"blocked":[]}'])[0])
            second, content = run(['{"blocked":[{"lane":"mac","since":100,"what":"Full"}]}'])
            self.assertEqual({"blocked": [one(what="Full")]}, content)
            self.assertEqual(second, run(['{"blocked":[{"lane":"mac","since":150,"what":"Full"}]}'])[0])
            self.assertEqual(second, run(["no list"], 1)[0])
            with mock.patch.object(ps.guard, "REPO", here):
                self.assertEqual(first, ps.git("rev-parse", second + "^"))
                self.assertEqual("status.json", ps.git("ls-tree", "-r", "--name-only", second))
            writable(d)


if __name__ == "__main__":
    unittest.main()
