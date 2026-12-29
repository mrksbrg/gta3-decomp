#!/usr/bin/env python
"""A series: small steps whose Code Health is judged together, not one by one.

    python tools/refactoring/series.py open --file src/peds/Ped.cpp --function CPed::Wait
    python tools/refactoring/series.py open --file src/peds/Ped.cpp --smell "duplicated leg checks"
    python tools/refactoring/step.py --series lap1-003 --recipe E --function CPed::Wait --defer-replay --commit
    python tools/refactoring/series.py open --file src/peds/A.cpp --file src/peds/B.cpp --helper Twice
    python tools/refactoring/series.py close
    python tools/refactoring/series.py list

Every step is still one recipe, one function, one commit, with every check but the score's.
A series has one goal: a function with the helpers extracted from it, or one named smell.
It stays in one file (and its own header, and the header of a class that gets one new member function
as Recipe E, point 2, allows it: that one line and nothing else), has at most 20 steps, and a lane has one open at
a time. While it is open, its file is changed only through it.

The one exception to "one file" is a helper that a split has copied (`--helper`): the series takes in all
the files that have a copy, and the header that declares it once it is shared (Recipe H). It is kept if no
file is lower than at the opening and at least one is higher.

A Recipe A step of a series may also change the declaration in a header and the calls in other files, and nothing else
there: argmap.py has to find every argument in its old place, in all files of the step. close then asks that none of
these files is lower than at the opening, and takes the steps back in all of them if the series is undone.

A series for whole cases of a switch (`--cases CPed::ProcessObjective`, Recipe C) holds only Recipe C steps of that
function and, as its last step, one split (Recipe S), which moves out exactly the functions that those steps have
made and the static helpers that only they call. It is kept if the old file is higher than at the opening and the new
file is not below the old one's score at the opening. Without the split it cannot be closed: `close --undo` takes it back.

A series for a function or a smell may end in a split, too: `step.py --series ID --recipe S --function F --commit` as its last
step, into one new .cpp file. The split moves helpers that the series has made, and static functions that these use. Then
the series is kept if the old file is higher than at the opening, and the new file is not below that score. It may do without.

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
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import members  # noqa: E402
import trial  # noqa: E402

FOLDER = "docs/refactoring/series-log"
FIELDS = ["id", "file", "goal", "opened", "start", "start_score", "steps", "closed", "end", "end_score", "result"]
TARGET = "target"  # one more column, only in a list with a long series: the score that it has to reach (trial.py)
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
        w = csv.DictWriter(f, FIELDS + [TARGET] * any(r.get(TARGET) for r in rows), restval="", extrasaction="ignore", lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def open_series(rows=None):
    return next((r for r in (load() if rows is None else rows) if r["result"] == "open"), None)


def most(row, closed=None):
    """How many steps the series may have: more than usual only with a goal score, as long as the trial is open"""
    return trial.LONG if row.get(TARGET) and not (trial.closed() if closed is None else closed) else MAX_STEPS


def open_at(commit):
    """Ids of the series that are open in the logs of every lane at a commit."""
    names = (guard.git("ls-tree", "-r", "--name-only", commit, "--", FOLDER) or "").split()
    return [r["id"] for n in names for r in parse(guard.git("show", commit + ":" + n)) if r["result"] == "open"]


def files_of(row):
    return row["file"].split()


def scores_of(text):
    return [float(x) for x in text.split()]


def better(start, now):
    """No file lower, at least one higher."""
    return len(start) == len(now) and all(b >= a for a, b in zip(start, now)) and any(b > a for a, b in zip(start, now))


def cases_of(row):
    """The function with the switch, if the series is one for Recipe C."""
    kind, _, name = row["goal"].partition(" ")
    return name if kind == "cases" else None


def at(commit, file):
    """The file at a commit, or as it is now."""
    text = guard.git("show", "%s:%s" % (commit, file)) if commit else guard.before_after(file)[1]
    return (text or "").replace("\r\n", "\n")


def split_moves(row, base="HEAD", tip=None):
    """Why this split does not move out exactly what the series has made, or None. A series for a function or a smell
    may leave some of it where it is, and the old file may go on using what has moved: splits.py checks the header."""
    file = files_of(row)[0]
    old, now = at(base, file), at(tip, file)
    started, before = ({f.name: f for f in cppscan.functions(t)} for t in (at(row["start"], file), old))
    made = set(before) - set(started)
    moved = set(before) - {f.name for f in cppscan.functions(now)}
    if cases_of(row) is None:
        if not made & moved:
            return "the split moves no function that the series has made"
        for n in sorted(moved - made):
            if not before[n].text.startswith("static") or not any(re.search(r"\b%s\b" % re.escape(n), cppscan.blank(before[m].text)) for m in moved - {n}):
                return "the split also moves %s, which no step of the series has made and none of the moved functions uses" % n
        return None
    if made - moved:
        return "the split leaves %s in %s" % (", ".join(sorted(made - moved)), file)
    if not made:
        return "the series has no Recipe C step before the split"
    left = cppscan.blank(now)
    for n in sorted(moved - made):
        if not before[n].text.startswith("static"):
            return "the split also moves %s, which no step of the series has made" % n
        if re.search(r"\b%s\b" % re.escape(n), left):
            return "the split also moves %s, which %s still uses" % (n, file)
        # `static` functions that nothing in the old file uses any more were used by what has moved: Recipe S leaves
        # no other, as the old file had none that nobody calls
        if not any(re.search(r"\b%s\b" % re.escape(n), cppscan.blank(before[m].text)) for m in moved - {n}):
            return "the split also moves %s, which none of the moved functions uses" % n
    return None


def recipe_of(commit):
    m = re.search(r"(?m)^Recipe: (\S+)", guard.git("log", "-1", "--format=%B", commit) or "")
    return m.group(1) if m else None


def split_step(row, commits=None):
    """The commit that splits the file, if the series has one."""
    return next((c for c in (not_reverted(row, steps(row)) if commits is None else commits) if recipe_of(c) == "S"), None)


def new_file(commit):
    names = (guard.git("diff", "--name-only", "--no-renames", "--diff-filter=A", commit + "^", commit, "--", "src") or "").split()
    return [n for n in names if n.endswith((".cpp", ".c"))]


def unfinished(row):
    """Why a series with a split cannot be closed yet, or None. Its commits are looked at again."""
    done = not_reverted(row, steps(row))
    kinds = [recipe_of(c) for c in done]
    if cases_of(row) is None and (kinds.count("S") != 1 or kinds[0] != "S"):
        return "%s may have one split (Recipe S), as its last step" % row["id"]
    if kinds.count("S") != 1 or kinds[0] != "S":
        return "%s needs exactly one split (Recipe S), as its last step" % row["id"]
    if cases_of(row) is not None and set(kinds[1:]) - {"C"}:
        return "%s holds a step that is not of Recipe C" % row["id"]
    if len(new_file(done[0])) != 1:
        return "the split of %s has to make one new .cpp file" % row["id"]
    return split_moves(row, done[0] + "^", done[0])


def cases_problem(row, function, files, recipe):
    name, file = cases_of(row), files_of(row)[0]
    if recipe not in ("C", "S"):
        return "series %s holds only Recipe C steps and one split, not Recipe %s" % (row["id"], recipe)
    if split_step(row):
        return "series %s has had its split: close it" % row["id"]
    if recipe == "C":
        more = beyond(row, files)
        if more:
            return "series %s is for %s only, not %s" % (row["id"], file, ", ".join(sorted(more)))
        return None if function == name else "series %s is for the cases of %s, not %s" % (row["id"], name, function)
    return split_problem(row, files)


def split_problem(row, files):
    """Why a split may not be the last step of this series, or None"""
    file = files_of(row)[0]
    new = [f for f in files if guard.git("cat-file", "-e", "HEAD:" + f) is None]
    if file not in files or len([f for f in new if f.endswith((".cpp", ".c"))]) != 1:
        return "the split of series %s takes %s apart into itself and one new .cpp file" % (row["id"], file)
    if any(f.endswith((".cpp", ".c")) for f in set(files) - set(new) - {file}):
        return "series %s is for %s only" % (row["id"], file)
    return split_moves(row)


def headers(row):
    """The headers a series may change: those beside its files with their names, and for a copied helper those
    that the series itself has made."""
    out = {os.path.splitext(f)[0] + ".h" for f in files_of(row)}
    if row["goal"].startswith("helper "):
        folder = os.path.dirname(files_of(row)[0])
        there = set((guard.git("ls-tree", "--name-only", row["start"], folder + "/") or "").split())
        for f in files_of(row):
            text = guard.before_after(f)[1] or ""
            out |= {folder + "/" + n for n in re.findall(r'(?m)^[ \t]*#[ \t]*include[ \t]*"([^"/]+)"', text)
                    if folder + "/" + n not in there and os.path.exists(os.path.join(machine.REPO, folder, n))}
    return out


def steps(row, tip="HEAD"):
    """Commits of the series, newest first."""
    return (guard.git("log", "--format=%H", "--fixed-strings", "--grep=Series: " + row["id"],
                      row["start"] + ".." + tip, "--", "src") or "").split()


def beyond(row, files, base="HEAD", tip=None):
    """The files of a step that its series does not cover. A class may be declared in a header with another name:
    that header may change by the declaration of the step's one new member function (members.py)."""
    more = set(files) - set(files_of(row)) - headers(row)
    if any(f.endswith(".h") for f in more):
        try:
            more &= set(members.without(files, base, tip))
        except members.Refused:
            pass  # then the header stays beyond it
    return more


def declared(row, commits):
    """[(header, name)] of the member functions that these steps have declared in headers beyond the series' own"""
    out = []
    for c in commits:
        files = (guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src") or "").split()
        if set(files) - set(files_of(row)) - headers(row):
            out += [(m.header, m.name) for m in members.of(files, c + "^", c)]
    return out


def not_reverted(row, commits):
    gone = guard.reverted(row["start"] + "..HEAD") if commits else set()
    return [c for c in commits if c not in gone]


def packs_only(files, base="HEAD", tip=None):
    """Why these files change by more than packed arguments, their declaration and their calls, or None"""
    import argmap
    problems, _ = argmap.check(files, base, tip)
    return "; ".join(problems[:3]) or None


def elsewhere(row, commits):
    """The files beyond the series' own that its Recipe A steps have changed"""
    out = set()
    for c in commits:
        if recipe_of(c) == "A":
            out |= set(beyond(row, (guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src") or "").split(), c + "^", c))
    return sorted(out)


def only_by(row, file, commits):
    """Did nothing but these commits, and what took them back, change the file since the opening?"""
    for c in (guard.git("log", "--format=%H", row["start"] + "..HEAD", "--", file) or "").split():
        back = re.search(r"This reverts commit ([0-9a-f]{40})", guard.git("log", "-1", "--format=%B", c) or "")
        if c not in commits and not (back and back.group(1) in commits):
            return False
    return True


def problem(series, function, files, rows=None, count=None, recipe=None):
    """Why step.py must refuse this step, or None. series is the --series option."""
    row = open_series(rows)
    if series is None:
        if row and set(files_of(row)) & set(files):
            return "%s is open in %s: use --series %s, or close it first" % (row["id"], row["file"], row["id"])
        return None
    if row is None or row["id"] != series:
        return "series %s is not open%s" % (series, " (%s is)" % row["id"] if row else "")
    ends = cases_of(row) is None and recipe is not None and not row["goal"].startswith("helper ")
    if ends and split_step(row):
        return "series %s has had its split: close it" % row["id"]
    if ends and recipe == "S":
        return "series %s has %d steps, the most allowed: close it" % (series, most(row)) if len(steps(row)) >= most(row) else split_problem(row, files)
    if cases_of(row) is None:
        more = beyond(row, files)
        if more:
            why = packs_only(files) if recipe == "A" and set(files) & set(files_of(row)) else ""
            if why is not None:
                return "series %s is for %s only, not %s%s" % (series, row["file"], ", ".join(sorted(more)), why and ". Recipe A may change the calls there, and nothing else: " + why)
    if (len(steps(row)) if count is None else count) >= most(row):
        return "series %s has %d steps, the most allowed: close it" % (series, most(row))
    if cases_of(row) is not None:
        return cases_problem(row, function, files, recipe)
    kind, _, name = row["goal"].partition(" ")
    if kind in ("function", "helper") and function != name:
        then = [x for f in files_of(row) for x in cppscan.functions((guard.git("show", row["start"] + ":" + f) or "").replace("\r\n", "\n"))]
        if kind == "helper" and any(f.name == name and re.search(r"\b%s\s*\(" % re.escape(function), cppscan.blank(f.text)) for f in then):
            return None  # a helper of the helper: its copies have to be shared, too
        if function in {f.name for f in then}:
            return "series %s is for %s and helpers extracted from it, not %s" % (series, name, function)
    return None


def commit(message, *paths):
    subprocess.run(["git", "add", "--"] + list(paths), cwd=machine.REPO, check=True, stderr=subprocess.DEVNULL)
    subprocess.run(["git", "commit", "--quiet", "-m", message], cwd=machine.REPO, check=True)


def now():
    return datetime.datetime.now().strftime("%Y-%m-%d %H:%M")


def in_words(score):
    return " ".join(repr(x) for x in score) if isinstance(score, list) else repr(score)


NUMBERS_FROM = "GTA3_SERIES_FROM"  # two folders of one lane that both open series: the second one counts from here


def do_open(file, goal, score, target=None):
    """`file`: one, or several with a space between them, and then a list of scores."""
    rows = load()
    if open_series(rows):
        raise SystemExit("%s is still open: close it first" % open_series(rows)["id"])
    numbers = [int(r["id"].rsplit("-", 1)[1]) for r in rows]
    numbers.append(int(os.environ.get(NUMBERS_FROM, 1)) - 1)
    row = dict.fromkeys(FIELDS, "")
    row.update(id="%s-%03d" % (machine.LANE, max(numbers + [0]) + 1), file=file, goal=goal, opened=now(),
               start=guard.git("rev-parse", "HEAD").strip()[:10], start_score=in_words(score), result="open")
    if target:
        row[TARGET] = repr(target)
    save(rows + [row])
    commit("Open series %s: %s, %s" % (row["id"], ", ".join(os.path.basename(f) for f in file.split()), goal + (", to reach %s" % target if target else "")), log_path())
    return row


def do_close(score, undo=False, others=()):
    """score is the file's Code Health now, or a list of all files'. For Recipe C: of the old and the new file.
    `others`: [(at the opening, now)] of the files beyond it that Recipe A steps have changed. Returns the closed row."""
    rows = load()
    row = open_series(rows)
    if row is None:
        raise SystemExit("no open series")
    done = steps(row)
    mine = files_of(row) + sorted(headers(row))
    apart = cases_of(row) is not None or split_step(row) is not None  # into the old file and a new one
    if undo:
        kept = False
    elif apart:
        why = unfinished(row)
        if why:
            raise SystemExit(why)
        (start,), (old, new) = scores_of(row["start_score"]), scores_of(in_words(score))
        kept = old > start and new >= start and all(b >= a for a, b in others if None not in (a, b))
    else:
        kept = better(scores_of(row["start_score"]), scores_of(in_words(score))) and all(b >= a for a, b in others if None not in (a, b))
    if kept and row.get(TARGET) and scores_of(in_words(score))[0] < float(row[TARGET]):
        kept = False
        print("%s misses its goal score %s, so all its steps are undone" % (row["id"], row[TARGET]))
    if apart:
        mine += [n for c in done for n in (guard.git("diff", "--name-only", "--diff-filter=A", c + "^", c, "--", "src") or "").split()]
    end = guard.git("rev-parse", "HEAD").strip()[:10]
    lines = [] if kept else declared(row, [c for c in done if recipe_of(c) != "A"])
    mine += [] if kept else [f for f in elsewhere(row, done) if only_by(row, f, done)]
    if not kept:
        for c in not_reverted(row, done):  # one may have been reverted already, after a replay
            r = subprocess.run(["git", "revert", "--no-edit", c], cwd=machine.REPO, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT)
            if r.returncode:
                raise SystemExit("reverting %s failed, finish it by hand and close again:\n%s"
                                 % (c[:10], r.stdout.decode("utf-8", "replace")[-600:]))
        if guard.git("diff", "--name-only", row["start"], "HEAD", "--", *mine).strip():
            raise SystemExit("%s is not what it was at %s after the reverts" % (row["file"], row["start"]))
        for h, name in lines:
            if re.search(r"\b%s\b" % re.escape(name), guard.git("show", "HEAD:" + h) or ""):
                raise SystemExit("%s still declares %s after the reverts" % (h, name))
    row.update(steps=str(len(done)), closed=now(), end=end, end_score=in_words(score), result="kept" if kept else "undone")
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


def scores_elsewhere(row):
    """[(at the opening, now)] of the files that elsewhere() names"""
    files = elsewhere(row, not_reverted(row, steps(row)))
    if not files:
        return []
    from score import Scorer
    s = Scorer()
    try:
        out = [s.before_after(f, row["start"]) for f in files]
    finally:
        s.close()
    for f, (a, b) in zip(files, out):
        print("%s: %s -> %s" % (f, a, b))
    return out


def not_all_copies(helper, files, families=None, text=None):
    """Why these are not exactly the files with a copy of the helper, or None."""
    import copied
    import splits
    text = text or (lambda f: copied.clean(splits.text_of(f)))
    for family in copied.families() if families is None else families:
        if files[0] not in family:
            continue
        found = [sorted(there) for k, there in copied.copies(family, text).items() if k[0] == helper]
        if files in found:
            return None
        if found:
            return "these files have a copy of %s: %s" % (helper, "  or  ".join(", ".join(f) for f in found))
    return "%s is no static function that a split has copied" % helper


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd")
    sub.required = True
    o = sub.add_parser("open")
    o.add_argument("--file", required=True, action="append", help="several only with --helper")
    g = o.add_mutually_exclusive_group(required=True)
    g.add_argument("--function", help="this function and the helpers extracted from it")
    g.add_argument("--helper", help="a static function that a split has copied, in all files that have it")
    g.add_argument("--cases", metavar="FUNCTION", help="the function whose cases move out by Recipe C, and then into a new file")
    g.add_argument("--smell", help="one named smell in the file, such as one duplicated block")
    o.add_argument("--target", type=float, help="the score that the file has to reach: then up to %d steps are allowed, in a lane for which the relaxed rules hold (trial.py)" % trial.LONG)
    c = sub.add_parser("close")
    c.add_argument("--undo", action="store_true", help="revert its steps, whatever the score")
    sub.add_parser("list")
    a = p.parse_args()
    if a.cmd == "list":
        for r in load():
            print("%(id)s %(result)-6s %(file)s, %(goal)s: %(start_score)s -> %(end_score)s, %(steps)s steps" % r)
        return 0
    if (guard.git("status", "--porcelain", "--untracked-files=no") or "").strip():
        raise SystemExit("commit or revert your changes first")
    if a.cmd == "open":
        if a.target and (a.helper or trial.closed()):
            raise SystemExit("no goal score with --helper" if a.helper else trial.closed())
        many = sorted({f.replace("\\", "/") for f in a.file})
        for f in many:
            if not os.path.exists(os.path.join(machine.REPO, f)):
                raise SystemExit("no such file: " + f)
        if a.helper:
            why = not_all_copies(a.helper, many)
            if why:
                raise SystemExit(why)
            row = do_open(" ".join(many), "helper " + a.helper, [score_of(f) for f in many])
            print("opened %(id)s for %(file)s, %(goal)s, at %(start_score)s" % row)
            return 0
        if len(many) > 1:
            raise SystemExit("only a helper that a split has copied (--helper) may have a series over several files")
        file = many[0]
        if a.function or a.cases:
            with open(os.path.join(machine.REPO, file), "rb") as f:
                text = f.read().decode("utf-8", "replace").replace("\r\n", "\n")
            if (a.function or a.cases) not in {f.name for f in cppscan.functions(text)}:
                raise SystemExit("no function %s in %s" % (a.function or a.cases, file))
        row = do_open(file, "function " + a.function if a.function else "cases " + a.cases if a.cases else "smell " + a.smell, score_of(file), a.target)
        print("opened %(id)s for %(file)s, %(goal)s, at %(start_score)s" % row)
        return 0
    row = open_series()
    if row is None:
        raise SystemExit("no open series")
    many = files_of(row)
    if split_step(row):
        many = many + new_file(split_step(row))
    row = do_close([score_of(f) for f in many] if len(many) > 1 else score_of(many[0]), a.undo, [] if a.undo or cases_of(row) is not None else scores_elsewhere(row))
    print("%(id)s %(result)s: %(steps)s steps, %(start_score)s -> %(end_score)s" % row)
    import gate
    waiting = set(gate.pending("HEAD")) & set(steps(row))
    if waiting:
        print("%d of its steps still wait for their replay (gate.py pending)" % len(waiting))
    return 0 if row["result"] == "kept" else 1


if __name__ == "__main__":
    sys.exit(main())
