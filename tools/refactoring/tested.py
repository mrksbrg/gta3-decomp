#!/usr/bin/env python
"""What do the mutation results say about the lines a step changes?

    python tools/refactoring/tested.py [BASE[..TIP]]      # default: the working tree against HEAD

A replay can only be trusted where it notices faults. If the changed lines had tested
mutants and none was killed, the step FAILs: leave that code alone. If fewer than half were
killed the step is SENSITIVE: replay soon after it. Results are matched to today's lines
through SOURCE, the version they belong to; a line changed by an earlier step has none.
Lines that only move or change indentation do not count as changed. For a file made by
Recipe S the results are those of the original (splits.py).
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
import splits  # noqa: E402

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
    # without indentation, or a guard clause would lose the evidence for all it un-nests
    a, b = [[l.strip() for l in lines_of(t)] for t in (source, before)]
    m = difflib.SequenceMatcher(None, a, b, autojunk=False)
    return {b + k + 1: a + k + 1 for a, b, n in m.get_matching_blocks() for k in range(n)}


def judge(killed, survived):
    if killed + survived == 0:
        return "no mutants"
    if killed == 0:
        return "FAIL"
    return "ok" if killed >= survived else "SENSITIVE"


def check(files, base="HEAD", tip=None):
    """-> (verdict, killed, survived, [(file, line, killed, survived)])"""
    for f in files:
        splits.check_known(f, SOURCE, tip)
    recorded = splits.load(tip)
    roots = {f: splits.root(f, tip, recorded) for f in files}
    results = load(set(roots.values()))
    killed = survived = 0
    rows = []
    for f in files:
        if roots[f] not in results:
            continue
        before, after = guard.before_after(f, base)
        if tip:
            after = splits.text_of(f, tip)
        source = guard.git("show", SOURCE + ":" + roots[f]) or ""
        to_source = splits.mapping(f, before, source) if f != roots[f] else mapping(source, before)
        here = splits.names(after)
        moved = {}
        for g in files:  # functions split off since `base`: compared where they are now
            if recorded.get(g, {}).get("original") == f and not guard.before_after(g, base)[0]:
                moved.update((x.name, x.text) for x in splits.functions(splits.text_of(g, tip)) if x.name not in here)
        kept, changed = before.replace("\r\n", "\n").split("\n"), set()
        for x in splits.functions(before):
            if x.name in moved:
                kept[x.start - 1:x.end] = [""] * (x.end - x.start + 1)
                changed |= {x.start + n - 1 for n in changed_lines(x.text, moved[x.name])}
        for line in sorted(changed | changed_lines("\n".join(kept), after)):
            c = results[roots[f]].get(to_source.get(line), {})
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
