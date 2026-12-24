#!/usr/bin/env python
"""Static helpers that a split has copied: where the copies are, and whether they still agree.

    python tools/refactoring/copied.py [COMMIT]          # list them, per lane; default: the working tree

A split (Recipe S) may copy a `static` function that both files call. From then on a step that changes one
copy leaves the others as they were, and the same code exists in two versions. So a step may only change a
copy if it changes all of them the same way, if it brings a copy back to the text of another one, or if it
shares them (PLAYBOOK.md, Recipe S). For now step.py warns, it does not refuse.
"""

import collections
import concurrent.futures
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import splits  # noqa: E402

TOKEN = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|\w+|[^\w\s]')
HEAD = re.compile(r"\s*static\b")


def tokens(text):
    """The text without comments and white space; preprocessor lines keep their ends."""
    return tuple(TOKEN.findall(re.sub(r"(?m)^(\s*#.*)$", r"\1 \\n", cppscan.blank(text, True))))


def key(f):
    """(name, parameter types): what tells two functions apart."""
    return f.name, tuple(" ".join(TOKEN.findall(t)) for t in types(f))


def types(f):
    """The types of the parameters, without the names, so that a renamed parameter is no other function."""
    text = cppscan.blank(f.text, True)
    at = text.index("(") + 1
    end, depth = at, 1
    while depth:
        depth += (text[end] == "(") - (text[end] == ")")
        end += 1
    parts, depth = [""], 0
    for c in text[at:end - 1]:
        depth += (c in "(<[") - (c in ")>]")
        if c == "," and not depth:
            parts.append("")
        else:
            parts[-1] += c
    out = []
    for p in parts:
        p = p.split("=")[0].strip()
        m = re.match(r"(.*[\w>*&\s])\b\w+\s*((?:\[[^\]]*\])*)$", p, re.S)
        out.append((m.group(1) + m.group(2)).strip() if m and re.search(r"\w", m.group(1)) else p)
    return [p for p in out if p]


def helpers(text):
    """{key: function} of the static functions of a file that are not inline: the kind a split may copy."""
    out = {}
    for f in cppscan.functions(text):
        head = cppscan.blank(f.text, True).split("{", 1)[0]
        if HEAD.match(head) and "::" not in f.name and not re.search(r"\binline\b", head):
            out[key(f)] = f
    return out


def families(tip=None):
    """[files] of the split families: an original and everything split off it, directly or in steps."""
    out = collections.defaultdict(set)
    rows = splits.load(tip)
    for f in rows:
        top = splits.root(f, tip, rows)
        out[top] |= {f, top}
    return [sorted(f for f in x if f.endswith((".cpp", ".c"))) for _, x in sorted(out.items())]


def same_groups(there):
    """[[files]] of the copies with the same text, the largest group first. `there`: {file: function}"""
    out = collections.defaultdict(list)
    for f, g in sorted(there.items()):
        out[tokens(g.text)].append(f)
    return sorted(out.values(), key=lambda x: (-len(x), x))


def copies(files, read):
    """{key: {file: function}} of the helpers that more than one of these files has."""
    out = collections.defaultdict(dict)
    for f in files:
        for k, g in helpers(read(f)).items():
            out[k][f] = g
    return {k: v for k, v in out.items() if len(v) > 1}


def clean(text):
    return (text or "").replace("\r\n", "\n")


def everywhere(tip=None):
    """[(key, {file: function})] of the whole campaign."""
    found = families(tip)
    names = [f for family in found for f in family]
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        text = dict(zip(names, pool.map(lambda f: clean(splits.text_of(f, tip)), names)))
    return [x for family in found for x in sorted(copies(family, text.get).items())]


def drifting(files, base="HEAD", tip=None, among=None):
    """[(helper, file, files that keep the old text)] for the copies that a step changes and that no longer
    agree with a copy they agreed with before. One that becomes the same as another copy is fine, and so is a
    change of a copy that agreed with none."""
    out = []
    for family in families(tip) if among is None else among:
        mine = [f for f in files if f in family]
        if not mine:
            continue
        before = copies(family, lambda f: clean(guard.git("show", base + ":" + f)))
        after = {f: helpers(clean(splits.text_of(f, tip))) for f in family}
        for k, there in sorted(before.items()):
            for f in [f for f in mine if f in there]:
                then = tokens(there[f].text)
                now = {g: tokens(after[g][k].text) for g in there if k in after[g]}
                left = [g for g in there if g != f and tokens(there[g].text) == then and g in now and now[g] != now.get(f)]
                if f in now and now[f] != then and left:
                    out.append((k[0], f, left))
    return out


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    import step
    own = step.owners()
    lanes = collections.defaultdict(list)
    rows = splits.load(tip)
    for k, there in everywhere(tip):
        lane = own.get(splits.root(sorted(there)[0], tip, rows), "win")
        lanes[lane].append((k[0], same_groups(there), max(len(g.text.splitlines()) for g in there.values())))
    for lane, found in sorted(lanes.items()):
        apart = [x for x in found if len(x[1]) > 1]
        print("%s: %d helpers with copies, %d of them no longer the same everywhere" % (lane, len(found), len(apart)))
        for name, groups, size in found:
            print("  %-40s %3d lines  %s" % (name, size, "  |  ".join(", ".join(os.path.basename(f) for f in g) for g in groups)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
