#!/usr/bin/env python
"""Which functions may be refactored, by the mutation results of all files.

    python tools/refactoring/ready.py            # rewrite docs/refactoring/ready-functions.csv
    python tools/refactoring/ready.py --check    # only show what would change

It also writes function-scores.csv: every tested function, and how many of the faults put into it
the replay noticed. A small share means: write a scenario, or reread the diff twice.

Two bars, both on the mutants that some harness run reaches: at least 50% of the file's are
killed, and at least 5 of the function's are tested and 50% of those killed. Any other
function may only be changed if the compiled code stays identical (identical.py). Functions that Recipe S moved are listed under
their new file, with the original's results; the original's score also stays the bar for the
new file, so that a split can neither free nor block anything.

A kill that rests on one single hang or early end is not certain, because the unmutated game
does that too now and then. A function has to pass its bar without those kills; the columns
show the counts with them. The retest (night.py hangs) settles them.
"""

import collections
import csv
import glob
import io
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import splits  # noqa: E402
import tested  # noqa: E402

FILE_BAR = FUNCTION_BAR = 0.5
AT_LEAST = 5
LIST = os.path.join(machine.REPO, "docs", "refactoring", "ready-functions.csv")
SCORES = os.path.join(machine.REPO, "docs", "refactoring", "function-scores.csv")  # all that were tested
HEAD = ["file", "function", "tested", "killed", "covered_score", "unreached"]


def measure():
    """{file: {function: Counter(status)}}; the newest results folder of a file wins."""
    found = {}
    for path in sorted(glob.glob(tested.RESULTS), key=os.path.dirname):
        here = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
        with open(path, encoding="utf-8") as f:
            for r in map(json.loads, f):
                here[r["file"]][r["function"]][r["status"]] += 1
                here[r["file"]][r["function"]]["uncertain"] += uncertain(r)
        found.update(here)
    return found


def uncertain(r):
    return r["status"] == "killed" and bool(re.search(r"(timeout|incomplete)$", r.get("by") or ""))


def score(counters):
    """(tested, killed, unreached) of some counters together."""
    c = sum(counters, collections.Counter())
    return c["killed"] + c["survived"], c["killed"], c["no_coverage"]


def file_scores(results):
    """{file: covered score} of the files with at least one tested mutant."""
    s = {f: score(fs.values()) for f, fs in results.items()}
    return {f: k / n for f, (n, k, _) in s.items() if n}


def blocked(files, results=None):
    """[(file, score)] of the files that are measured and under the bar."""
    scores = file_scores(measure() if results is None else results)
    return [(f, scores[splits.root(f)]) for f in files if scores.get(splits.root(f), 1) < FILE_BAR]


def unready(files, base="HEAD"):
    """[(file, function, why)]: changed functions that no test protects well enough, so that
    only identical code allows the change. A helper that the campaign extracted has no results
    of its own: there the mutants on its lines decide."""
    with open(LIST, newline="") as f:
        listed = {tuple(r[:2]) for r in csv.reader(f)}
    low = {f for f, _ in blocked(files)}
    out = []
    for f in files:
        before, after = guard.before_after(f, base)
        existing = splits.names(before)
        original = splits.names(guard.git("show", tested.SOURCE + ":" + splits.root(f)) or "")
        for name in cppscan.changed_functions(before, after)[0]:
            if name not in existing or (f, name) in listed and f not in low:
                continue
            if name in original or f in low:
                out.append((f, name, "not in ready-functions.csv"))
            elif tested.check([f], base)[0] in ("no mutants", "FAIL"):
                out.append((f, name, "a helper without killed mutants"))
    return out


def rows(results):
    scores = file_scores(results)
    now = {}  # where split-off functions are; the last split of a function wins
    recorded = splits.load()
    for new in recorded:
        if not splits.text_of(new):
            continue  # split off on the branch of another lane, and not in this copy yet
        splits.trace(new)
        top = splits.root(new, rows=recorded)
        for name in splits.names(splits.text_of(new)) - splits.names(splits.text_of(top)):
            now[(top, name)] = new
    out = []
    for f in sorted(results):
        if scores.get(f, 0) < FILE_BAR:
            continue
        for fn, c in results[f].items():
            n, k, u = score([c])
            if n >= AT_LEAST and (k - c["uncertain"]) / n >= FUNCTION_BAR:
                out.append([now.get((f, fn), f), fn, n, k, "%.2f" % (k / n), u])
    return sorted(out, key=lambda r: (r[0], -r[2], r[1]))


def all_scores(results):
    """Every tested function: how many faults were put into it and noticed, weakest first per file."""
    out = []
    for f in sorted(results):
        for fn, c in results[f].items():
            n, k, u = score([c])
            if n:
                out.append([f, fn, n, k, "%.2f" % (k / n), u])
    return sorted(out, key=lambda r: (r[0], float(r[4]), r[1]))


def file_table(rows):
    """A table for people from the rows of all_scores(), the weakest files first."""
    files = {}
    for f, _, n, k, _, _ in rows:
        a, b = files.get(f, (0, 0))
        files[f] = a + n, b + k
    tested, noticed = (sum(v[i] for v in files.values()) for i in (0, 1))
    low = sum(k / n < FILE_BAR for n, k in files.values())
    lines = ["# Planted faults per file", "",
             "Written by `tools/refactoring/ready.py` from `function-scores.csv`. Tested: faults on lines that a run",
             "executes. Noticed: the replay differed. The replays here did not compare pictures, so faults that only",
             "change a drawing count as not noticed. Nor did they compare the third file beside a trace",
             "(`<trace>.state.csv`, since 2026-12-26), which only the rounds do: so all scores are measured alike.", "",
             "%d files, %d faults tested, %d noticed (%d%%), %d files under %d%%." % (len(files), tested, noticed, 100 * noticed // max(tested, 1), low, 100 * FILE_BAR), "",
             "| File | Tested | Noticed | Share |", "| --- | ---: | ---: | ---: |"]
    lines += ["| %s | %d | %d | %d%% |" % (f, n, k, 100 * k // n) for f, (n, k) in sorted(files.items(), key=lambda x: (x[1][1] / x[1][0], x[0]))]
    return "\n".join(lines) + "\n"


def main():
    results = measure()
    with open(LIST, newline="") as f:
        old = {tuple(r[:2]) for r in list(csv.reader(f))[1:]}
    new = rows(results)
    for f, s in blocked(sorted(results), results):
        print("blocked: %s, %.1f%% of its tested mutants are killed" % (f, 100 * s))
    names = {tuple(r[:2]) for r in new}
    for mark, some in (("-", old - names), ("+", names - old)):
        for r in sorted(some):
            print("%s %s %s" % ((mark,) + r))
    print("%d functions in %d files" % (len(new), len({r[0] for r in new})))
    if "--check" not in sys.argv:
        text = io.StringIO()
        csv.writer(text, lineterminator="\n").writerows([HEAD] + new)
        with open(LIST, "w", newline="\n") as f:
            f.write(text.getvalue())
        with open(SCORES, "w", newline="\n") as f:
            csv.writer(f, lineterminator="\n").writerows([HEAD[:4] + ["share", "unreached"]] + all_scores(results))
        with open(os.path.join(os.path.dirname(SCORES), "file-scores.md"), "w", newline="\n") as f:
            f.write(file_table(all_scores(results)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
