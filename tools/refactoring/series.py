#!/usr/bin/env python
"""A series: small steps whose Code Health is judged together, not one by one.

    python tools/refactoring/series.py open --file src/peds/Ped.cpp --function CPed::Wait
    python tools/refactoring/series.py open --file src/peds/Ped.cpp --smell "duplicated leg checks"
    python tools/refactoring/step.py --series lap1-003 --recipe E --function CPed::Wait --defer-replay --commit
    python tools/refactoring/series.py close
    python tools/refactoring/series.py list

Every step is still one recipe, one function, one commit, with every check but the score's.
A series has one goal: a function with the helpers extracted from it, or one named smell.
It stays in one file (and its own header), has at most 20 steps, and a lane has one open at
a time. While it is open, its file is changed only through it.

close compares the file's score with the one at the opening. Higher: the series is kept.
Otherwise every step is reverted, newest first, one revert commit each. Both are logged in
docs/refactoring/series-log/<lane>.csv, by a commit that opens and one that closes.
"""

import argparse
import csv
import datetime
import glob
import io
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

FOLDER = "docs/refactoring/series-log"
FIELDS = ["id", "file", "goal", "opened", "start", "start_score", "steps", "closed", "end", "end_score", "result"]
MAX_STEPS = 20


def log_path(lane=None):
    return "%s/%s.csv" % (FOLDER, lane or machine.LANE)


def parse(text):
    return list(csv.DictReader(io.StringIO(text or "")))


def load():
    p = os.path.join(machine.REPO, log_path())
    if not os.path.exists(p):
        return []
    with open(p, encoding="utf-8", newline="") as f:
        return parse(f.read())


def save(rows):
    p = os.path.join(machine.REPO, log_path())
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, FIELDS, lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def open_series(rows=None):
    return next((r for r in (load() if rows is None else rows) if r["result"] == "open"), None)


def open_at(commit):
    """Ids of the series that are open in the logs of every lane at a commit."""
    names = (guard.git("ls-tree", "-r", "--name-only", commit, "--", FOLDER) or "").split()
    return [r["id"] for n in names for r in parse(guard.git("show", commit + ":" + n)) if r["result"] == "open"]


def steps(row, tip="HEAD"):
    """Commits of the series, newest first."""
    return (guard.git("log", "--format=%H", "--fixed-strings", "--grep=Series: " + row["id"],
                      row["start"] + ".." + tip, "--", "src") or "").split()


def not_reverted(row, commits):
    log = guard.git("log", "--format=%B", row["start"] + "..HEAD") or ""
    return [c for c in commits if "This reverts commit " + c not in log]


def problem(series, function, files, rows=None, count=None):
    """Why step.py must refuse this step, or None. series is the --series option."""
    row = open_series(rows)
    if series is None:
        if row and row["file"] in files:
            return "%s is open in %s: use --series %s, or close it first" % (row["id"], row["file"], row["id"])
        return None
    if row is None or row["id"] != series:
        return "series %s is not open%s" % (series, " (%s is)" % row["id"] if row else "")
    allowed = {row["file"], os.path.splitext(row["file"])[0] + ".h"}
    if set(files) - allowed:
        return "series %s is for %s only, not %s" % (series, row["file"], ", ".join(sorted(set(files) - allowed)))
    if (len(steps(row)) if count is None else count) >= MAX_STEPS:
        return "series %s has %d steps, the most allowed: close it" % (series, MAX_STEPS)
    kind, _, name = row["goal"].partition(" ")
    if kind == "function" and function != name:
        then = cppscan.functions((guard.git("show", row["start"] + ":" + row["file"]) or "").replace("\r\n", "\n"))
        if function in {f.name for f in then}:
            return "series %s is for %s and helpers extracted from it, not %s" % (series, name, function)
    return None


def commit(message, *paths):
    subprocess.run(["git", "add", "--"] + list(paths), cwd=machine.REPO, check=True, stderr=subprocess.DEVNULL)
    subprocess.run(["git", "commit", "--quiet", "-m", message], cwd=machine.REPO, check=True)


def now():
    return datetime.datetime.now().strftime("%Y-%m-%d %H:%M")


def do_open(file, goal, score):
    rows = load()
    if open_series(rows):
        raise SystemExit("%s is still open: close it first" % open_series(rows)["id"])
    numbers = [int(r["id"].rsplit("-", 1)[1]) for r in rows]
    row = dict.fromkeys(FIELDS, "")
    row.update(id="%s-%03d" % (machine.LANE, max(numbers + [0]) + 1), file=file, goal=goal, opened=now(),
               start=guard.git("rev-parse", "HEAD").strip()[:10], start_score=repr(score), result="open")
    save(rows + [row])
    commit("Open series %s: %s, %s" % (row["id"], os.path.basename(file), goal), log_path())
    return row


def do_close(score):
    """score is the file's Code Health now. Returns the closed row."""
    rows = load()
    row = open_series(rows)
    if row is None:
        raise SystemExit("no open series")
    done = steps(row)
    kept = score > float(row["start_score"])
    end = guard.git("rev-parse", "HEAD").strip()[:10]
    if not kept:
        for c in not_reverted(row, done):  # one may have been reverted already, after a replay
            r = subprocess.run(["git", "revert", "--no-edit", c], cwd=machine.REPO, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT)
            if r.returncode:
                raise SystemExit("reverting %s failed, finish it by hand and close again:\n%s"
                                 % (c[:10], r.stdout.decode("utf-8", "replace")[-600:]))
        if guard.git("diff", "--name-only", row["start"], "HEAD", "--", row["file"],
                     os.path.splitext(row["file"])[0] + ".h").strip():
            raise SystemExit("%s is not what it was at %s after the reverts" % (row["file"], row["start"]))
    row.update(steps=str(len(done)), closed=now(), end=end, end_score=repr(score), result="kept" if kept else "undone")
    save(rows)
    commit("Close series %s: %s, %d steps, %s -> %s" % (row["id"], row["result"], len(done),
                                                       row["start_score"], row["end_score"]), log_path())
    return row


def score_of(file):
    from score import Scorer
    s = Scorer()
    try:
        score = s.score_file(file)
        if score is None:
            raise SystemExit("%s has no functions to score" % file)
        return score
    finally:
        s.close()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd")
    sub.required = True
    o = sub.add_parser("open")
    o.add_argument("--file", required=True)
    g = o.add_mutually_exclusive_group(required=True)
    g.add_argument("--function", help="this function and the helpers extracted from it")
    g.add_argument("--smell", help="one named smell in the file, such as one duplicated block")
    sub.add_parser("close")
    sub.add_parser("list")
    a = p.parse_args()
    if a.cmd == "list":
        for r in load():
            print("%(id)s %(result)-6s %(file)s, %(goal)s: %(start_score)s -> %(end_score)s, %(steps)s steps" % r)
        return 0
    if (guard.git("status", "--porcelain", "--untracked-files=no") or "").strip():
        raise SystemExit("commit or revert your changes first")
    if a.cmd == "open":
        file = a.file.replace("\\", "/")
        if not os.path.exists(os.path.join(machine.REPO, file)):
            raise SystemExit("no such file: " + file)
        if a.function:
            with open(os.path.join(machine.REPO, file), "rb") as f:
                text = f.read().decode("utf-8", "replace").replace("\r\n", "\n")
            if a.function not in {f.name for f in cppscan.functions(text)}:
                raise SystemExit("no function %s in %s" % (a.function, file))
        row = do_open(file, "function " + a.function if a.function else "smell " + a.smell, score_of(file))
        print("opened %(id)s for %(file)s, %(goal)s, at %(start_score)s" % row)
        return 0
    row = open_series()
    if row is None:
        raise SystemExit("no open series")
    row = do_close(score_of(row["file"]))
    print("%(id)s %(result)s: %(steps)s steps, %(start_score)s -> %(end_score)s" % row)
    import gate
    waiting = set(gate.pending("HEAD")) & set(steps(row))
    if waiting:
        print("%d of its steps still wait for their replay (gate.py pending)" % len(waiting))
    return 0 if row["result"] == "kept" else 1


if __name__ == "__main__":
    sys.exit(main())
