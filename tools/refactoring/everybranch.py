#!/usr/bin/env python
"""Is a step the same in every branch of its #ifs, also in those that the played build leaves out?

    python tools/refactoring/everybranch.py COMMIT...

No game runs a line that the played build leaves out, and nobody who plays gets there. Equal machine code is the best proof
(identical.py and putback.py turn the #ifs round). Where the compiler does not find it, or cannot build the other branch at all
(GTA_PS2), the owner allows such a step as not proven, if one of these finds old and new the same with nothing left out:

  * Recipe A: argmap.py, every argument is in its old place. It reads the whole text, with all branches
  * Recipe T: phrases.py, row for row. It reads the whole text, too
  * the others: samewords.py, every word is the old one in the old order. An #if is a word for it, so nothing can go from one branch to another
  * or logic.py, once for every combination of the conditions around and in the changed functions: each text without the lines that this
    combination leaves out. Nothing may have changed outside functions, and no function may be gone

If none of them can read the step, it is refused. So is a pure move (Recipe S): splits.py and the compiler answer for it.
unproven.py asks this for lines, functions and files that the played build leaves out.
"""

import collections
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import leftout  # noqa: E402
import splits  # noqa: E402

SAYS = "the same in every #if branch, also in those that the played build leaves out"
MOST = 64  # combinations


def atoms(condition):
    """The names of a condition that is made of `defined X` alone, or else the condition itself: it is true or false as a whole."""
    positive = condition[1:] if condition.startswith("!defined") and "&" not in condition and "|" not in condition else condition
    names = re.findall(r"\bdefined \w+", positive)
    return set(names) if names and not re.sub(r"\bdefined \w+|&&|\|\||[!()\s]", "", positive) else {positive}


def groups(text):
    """[(first line, last line, the conditions of this #if and its #elifs)]"""
    out, stack = [], []
    for n, l in enumerate(leftout.joined(text), 1):
        m = leftout.DIRECTIVE.match(l)
        if not m or m.group(1) in ("define", "undef"):
            continue
        word, rest = m.groups()
        if word == "endif":
            if stack:
                a, cs = stack.pop()
                out.append((a, n, cs))
        elif word == "else":
            pass
        elif word == "elif":
            if stack:
                stack[-1][1].append(leftout.plainly("if", rest))
        else:
            stack.append((n, [leftout.plainly(word, rest)]))
    return out


def changed(pair):
    """For the old and the new text: the functions that are not in the other one word for word"""
    fs = [splits.functions(t) for t in pair]
    texts = [collections.Counter((f.name, f.text) for f in x) for x in fs]
    return [[f for f in fs[k] if texts[k][f.name, f.text] != texts[1 - k][f.name, f.text]] for k in (0, 1)]


def conditions(pair):
    """What decides about the changed functions: the atoms of every #if around them or in them"""
    out = set()
    for text, fs in zip(pair, changed(pair)):
        for a, b, cs in groups(text):
            if any(a <= f.end and f.start <= b for f in fs):
                for c in cs:
                    out |= atoms(c) - {"0", "1"}
    return out


def resolved(rel, text, known):
    """The text as one build sees it: no comments, no #if, and nothing that this build leaves out. The lines keep their numbers."""
    rows, away = cppscan.blank(text, True).split("\n"), leftout.lines(rel, text, known, every=True)
    out, n = list(rows), 0
    while n < len(rows):
        first, m = n, leftout.DIRECTIVE.match(rows[n])
        while re.match(r"\s*#", rows[first]) and rows[n].rstrip().endswith("\\") and n + 1 < len(rows):
            n += 1
        if first + 1 in away or m and m.group(1) not in ("define", "undef"):
            out[first:n + 1] = [""] * (n + 1 - first)
        n += 1
    return "\n".join(out)


def builds(names, table):
    """A table like leftout.table() for each combination of these atoms"""
    word = lambda a: a[len("defined "):] if a.startswith("defined ") else a  # noqa: E731
    asked = {word(a) for a in names}
    rest = {(f, c): v for (f, c), v in table.items() if c not in names and not any(re.search(r"\bdefined %s\b" % re.escape(w), c) for w in asked)}
    names = sorted(names)
    for values in itertools.product((False, True), repeat=len(names)):
        yield {**rest, **{("", n): v for n, v in zip(names, values)}}


def by_logic(both, base, tip):
    """[what is not the same in some combination]; `both`: {file: (before, after)}"""
    import logic
    import samewords
    out = samewords.outside(both)
    if out:
        return out
    names = set().union(*[conditions(t) for t in both.values()])
    if 2 ** len(names) > MOST:
        return ["%d conditions, %s: more than %d combinations" % (len(names), ", ".join(sorted(names)), MOST)]
    done = set()
    for known in builds(names, leftout.table()):
        texts = {f: tuple(resolved(f, t, known) for t in pair) for f, pair in both.items()}
        key = tuple(sorted(texts.items()))
        if key in done:
            continue
        done.add(key)
        count = [collections.Counter(f.name for pair in texts.values() for f in splits.functions(pair[k])) for k in (0, 1)]
        gone = sorted((count[0] - count[1]).elements())
        odd = ["%s is gone" % n for n in gone] or logic.check(list(both), base, tip, texts_of=texts)
        if odd:
            return ["with %s: %s" % (", ".join("%s %s" % (n, "true" if known["", n] else "false") for n in sorted(names)) or "no condition", x) for x in odd[:4]]
    return []


def check(files, base="HEAD", tip=None, recipe="E"):
    """-> ([why it is not known to be the same], "which check says so")"""
    import argmap
    import phrases
    import samewords
    files = [f for f in files if f.endswith((".cpp", ".c", ".h"))]
    if recipe == "S":
        return ["a split needs the same machine code in the lines that the played build leaves out"], ""
    if recipe == "A":
        bad, _ = argmap.check(files, base, tip)
        return bad, "" if bad else "argmap.py"
    if recipe == phrases.RECIPE:
        bad = phrases.check(phrases.texts(files, base, tip))
        return bad, "" if bad else "phrases.py"
    both = {f: tuple(t.replace("\r\n", "\n") for t in ab) for f, ab in samewords.texts_of(files, base, tip).items()}
    words = samewords.compare(both) + samewords.outside(both)
    if not words:
        return [], "samewords.py"
    odd = by_logic(both, base, tip)
    return ["not the same words: " + w for w in words[:3]] + ["nor the same logic: " + x for x in odd] if odd else [], "" if odd else "logic.py"


def main(argv):
    import identical
    if not argv or argv[0].startswith("-"):
        print(__doc__)
        return 2
    bad = 0
    for c in argv:
        recipe = re.search(r"(?m)^Recipe: (\S+)", identical.message(c))
        no, how = check(guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split(), c + "^", c, recipe.group(1) if recipe else "E")
        bad += bool(no)
        print("%s  %s" % (c[:10], "NOT KNOWN TO BE THE SAME" if no else "%s (%s)" % (SAYS, how)))
        print("".join("    %s\n" % x for x in no[:10]), end="")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
