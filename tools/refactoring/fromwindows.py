#!/usr/bin/env python
"""What only a Windows computer sees, written down for the others.

    python tools/refactoring/fromwindows.py --write COMMIT      # on Windows, 1-3 minutes: makes the list anew
    python tools/refactoring/fromwindows.py COMMIT              # would step.py refuse this step elsewhere?

A round refuses two kinds of steps for a reason that needs the Windows compiler. Without it step.py used to
accept them, and they were undone hours later. docs/refactoring/from-windows.csv has the facts:

  unset     the function may read the variable before it is set. A step that changes it needs identical code.
  switch    the file does not compile with this switch the other way. So nobody can compile a new helper
            that stands in an #if the played build leaves out, if this switch has to do with the function.
  file      the file was looked at, so that no other row means: nothing of the kind.

A step that begins to pass such a variable on by value, or to return it, is refused even with identical code.
A variable that a person has checked (checked-variables.csv) is no reason here, nor one that the function does not
name after the step. For a function on the list step.py takes --identical: then the step rests on identical code
alone, and a round undoes it if that fails.
A file or function that is newer than the list is found through the file it was split off.
"""

import argparse
import concurrent.futures
import csv
import functools
import io
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import settings  # noqa: E402
import splits  # noqa: E402
import trial  # noqa: E402
import wrapped  # noqa: E402

LIST = "docs/refactoring/from-windows.csv"
FIELDS = ["kind", "file", "function", "what"]


def as_rows(path):
    with open(path, encoding="utf-8", newline="") as f:
        return [tuple(r[k] for k in FIELDS) for r in csv.DictReader(f)]


@functools.lru_cache(None)
def rows():
    path = os.path.join(machine.REPO, LIST)
    return as_rows(path) if os.path.exists(path) else []


def variables(rel, function, known):
    """The variables that this function may read unset. A member function is the same one in whatever file it stands."""
    return sorted({w for kind, f, name, w in known if kind == "unset" and name == function and ("::" in name or splits.root(f) == splits.root(rel))})


def switches_of(rel, known):
    """The names of the switches with which this file, or the one it was split off, does not compile."""
    seen = {f for kind, f, _, _ in known if kind == "file"}
    home = rel if rel in seen else splits.nearest(rel, seen) or splits.root(rel)
    return {w for kind, f, _, w in known if kind == "switch" and f == home}


def unset_ones(rel, before, after, known):
    import unset
    fs, gs = splits.functions(before), splits.functions(after)
    out = []
    for old in fs:
        new = [g for g in gs if g.name == old.name]
        names = variables(rel, old.name, known)
        if len(new) != 1 or new[0].text == old.text or not names and old.name not in unset.KNOWN:
            continue
        if old.name not in unset.KNOWN:
            # one that is not named any more is a question for logic.py, which every step without a proof has to pass
            now = cppscan.blank(new[0].text)
            names = [v for v in names if not unset.listed(rel, old.name, v) and re.search(r"\b%s\b" % re.escape(v), now)]
            if not names:
                continue
        out.append("%s %s: %s may be read before it is set, so it needs identical code" % (rel, old.name, ", ".join("`%s`" % v for v in names) or "a variable"))
    return out


def handed_on(rel, before, after, known):
    """([why the step is refused], [what a person has to read]): variables that a step begins to hand to a function by value, or to return,
    where the old code did not read them in every case (unset.handed_over). On the list: refused, also with identical code."""
    import unset
    odd = {w for kind, f, _, w in known if kind == "unset" and splits.root(f) == splits.root(rel)}
    out = unset.begins_to_hand(before, after, rel)
    sure = [v in odd or unset.KNOWN.get(name) == v for name, v, _ in out]
    return ["%s. %s" % (o[2], unset.REPAIR) for o, s in zip(out, sure) if s], [o[2] for o, s in zip(out, sure) if not s]


def helpers(rel, before, after, known):
    import everyswitch
    import identical
    import leftout
    try:
        new = [f for g in wrapped.found(before, after) for f in g[2]]
    except wrapped.Refused:
        return []  # step.py says so itself
    away = set(leftout.lines(rel, after, leftout.of_file(rel, splits.root(rel))))
    new = [f for f in new if f.start in away]
    if not new:
        return []
    names = set()
    for text, other in ((before, after), (after, before)):
        mine = identical.new_functions(other, text)
        for start, end, conditions in settings.groups(cppscan.blank(text, True)):
            if any(start <= f.end and end >= f.start for f in mine):
                names |= set().union(*[everyswitch.mentioned("#if %s\n" % c) for c in conditions])
    bad = sorted(names & switches_of(rel, known))
    return ["%s, %s: a new helper inside an #if that the played build leaves out, and the file does not compile with %s the other way" % (
        rel, ", ".join(f.name for f in new), ", ".join(bad))] if bad else []


def refused(files, base="HEAD", tip=None, recipe="E", known=None):
    """([reasons that only --identical takes away], [reasons that nothing takes away], [what a person has to read])"""
    import replayed
    known = rows() if known is None else known
    soft, hard, read = [], [], []
    for f in files if recipe != "S" else []:
        before, after = replayed.show(base, f), replayed.clean(splits.text_of(f, tip))
        if before and after:
            soft += unset_ones(f, before, after, known)
            no, look = handed_on(f, before, after, known)
            away = helpers(f, before, after, known) if f.endswith(".cpp") else []
            if away and trial.allows(trial.LEFT_OUT, tip) and not trial.same_everywhere(files, base, tip, recipe):
                away = []
            hard += away + no
            read += look
    return soft, hard, read


def made(commit, jobs):
    """The rows for all files of a commit"""
    import everyswitch
    import identical
    import unset
    everyswitch.WORK = machine.cache("fromwindows")
    shutil.rmtree(everyswitch.WORK, ignore_errors=True)  # a tree from last time has everyswitch.cpp in it
    cc = identical.Compiler()
    cc.learn([], commit)
    root, tree = identical.snapshot(commit), everyswitch.Tree(commit)
    files = sorted(f for f in tree.text if f.endswith(".cpp") and f.startswith("src/") and cc.compiles(f))
    names = sorted(n for n in set().union(*[tree.names[f] for f in files]) - {"GTA_VERSION"} if not n.startswith("GTA3_"))
    tree.hook(names, [])
    choice, fixed = everyswitch.flags(cc, tree, names, [])
    out = [("file", f, "", "") for f in files]
    # common.h itself does not compile with these the other way (GTA_PS2), or the file sets them itself
    out += [("switch", f, "", n) for n in fixed for f in files if n in tree.names[f]]
    print("cannot be turned over: " + ", ".join(fixed))
    todo = [(flag, f) for flag, n in sorted(choice.items()) for f in files if n in tree.names[f]]
    headers = [f for f in tree.text if f.endswith(".h")]
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        for (flag, f), odd in zip(todo, pool.map(lambda j: tree.errors(cc, j[1], j[0]), todo)):
            out += [("switch", f, "", choice[flag])] if odd else []
        for f, found in zip(files + headers, pool.map(lambda f: unset.warned(cc, root, f), files + headers)):
            out += [("unset", f, k, v) for k, vs in found.items() for v in vs]
    shutil.rmtree(everyswitch.WORK, ignore_errors=True)
    return sorted(set(out))


def as_csv(found):
    out = io.StringIO()
    w = csv.writer(out, lineterminator="\n")
    w.writerow(FIELDS)
    w.writerows(found)
    return out.getvalue()


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("commit")
    p.add_argument("--write", action="store_true")
    p.add_argument("--jobs", type=int, default=max(1, machine.JOBS // 2))
    a = p.parse_args()
    if a.write:
        if not machine.WINDOWS:
            print("only a Windows computer can make this list")
            return 2
        found = made(a.commit, a.jobs)
        with open(os.path.join(machine.REPO, LIST), "w", encoding="utf-8", newline="\n") as f:
            f.write(as_csv(found))
        print(", ".join("%d %s" % (sum(r[0] == k for r in found), k) for k in ("file", "switch", "unset")))
        return 0
    text = guard.git("log", "-1", "--format=%B", a.commit) or ""
    files = guard.git("diff", "--name-only", "--no-renames", a.commit + "^", a.commit, "--", "src").split()
    soft, hard, read = refused(files, a.commit + "^", a.commit, (re.search(r"(?m)^Recipe: (\w+)", text) or ["", "E"])[1])
    print("\n".join(soft + hard + ["READ IT YOURSELF: " + r for r in read]) or "nothing against it")
    return 1 if soft + hard else 0


if __name__ == "__main__":
    sys.exit(main())
