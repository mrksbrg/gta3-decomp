#!/usr/bin/env python
"""Mechanical check that a refactoring kept every constant, operator and #if block.

    python tools/refactoring/guard.py                      # every changed src/ file vs HEAD
    python tools/refactoring/guard.py src/renderer/Sprite.cpp --base HEAD~1
    python tools/refactoring/guard.py --together           # Recipe S: compare the files as one
    python tools/refactoring/guard.py --dedup              # Recipe D: see below

The C++ successor of the 3SX campaign's refactor_guard.py. Per file it compares, before
and after:

  literals      numbers (with float/double and unsigned kept apart), strings, characters
  operators     arithmetic, bit and assignment operators ('*', '&', '-' and '>>' are
                skipped: they are also pointer syntax, signs and template brackets)
  directives    every preprocessor line

each together with the #if conditions around it. The replay harness runs one build
configuration, so code moved out of, say, `#ifdef GTA_PS2` could change another
configuration unnoticed; here it shows up as a removal.

Anything REMOVED fails. Anything added is only listed: a guard clause brings its own
`return false`. --dedup lets a removal pass when the same token is still present in the
same #if context, because removing a duplicated block is what Recipe D does.

It does not check control flow: an inverted condition passes. That is the replay's job.
Exit code 0 = pass, 1 = fail.
"""

import argparse
import collections
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import cppscan  # noqa: E402


def git(*args):
    p = subprocess.run(["git"] + list(args), cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.stdout.decode("utf-8", "replace") if p.returncode == 0 else None


def show_many(places):
    """{"commit:path": its text}, those that exist, with one process instead of a `git show` for each."""
    p = subprocess.run(["git", "cat-file", "--batch"], cwd=REPO, input="".join(x + "\n" for x in places).encode(), stdout=subprocess.PIPE)
    out, at, data = {}, 0, p.stdout
    for x in places:
        end = data.index(b"\n", at)
        head, at = data[at:end].decode("utf-8", "replace").rsplit(" ", 2), end + 1
        if len(head) == 3 and head[1] == "blob":
            size = int(head[2])
            out[x] = data[at:at + size].decode("utf-8", "replace")
            at += size + 1
        elif len(head) == 3 and head[2].isdigit():  # a folder, for example
            at += int(head[2]) + 1
    return out


def changed_files(base="HEAD"):
    """Changed, added and deleted source files under src/, including untracked ones."""
    names = (git("diff", "--name-only", "--no-renames", base, "--", "src") or "").split("\n")
    names += (git("ls-files", "--others", "--exclude-standard", "--", "src") or "").split("\n")
    return sorted({n for n in names if n.endswith((".cpp", ".c", ".h"))})


def before_after(rel, base="HEAD"):
    path = os.path.join(REPO, rel)
    after = ""
    if os.path.exists(path):
        with open(path, "rb") as f:
            after = f.read().decode("utf-8", "replace")
    return git("show", "%s:%s" % (base, rel)) or "", after


def patch(commit, reverse=False):
    """[(file, line)] that a commit adds and removes in src/, without blank ones; `reverse`: undone."""
    out, name = [], ""
    for l in (git("diff", "--no-renames", "--no-color", *(([commit, commit + "^"] if reverse else [commit + "^", commit]) + ["--", "src"])) or "").split("\n"):
        if l.startswith(("diff ", "index ")):
            name = l if l.startswith("diff ") else name
            body = False
        elif l.startswith("@@"):
            body = True
        elif body and l[:1] in ("+", "-") and l[1:].strip():
            out.append((name, l.rstrip()))
    return out


def ancestry(tips):
    """is_before(name, by): is the commit an ancestor of the other one, or that one itself? For the history of these tips, read once:
    a `git merge-base` for each of 860 reverts took 39 seconds (2026-12-30). A name that is not in it is no ancestor."""
    number, seen = {}, []
    text = subprocess.run(["git", "rev-list", "--topo-order", "--reverse", "--parents", "--stdin"], cwd=REPO, input="".join(x + "\n" for x in tips).encode(),
                          stdout=subprocess.PIPE, check=True).stdout.decode() if tips else ""
    for l in text.split("\n"):
        ws = l.split()
        if ws:
            number[ws[0]] = len(seen)
            mine = 1 << len(seen)
            for parent in ws[1:]:
                mine |= seen[number[parent]] if parent in number else 0
            seen.append(mine)
    return lambda name, by: name in number and by in number and bool(seen[number[by]] >> number[name] & 1)


def reverted(*spec):
    """The commits that a commit in this range undoes: those it names in full, as git revert does, and
    those it names in short, if it is their exact reverse. Blank lines do not count.
    A name from before a rebase is in no branch: then it is the newest step of that title before the
    revert, if that is its exact reverse."""
    out = set()
    entries = [e.strip().partition("\0")[::2] for e in (git("log", "--topo-order", "--format=%H%x00%B%x01", *spec) or "").split("\x01")]
    is_before = ancestry([by for by, text in entries if "This reverts commit " in text])
    for n, (by, text) in enumerate(entries):
        for name in re.findall(r"This reverts commit ([0-9a-f]{7,40})\b", text):
            if len(name) == 40:
                out.add(name)
                title = re.match(r'Revert "(.*)"\n', text)
                if title and not is_before(name, by):
                    step = next((c for c, t in entries[n + 1:] if t.split("\n")[0] == title.group(1) and c not in out), None)
                    if step and patch(by) and patch(by) == patch(step, True) and is_before(step, by):
                        out.add(step)
                continue
            full = (git("rev-parse", "--verify", "--quiet", name + "^{commit}") or "").strip()
            if full and patch(by) and patch(by) == patch(full, True):
                out.add(full)
    return out


def signature(text):
    c = collections.Counter()
    for ctx, kind, tok in cppscan.tokens_by_condition(text):
        if kind == "directive" and re.match(r"#(ifdef|ifndef|if|else)\b", tok) and ctx and cppscan.plainly(ctx[-1]) != ctx[-1]:
            tok = "#" + cppscan.plainly(ctx[-1])  # an #else counts as the #ifndef that it is
        ctx = tuple(map(cppscan.plainly, ctx))
        if kind == "num":
            c[(ctx, "number", cppscan.number(tok))] += 1
        elif kind in ("str", "chr"):
            c[(ctx, "literal", tok)] += 1
        elif kind == "directive":
            c[(ctx, "directive", tok)] += 1
        elif kind == "op" and tok in cppscan.ARITHMETIC:
            c[(ctx, "operator", tok)] += 1
    return c


def stands_further_out(k, a, b):
    """Does the same token stand, before and after, under only a part of these conditions? What it stands in is compiled wherever
    the removed copy was. Before as well: then it is a second copy that went, and not one that moved to where more builds see it."""
    ctx, kind, tok = k
    return any((kind, tok) == other[1:] and set(other[0]) < set(ctx) and b[other] >= a[other] for other in a)


def opposite(condition):
    """The condition of the other half: `ifndef X` for `ifdef X`"""
    return cppscan.plainly(cppscan.branch([condition, "else"]))


def from_both_halves(k, removed, a, b):
    """Did this token stand in both halves of an #if, as often in the one as in the other, and does it stand in front of the #if now at least as often
    more? Then every build saw it and still does: two equal helpers in the two halves have become one (the owner's rule of 1 January 2027). What
    counts is how many went in each half: one of them may use the token in another place too, and keeps it there."""
    ctx, kind, tok = k
    if not ctx:
        return False
    other, outer = (ctx[:-1] + (opposite(ctx[-1]),), kind, tok), (ctx[:-1], kind, tok)
    return removed[other] == removed[k] and b[outer] - a[outer] >= removed[k]


def compare(before, after, dedup=False):
    """Returns (removed, added) lists of readable lines."""
    a, b = signature(before), signature(after)

    def show(diff):
        return ["%s %s x%d%s" % (kind, tok, n, " [inside %s]" % " / ".join(ctx) if ctx else "")
                for (ctx, kind, tok), n in sorted(diff.items())]
    removed = a - b
    if dedup:
        removed = collections.Counter({k: n for k, n in removed.items() if not b[k] and not (k[1] != "directive" and (stands_further_out(k, a, b) or from_both_halves(k, removed, a, b)))})
    return show(removed), show(b - a)


def check(files, base="HEAD", together=False, dedup=False):
    """Returns (ok, report lines)."""
    pairs = [(rel,) + before_after(rel, base) for rel in files]
    if together:
        import splits  # the guard of a new header is no condition of its declarations
        pairs = [(rel, a, b if a or not rel.endswith(".h") else splits.without_guard(b)[0] or b) for rel, a, b in pairs]
        pairs = [(" + ".join(files), "\n".join(p[1] for p in pairs), "\n".join(p[2] for p in pairs))]
    ok, lines = True, []
    for name, before, after in pairs:
        removed, added = compare(before, after, dedup)
        if together:
            # a new file needs its own includes; that is an addition, never a removal
            pass
        ok = ok and not removed
        lines.append("%s %s" % ("FAIL" if removed else "ok  ", name))
        lines += ["  removed " + r for r in removed] + ["  added   " + r for r in added]
    return ok, lines


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("files", nargs="*")
    p.add_argument("--base", default="HEAD")
    p.add_argument("--together", action="store_true", help="Recipe S: compare all files as one text")
    p.add_argument("--dedup", action="store_true", help="Recipe D: allow removals of tokens that still occur")
    a = p.parse_args()
    files = [f.replace("\\", "/") for f in a.files] or changed_files(a.base)
    if not files:
        print("nothing changed under src/")
        return 0
    ok, lines = check(files, a.base, a.together, a.dedup)
    print("\n".join(lines))
    print("PASS" if ok else "FAIL: something was removed or altered; this is not a legal step")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
