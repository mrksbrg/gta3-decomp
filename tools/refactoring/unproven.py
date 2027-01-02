#!/usr/bin/env python
"""Steps that nothing proves: the evidence "Not-proven". Switched on by the owner.

    python tools/refactoring/unproven.py                 # writes not-proven.csv and not-proven-play.md
    python tools/refactoring/unproven.py BRANCH...       # the same for these branches and the main branch
    python tools/refactoring/unproven.py --in FUNCTION   # after a crash: the steps in this function or file, riskiest first
    python tools/refactoring/unproven.py --replayed      # after new runs have passed with the lanes' code: takes the steps off the list that they prove

Otherwise a step needs one of these: a test that notices faults, runs that execute every line, or the same machine
code. With SWITCH = True a step that has none of them may be made as well. The commit says so, and why:

    Not-proven: 2 of 9 lines executed by no known run
    Read-by-eye: <one line of reasoning>      only where logic.py or callorder.py cannot follow the step

It replaces only the demand for the same machine code. What stays: the build, every replay (all runs, before the
merge), the other settings of the #ifs, the score, one recipe on one function in a commit, logic.py, guard.py,
unset variables, the order of calls and random numbers, the values that a helper gives back.

Recipes T, J, W (a switch becomes a table) and O (a chain of comparisons becomes a call) exist only under this rule, and each has a check of its own: own.py.

Never with this evidence: never-compiled code (Recipe N), and Recipe H. Recipe A only if argmap.py finds every argument in its old place, at every call,
also between the #ifs of other platforms; parameters of one type that stand beside each other are read by eye as well.

A lane without the compiler commits "Evidence: identical code, pending", and may be wrong about that. If a round finds other
machine code, and the step passes everything above with nothing to read by eye, it stays as well: found() notes it in
not-proven-found.csv, and it is on the list like the others.

Code that the played build leaves out by an #if (leftout.py, unplayed.py), also a whole file: no replay and nobody who plays would see
a mistake. Equal machine code is the best proof. Without it, the step may stay if everybranch.py finds it the same in every branch, and
is refused if not. In the list its `reach` says "not reachable by playing", or "partly" if it also changes played lines that no run
executes. The guide names these steps at its end, as nobody can play them. left-out-waits.csv has those from before this rule.

Only the owner turns the switch on or off. It counts where the steps are checked: a round refuses every such step while it is
off on the shared branch, whatever the lane had.
"""

import argparse
import collections
import concurrent.futures
import csv
import functools
import glob
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cppscan  # noqa: E402
import guard  # noqa: E402
import trial  # noqa: E402

SWITCH = True
GOTOS = True  # may a `goto` become something else when only logic.py finds both versions the same? Since 1 January 2027, by the owner's decision
EVIDENCE = "Not-proven: "
READ = "Read-by-eye: "
RECIPES = set("EPGDCMSATJWOVRLXFQK")  # T, J, W, O, L, X, F, Q and K exist only under this rule
DOCS = os.path.join(guard.REPO, "docs", "refactoring")
LIST, GUIDE, PLACES = [os.path.join(DOCS, n) for n in ("not-proven.csv", "not-proven-play.md", "play-places.csv")]
ELSEWHERE = {  # files that the Windows build does not hold: what the guide says about them
    "src/skel/glfw/glfw.cpp": "`glfw.cpp` is not part of the Windows build. It compiles and links on macOS (full build of 4e47a6ee2, Release, "
                              "macosx-arm64-librw_gl3_glfw-oal), but nobody has played with it: play these on a Mac."}
FOUND = os.path.join(DOCS, "not-proven-found.csv")  # commit,why: steps of which only a round could tell that nothing proves them
REPLAYED = os.path.join(DOCS, "not-proven-replayed.csv")  # commit,date: steps that newer runs execute line by line, as replayed.py asks
COLUMNS = "risk,commit,date,lane,recipe,file,functions,lines,without_a_run,reach,why,read_by_eye,undo".split(",")
MAIN = "origin/master"
NOBODY = "not reachable by playing"
ASKS = "logic.py cannot follow this step, or the order of two calls is not to be seen. Read old and new beside each other, then " \
       "give the reasoning in one line: --read-by-eye \"...\""


def judge(files, base="HEAD", tip=None, recipe="E", later=False):
    """-> ([why the step is refused all the same], "why nothing proves it", [what a person has to read]). `later`: another
    computer compares the compiled code, also of the lines that an #if leaves out, so they are no reason here."""
    import everybranch
    import drawn
    import identical
    import own
    import replayed
    import splits
    if recipe not in RECIPES and recipe not in own.RECIPES:
        return ["Recipe %s may not rest on this" % recipe], "", []
    import leftout
    import unplayed
    import unused
    if leftout.is_repair(tip):
        return ["a repair in code that is left out (repairs.csv) counts only with the same machine code"], "", []
    away = unused.of(files, base, tip)
    if away:
        return away, "", []
    empty, kept = [f for f in files if identical.other_home(f, tip)], leftout.is_kept(tip)
    unseen = ["%s is empty in the played build: no game shows a mistake there" % f for f in empty] + ["%s %s" % (f, unplayed.SAID) for f in unplayed.of(files, base, tip)]
    unseen, said, how = [] if kept else unseen, "", ""
    lines = leftout.of(files, base, tip)
    if unseen or lines:
        no, how = everybranch.check(files, base, tip, recipe)
        if no and (unseen or not later):
            return unseen + lines + no, "", []
        said = "" if no else "; %s (%s)" % (everybranch.SAYS, how)
    if recipe in own.RECIPES:  # a check of its own, which needs no run
        problems, why = own.proof(recipe, files, base, tip)
        return problems, "" if problems else why + said, [] if problems else to_read(recipe, why)
    followed = ()
    if recipe in own.ALSO:  # asked in addition to all below
        problems, why = own.proof(recipe, files, base, tip)
        if problems:
            return problems, "", []
        said += "; " + why
        followed = own.with_ifs(files, base, tip)
    if recipe == "S":  # splits.py has compared every line
        return [], "a split with other machine code", []
    problems, gone, new = replayed.check(files, base, tip, executed=False, put_back=False, away=bool(empty), followed=followed,
                                        branches=recipe in own.ALSO and everybranch.FIELDS_SUFFICE or recipe == "E" and bool(said) and how == "logic.py",
                                        twins=recipe == "D" and bool(said) and how == "logic.py")
    jumps = []
    for f in files:
        jump = replayed.fewer_gotos(replayed.show(base, f) or "", replayed.clean(splits.text_of(f, tip)))
        if jump:
            problems = [p for p in problems if not (p.startswith(f + ": `") and "became something else" in p)]
            jumps.append("%s: `%s` became something else" % (f, " ".join(jump.split())))
    problems += drawn.problems(files, base, tip)
    if recipe == "A":
        import argmap
        moved, twins = argmap.check(files, base, tip)
        if problems and not moved:
            problems, unset = argmap.without_unset(problems, *argmap.texts_of(files, base, tip))
            twins = twins + unset
        problems += moved
        jumps += twins
    if problems:
        return problems, "", []
    _, gone, new = replayed.check(files, base, tip, away=bool(empty))
    lines = gone + new
    weak = [l for l in lines if not l.runs and l.why.startswith(replayed.ON_THE_LIST.split("%")[0])]
    bare = [l for l in lines if not l.runs and l not in weak]
    why = []
    if bare:
        why.append("%d of %d lines executed by no known run" % (len(bare), len(lines)))
    if weak:
        why.append("%d of %d lines in weak-lines.csv" % (len(weak), len(lines)))
    why = ("; ".join(why) or "other machine code") + said
    if recipe == "A":  # argmap.py has compared every word, which is more than logic.py asks
        return [], why, jumps
    import logic
    import samewords
    # of a step of Recipe V or R, own.proof() has asked logic.py with every field as a variable of its own, in every #if branch, and nothing
    # was left open. Here a field of a struct would only be another word than the old variable
    unclear = jumps + ([] if recipe in own.ALSO else everybranch.by_logic_alone(files, base, tip, logic.check(files, base, tip)))
    if trial.allows(trial.RETURN, tip):
        odd = trial.returns_problem(files, base, tip)  # logic.py in every #if branch; nobody's reading replaces it
        return ([odd] if odd else []), "" if odd else why, []
    all_followed = recipe in own.ALSO and everybranch.FIELDS_SUFFICE  # in every branch, so an #if asks for nothing more
    words = samewords.check(files, base, tip) if unclear or not all_followed and samewords.has_settings(files, base, tip) else []
    if jumps and words and GOTOS and unclear == jumps and not goto_problems(files, base, tip):
        return [], why, unclear  # the logic is the same with every way to choose the #if lines; a person still reads where the jump went
    if unclear and words:  # a swapped constant is easily read over, and no game shows it
        return ["not the same words: " + w for w in words], "", []
    return [], why, unclear + ["not the same words: " + w for w in words]  # logic.py reads only what this build compiles


def to_read(recipe, why):
    """What somebody has to read although the recipe's own check is content: all of a step that a program has compared, and each place that a check names"""
    import own
    named = re.findall(r"to read: ([^;]*)", why)
    return (["a program has compared it; somebody who did not draw it reads all of both functions"] if recipe == own.byprogram.RECIPE else []) + named


def goto_problems(files, base, tip):
    """What speaks against a step that turns a `goto` into something else and whose words differ: logic.py has to find both versions the same with every
    way to choose the #if lines, in .cpp files that were there before."""
    import everybranch
    import samewords
    both = {f: ab for f, ab in samewords.texts_of(files, base, tip).items()}
    odd = [f for f, (a, b) in both.items() if not f.endswith(".cpp") or not a or not b]
    return ["%s: only a .cpp file that was there may change" % f for f in odd] or everybranch.by_logic(both, base, tip)


def trailers(why, read, reasoning):
    out = EVIDENCE + why
    return out + ("\n" + READ + " ".join(reasoning.split()) if read else "")


def field(name, message):
    m = re.search(r"(?m)^%s(.*)$" % re.escape(name), message)
    return m.group(1).strip() if m else ""


def rests_on_it(message):
    return "\n" + EVIDENCE in message


def refused(commit):
    """Why a commit with this evidence may not stay, or "". Asked again in every round, with the switch of the shared branch."""
    if not SWITCH:
        return "nothing proves it, and the owner has not allowed such steps (unproven.py)"
    text = guard.git("log", "-1", "--format=%B", commit) or ""
    files = guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src").split()
    import splits
    with splits.reading(commit):
        problems, _, read = judge(files, commit + "^", commit, field("Recipe: ", text))
    if problems:
        return "; ".join(problems[:4])
    return "logic.py cannot follow it, and it has no line \"%s\"" % READ.strip() if read and not field(READ, text) else ""


def of_rounds():
    """{commit: why nothing proves it} of the steps that found() has noted"""
    if not os.path.exists(FOUND):
        return {}
    with open(FOUND, encoding="utf-8", newline="") as f:
        return {r["commit"]: r["why"] for r in csv.DictReader(f)}


def now_replayed():
    if not os.path.exists(REPLAYED):
        return set()
    with open(REPLAYED, encoding="utf-8", newline="") as f:
        return {r["commit"] for r in csv.DictReader(f)}


def replay_again(rows):
    """Notes which of these steps rest on replayed lines by now, with every question that such a step has to answer"""
    import datetime
    import replayed
    done = [r["commit"] for r in rows if not replayed.check(guard.git("diff", "--name-only", "--no-renames", r["commit"] + "^", r["commit"], "--", "src").split(),
                                                            r["commit"] + "^", r["commit"])[0]]
    if done:
        new = not os.path.exists(REPLAYED)
        with open(REPLAYED, "a", encoding="utf-8", newline="") as f:
            csv.writer(f, lineterminator="\n").writerows(([["commit", "date"]] if new else []) + [[c, datetime.date.today()] for c in done])
    return done


def found(commit):
    """May a step that promised the same machine code, and does not have it, stay as one that nothing proves? Then why, otherwise "".
    Only if its lane could not know: with the compiler at hand step.py has decided it."""
    import identical
    if not SWITCH or identical.PENDING not in identical.message(commit):
        return ""
    files = guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src").split()
    problems, why, read = judge(files, commit + "^", commit, field("Recipe: ", guard.git("log", "-1", "--format=%B", commit) or ""))
    if problems or read:
        return ""
    if commit not in of_rounds():
        new = not os.path.exists(FOUND)
        with open(FOUND, "a", encoding="utf-8", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerows(([["commit", "why"]] if new else []) + [[commit, why]])
    return why


# ---------------------------------------------------------------------------
# the list, and the guide for playing by hand

def functions_of(commit, files):
    out = []
    for f in files:
        texts = [(guard.git("show", "%s:%s" % (c, f)) or "").replace("\r\n", "\n") for c in (commit + "^", commit)]
        out += [n for n in cppscan.changed_functions(*texts)[0] if n not in out]
    return out


def undoing(commit, tip):
    """Can this commit alone be taken back at `tip`? "git revert" does it, or the files where later steps are in the way."""
    import subprocess
    p = subprocess.run(["git", "merge-tree", "--write-tree", "--name-only", "--no-messages", "--merge-base", commit, tip, commit + "^"],
                       cwd=guard.REPO, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, universal_newlines=True)
    away = [l for l in p.stdout.split("\n")[1:] if l.startswith("src/")]
    if p.returncode not in (0, 1):
        return "not known"
    return "later steps are in the way in " + " ".join(sorted(set(away))) if away else "git revert"


@functools.lru_cache(None)
def weak_files():
    """The files of the original in which the games notice less than half of the planted faults that they run (file-scores.md)"""
    with open(os.path.join(DOCS, "file-scores.md"), encoding="utf-8") as f:
        return {n for n, ran, seen in re.findall(r"(?m)^\| (src/\S+) \| (\d+) \| (\d+) \|", f.read()) if 2 * int(seen) < int(ran)}


@functools.lru_cache(None)
def is_weak(file):
    import splits
    return splits.root(file, rows=parents()) in weak_files()


@functools.lru_cache(None)
def parents():
    import splits
    return splits.load()


WEAK = 50  # so that these stand before all others: a passed round says least about them


def risk(row):
    """More is worse: files where the games notice few faults come first, then lines that nothing ran, a step that only a person
    has compared, and recipes that change more."""
    return (WEAK if any(is_weak(f) for f in row["file"].split()) else 0) + min(int(row["without_a_run"]), 20) + (15 if row["read_by_eye"] else 0) + (5 if "weak-lines" in row["why"] else 0) + {"A": 10, "M": 10, "C": 3, "D": 3}.get(row["recipe"], 0)


def reach_of(commit, files, bare, why=""):
    """Can somebody who plays get to what a step changed? `bare`: the number of its lines without a run"""
    import everybranch
    import leftout
    import replayed
    import splits
    if commit not in leftout.waiting() and everybranch.SAYS not in why:
        return ""
    out = sum(len(leftout.between(f, replayed.show(commit + "^", f), replayed.show(commit, f), leftout.of_file(f, splits.root(f, commit)))) for f in files if f.endswith((".cpp", ".h")))
    return NOBODY if bare <= out else "partly " + NOBODY


def row_of(commit, tip):
    text = guard.git("log", "-1", "--format=%cs%n%B", commit)
    files = guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src").split()
    why, units = field(EVIDENCE, text) or of_rounds().get(commit, ""), [f for f in files if f.endswith(".cpp")] or files
    bare = re.search(r"(\d+) of (\d+) lines executed by no", why)
    lines = re.search(r"\d+ of (\d+) lines", why)
    row = dict(commit=commit, date=text.split("\n")[0], lane=field("Lane: ", text), recipe=field("Recipe: ", text), file=" ".join(units),
               functions=" ".join(functions_of(commit, files)), lines=lines.group(1) if lines else "", without_a_run=bare.group(1) if bare else "0", reach=reach_of(commit, files, int(bare.group(1)) if bare else 0, why),
               why=why, read_by_eye=field(READ, text), undo=undoing(commit, tip))
    return dict(row, risk=str(risk(row)))


def proven_since():
    """{commit} of the steps that a round has found to have the same machine code since, as it is or with the function put back. A
    computer without the compiler of the played build says "not proven" of them, as it cannot know."""
    out = set()
    for path in glob.glob(os.path.join(DOCS, "*-results.md")):
        with open(path, encoding="utf-8") as f:
            for commit, by, result in re.findall(r"(?m)^\| `([0-9a-f]{40})` \| .* \| ([^|]*) \| ([^|]*) \|$", f.read().replace("\r\n", "\n")):
                if result.startswith("passed") and (by == "identical code" or by.startswith("not identical, but ") and "nothing has to prove it" not in by):
                    out.add(commit)
    return out


def common(commits, most=400):
    """The newest commit that all of `commits` rest on, "" for none. Asked in parts: Windows takes no command line above 32,767 characters."""
    first = ""
    for i in range(0, len(commits), most):
        first = guard.git("merge-base", "--octopus", *([first] if first else []) + commits[i:i + most]).strip()
    return first


def collect(tips):
    """The rows of all steps with this evidence that are in one of `tips` and were not taken back there, riskiest first"""
    since = proven_since()
    out = collections.OrderedDict()
    for tip in tips:
        found = (guard.git("log", "--no-merges", "--format=%H", "--grep=^" + EVIDENCE, tip, "--", "src") or "").split()
        found += [c for c in of_rounds() if c not in found and guard.git("merge-base", "--is-ancestor", c, tip) is not None]
        first = common(found)
        gone = guard.reverted(first + ".." + tip) if found else set()
        for c in found:
            if c not in gone and c not in out and c not in since and c not in now_replayed():
                out[c] = tip
    with concurrent.futures.ThreadPoolExecutor(8) as pool:  # each row waits for several calls of git
        rows = list(pool.map(row_of, out, out.values()))
    return sorted(rows, key=lambda r: (-int(r["risk"]), r["file"], r["commit"]))


def places():
    with open(PLACES, encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def place(file, functions, rows, parents=None):
    """The first row that fits the file and, if it names functions, one of these. A split-off file without a row has that of the
    file it comes from. `parents`: the result of splits.load()"""
    import splits
    parents, seen = splits.load() if parents is None else parents, set()
    while file not in seen:
        for r in rows:
            if re.fullmatch(r["files"], file[len("src/"):]) and (not r["functions"] or any(re.search(r["functions"], n) for n in functions.split())):
                return r
        seen.add(file)
        file = parents[file]["original"] if file in parents else file
    return None


def guide(rows, known, parents=None):
    """The text for the one who plays: what to do in the game, the riskiest first"""
    by = collections.defaultdict(list)
    for r in rows:
        for f in r["file"].split() if r["reach"] != NOBODY else ():
            p = place(f, r["functions"], known, parents)
            by[(p["place"], p["do"]) if p else ("Not on the list of places", "Look at the file's name, and add it to play-places.csv.")].append((f, r))
    out = ["# What to play by hand", "",
           "Written by `tools/refactoring/unproven.py` from `not-proven.csv`: %d steps that neither a test nor the compiler shows to be right." % len(rows),
           "The riskiest come first. If the game crashes or does something odd, `python tools/refactoring/unproven.py --in FUNCTION` names the",
           "steps in that function or file, and `git revert COMMIT` takes one back.", ""]
    worst = lambda x: (-max(int(r["risk"]) for _, r in x[1]), -sum(int(r["risk"]) for _, r in x[1]), x[0])  # noqa: E731
    for n, ((name, what), found) in enumerate(sorted(by.items(), key=worst), 1):
        out += ["## %d. %s" % (n, name), "", what, ""]
        out += [x for f in sorted({f for f, _ in found} & set(ELSEWHERE)) for x in (ELSEWHERE[f], "")]
        for f, r in sorted(found, key=lambda x: -int(x[1]["risk"])):
            out.append("- risk %s: %s in `%s`, %s%s" % (r["risk"], ", ".join("`%s`" % x for x in r["functions"].split()[:4]) or "no function", os.path.basename(f), r["commit"][:10],
                                                        ", compared only by eye" if r["read_by_eye"] else ""))
        out.append("")
    if not rows:
        out += ["Nothing at the moment.", ""]
    import everybranch
    import leftout
    more = [r for r in rows if everybranch.SAYS in r["why"] and r["commit"] not in leftout.waiting()]
    if leftout.waiting() or more:
        out += ["## Not reachable by playing", "",
                "These steps change lines that the played build leaves out by an `#if`. Nothing you do in the game gets there, so there is nothing to try.",
                "Those that are also named above change played lines, too. `left-out-waits.csv` says how the older ones were compared.", ""]
        out += ["- `%s`, %s: %s" % ("`, `".join(w["file"].split()), c[:10], w["compared"]) for c, w in leftout.waiting().items()]
        out += ["- `%s`, %s: %s" % ("`, `".join(r["file"].split()), r["commit"][:10], r["why"].split("; ")[-1]) for r in more] + [""]
    return "\n".join(out)


def as_csv(rows):
    out = io.StringIO()
    w = csv.DictWriter(out, COLUMNS, lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    return out.getvalue()


def write(tips):
    import splits
    rows, parents = collect(tips), {}
    for t in tips:
        parents.update(splits.load(t))
    for path, text in ((LIST, as_csv(rows)), (GUIDE, guide(rows, places(), parents))):
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    return rows


def newest():
    """The main branch, and the newest branch of each lane"""
    tips = {}
    for name in (guard.git("for-each-ref", "--sort=committerdate", "--format=%(refname:short)", "refs/remotes/origin/campaign") or "").split():
        m = re.fullmatch(r"origin/campaign/(win|mac|lap\d+)-\d+", name)
        if m:
            tips[m.group(1)] = name
    return [MAIN] + sorted(tips.values())


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("branches", nargs="*")
    p.add_argument("--in", dest="where", help="a function or a file: only show the steps there")
    p.add_argument("--replayed", action="store_true", help="take the steps off the list that newer runs prove; only after a round with these runs has passed")
    a = p.parse_args()
    tips = a.branches + [MAIN] if a.branches else newest()
    if a.replayed:
        print("replayed by now: %s" % (" ".join(c[:10] for c in replay_again(collect(tips))) or "none"))
    if a.where:
        rows = [r for r in collect(tips) if a.where in r["file"] or any(a.where in x for x in r["functions"].split())]
        for r in rows:
            print("risk %s  %s  %s  Recipe %s  %s  %s\n    %s%s\n    undo: %s" % (r["risk"], r["commit"][:10], r["date"], r["recipe"], r["file"], r["functions"], r["why"],
                                                                          "\n    read by eye: " + r["read_by_eye"] if r["read_by_eye"] else "", r["undo"]))
        print("%d steps that nothing proves" % len(rows))
        return 0
    print("%d steps that nothing proves, in %s and %s; the switch is %s" % (len(write(tips)), os.path.basename(LIST), os.path.basename(GUIDE), "ON" if SWITCH else "off"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
