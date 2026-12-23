#!/usr/bin/env python
"""What do the mutation results say about the lines a step changes?

    python tools/refactoring/tested.py [BASE[..TIP]]      # default: the working tree against HEAD

A replay can only be trusted where it notices faults. If the changed lines had tested
mutants and none was killed, the step FAILs: leave that code alone. If fewer than half were
killed the step is SENSITIVE: replay soon after it. Results are matched to today's lines
through SOURCE, the version they belong to; a line changed by an earlier step has none.
Lines that only move or change indentation do not count as changed.
"""

import collections
import difflib
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import guard  # noqa: E402
import machine  # noqa: E402

SOURCE = "c00f8a95"
RESULTS = os.path.join(machine.REPO, "tools", "mutation", "results", "*", "results.jsonl")


def lines_of(text):
    return text.replace("\r\n", "\n").split("\n")


def load(files):
    """{file: {line in SOURCE: Counter(status)}}; the newest results folder wins."""
    found = {}
    for path in sorted(glob.glob(RESULTS), key=os.path.dirname):
        here = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
        with open(path, encoding="utf-8") as f:
            for l in f:
                m = re.search(r'"file": "([^"]+)"', l)
                if m and m.group(1) in files:
                    r = json.loads(l)
                    here[r["file"]][r["line"]][r["status"]] += 1
        found.update(here)
    return found


def changed_lines(before, after):
    """Lines of `before` (from 1) whose text, without indentation, is not in the same order after."""
    a, b = [[l.strip() for l in lines_of(t)] for t in (before, after)]
    out = set()
    for tag, i1, i2, _, _ in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag in ("replace", "delete"):
            out |= {i + 1 for i in range(i1, i2) if a[i]}
    return out


def mapping(source, before):
    """{line of `before`: line of `source`} for unchanged lines."""
    m = difflib.SequenceMatcher(None, lines_of(source), lines_of(before), autojunk=False)
    return {b + k + 1: a + k + 1 for a, b, n in m.get_matching_blocks() for k in range(n)}


def judge(killed, survived):
    if killed + survived == 0:
        return "no mutants"
    if killed == 0:
        return "FAIL"
    return "ok" if killed >= survived else "SENSITIVE"


def check(files, base="HEAD", tip=None):
    """-> (verdict, killed, survived, [(file, line, killed, survived)])"""
    results = load(set(files))
    killed = survived = 0
    rows = []
    for f in files:
        if f not in results:
            continue
        before, after = guard.before_after(f, base)
        if tip:
            after = guard.git("show", tip + ":" + f) or ""
        to_source = mapping(guard.git("show", SOURCE + ":" + f) or "", before)
        for line in sorted(changed_lines(before, after)):
            c = results[f].get(to_source.get(line), {})
            k, s = c.get("killed", 0), c.get("survived", 0)
            if k + s:
                killed, survived = killed + k, survived + s
                rows.append((f, line, k, s))
    return judge(killed, survived), killed, survived, rows


def main():
    base, _, tip = (sys.argv[1] if len(sys.argv) > 1 else "HEAD").partition("..")
    names = guard.git(*(["diff", "--name-only", base] + ([tip] if tip else []) + ["--", "src"])).split()
    verdict, k, s, rows = check(names, base, tip or None)
    for r in rows:
        print("  %s:%d killed %d survived %d" % r)
    print("%s: %d killed, %d survived on the changed lines" % (verdict, k, s))
    return 1 if verdict == "FAIL" else 0


if __name__ == "__main__":
    sys.exit(main())
