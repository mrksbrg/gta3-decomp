#!/usr/bin/env python
"""Files made by Recipe S, and where the evidence for their functions is.

    python tools/refactoring/splits.py                      # list the splits and check them

docs/refactoring/splits/<lane>.csv (before 2026-12-23 splits.csv) has a row per new file: new_file, original, before, where
`before` is the commit the split started from (the split commit itself is the one that adds
new_file). Coverage, mutants and ready functions were recorded under the original's name.
The tools find them through this file: by function name, and within a function by unchanged
line text. A function they cannot trace is an error, never "nothing known".
"""

import collections
import csv
import difflib
import functools
import glob
import io
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

REL = "docs/refactoring/splits.csv"
FOLDER = "docs/refactoring/splits"  # since 2026-12-23 one file per lane: two lanes never add to the same one
HEAD = ["new_file", "original", "before"]
PENDING = {}  # the split step.py is checking, before its commit


class Unmatched(RuntimeError):
    pass


def functions(text):
    return cppscan.functions((text or "").replace("\r\n", "\n"))


def names(text):
    return {f.name for f in functions(text)}


def rows_at(commit):
    names = (guard.git("ls-tree", "-r", "--name-only", commit, "--", REL, FOLDER) or "").split()
    return [r for n in names for r in csv.DictReader(io.StringIO((guard.git("show", commit + ":" + n) or "").replace("\r\n", "\n")))]


def load(tip=None):
    """{new file: {original, before}} of this copy, the pending split and those of `tip`."""
    rows = []
    for path in [os.path.join(guard.REPO, REL)] + sorted(glob.glob(os.path.join(guard.REPO, FOLDER, "*.csv"))):
        if os.path.exists(path):
            with open(path, newline="") as f:
                rows += csv.DictReader(f)
    if tip:
        rows += rows_at(tip)
    out = {r["new_file"]: r for r in rows}
    out.update(PENDING)
    return out


def root(rel, tip=None):
    """The file under which the evidence for `rel` was recorded: itself, unless it is split off."""
    rows, seen = load(tip), {rel}
    while rel in rows:
        rel = rows[rel]["original"]
        if rel in seen:
            raise Unmatched("%s goes round in circles at %s" % (REL, rel))
        seen.add(rel)
    return rel


def nearest(rel, known, tip=None):
    """`rel` or the closest file it was split off from, directly or in steps, that is in `known`;
    so parts of ShadowsStatic.cpp go with it, not with Shadows.cpp. None if there is none."""
    rows, seen = load(tip), set()
    while rel not in known and rel in rows and rel not in seen:
        seen.add(rel)
        rel = rows[rel]["original"]
    return rel if rel in known else None


def text_of(rel, tip=None):
    return guard.git("show", "%s:%s" % (tip, rel)) or "" if tip else guard.before_after(rel)[1]


def trace(rel, tip=None):
    """Checks that everything split off into `rel` came from its original."""
    row = load(tip)[rel]
    old = guard.git("show", "%s:%s" % (row["before"], row["original"]))
    if old is None:
        raise Unmatched("%s: %s has no %s at commit %s" % (rel, REL, row["original"], row["before"]))
    added = (guard.git("log", "--diff-filter=A", "--format=%H", tip or "HEAD", "--", rel) or "").split()
    born = text_of(rel, added[-1] if added else tip)
    lost = names(born) - names(old)
    if lost or not born:
        raise Unmatched("%s: not found in %s at %s: %s" % (rel, row["original"], row["before"][:8],
                                                          ", ".join(sorted(lost)) or "the file"))


def check_known(rel, base_commit, tip=None):
    """A .cpp file that is neither in `base_commit` nor in the list has lost its evidence."""
    if rel in load(tip):
        trace(rel, tip)
    elif rel.endswith((".cpp", ".c")) and text_of(rel, tip) and guard.git("cat-file", "-e", "%s:%s" % (base_commit, rel)) is None:
        raise Unmatched("%s is new and not in %s: nothing is known about its functions" % (rel, REL))


def mapping(rel, before, source):
    """{line of `before`: line of `source`}, function by function, for a split-off file."""
    lines = lambda t: [l.strip() for l in t.replace("\r\n", "\n").split("\n")]  # noqa: E731
    by_name = collections.defaultdict(list)
    for f in functions(source):
        by_name[f.name].append((f.start, lines(f.text)))
    whole, out = [(1, lines(source))], {}
    for f in functions(before):
        mine, best = lines(f.text), {}
        for start, theirs in by_name.get(f.name) or whole:  # helpers extracted since: anywhere
            m = difflib.SequenceMatcher(None, theirs, mine, autojunk=False)
            found = {f.start + b + k: start + a + k for a, b, n in m.get_matching_blocks() for k in range(n)}
            best = max(best, found, key=len)
        if f.name in by_name and not any(len(mine[n - f.start].strip()) > 3 for n in best):
            raise Unmatched("%s: no line of %s is as it was in the original" % (rel, f.name))
        out.update(best)
    return out


# ---------------------------------------------------------------------------
# the check of a split

def around(text):
    """{line number: the #if conditions around it}"""
    lines, stack, at = cppscan.blank(text.replace("\r\n", "\n"), True).split("\n"), [], {}
    for i, l in enumerate(lines):
        at[i + 1] = tuple(stack)
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)", l)
        if not m:
            continue
        kind, rest = m.group(1), re.sub(r"\s+", " ", m.group(2)).strip()
        if kind in ("if", "ifdef", "ifndef"):
            stack.append("%s %s" % (kind, rest))
        elif kind == "endif":
            stack.pop()
        else:
            stack[-1] += " / %s %s" % (kind, rest)
    return at


def conditions(text):
    """[(function, the #if conditions around it)]"""
    at = around(text)
    return [(f, at[f.start]) for f in functions(text)]


def outside(text):
    """Lines outside the functions, without comments and indentation."""
    lines = cppscan.blank(text.replace("\r\n", "\n"), True).split("\n")
    for f in functions(text):
        lines[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
    lines = re.sub(r"\\\n", " ", "\n".join(lines)).split("\n")  # a #define of several lines is one
    return collections.Counter(re.sub(r"\s+", " ", l).strip() for l in lines if l.strip())


def copyable(text):
    """A small static function that both files call may be in both, if it keeps no data."""
    return text.startswith("static") and not re.search(r"\bstatic\b", cppscan.blank(text[6:]))


# ---------------------------------------------------------------------------
# constants with a constructor, such as the colours of the menu: a copy in the new file is allowed
# if nobody can tell the two apart, also not before main

NUMBER = r"[-+]?(?:0[xX][0-9a-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+)?|\.\d+)[uUlLfF]*"
CONSTANT = re.compile(r"(?:static )?const (?P<type>[A-Za-z_]\w*) (?P<name>[A-Za-z_]\w*) ?(?:\((?P<args>.*)\)|= ?(?P<value>.*?)) ?;$")


@functools.lru_cache(maxsize=None)
def class_text(name):
    """The definitions of a class or struct in this copy's src/, without comments."""
    files = (guard.git("grep", "-l", "-w", "-E", r"(class|struct)\s+%s" % name, "--", "src") or "").split()
    found = []
    for f in files:
        text = cppscan.blank(text_of(f) or "")
        for m in re.finditer(r"\b(?:class|struct)\s+%s\b\s*(:[^{;]*)?\{" % name, text):
            depth, i = 1, m.end()
            while depth and i < len(text):
                depth += {"{": 1, "}": -1}.get(text[i], 0)
                i += 1
            found.append((m.group(1) or "") + text[m.end():i - 1])
    return tuple(found)


def only_stores(name, body):
    """Whether every constructor of this class only stores its arguments, one in each member."""
    if len(body) != 1 or body[0].startswith(":") or re.search(r"~|\bvirtual\b", body[0]):
        return False
    body = re.sub(r"\s+", " ", body[0])
    # not a constructor: a type in an argument, a return type, or a call
    made = [m for m in re.finditer(r"(?:^|[;{}:] ?)(?:inline |constexpr |explicit )*%s ?\(([^()]*)\)(.)?" % name, body)]
    fine = 0
    for m in made:
        if m.group(1).strip() in ("", "void"):
            continue  # cannot give a constant its value: the arguments are asked for below
        left = re.match(r" ?: ?((?:\w+ ?\( ?\w+ ?\) ?,? ?)+)\{ ?\}", body[m.end(1) + 1:])
        params = re.findall(r"(\w+) ?(?:,|$)", m.group(1).strip())
        stored = re.findall(r"\w+ ?\( ?(\w+) ?\)", left.group(1)) if left else None
        if stored is None or sorted(stored) != sorted(params) or re.search(r"[&*=]", m.group(1)):
            return False
        fine += 1
    return fine > 0


def constants(text):
    """{name: {(line, type, the #if conditions around it)}} of the constants outside the functions."""
    at, lines = around(text), cppscan.blank(text.replace("\r\n", "\n"), True).split("\n")
    for f in functions(text):
        lines[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
    found = collections.defaultdict(set)
    for n, l in enumerate(lines, 1):
        l = re.sub(r"\s+", " ", l).strip()
        m = CONSTANT.match(l)
        if m and not l.startswith("extern"):
            found[m.group("name")].add((l, m.group("type"), at[n]))
    return dict(found)


def may_be_copied(old, name, classes=class_text, seen=()):
    """Why a second copy of this constant of the text `old` could be told from the first, or None."""
    known = constants(old)
    if name not in known or name in seen:
        return "%s is not a constant with plain values" % name
    for line, kind, _ in known[name]:
        if not only_stores(kind, classes(kind)):
            return "the constructor of %s does more than store its arguments, or is not found" % kind
        m = CONSTANT.match(line)
        args = m.group("args")
        if args is None:
            own = re.match(r"%s ?\((.*)\)$" % kind, m.group("value"))
            args = own.group(1) if own else None
        if args is None:
            values = [m.group("value")]
            if values[0] not in known or {k for _, k, _ in known[values[0]]} != {kind}:
                return "%s gets a value that is not known: %s" % (name, line)
        else:
            values = [a.strip() for a in args.split(",")]
        for v in values:
            if re.match(NUMBER + "$", v):
                continue
            other = re.match(r"(\w+)(?:\.\w+)?$", v)
            why = may_be_copied(old, other.group(1), classes, seen + (name,)) if other else "%s is computed: %s" % (name, v)
            if why:
                return why
    code = cppscan.blank(old.replace("\r\n", "\n"))
    for pattern, what in ((r"(?<!&)&\s*\(*\s*%s\b", "its address is taken"), (r"&\s*\)\s*\(*\s*%s\b", "it is cast to a reference"),
                          (r"\bconst_cast\b[^;]*\b%s\b", "const_cast is used on it"), (r"&\s*\w+\s*=[^;=]*\b%s\b", "a reference is made to it")):
        if re.search(pattern % name, code):
            return "%s: %s" % (name, what)
    fixed = {l for c in known.values() for l, _, _ in c}
    for line in outside(old):
        macro = re.match(r"#\s*define\b", line)  # a macro is text for later: reading a member is fine
        if line not in fixed and re.search(r"\b%s\b%s" % (name, r"(?!\s*\.\s*\w)" if macro else ""), line):
            return "%s is used outside the functions: %s" % (name, line)
    return None


def kept_constants(old, new, names, classes=class_text):
    """Constants with a constructor that are in the text `new` but not in `names`, and that hold nothing
    but plain values, perhaps read from one of `names`: their start-up code uses only its own file."""
    return sorted(n for n, lines in constants(new).items() if n not in names and lines == constants(old).get(n)
                  and any(classes(kind) for _, kind, _ in lines) and may_be_copied(old, n, classes) is None)


def read_too_early(text, classes=class_text):
    """A constant with a constructor that reads one the same file sets up only later, or None. A file
    sets its globals up from top to bottom, so it would read zeros."""
    known, last = constants(text), {}
    lines = [re.sub(r"\s+", " ", l).strip() for l in cppscan.blank(text.replace("\r\n", "\n"), True).split("\n")]
    made = [(n, m) for n, m in ((n, CONSTANT.match(l)) for n, l in enumerate(lines)) if m and m.group("name") in known]
    for n, m in made:
        last[m.group("name")] = n
    for n, m in made:
        for other in set(re.findall(r"[A-Za-z_]\w*", m.group("args") or m.group("value") or "")) & set(known):
            if last[other] >= n and any(classes(kind) for _, kind, _ in known[other]):
                return "%s reads %s, which this file sets up later" % (m.group("name"), other)
    return None


def copied_constants(old, parts, classes=class_text):
    """(names of the constants with a constructor that more than one part has, problem or None)"""
    first, found = constants(old), [constants(p) for p in parts]
    names = sorted(n for n in first if sum(n in p for p in found) > 1 and any(classes(kind) for _, kind, _ in first[n]))
    for n in names:
        for p in found:
            if n in p and p[n] != first[n]:
                return names, "%s has another value, type or #if in one of the files" % n
        why = may_be_copied(old, n, classes)
        if why:
            return names, why
    return names, None


def pure_move(old, parts, classes=class_text):
    """What is wrong with splitting the text `old` into `parts`, or None."""
    key = lambda text: collections.Counter((f.name, f.text, c) for f, c in conditions(text))  # noqa: E731
    a, b = key(old), sum(map(key, parts), collections.Counter())
    for (name, text, cond), n in ((a - b) + (b - a)).items():
        if copyable(text) and 0 < a[(name, text, cond)] < b[(name, text, cond)] <= len(parts):
            continue
        same = [c for (x, t, c) in (b if (name, text, cond) in a else a) if x == name and t == text]
        if same and same[0] != cond:
            return "%s is inside other #if conditions: %s, was %s" % (
                name, *((" and ".join(c) or "none") for c in ((same[0], cond) if (name, text, cond) in a else (cond, same[0]))))
        if a[(name, text, cond)] and b[(name, text, cond)]:
            return "%s is there %d times, was %d" % (name, b[(name, text, cond)], a[(name, text, cond)])
        return "%s is not moved unchanged" % name if name in {k[0] for k in a} else "%s is new" % name
    a, b = outside(old), sum(map(outside, parts), collections.Counter())
    for line, n in (a - b).items():
        if line[0] != "#":
            return "a line outside the functions is gone%s: %s" % (", a static" if line.startswith("static") else "", line)
    for line in b:
        if re.match(r"#\s*(define|undef)\b", line) and line not in a:
            return "a #define may be repeated in a new file, but only as it is in the original: " + line
    for line in (b - a):
        harmless = line[0] in "#{}" or re.match(r"(extern|const|enum|struct|typedef|class|static const)\b", line) or line == "};"
        if line in a and re.match(r"(static )?const\b[^=(]*\*(?! ?const\b)", line):
            return "a line outside the functions is there twice, and its pointer is not constant: " + line
        if not harmless or (line[0] != "#" and not line.startswith("extern") and line not in a and line not in "{}};"):
            return "a line outside the functions is %s: %s" % ("there twice, so there would be two of it" if line in a else "new", line)
    problem = copied_constants(old, parts, classes)[1] or next(filter(None, (read_too_early(p, classes) for p in parts)), None)
    return problem and "a constant with a constructor cannot be split like this: " + problem


def check_split(files):
    """-> (problem or None, summary). Sets PENDING when the changed files are a proper split."""
    new = [f for f in files if guard.git("cat-file", "-e", "HEAD:" + f) is None]
    old = [f for f in files if f not in new and f.endswith((".cpp", ".c"))]
    if len(old) != 1 or not new or not all(f.endswith((".cpp", ".c")) for f in new):
        return "Recipe S splits one .cpp file into itself and new .cpp files", None
    for h in files:
        if h.endswith(".h") and outside(guard.before_after(h)[0]) - outside(guard.before_after(h)[1]):
            return "%s: a split may only add lines to a header" % h, None
    before, after = guard.before_after(old[0])
    parts = [text_of(f) for f in new]
    problem = pure_move(before, [after] + parts)
    if problem:
        return problem, None
    head = guard.git("rev-parse", "--short=10", "HEAD").strip()
    PENDING.update({f: {"new_file": f, "original": old[0], "before": head} for f in new})
    kept = names(after)
    text = []
    for f, t in zip(new, parts):
        both = sorted(names(t) & kept)
        text.append("%d functions moved to %s%s" % (len(functions(t)) - len(both), f,
                                                  " (in both files: %s)" % ", ".join(both) if both else ""))
    return None, ", ".join(text)


def recheck(commit):
    """The pure-move check of a committed split: the problem, or None."""
    show = lambda ref, f: (guard.git("show", ref + ":" + f) or "").replace("\r\n", "\n")  # noqa: E731
    rows = lambda ref: {r["new_file"]: r["original"] for r in rows_at(ref)}  # noqa: E731
    before, after = rows(commit + "^"), rows(commit)
    new = {f: o for f, o in after.items() if f not in before}
    if not new:
        return "it lists no new file in " + FOLDER
    for o in sorted(set(new.values())):
        problem = pure_move(show(commit + "^", o), [show(commit, o)] + [show(commit, f) for f in new if new[f] == o])
        if problem:
            return problem
    return None


def save():
    """Writes the pending split into the list and returns the list's path."""
    path = os.path.join(guard.REPO, FOLDER, machine.LANE + ".csv")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    exists = os.path.exists(path)
    with open(path, "a", newline="\n") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerows(([] if exists else [HEAD]) + [[r[h] for h in HEAD] for r in PENDING.values()])
    return path


def main():
    bad = 0
    for new, r in load().items():
        try:
            trace(new)
            print("ok   %s from %s, %d functions" % (new, root(new), len(functions(text_of(new)))))
        except Unmatched as e:
            bad = 1
            print("FAIL %s" % e)
    return bad


if __name__ == "__main__":
    sys.exit(main())
