#!/usr/bin/env python
"""A quick check of a batch between two rounds: only the games that reach what the batch changes, and a fixed few.

    python tools/refactoring/quick.py origin/campaign/mac-05 origin/campaign/lap2-33
    python tools/refactoring/quick.py --plan origin/campaign/mac-05      # says what it would play, and why

The batch is merged with the newest main branch, as in a round. The coverage map tells which games run the changed
functions; the fewest that together reach every place that any game reaches are played, and the fixed few beside them.
A file and all that is split off from it count as one text, so a split by itself chooses no game (whether it is right,
splits.py and identical.py tell).
All games are played instead if the map can't place a change (whole_set). A quick check passes nothing: it writes no
log, and before a pull request a round (gate.py combine) plays all games.
"""

import argparse
import collections
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import covmap  # noqa: E402
import cppscan  # noqa: E402
import gate  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import splits  # noqa: E402

FIXED = 10  # so many games, those that together run the most code of the whole game

# a line that can stand in a header or outside the functions without a change to data or to other code
OPERATOR = re.compile(r"operator|^(new|delete)$")  # cppscan calls operator new just new
HARMLESS = re.compile(r"\s*(#include\s+[\"<][\w./]+[\">]|extern\s+(const\s+)?[\w:]+[\s*&]+\w+(\[\w*\])*;|(class|struct|enum)\s+\w+;|(static\s+|inline\s+|extern\s+)*(const\s+)?[\w:]+[\s*&]+"
                      r"(\w+::)?\w+\([^()={}]*\)(\s*const)?(\s+[A-Z_]+)?;)?\s*(//.*)?$")


def fixed_set(cov, count=FIXED):
    everything = [e for functions in cov["files"].values() for e in functions.values()]
    return covmap.pick_runs(everything, at_least=1, at_most=count)[0]


def outside_lines(text):
    """The lines that stand outside the functions, without comments, trimmed"""
    lines = cppscan.blank(text.replace("\r\n", "\n"), True).split("\n")
    raw = text.replace("\r\n", "\n").split("\n")  # blank() empties the names of included files
    for f in cppscan.functions(text.replace("\r\n", "\n")):
        lines[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
    return [(r if l.lstrip().startswith("#include") else l).strip() for l, r in zip(lines, raw)]


def odd_line(before, after):
    """A line outside the functions that came or went and may change more than the functions named, or None"""
    old, new = outside_lines(before), outside_lines(after)
    for some, others in ((old, new), (new, old)):
        left = list(others)
        for line in some:
            if line in left:
                left.remove(line)
            elif not HARMLESS.match(line) and not re.match(r"#\s*(if|el|endif)", line):
                return line
    return None


def moved_ifs(before, after):
    """The functions that lost a place between #if lines: another copy may be compiled now, so they count as changed.
    An #if that came for a new helper leaves the older functions where they were."""
    then, now = conditions(before), conditions(after)
    return [n for n in then if n in now and collections.Counter(then[n]) - collections.Counter(now[n])]


def conditions(text):
    """{function: the #if lines around its copies}"""
    lines, stack, at = cppscan.blank(text.replace("\r\n", "\n"), True).split("\n"), [], {}
    for number, line in enumerate(lines, 1):
        m = re.match(r"\s*#\s*(if\w*|el\w+|endif)\b(.*)", line)
        if m and m.group(1).startswith("if"):
            stack.append([line.strip()])
        elif m and stack:
            stack.pop() if m.group(1) == "endif" else stack[-1].append(line.strip())
        at[number] = str(stack)
    out = {}
    for f in cppscan.functions(text.replace("\r\n", "\n")):
        out.setdefault(f.name, []).append(at[f.start])
    return out


def place(file, before, after, cov, root):
    """(map entries of what changed in a file, None) or (None, why the map can't place it)"""
    if not before or not after:
        return None, "%s is a new or a deleted file" % file
    odd = odd_line(before, after)
    if odd:
        return None, "%s changes outside the functions: %s" % (file, odd[:80])
    names, _ = cppscan.changed_functions(before, after)
    names += [n for n in moved_ifs(before, after) if n not in names]
    had = {f.name for f in cppscan.functions(before.replace("\r\n", "\n"))}
    names = [n for n in names if n in had]  # a new helper runs where the function that calls it runs, and that one changed
    if not names:
        return {}, None
    if file.endswith(".h"):
        return None, "%s changes a function in a header" % file
    known, found = {}, set()
    for n in names:
        es = covmap.entries(cov, root, {n})
        if es:
            known.update(es)
            found.add(n)
    if len(found) < len(names):  # helpers of earlier steps are younger than the map
        known = covmap.entries(cov, root)
    return (known, None) if known else (None, "%s is not in the map" % file)


def one_text(files):
    """A file with everything that is split off from it as one text. `static` goes before what stands at the edge of a
    line, and so does the guard of a header: a split takes the one away and brings the other."""
    text = "\n".join(t.replace("\r\n", "\n") for t in files)
    return re.sub(r"(?m)^(static[ \t]+|#pragma once[ \t]*$)", "", text)


def in_the_build(root, cov):
    """False if the file had functions when the campaign began and the map has none of them: they stand behind an #if
    that is off, or belong to another platform. The map leaves out operators, and it knows nothing of variables, so a
    file with only those (Lists.cpp, TimeStep.cpp) says nothing by not being there."""
    if root in cov["files"] or not root.endswith((".cpp", ".c")):
        return True
    with open(gate.BASE_COMMIT) as f:
        text = guard.git("show", "%s:%s" % (f.read().split()[0], root)) or ""
    return all(OPERATOR.search(f.name) for f in cppscan.functions(text.replace("\r\n", "\n")))


def place_family(root, before, after, cov):
    """place() for a file and what is split off from it. before, after: {file: text}"""
    if root not in before or root not in after:
        return None, "%s is a new or a deleted file" % root
    if not in_the_build(root, cov):
        old, new = (one_text(texts[f] for f in sorted(texts)) for texts in (before, after))
        odd = odd_line(old, new)
        if odd or any(OPERATOR.search(n) for n in cppscan.changed_functions(old, new)[0]):
            return None, "%s is not in the map and changes more than functions" % root
        return {}, None
    if set(before) == set(after) == {root}:
        return place(root, before[root], after[root], cov, root)
    for f in sorted(set(before) | set(after)):
        old, new = before.get(f, ""), after.get(f, "")
        if f.endswith(".h") and old != new and (cppscan.functions(old) or cppscan.functions(new)):
            return None, "%s is a header with functions" % f
    return place(root, one_text(before[f] for f in sorted(before)), one_text(after[f] for f in sorted(after)), cov, root)


def plan(base, tip, cov=None):
    """(runs, why). `why` tells what made it all games, or is empty."""
    cov = cov or covmap.load()
    every, chosen, changed = sorted(cov["runs"], key=gate.parse), {}, set()
    for f in (guard.git("diff", "--name-only", "--no-renames", base, tip) or "").split("\n"):
        if not f or f.startswith(("docs/", "tools/", ".github/")) or f.endswith(".md") or gate.is_harness(f):
            continue
        if not f.startswith("src/") or not f.endswith((".cpp", ".c", ".h")):
            return every, "%s is no code of the game" % f
        changed.add(f)
    rows = splits.load(tip)
    for root in sorted({splits.root(f, tip, rows) for f in changed}):
        # the whole family, for a function can go from a part that changed into another
        family = {f for f in changed | set(rows) if splits.root(f, tip, rows) == root} | {root}
        texts = [{f: t for f in family for t in [guard.git("show", "%s:%s" % (c, f))] if t} for c in (base, tip)]
        entries, why = place_family(root, texts[0], texts[1], cov)
        if why:
            return every, why
        chosen.update(((root, k), e) for k, e in entries.items())
    runs, _, _ = covmap.pick_runs(list(chosen.values()), at_least=0, at_most=len(every))
    return sorted(set(runs) | set(fixed_set(cov)), key=gate.parse), ""


def check(branches, worktree, only_plan=False):
    main = (guard.git("rev-parse", "--verify", "--quiet", gate.MAIN) or "").strip()
    if not main:
        raise RuntimeError("fetch the main branch first: " + gate.MAIN)
    if os.path.exists(os.path.join(worktree, ".git")):  # the tool's own folder, left with the newest driver in it
        subprocess.run(["git", "reset", "--hard", "--quiet"], cwd=worktree, check=True)
    gate.prepare_worktree(worktree, main)
    for b in branches:
        tip = (guard.git("rev-parse", "--verify", "--quiet", b + "^{commit}") or "").strip()
        if not tip:
            raise RuntimeError("no such branch: " + b)
        clash = gate.merge_in(worktree, tip)
        if clash:
            raise RuntimeError("%s conflicts: %s" % (b, ", ".join(clash)))
    head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=worktree, stdout=subprocess.PIPE, check=True, universal_newlines=True).stdout.strip()
    cov = covmap.load()
    runs, why = plan(main, head, cov)
    print("%d of %d games%s: %s" % (len(runs), len(cov["runs"]), ", because " + why if why else "", " ".join(runs)))
    if only_plan:
        return 0
    gate.need_replay()
    gate.newest_harness(worktree)
    ok, errors, _ = machine.build(worktree, regenerate=True)
    if not ok:
        print("BUILD " + "\n".join(errors[:5]))
        return 3
    results = gate.run_all(os.path.join(worktree, machine.EXE), runs, cov, "quick", [head])
    print("".join("  %s %s: %s\n" % r for r in results if r[1] != "ok" or r[2]), end="")
    print("quick check: %s. Before a pull request all games are played." % gate.verdict(results))
    return {"PASS": 0, "FAIL": 3}.get(gate.verdict(results), 2)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("branches", nargs="+")
    p.add_argument("--plan", action="store_true")
    p.add_argument("--worktree", default=machine.REPO + "-verify-combine")
    a = p.parse_args()
    try:
        return check(a.branches, a.worktree, a.plan)
    except RuntimeError as e:
        print("ERROR: %s" % e)
        return 2


if __name__ == "__main__":
    sys.exit(main())
