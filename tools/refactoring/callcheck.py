#!/usr/bin/env python
"""May a caller change its call of a function, although no test protects the caller? Recipe A only.

    python tools/refactoring/callcheck.py      # what is recorded, per function and call

Yes, if exactly those calls were tested: tools/mutation/calls.py puts arguments in the wrong
place, night.py replays each such fault, and every one has to be killed. A fault that cannot
show may be excused in docs/refactoring/call-exceptions.csv (id, reason); the coordinator of
the campaign gets that list, per function. A call without a recorded result does not count.
"""

import csv
import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import machine  # noqa: E402
import splits  # noqa: E402

RESULTS = os.path.join(machine.REPO, "tools", "mutation", "results", "*", "calls.jsonl")
EXCUSED = os.path.join(machine.REPO, "docs", "refactoring", "call-exceptions.csv")


def load():
    """{(function, file, first line, last line): [result]}, lines of tested.SOURCE; the newest folder wins."""
    out = {}
    for path in sorted(glob.glob(RESULTS)):
        new = {}
        with open(path) as f:
            for r in map(json.loads, f):
                new.setdefault((r["callee"], r["file"], r["line"], r["last"]), []).append(r)
        out.update(new)
    return out


def excused():
    if not os.path.exists(EXCUSED):
        return {}
    with open(EXCUSED, newline="", encoding="utf-8") as f:
        return {r["id"]: r["reason"] for r in csv.DictReader(f) if r["reason"].strip()}


def alive(rows, fine):
    return [r for r in rows if r["status"] != "killed" and r["id"] not in fine]


def allowed(callee, rel, function, found, results=None, fine=None):
    """Why the changed lines of `function` in `rel` are not all tested calls of `callee`, or None.
    `found`: reach.lines() of the step."""
    results, fine = load() if results is None else results, excused() if fine is None else fine
    root, mine = splits.root(rel), [l for l in found if l.file == rel and l.function == function]
    if not mine:
        return "no changed line of it could be traced"
    for l in mine:
        rows = next((rs for (c, f, a, b), rs in results.items() if c == callee and f == root and l.at and a <= l.at <= b), None)
        if rows is None:
            return "line %d is no tested call of %s" % (l.line, callee)
        left = alive(rows, fine)
        if left:
            return "line %d: %d of %d faults in this call went unnoticed" % (l.line, len(left), len(rows))
    return None


def main():
    fine = excused()
    for (callee, rel, line, _), rows in sorted(load().items()):
        left = alive(rows, fine)
        print("%-4s %s in %s:%d, %d faults%s" % ("no" if left else "ok", callee, rel, line, len(rows),
                                                 ": unnoticed " + ", ".join(r["op"] for r in left) if left else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
