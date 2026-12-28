#!/usr/bin/env python
"""A quick check of a batch between two rounds: only the games that reach what the batch changes, and a fixed few.

    python tools/refactoring/quick.py origin/campaign/mac-05 origin/campaign/lap2-33
    python tools/refactoring/quick.py --plan origin/campaign/mac-05      # says what it would play, and why

The batch is merged with the newest main branch, as in a round. The coverage map tells which games run the changed
functions; the fewest that together reach every place that any game reaches are played, and the fixed few beside them.
All games are played instead if the map can't place a change (whole_set). A quick check passes nothing: it writes no
log, and before a pull request a round (gate.py combine) plays all games.
"""

import argparse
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
HARMLESS = re.compile(r"\s*(#include\s+[\"<][\w./]+[\">]|(class|struct|enum)\s+\w+;|(static\s+|inline\s+|extern\s+)*(const\s+)?[\w:]+[\s*&]+"
                      r"(\w+::)?\w+\([^()={}]*\)(\s*const)?;)?\s*(//.*)?$")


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
    then, now = conditions(before), conditions(after)
    for name in then:  # an #if that came for a new helper leaves the older functions where they were
        if name in now and then[name] != now[name]:
            return "the #if around " + name
    return None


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


def plan(base, tip, cov=None):
    """(runs, why). `why` tells what made it all games, or is empty."""
    cov = cov or covmap.load()
    every, chosen = sorted(cov["runs"], key=gate.parse), {}
    for f in (guard.git("diff", "--name-only", "--no-renames", base, tip) or "").split("\n"):
        if not f or f.startswith(("docs/", "tools/", ".github/")) or f.endswith(".md") or gate.is_harness(f):
            continue
        if not f.startswith("src/") or not f.endswith((".cpp", ".c", ".h")):
            return every, "%s is no code of the game" % f
        before, after = (guard.git("show", "%s:%s" % (c, f)) or "" for c in (base, tip))
        entries, why = place(f, before, after, cov, splits.root(f, tip))
        if why:
            return every, why
        chosen.update(((f, k), e) for k, e in entries.items())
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
