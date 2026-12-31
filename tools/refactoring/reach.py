#!/usr/bin/env python
"""Do the harness runs execute every line that a step changes? Needed by Recipes A and M.

    python tools/refactoring/reach.py            # the working tree against HEAD

Those recipes change the compiled code, and more than one function at once. They are allowed
only where runs execute all of it. Every changed or removed line inside a function has to be one
that a run executes; that covers the changed call sites too. What the runs execute comes from
replayed.py: it follows the lines from the coverage map (the newer one where the branch contains
its version) through every step since. A line in code that this build switches off, or of which it
is not certain that a run executes it, counts as not reached.

It also checks what can be checked of the recipes' limits:

  - a function whose arguments change has at most four afterwards, a new struct's
    constructor too, and that struct holds no logic
  - every call that names the function has a fitting number of arguments, in all files, so
    that none was forgotten in code that this build switches off
  - no argument of such a call changes a variable, and at most one draws a random number
"""

import collections
import difflib
import glob
import gzip
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import packed  # noqa: E402
import randoms  # noqa: E402
import splits  # noqa: E402
import tested  # noqa: E402

REGIONS = os.path.join(machine.REPO, "docs", "refactoring", "covregions.json.gz")
MOST = 4
LOGIC = re.compile(r"\b(if|for|while|do|switch|return|new|delete|virtual)\b")
JUMPS = re.compile(r"[{}?]|&&|\|\||\b(if|else|for|while|do|switch|case|default|goto|return|break|continue)\b")
RANDOM = re.compile(r"\b(GetRandom\w*|myrand|rand)\s*\(")

Line = collections.namedtuple("Line", "file line function runs why text at every")
Line.__new__.__defaults__ = (None, frozenset())  # at: line in SOURCE; every: runs that execute each part of it


def save(regions):
    data = json.dumps(regions, sort_keys=True, separators=(",", ":")).encode()
    with open(REGIONS, "wb") as f:
        f.write(gzip.compress(data, 9))


def load():
    with gzip.open(REGIONS, "rt", encoding="utf-8") as f:
        return json.load(f)


def runs_at(entry, regions, line, col):
    """The runs that execute this position: the innermost region around it decides."""
    def inside(r):
        return (r[0], r[1]) <= (line, col) < (r[2], r[3])
    code, off = regions
    if any(inside(r) for r in off):
        return set()
    around = [(r[2] - r[0], r[3] - r[1], -i, i) for i, r in enumerate(code) if inside(r)]
    if not around:
        return None
    i = min(around)[3]
    return {run for run, mask in entry["runs"].items() if int(mask, 16) >> i & 1}


def changed_lines(before, after):
    """Lines of `before` within functions that are gone, changed or moved elsewhere. A function is
    compared with the one of its name, so that a long block that moves out of it cannot make the
    lines around it look changed. Only functions without such a partner are compared as one text.
    Every line that stays has a line of its own afterwards."""
    a, b = [t.replace("\r\n", "\n") for t in (before, after)]
    fs, gs = splits.functions(a), splits.functions(b)
    count = collections.Counter(f.name for f in fs) | collections.Counter(g.name for g in gs)
    partner, out = {g.name: g for g in gs if count[g.name] == 1}, set()
    rest = [[], []]
    for f in fs:
        g = partner.get(f.name) if count[f.name] == 1 else None
        if g is None:
            rest[0] += range(f.start, f.end + 1)
        elif f.text != g.text:
            out |= {f.start - 1 + n for n in tested.changed_lines(f.text, g.text)}
    names = {f.name for f in fs if count[f.name] == 1}
    for g in gs:
        if g.name not in names:
            rest[1] += range(g.start, g.end + 1)
    if rest[0]:
        x, y = a.split("\n"), b.split("\n")
        out |= {rest[0][n - 1] for n in tested.changed_lines("\n".join(x[n - 1] for n in rest[0]), "\n".join(y[n - 1] for n in rest[1]))}
    return out


def changed_in_functions(before, after):
    """[(line, function, code)] of `before`: changed lines within functions that hold code."""
    code = cppscan.blank(before.replace("\r\n", "\n"), True).split("\n")
    fs = splits.functions(before)
    out = []
    for n in sorted(changed_lines(before, after)):
        text = code[n - 1].strip()
        f = next((f for f in fs if f.start <= n <= f.end), None)
        if f and re.search(r"\w", text) and text != "else":
            out.append((n, f, text))
    return out


def in_place(source, before):
    """{line of `before`: line of `source`} for statements that an earlier step replaced one for
    one in straight code: they are executed exactly when the old ones were."""
    a, b = [[l.strip() for l in t.replace("\r\n", "\n").split("\n")] for t in (source, before)]
    out = {}
    for op, i, i2, j, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if op == "replace" and i2 - i == j2 - j and all(l.endswith(";") and not JUMPS.search(l) for l in a[i:i2] + b[j:j2]):
            out.update((j + k + 1, i + k + 1) for k in range(j2 - j))
    return out


def look(rel, before, after, source, entries, regions, mapped=None):
    """[Line] for the changed lines of one file."""
    mapped = tested.mapping(source, before) if mapped is None else mapped
    rows = source.replace("\r\n", "\n").split("\n")
    out, changed, header = [], changed_in_functions(before, after), None
    if any(n not in mapped for n, _, _ in changed):
        mapped = {**in_place(source, before), **mapped}
    for n, f, text in changed:
        at, runs, why, every = mapped.get(n), None, "", set()
        if at is None:
            out.append(Line(rel, n, f.name, set(), "changed by an earlier step", text, None))
            continue
        row = cppscan.blank(rows[at - 1], True)
        first = re.match(r"[\s}]*(else\b\s*)?", row).end() + 1  # "} else if(b)": b's region, not the end of the one before
        last = max(first, len(row.rstrip().rstrip("{;").rstrip()))  # the region of a case ends before the semicolon of its `break;`
        for k, e in entries.items():
            if k not in regions:
                continue
            start = regions[k][0][0]
            if int(k.split("@")[1]) == start[0] and f.name == k.split("@")[0]:
                header = splits.functions(source) if header is None else header
                if any(h.name == f.name and h.start <= at <= start[0] <= h.end for h in header):  # of this overload
                    runs = runs_at(e, regions[k], start[0], start[1])  # the header: entered at all?
                    break
            a, b = (runs_at(e, regions[k], at, c) for c in (first, last))
            if a is not None and b is not None:
                runs = a & b
                parts = [runs_at(e, regions[k], at, r[1]) for r in regions[k][0] if r[0] == at]
                every = runs.intersection(*[p for p in parts if p is not None])  # what is behind || on the line, too
                break
        why = "" if runs else "no run executes it" if runs is not None else "not in this build"
        out.append(Line(rel, n, f.name, runs or set(), why, text, at, frozenset(every)))
    return out


def lines(files, base="HEAD"):
    """[Line] for what a step changes. Their runs are those of replayed.state(); `at` is the line of
    the first map's version, by which callcheck.py finds the tested calls, or None."""
    import replayed
    commit, out = guard.git("rev-parse", base).strip(), []
    for f in files:
        before, after = guard.before_after(f, base)
        root = splits.root(f)
        source = guard.git("show", "%s:%s" % (tested.SOURCE, root)) or ""
        mapped = splits.mapping(f, before, source) if root != f else tested.mapping(source, before)
        mapped = {**in_place(source, before), **mapped}
        now = replayed.state(f, commit)
        for n, function, text in changed_in_functions(before, after):
            known = now.get(n, replayed.NOTHING)
            out.append(Line(f, n, function.name, set(known.runs), "" if known.runs else "no run is known to execute it",
                            text, mapped.get(n), frozenset(known.every)))
    return out


def enough(chosen, found):
    """`chosen` and the fewest further runs, greedily, so that every line is executed by one."""
    chosen = list(chosen)
    left = [l for l in found if not l.runs & set(chosen)]
    while left:
        best = max(sorted(set.union(*[l.runs for l in left])), key=lambda r: sum(r in l.runs for l in left))
        chosen.append(best)
        left = [l for l in left if best not in l.runs]
    return chosen


# ---------------------------------------------------------------------------
# the recipes' limits

def pieces(text, i):
    """The arguments between the bracket before i and its partner."""
    end, depth, out = randoms.closing(text, i) - 1, 0, [""]
    for c in text[i:end]:
        depth += (c in "([{") - (c in ")]}")
        if c == "," and not depth:
            out.append("")
        else:
            out[-1] += c
    return [] if not out[0].strip() and len(out) == 1 else [x.strip() for x in out]


def parameters(function):
    text = cppscan.blank(function.text)
    return [p for p in pieces(text, text.index("(") + 1) if p != "void"]


def changed_signatures(before, after):
    old = collections.defaultdict(list)
    for f in splits.functions(before):
        old[f.name].append([" ".join(p.split()) for p in parameters(f)])
    return [f for f in splits.functions(after)
            if f.name in old and [" ".join(p.split()) for p in parameters(f)] not in old[f.name]]


def structs(text):
    """{name: body} of the structs and classes defined in a file."""
    text = cppscan.blank(text.replace("\r\n", "\n"))
    return {m.group(1): text[m.end():randoms.closing(text.replace("{", "(").replace("}", ")"), m.end()) - 1]
            for m in re.finditer(r"\b(?:struct|class)\s+(\w+)[^;{}()]*\{", text)}


def own_static(text, name):
    """Does this file have a static function of its own with this name, defined there and outside a class?"""
    if "::" in name or name not in text:
        return False
    return any(f.name == name and re.match(r"(?:\w+\s+)*?static\b", cppscan.blank(f.text).lstrip()) for f in splits.functions(text))


def limits(files, base="HEAD", texts=None, more=None):
    """What breaks the recipes' limits, as a list of sentences. `more`: {file: text} of the files that do not change, for the tests."""
    bad, changed = [], []
    texts = texts or {f: guard.before_after(f, base) for f in files}
    for f, (before, after) in texts.items():
        old = structs(before)
        for name, body in structs(after).items():
            if name in old:
                continue
            for m in re.finditer(r"\b%s\s*\(" % name, body):
                if len(pieces(body, m.end())) > MOST:
                    bad.append("%s: the constructor of %s has more than %d arguments" % (f, name, MOST))
            if LOGIC.search(body):
                bad.append("%s: %s must only store values" % (f, name))
        for fn in changed_signatures(before, after):
            changed.append(fn)
            if len(parameters(fn)) > MOST:
                bad.append("%s: %s still has %d arguments, %d is the most" % (f, fn.name, len(parameters(fn)), MOST))
    if not changed:
        return bad
    names = {fn.name for fn in changed}
    whose = {n: {f for f, (a, b) in texts.items() if f.endswith((".cpp", ".c")) and any(x.name == n for x in changed_signatures(a, b))} for n in names}
    # a static function that changes, and is called nowhere but in its file: {name: that file}
    alone = {n: f for n, fs in whose.items() if len(fs) == 1 for f in fs if own_static(texts[f][1], n) and sum(x.name == n for x in changed) == 1}
    fits = collections.defaultdict(set)
    everything = {f: t[1] for f, t in texts.items()}
    everything.update(more or {})
    for p in [] if more is not None else glob.glob(os.path.join(machine.REPO, "src", "**", "*.*"), recursive=True):
        rel = os.path.relpath(p, machine.REPO).replace("\\", "/")
        if rel.endswith((".cpp", ".h")) and rel not in everything:
            with open(p, encoding="utf-8", errors="replace") as fh:
                everything[rel] = fh.read()
    # every overload counts, and defaults stand in the declaration
    for f in everything:
        if f not in texts:
            continue
        # the twin of a static function, in another file, is another function
        twins = {n for n, home in alone.items() if f != home and own_static(everything[f], n)}
        for x in splits.functions(everything[f]):
            if x.name in names - twins:
                ps = parameters(x)
                fits[x.name] |= set(range(sum("=" not in p for p in ps), len(ps) + 1))
        t = cppscan.blank(everything[f].replace("\r\n", "\n"))
        for name in names - twins:
            for m in re.finditer(r"(?m)^[ \t]*(?:static |virtual |inline )*[\w:]+[ \t*&]+%s\(" % re.escape(name.split("::")[-1]), t):
                ps = [p for p in pieces(t, m.end()) if p != "void"]
                fits[name] |= set(range(sum("=" not in p for p in ps), len(ps) + 1))
    others = collections.defaultdict(list)  # {short name: [(class, number of arguments, file)]} of functions with the same last name
    for f in texts:
        for x in splits.functions(everything[f] or ""):
            if x.name not in names and x.name.split("::")[-1] in {n.split("::")[-1] for n in names}:
                others[x.name.split("::")[-1]].append((x.name.rpartition("::")[0], len(parameters(x)), f))
    for f, text in everything.items():
        t = cppscan.blank(text.replace("\r\n", "\n"))
        for name in names:
            if name in alone and f != alone[name] and own_static(text, name):
                continue
            short = name.split("::")[-1]
            cls = name.rpartition("::")[0]
            classes = {cls} | {c for c, _, _ in others[short]}
            rx = r"(?<![\w:])(?:%s)\s*\(" % ("|".join({re.escape(name), re.escape(short)} if f in texts else {re.escape(name)}))
            for m in re.finditer(rx, t):
                args, line = pieces(t, m.end()), t.count("\n", 0, m.start()) + 1
                count = len([a for a in args if a != "void"])
                if count not in fits[name] and others[short]:
                    whose = packed.owner(t, m.end() - len(re.search(r"%s\s*\($" % re.escape(short), t[:m.end()]).group()), False, classes, splits.grep)
                    # a static function of this file, or of another class; if it is not said, the number of arguments tells
                    if whose is not None and whose != cls or whose is None and any(n == count and (c or g == f) for c, n, g in others[short]):
                        continue
                if count not in fits[name]:
                    bad.append("%s:%d: %s is still called with %d arguments" % (f, line, name, len(args)))
                if re.match(r"\s*(const\s*)?\{", t[randoms.closing(t, m.end()):]):
                    continue  # its own definition, where "=" is a default
                if any(re.search(r"\+\+|--|(?<![=!<>])=(?!=)", a) for a in args) and not re.search(r"\w[ *&]+\w+\s*(=|$)", args[0]):
                    bad.append("%s:%d: an argument of %s changes a variable" % (f, line, name))
                if len(RANDOM.findall(" ".join(args))) > 1:
                    bad.append("%s:%d: the arguments of %s draw several random numbers" % (f, line, name))
    return bad


def main():
    files = guard.changed_files()
    found = lines(files)
    for l in found:
        print("%-12s %s:%d %s: %s" % ("%d runs" % len(l.runs) if l.runs else "NOT REACHED", l.file, l.line, l.function, l.why or l.text[:80]))
    bad = limits(files)
    print("\n".join(bad))
    out = [l for l in found if not l.runs]
    print("%d changed lines, %d not reached, %d limits broken" % (len(found), len(out), len(bad)))
    return 1 if out or bad else 0


if __name__ == "__main__":
    sys.exit(main())
