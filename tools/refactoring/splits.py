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
import contextlib
import csv
import difflib
import functools
import glob
import itertools
import io
import os
import re
import shlex
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import trial  # noqa: E402

REL = "docs/refactoring/splits.csv"
FOLDER = "docs/refactoring/splits"  # since 2026-12-23 one file per lane: two lanes never add to the same one
HEAD = ["new_file", "original", "before"]
PENDING = {}  # the split step.py is checking, before its commit
SHARED = []  # the variables that lose `static` in the split that split_problem() saw last
CALLED = []  # and the functions
DECLARED = []  # the functions that a new line in one of its .cpp files declares
NEW_LINES = True  # may there be such a line? The owner allowed it on 30 December 2026


class Unmatched(RuntimeError):
    pass


def functions(text):
    return cppscan.functions((text or "").replace("\r\n", "\n"))


def names(text):
    return {f.name for f in functions(text)}


AT = {}  # {(repository, commit): its rows}; a commit does not change


def rows_at(commit):
    full = commit if re.match(r"[0-9a-f]{40}$", commit) else (guard.git("rev-parse", "--verify", "-q", commit + "^{commit}") or "").strip()
    key = guard.REPO, full
    if not full or key not in AT:
        found = read_at(commit)
        if not full:
            return found
        AT[key] = found
    return AT[key]


def read_at(commit):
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


def root(rel, tip=None, rows=None):
    """The file under which the evidence for `rel` was recorded: itself, unless it is split off. For many files
    hand over `rows`, the result of load(tip), or the table is read again for each."""
    rows, seen = load(tip) if rows is None else rows, {rel}
    while rel in rows:
        rel = rows[rel]["original"]
        if rel in seen:
            raise Unmatched("%s goes round in circles at %s" % (REL, rel))
        seen.add(rel)
    return rel


def nearest(rel, known, tip=None, rows=None):
    """`rel` or the closest file it was split off from, directly or in steps, that is in `known`;
    so parts of ShadowsStatic.cpp go with it, not with Shadows.cpp. None if there is none."""
    rows, seen = load(tip) if rows is None else rows, set()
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
    added = (guard.git("log", "--diff-filter=A", "--format=%H", tip or "HEAD", "--", rel) or "").split()
    if old is None and added:  # the branch was rebased after the split
        old = guard.git("show", "%s^:%s" % (added[-1], row["original"]))
    if old is None:
        raise Unmatched("%s: %s has no %s at commit %s" % (rel, REL, row["original"], row["before"]))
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


REWRITTEN = True  # may no line of a function be as it was, if its commits show where it comes from? The owner allowed it on 30 December 2026


def stripped(text):
    return [l.strip() for l in text.replace("\r\n", "\n").split("\n")]


def was_known(rel, name, source, seen=()):
    """Did an earlier version of this function, here or in the file that this one was split off from, still have a line of the original?
    Each step in between was checked by itself, so then it is that function, written anew. Its lines stay without a place there."""
    row = load().get(rel)
    if not REWRITTEN or not row or rel in seen:
        return False

    def inside(text):  # the lines behind its first bracket: its head alone shows nothing
        return {l for f in functions(text or "") if f.name == name for l in stripped(f.text.partition("{")[2]) if len(l) > 3 and re.search(r"\w", l)}
    texts = [guard.git("show", "%s:%s" % (c, rel)) for c in (guard.git("log", "--format=%H", "HEAD", "--", rel) or "").split()]
    theirs, mine = inside(source), list(itertools.takewhile(bool, map(inside, texts)))  # without a break since it came
    if any(theirs & x for x in mine):
        return True
    before = inside(guard.git("show", "%s:%s" % (row["before"], row["original"])))
    if not mine or not mine[-1] & before:  # it did not come here with the split
        return False
    # rewritten before the split: under its name, in the original itself, it is that function
    return bool(theirs & before) or bool(theirs) and row["original"] not in load() or was_known(row["original"], name, source, seen + (rel,))


def mapping(rel, before, source):
    """{line of `before`: line of `source`}, function by function, for a split-off file."""
    lines = stripped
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
        # its head shows nothing: `void` stands in many. A function without a line that says something has nothing else, though
        head = next((k for k, l in enumerate(mine) if "{" in l), 0)
        telling = {k for k, l in enumerate(mine) if len(l) > 3 and re.search(r"\w", l) and (k > head or k == head and l.index("{") < len(l) - 1)}
        if f.name in by_name and not any(n - f.start in telling or not telling and len(mine[n - f.start]) > 3 for n in best) and not was_known(rel, f.name, source):
            raise Unmatched("%s: no line of %s is as it was in the original" % (rel, f.name))
        out.update(best)
    return out


# ---------------------------------------------------------------------------
# the check of a split

def around(text):
    """{line number: the #if conditions around it}"""
    lines, stack, at = cppscan.blank(text.replace("\r\n", "\n"), True).split("\n"), [], {}
    for i, l in enumerate(lines):
        at[i + 1] = tuple(cppscan.branch(s) for s in stack)
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)", l)
        if not m:
            continue
        kind, rest = m.group(1), re.sub(r"\s+", " ", m.group(2)).strip()
        if kind in ("if", "ifdef", "ifndef"):
            stack.append([("%s %s" % (kind, rest)).strip()])
        elif kind == "endif":
            stack.pop()
        else:
            stack[-1].append(("%s %s" % (kind, rest)).strip())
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


READ_AT = None  # the commit whose src/ is read where a name is looked up in all files. None: the files in this folder
LOOKED_UP = []  # the caches that hold answers from there


@contextlib.contextmanager
def reading(commit):
    """What a commit is asked about, its own src/ answers. A round stands in a folder with another version: there a new struct of the
    branch was unknown, and a sound step was refused (867d61c8e, 30 December 2026)."""
    global READ_AT
    before, READ_AT = READ_AT, commit
    if READ_AT != before:
        for cache in LOOKED_UP:
            cache.cache_clear()
    try:
        yield
    finally:
        if READ_AT != before:
            for cache in LOOKED_UP:
                cache.cache_clear()
        READ_AT = before


@functools.lru_cache(maxsize=None)
def class_text(name):
    """The definitions of a class or struct in src/, without comments: of this copy, or see reading()."""
    files = (guard.git("grep", "-l", "-w", "-E", r"(class|struct)[[:space:]]+%s" % name, *([READ_AT] if READ_AT else []), "--", "src") or "").split()
    found = []
    for f in files:
        text = cppscan.blank((text_of(f[len(READ_AT) + 1:], READ_AT) if READ_AT else text_of(f)) or "")
        for m in re.finditer(r"\b(?:class|struct)\s+%s\b\s*(:[^{;]*)?\{" % name, text):
            depth, i = 1, m.end()
            while depth and i < len(text):
                depth += {"{": 1, "}": -1}.get(text[i], 0)
                i += 1
            found.append((m.group(1) or "") + text[m.end():i - 1])
    return tuple(found)


LOOKED_UP.append(class_text)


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
            if n in p and not all(any(l == line and k == kind and at[:len(cond)] == cond for l, k, cond in first[n]) for line, kind, at in p[n]):
                # one more #if around a copy is fine: where it is switched off, a use does not compile
                return names, "%s has another value, type or #if in one of the files" % n
        why = may_be_copied(old, n, classes)
        if why:
            return names, why
    return names, None


def other_condition(old, parts):
    """A declaration that stands under other #if conditions than in the original, or that has other #if lines in it, or None"""
    was, plain = collections.defaultdict(set), set()
    without = lambda text: bare(re.sub(r"(?m)^[ \t]*#.*$", "", text))  # noqa: E731
    for i in items(old):
        if i.kind in ("type", "other"):
            was[bare(i.text)].add(i.cond)
            plain.add(without(i.text))
    for p in parts:
        for i in items(p):
            if CONSTANT.match(squeeze(i.text)):
                continue  # looked at by itself: a copy that is missing somewhere does not compile
            if i.kind in ("type", "other") and "{" in i.text and bare(i.text) not in was and without(i.text) in plain:
                return "%s has other #if lines in it than in the original" % squeeze(i.text)[:60]
            if i.kind in ("type", "other") and i.cond not in was.get(bare(i.text), {i.cond}):
                return "%s is inside other #if conditions: %s, was %s" % (squeeze(i.text)[:60], " and ".join(i.cond) or "none", " and ".join(min(was[bare(i.text)])) or "none")
    return None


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
    problem = other_condition(old, parts)
    if problem:
        return problem
    problem = copied_constants(old, parts, classes)[1] or next(filter(None, (read_too_early(p, classes) for p in parts)), None)
    return problem and "a constant with a constructor cannot be split like this: " + problem


# ---------------------------------------------------------------------------
# one new header with the declarations that the files of a split share

Item = collections.namedtuple("Item", "kind text cond start end names")  # names: what it declares
IFS = ("if", "ifdef", "ifndef", "elif", "else", "endif")
TYPE = re.compile(r"(?:struct|union|enum)(?: (?P<tag>\w+))?(?: ?: ?[^{}=();]*)? ?\{")
IDENTIFIER = re.compile(r"[A-Za-z_]\w*")
INLINE = r"(static\s+)?(inline|__inline|__forceinline)\b"
ONE_LINE = re.compile(r"[\w\s*&:<>,]*?(?P<name>[\w:~]+)\s*\([^;{}]*\)\s*(?:const\s*)?\{.*\}\s*$")  # a function on one line
FORWARD = r"(struct|union|class) \w+ ?;$"


def squeeze(text):
    return re.sub(r"\s+", " ", text).strip()


def closing(text, at):
    """The place after the brace that closes the one at text[at], or None."""
    depth = 0
    for i in range(at, len(text)):
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        if not depth:
            return i + 1
    return None


def declares(text):
    """(whether the header may have this declaration, the names it declares). `text`: without comments
    and strings. One that is not understood declares every name in it."""
    code = squeeze("\n".join(l for l in text.split("\n") if not l.lstrip().startswith("#")))
    typedef = code.startswith("typedef ")
    rest = code[8:] if typedef else code
    everything = set(IDENTIFIER.findall(code))
    m = TYPE.match(rest)
    if m:
        end = closing(rest, m.end() - 1)
        if end is None:
            return False, everything
        body, tail = rest[m.end():end - 1], rest[end:].strip()
        found = {m.group("tag")} - {None}
        if rest.startswith("enum"):
            found |= {n for n in re.findall(r"(?:^|,)\s*([A-Za-z_]\w*)", re.sub(r"\([^()]*\)", "", body))}
        alias = re.match(r"(\w+) ?;$", tail) if typedef else re.match(r";$", tail)
        if not alias or not (typedef or found):
            return False, everything
        if typedef:
            found.add(alias.group(1))
        return not re.search(r"\b(static|virtual)\b", body), found
    m = re.match(r"(?:struct|union|class) (\w+) ?;$", code)
    if m:
        return True, {m.group(1)}
    if typedef and code.count(";") == 1 and "{" not in code:
        m = re.search(r"\( ?(?:\w+ ?:: ?)?\* ?(\w+) ?\)|(\w+) ?(?:\[[^\]]*\] ?)*;$", code)
        return (True, {m.group(1) or m.group(2)}) if m else (False, everything)
    # a variable or a prototype: the names in front of [ = ; , and ( outside all brackets
    flat, old = code, None
    while flat != old:
        flat, old = re.sub(r"\([^(){}]*\)|\{[^(){}]*\}", lambda m: "@" if m.group(0)[0] == "(" else "", flat), flat
    if not re.search(r"[(){}]", flat):  # `static RwBool ForegroundApp = TRUE;` does not declare TRUE
        flat = re.sub(r"(?<![=!<>])=[^,;]*", "=", flat)
    return False, set(re.findall(r"(?<![:\w])([A-Za-z_]\w*)\s*(?=[\[=;,@({])", flat))


def items(text):
    """What a file consists of, from top to bottom: functions, declarations and preprocessor lines."""
    text = text.replace("\r\n", "\n")
    at, lines, bare = around(text), cppscan.blank(text, True).split("\n"), cppscan.blank(text).split("\n")
    known, out, n = {f.start: f for f in functions(text)}, [], 1
    while n <= len(lines):
        if n in known:
            f = known[n]
            out.append(Item("function", f.text, at[n], n, f.end, frozenset([f.name] if "::" not in f.name else [])))
            n = f.end + 1
            continue
        if not lines[n - 1].strip():
            n += 1
            continue
        first, depth = n, 0
        short = ONE_LINE.match(bare[n - 1])
        if short and closing(bare[n - 1], bare[n - 1].index("{")) == len(bare[n - 1].rstrip()):
            out.append(Item("function", squeeze(lines[n - 1]), at[n], n, n, frozenset([short.group("name")] if "::" not in short.group("name") else [])))
            n += 1
            continue
        if lines[n - 1].lstrip().startswith("#"):
            while lines[n - 1].rstrip().endswith("\\") and n < len(lines):
                n += 1
            whole = squeeze(re.sub(r"\\\n", " ", "\n".join(lines[first - 1:n])))
            word = re.match(r"# ?(\w*) ?(\w*)", whole)
            out.append(Item(word.group(1), re.sub(r"^# ", "#", whole), at[first], first, n,
                            frozenset([word.group(2)] if word.group(1) == "define" else [])))
        else:
            while True:
                if not lines[n - 1].lstrip().startswith("#"):
                    depth += sum(bare[n - 1].count(c) for c in "{(") - sum(bare[n - 1].count(c) for c in "})")
                    if depth <= 0 and bare[n - 1].rstrip().endswith(";"):
                        break
                if n == len(lines) or n + 1 in known:
                    break
                n += 1
            whole = "\n".join(squeeze(l) for l in lines[first - 1:n] if l.strip())
            fine, found = declares("\n".join(bare[first - 1:n]))
            out.append(Item("type" if fine else "other", whole, at[first], first, n, frozenset(found)))
        n += 1
    return out


def preamble(text):
    """[(kind, text)] of the #define, #include, #undef and #pragma lines before anything else in a file."""
    its = [(i.kind, i.text) for i in items(text)]
    return its[:next((n for n, i in enumerate(its) if i[0] not in ("define", "include", "undef", "pragma")), len(its))]


def enclosing(text):
    """The one #if condition around everything in a file but its preamble(), as items() gives it: (condition,),
    or () if something else stands outside it or it has an #else."""
    its = items(text)[len(preamble(text)):]
    if len(its) < 3 or its[0].kind not in ("if", "ifdef", "ifndef") or its[-1].kind != "endif":
        return ()
    c = its[1].cond[:1]
    return c if all(o.cond[:1] == c for o in its[1:]) else ()


def without_guard(text):
    """(a header without its #pragma once or include guard, the guard's macro or None); the lines keep
    their numbers. (None, None) if it has neither."""
    lines = text.replace("\r\n", "\n").split("\n")
    seen = [(n, squeeze(l)) for n, l in enumerate(cppscan.blank("\n".join(lines), True).split("\n")) if l.strip()]
    if seen and re.match(r"# ?pragma once$", seen[0][1]):
        gone, macro = [seen[0][0]], None
    else:
        a, b = [re.match(r"# ?%s (\w+)$" % w, seen[k][1]) if len(seen) > 2 else None for k, w in enumerate(("ifndef", "define"))]
        if not a or not b or a.group(1) != b.group(1) or not re.match(r"# ?endif$", seen[-1][1]):
            return None, None
        # the last line has to close the first, which has no #else
        if any(not c or c[0] != "ifndef " + a.group(1) for n, c in around(text).items() if seen[0][0] + 1 < n <= seen[-1][0] + 1):
            return None, None
        gone, macro = [seen[0][0], seen[1][0], seen[-1][0]], a.group(1)
    for n in gone:
        lines[n] = ""
    return "\n".join(lines), macro


# Nothing can declare these: a declaration that is not understood does not declare the words of its types.
RESERVED = frozenset("""alignas alignof and and_eq asm auto bitand bitor bool break case catch char char16_t char32_t class compl
    const constexpr const_cast continue decltype default delete do double dynamic_cast else enum explicit export extern false
    float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq private
    protected public register reinterpret_cast return short signed sizeof static static_assert static_cast struct switch
    template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t
    while xor xor_eq""".split())


def used_names(text):
    """The identifiers in a text, without those in comments, strings and #include lines."""
    code = cppscan.blank(text.replace("\r\n", "\n"))
    return set(IDENTIFIER.findall(re.sub(r"(?m)^[ \t]*#[ \t]*include\b.*$", "", code)))


def shared_header(path, text, old, parts, variables=()):
    """What is wrong with the new header `path`, judged by the texts of the split alone, or None.
    `old`: the original before; `parts`: {file: text} of the .cpp files after; `variables`: those that
    shared_variables() has found in it, and taken out of these texts."""
    name = os.path.basename(path)
    inner, macro = without_guard(text)
    if inner is None:
        return "%s needs #pragma once, or an include guard around all of it" % name
    before, mine = items(old), [i for i in items(inner) if i.kind not in ("include",) + IFS]
    first = lambda i: squeeze(i.text)[:70]  # noqa: E731
    if not mine and not variables:
        return "%s declares nothing" % name
    last, taken = -1, set()
    for i in mine:
        if i.kind == "function":
            if not re.match(INLINE, i.text):
                return "%s: only an inline function may be in the header: %s" % (name, first(i))
            if not i.names or re.search(r"\bstatic\b", cppscan.blank(re.sub(r"^static\b", "", i.text))):
                return "%s: a function with static data, or a member of a class, cannot be in the header: %s" % (name, first(i))
        elif i.kind not in ("type", "define"):
            return "%s may hold types, their #defines and inline functions without static data, not this: %s" % (name, first(i))
        same = [k for k, o in enumerate(before) if (o.kind, o.text) == (i.kind, i.text)]
        if not same:
            return "%s: not word for word as it was in the original: %s" % (name, first(i))
        same = [k for k in same if before[k].cond == i.cond]
        if not same:
            return "%s: under other #if conditions than in the original: %s" % (name, first(i))
        same = [k for k in same if k > last]
        if not same:
            return "%s: not in the order of the original: %s" % (name, first(i))
        last = same[0]
        taken.add(last)
    for i in mine:
        if i.kind == "define" and not any(i.names & used_names(o.text) for o in mine if o is not i):
            return "%s: nothing in the header uses this #define: %s" % (name, first(i))
        for f, t in parts.items():
            if any((o.kind, o.text) == (i.kind, i.text) or o.kind == "define" and o.names == i.names for o in items(t)):
                return "%s is in the header and still in %s" % (first(i), os.path.basename(f))
    # nothing that the header now sees or does earlier may make a difference
    declared = set().union(*[i.names for i in mine])
    own = set().union(*[o.names - (frozenset() if o.kind == "define" else RESERVED) for k, o in enumerate(before) if k not in taken]) - declared
    clash = sorted(own & used_names(inner))
    if clash:
        return "%s uses names that the original declares itself: %s" % (name, ", ".join(clash[:5]))
    includes = [o for o in before if o.kind == "include"]
    code = cppscan.blank(old.replace("\r\n", "\n")).split("\n")
    for k, o in enumerate(before):
        again = o.names if o.kind == "define" or o.kind == "type" and not re.match(FORWARD, o.text) else set(o.text.split()[1:2]) if o.kind == "undef" else set()
        if k not in taken and again & declared:
            return "%s is declared or changed a second time in the original, line %d" % (sorted(again & declared)[0], o.start)
    for k in sorted(taken):
        for j, o in enumerate(before[:k]):
            if o.kind == "include" or j in taken:
                continue
            early = before[k].names & used_names("\n".join(code[o.start - 1:o.end]))
            if early:
                return "%s was used before it was declared in the original, line %d" % (sorted(early)[0], o.start)
        if before[k].kind == "define" and includes and before[k].start < includes[-1].start:
            return "%s stands before an #include in the original, which might see it" % first(before[k])
    amid = {(o.kind, o.text, o.cond) for o in before if o.kind == "other" and "{" not in o.text and includes and o.start < includes[-1].start}
    users, around_all = 0, enclosing(old)  # a file that is one single #if keeps it: around the #include, too
    if any(enclosing(t) != around_all or preamble(t) != preamble(old) for t in parts.values()):
        around_all = ()
    for f, t in parts.items():
        its = items(t)
        here = [k for k, o in enumerate(its) if o.kind == "include" and re.search(r'"%s"' % re.escape(name), o.text)]
        if not here:
            continue
        users += 1
        # glfw.cpp defines a variable between its #include lines: what stood there before may stay
        k, code = here[0], [n for n, o in enumerate(its) if o.kind in ("function", "type", "other") and (o.kind, o.text, o.cond) not in amid]
        top = its[:code[0]] if code else its  # an #include further down, between functions, stays where it is
        if len(here) > 1 or its[k].cond != around_all or k >= len(top) or any(o.kind == "include" for o in top[k + 1:]):
            return "%s has to include %s once, after the other #includes at its top, before all code and under no #if%s" % (
                os.path.basename(f), name, " but the one around the whole file" if around_all else "")
    if users < 2:
        return "%s is included by %d file of the split: leave the declarations in the .cpp file" % (name, users)
    return None


def grep(word, tip=None):
    """{file: text} of the files in src/, new ones too, that have this word in any case."""
    tip = tip or READ_AT
    args = ["grep", "-l", "-i", "-F", "-e", word] + ([tip] if tip else ["--untracked"]) + ["--", "src"]
    found = [l[len(tip) + 1:] if tip else l for l in (guard.git(*args) or "").split("\n") if l]
    return {f: text_of(f, tip) for f in found if f.endswith((".cpp", ".c", ".h"))}


# no build defines both: premake5.lua and src/CMakeLists.txt choose one. RW_GL3 is librw with OpenGL; RWLIBS is RenderWare itself, and __MWERKS__ a compiler that has only that
APART = [{"AUDIO_MSS", "AUDIO_OAL"}, {"RW_GL3", "RW_D3D9"}, {"RW_GL3", "RWLIBS"}, {"RW_GL3", "__MWERKS__"}]


def all_around(text):
    """The conditions, such as `ifdef X`, that all code of a file stands in. Other lines are only directives."""
    code, at = cppscan.blank((text or "").replace("\r\n", "\n"), True), around(text or "")
    code = re.sub(r"(?m)^[ \t]*#(?:.*\\\n)*.*$", lambda m: "\n" * m.group().count("\n"), code).split("\n")
    found = [set(at[n + 1]) for n, l in enumerate(code) if l.strip()]
    return set.intersection(*found) if found else set()


def needs(text):
    """[settings of which at least one is on whenever this file has any code], as sets. Only what can be read for sure: `ifdef X`,
    `if defined X && !defined Y`, `if defined X || defined Y`; of a mix of && and ||, or with brackets, nothing."""
    out = []
    for c in all_around(text):
        m = re.match(r"ifdef (\w+)$", c)
        if m:
            out.append({m.group(1)})
            continue
        parts = re.split(r"\s*(\|\||&&)\s*", c[3:]) if c.startswith("if ") and " / " not in c else []  # a branch behind an #elif has a slash
        names = [re.match(r"defined\s*(?:\(\s*(\w+)\s*\)|\s(\w+))$", p.strip()) for p in parts[::2]]
        if parts and set(parts[1::2]) <= {"||"} and all(names):
            out.append({m.group(1) or m.group(2) for m in names})
        elif set(parts[1::2]) == {"&&"}:
            out += [{m.group(1) or m.group(2)} for m in names if m]
    return out


def never_together(texts, other):
    """Is `other` never compiled in a build that compiles any of these files? Then both may define a type of the same name."""
    theirs, ours = needs(other), [needs(t) for t in texts]
    against = lambda some, more: any(all({x, y} in APART for x in a for y in b) for a in some for b in more)  # noqa: E731
    return bool(texts) and all(against(o, theirs) for o in ours) and not any(against(o, o) for o in ours + [theirs])  # such a one is read wrongly


def is_apart(family, tip=None, find=grep):
    """A function (file, text): does no build that compiles a file of the split see this one? `family`: {file: text}. A header counts
    if only .cpp files include it, at least one, and each of them is apart."""
    ours = [t for f, t in family.items() if f.endswith(".cpp")] if isinstance(family, dict) else []

    def apart(f, text):
        if f.endswith(".cpp"):
            return never_together(ours, text)
        name = os.path.basename(f).lower()
        users = [(g, t) for g, t in find(name, tip).items() if g != f and name in t.lower()] if f.endswith(".h") else []
        return bool(users) and all(g.endswith(".cpp") and never_together(ours, t) for g, t in users)
    return apart


def elsewhere(path, text, family, tip=None, find=grep, files=None):
    """What outside this split speaks against the new header, or None. `family`: the split's .cpp files, best with
    their texts as {file: text}."""
    apart = lambda f, t: f.endswith(".cpp") and isinstance(family, dict) and never_together(list(family.values()), t)  # noqa: E731
    name = os.path.basename(path)
    if files is None:
        files = (guard.git(*(["ls-tree", "-r", "--name-only", tip] if tip else ["ls-files", "-co", "--exclude-standard"])) or "").split("\n")
    twins = sorted(f for f in files if f != path and os.path.basename(f).lower() == name.lower())
    if twins:
        return "%s: there is another file of that name: %s" % (name, twins[0])
    for f, t in sorted(find(name, tip).items()):
        for inc in re.findall(r'(?m)^[ \t]*#[ \t]*include\s*[<"]([^">]*)[">]', cppscan.blank(t, True)):
            if os.path.basename(inc).lower() == name.lower() and (f not in family or inc != name):
                return "%s: %s includes it%s" % (name, f, " as " + inc if f in family else ", and is not a file of this split")
    inner, macro = without_guard(text)
    if macro:
        others = sorted(f for f, t in find(macro, tip).items() if f != path and macro in used_names(t))
        if others:
            return "%s: its include guard %s is also used in %s" % (name, macro, others[0])
    for i in items(inner or text):
        if i.kind not in ("type", "function") or re.match(FORWARD, i.text):
            continue
        for n in sorted(i.names if i.kind == "function" else type_names(i)):
            for f, t in sorted(find(n, tip).items()):
                if f != path and (same_function(i, n, t) if i.kind == "function" else defines_type(n, t) and not apart(f, t)):
                    return "%s: %s is declared in %s, too" % (name, n, f)
    return None


def type_names(item):
    """The names of the type itself, without the values of an enum."""
    return item.names & set(IDENTIFIER.findall(re.sub(r"(?s)\{.*\}", " ", item.text)))


def defines_type(name, text):
    """Also a type inside a class or function counts: rather refuse one too many."""
    code = cppscan.blank(text.replace("\r\n", "\n"))
    return bool(re.search(r"\b(?:struct|union|class|enum)\s+%s\b[^;{}()=]*\{" % name, code)
                or re.search(r"\btypedef\b[^;{}]*\b%s\s*(?:\[[^\]]*\]\s*)*;" % name, code)
                or any(o.kind == "type" and name in type_names(o) and not re.match(FORWARD, o.text) for o in items(text)))


def same_function(item, name, text):
    """A static function that is not inline is another file's own business, if ours is static."""
    return any(o.kind == "function" and name in o.names and (not item.text.startswith("static") or re.match(INLINE, o.text)) for o in items(text))


# ---------------------------------------------------------------------------
# static variables that both files need: they lose `static`, and the header declares them

MOST_VARIABLES = 10
VALUE = re.compile(r"(?:%s|L?\"(?:[^\"\\]|\\.)*\"|L?'(?:[^'\\]|\\.)+'|true|false|nil|[A-Z][A-Z0-9_]*|\b(?:RWSTRING|_T|TEXT)\s*(?=\(\s*\")|[-+|~{},()\s])*$" % NUMBER)


PLAIN = r"u?int(?:8|16|32|64)?|float|double|bool|char|wchar|(?:un)?signed(?: int| char| short)?|short|long|RwUInt8|RwInt32|RwUInt32|RwReal"


FIRST = re.compile(r"^(\s*(?:[Cc]onst )?)static\b ?")  # the game also writes `Const static T a[]`; Const is const


def bare(text):
    """A declaration without its `static`."""
    return squeeze(FIRST.sub(r"\1", squeeze(text)))


def is_static(text):
    return bool(FIRST.match(squeeze(text)))


def plain_structs(text, find=None, tip=None):
    """A function: is this the name of a struct that holds only numbers, enums and arrays of them, so that a table of
    it needs no code? The struct and the enums are declared in `text`, the split's header, or once in a header of the game."""
    find = find or grep

    def body(name, what):
        """What is between the braces of the one `what name { ... }`, or None."""
        kind = re.compile(r"\b(struct|class|union|enum)\s+%s\b([^;{}()]*)\{" % re.escape(name))
        there = lambda t: [(c, m) for c in [cppscan.blank(t.replace("\r\n", "\n"))] for m in kind.finditer(c)]  # noqa: E731
        found = there(text) or [x for f, t in sorted(find(name, tip).items()) if f.endswith(".h") for x in there(t)]
        if len(found) != 1 or found[0][1].group(1) != what or what == "struct" and found[0][1].group(2).strip():
            return None
        code, m = found[0]
        return code[m.end():(closing(code, m.end() - 1) or 0) - 1]

    def plain(name):
        fields = (body(name, "struct") or "").strip()
        its = [re.match(r"(%s|[A-Za-z_]\w*) [A-Za-z_]\w*(?: ?\[[\w ]+\])*$" % PLAIN, squeeze(f)) for f in fields[:-1].split(";")]
        return fields.endswith(";") and all(m and (re.match(r"(?:%s)$" % PLAIN, m.group(1)) or body(m.group(1), "enum") is not None) for m in its)
    return plain


def variables(text, plain=lambda name: False):
    """[(name, how it is declared but for its value, its value or None)] of a declaration such as
    `static int a = 1, *b, c[3] = { 0 };`, without `static` and `extern`, or None if it is not understood.
    A constant has to be a table of plain numbers, `static const float a[] = { 1.0f };`, or of structs for which
    `plain` says that they hold nothing else."""
    text = squeeze(re.sub(r"^\s*extern\b", "", bare(text)))
    if re.match("[Cc]onst ", text):
        kind = re.match(r"\w+ (%s|\w+) [^*&]*$" % PLAIN, text.split("=")[0].rstrip("; "))
        its = variables(text[6:]) if kind and (re.match(r"(?:%s)$" % PLAIN, kind.group(1)) or plain(kind.group(1))) else None
        return [(n, "const " + how, v) for n, how, v in its] if its and all("[" in how for _, how, _ in its) else None
    if not text.endswith(";") or re.match(r'"|(const|class|typedef|using|template|volatile|thread_local)\b', text):
        return None
    parts, depth, at = [], 0, 0
    code = cppscan.blank(text)  # the same length, without what is in strings
    if len(code) != len(text):
        return None
    for k, c in enumerate(code):
        depth += (c in "([{") - (c in ")]}")
        if c in ",;" and not depth:
            parts.append(text[at:k])
            at = k + 1
    m = re.match(r"\s*((?:(?:struct|enum|union|unsigned|signed|long|short)\s+)*[A-Za-z_]\w*)(?=[\s*])(.*)$", parts[0])
    if depth or at != len(text) or not m:
        return None
    kind, out = m.group(1), []
    for p in [m.group(2)] + parts[1:]:
        v = re.match(r"\s*(\**)\s*([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)(?:=(?!=)\s*(.*))?$", p)
        if not v:
            return None
        out.append((v.group(2), "%s %s@%s" % (kind, v.group(1), re.sub(r"\s", "", v.group(3))), v.group(4)))
    return out


def both_branches(its, names):
    """{name: the #if conditions around it} of those that the original defines twice, in the two branches of one
    #if ... #else: one of the two is always there."""
    found = collections.defaultdict(list)
    for i in its:
        for n in i.names & names if i.kind == "other" else ():
            found[n].append(i.cond)
    out = {}
    for n, conds in found.items():
        if len(conds) == 2 and conds[0] and conds[0][:-1] == conds[1][:-1] and " / " not in conds[0][-1] \
                and conds[1][-1] == cppscan.branch([conds[0][-1], "else"]):
            out[n] = conds[0][:-1]
    return out


def shared_variables(path, text, old, after, parts, tip=None, find=None):
    """(the header without its `extern` lines, the original after the split with `static` back in its place, names,
    problem or None). The rest of the checks then sees a split in which nothing has lost its `static`."""
    name, inner = os.path.basename(path), without_guard(text)[0]
    its = [i for i in items(inner or "") if i.kind == "other" and re.match(r"extern\b", i.text)]
    if not its:
        return text, after, [], None
    declared, back = {}, []
    plain = plain_structs(inner, find, tip)
    stop = lambda why: (text, after, sorted(declared), "%s: %s" % (name, why))  # noqa: E731
    for i in its:
        for v in variables(i.text, plain) or [None]:
            if v is None or v[2] is not None:
                return stop("only plain variables without a value may be extern in it, not this: %s" % squeeze(i.text)[:70])
            if v[0] in declared:
                return stop("%s is there twice" % v[0])
            declared[v[0]] = v[1], i.cond
    if len(declared) > MOST_VARIABLES:
        return stop("%d variables would lose `static`, at most %d may" % (len(declared), MOST_VARIABLES))
    before, now = items(old), items(after)
    left, last, done = dict(declared), -1, set()
    twice = both_branches(before, set(declared))
    for k, o in enumerate(before):
        if o.kind != "other" or not o.names & set(declared):
            continue
        its = variables(o.text, plain) if is_static(o.text) else None
        if its is None:
            return stop("%s is no plain static variable of the original: %s" % (sorted(o.names & set(declared))[0], squeeze(o.text)[:70]))
        for n, how, value in its:
            if n in done and n not in twice:
                return stop("%s is declared several times in the original" % n)
            done.add(n)
            if n in twice:
                left.pop(n, None)
                if declared[n] != (how, twice[n]):
                    return stop("%s has another type or #if than in the original" % n)
            elif n not in left:
                return stop("%s stands in one declaration with a variable that loses `static`, so the header has to declare it, too" % n)
            elif left.pop(n) != (how, o.cond):
                return stop("%s has another type or #if than in the original" % n)
            if value is not None and not VALUE.match(value):
                return stop("the value of %s is no constant: %s" % (n, value[:60]))
        there = [j for j, x in enumerate(now) if x.kind == "other" and x.cond == o.cond and squeeze(x.text) == bare(o.text)]
        if len(there) != 1:
            return stop("the original has to keep the definition as it was, but for `static`: %s" % o.text[:70])
        # its place: the same declarations stand before it, but for what has moved
        above = lambda some, n: [x.text for x in some[:n] if x.kind == "other"]  # noqa: E731
        kept = {bare(x.text) for x in now}
        want = [bare(t) for t in above(before, k)]
        have = [bare(t) for t in above(now, there[0])]
        if there[0] < last or [t for t in have if t in want] != [t for t in want if t in have] or \
                [t for t in want if t in kept and t not in have]:
            return stop("%s does not stand at its place in the original" % its[0][0])
        last = there[0]
        back.append((now[there[0]], o.text))
    if left:
        return stop("%s is no static variable of the original" % sorted(left)[0])
    for f, t in parts.items():
        if not re.search(r'(?m)^[ \t]*#[ \t]*include\s*"%s"' % re.escape(name), t):
            continue
        for g in functions(t):
            code = re.sub(r"(?m)^[ \t]*#.*$", ";", cppscan.blank(g.text))  # `#ifdef X` is no type
            for n in sorted(declared):
                table, head = declared[n][0].startswith("const "), code[:code.find("{")]
                if re.search(DECLARES % n, head if table else code) or table and re.search(BEGINS + DECLARES % n, code[len(head):]):
                    return stop("%s is also declared in %s, %s" % (n, g.name, os.path.basename(f)))
    for n in sorted(n for n, (how, _) in declared.items() if how.startswith("const ")):  # the address of a table is no value
        for f, t in parts.items():
            if re.search(r"[=!<>]=\s*&?\s*%s\b(?!\s*\[)|(?<![\w.>])%s\s*(?:[=!<>]=|<|>)|(?<!&)&\s*%s\b" % (n, n, n), cppscan.blank(t)):
                return stop("the address of the table %s is used in %s" % (n, os.path.basename(f)))
    for i in items(inner):
        if i.kind != "other" and i.names & set(declared):
            return stop("%s has two meanings in it" % sorted(i.names & set(declared))[0])
    for n in sorted(declared):  # and the new files have no other declaration of it
        for f, t in parts.items():
            if any(n in o.names and (o.kind == "define" or bare(o.text) not in {squeeze(b.text) for b, _ in back}) for o in items(t)):
                return stop("%s is declared in another way in %s, too" % (n, os.path.basename(f)))
    lines = after.replace("\r\n", "\n").split("\n")
    for i, was in back:  # `static` goes back where it was
        first = r"^(\s*[Cc]onst )" if re.match("[Cc]onst static", was) else r"^(\s*)"
        lines[i.start - 1] = re.sub(first, r"\1static ", lines[i.start - 1], 1)
    head = text.replace("\r\n", "\n").split("\n")
    for i in items(inner):
        if i.kind == "other" and re.match(r"extern\b", i.text):
            head[i.start - 1:i.end] = [""] * (i.end - i.start + 1)
    return "\n".join(head), "\n".join(lines), sorted(declared), None


# `n * aSpeed[k]` and `n && aSpeed[k]` are no declarations; those begin a statement
BEGINS = r"(?:[;{}:]|\bfor\s*\()\s*(?:(?:const|static|register|unsigned|struct)\s+)*"
# a type, then the name: `int n;`, `CPed *n = p`, `(float a, int n)`, `int k, n;`
DECLARES = r"(?<![\w.>])(?!(?:return|else|delete|new|goto|case|throw)\b)[A-Za-z_][\w:<>]*(?:\s*[*&]+\s*|\s+)(?:\w+\s*(?:\[[^\]]*\]\s*|=[^;(){}]*)*,\s*[*&]*\s*)*%s\s*(?=[=;,()\[])"


# ---------------------------------------------------------------------------
# static functions that are called from another file of the split: they lose `static`, too

PROTOTYPE = re.compile(r"(?!(?:extern|static|typedef|using|template|return|virtual|friend)\b)[A-Za-z_][\w:<>,*& ]*?[ *&]([A-Za-z_]\w*) ?\([^;{}=]*\) ?;$")


def in_both_halves(a, b):
    """Does one of these places stand in the #if where the other stands in its #else? Never with an #elif."""
    return bool(a) and a[:-1] == b[:-1] and any(re.match(r"(?:if|ifdef|ifndef) ", x) and " / " not in x and y in (cppscan.plainly("else of " + x), x + " / else") for x, y in ((a[-1], b[-1]), (b[-1], a[-1])))


def with_short_ones(text):
    """conditions() and the functions on one line, as `static void Shake() {}`, which cppscan.functions() leaves out"""
    text = (text or "").replace("\r\n", "\n")
    found, raw = conditions(text), text.split("\n")
    known = {f.start for f, _ in found}
    short = [(cppscan.Function(next(iter(i.names)), i.start, i.end, raw[i.start - 1]), i.cond) for i in items(text) if i.kind == "function" and i.start == i.end and i.start not in known and len(i.names) == 1]
    return sorted(found + short, key=lambda fc: fc[0].start)


def shared_functions(path, text, old, parts):
    """(the header without its prototypes, `parts` with `static` back in its place, names, problem or None). The
    rest of the checks then sees a split in which no function has lost its `static`."""
    name, inner = os.path.basename(path), without_guard(text)[0]
    its = [(i, m.group(1)) for i in items(inner or "") if i.kind == "other" for m in [PROTOTYPE.match(squeeze(i.text))] if m]
    if not its:
        return text, parts, [], None
    found = sorted(n for _, n in its)
    stop = lambda why: (text, parts, found, "%s: %s" % (name, why))  # noqa: E731
    before, its_code, parts = with_short_ones(old), {f: with_short_ones(t) for f, t in parts.items()}, dict(parts)
    others = [i for t in [old] + list(parts.values()) for i in items(t) if i.kind != "function"]
    head = text.replace("\r\n", "\n").split("\n")
    for i, n in its:
        if found.count(n) > 1:
            return stop("%s is there twice" % n)
        was = [(f, c) for f, c in before if f.name.split("::")[-1] == n]
        halves = len(was) == 2 and in_both_halves(was[0][1], was[1][1])  # then the header declares both with one line, for the outer conditions
        if len(was) != 1 and not halves or any(not re.match(r"static\s", f.text) or re.match(INLINE, f.text) for f, _ in was):
            return stop("%s is not the one static function of that name in the original" % n)
        nows = [re.sub(r"^static\s+", "", f.text) for f, _ in was]
        if any(squeeze(cppscan.blank(now)[:cppscan.blank(now).index("{")]) + ";" != re.sub(r" ;$", ";", squeeze(i.text)) for now in nows):
            return stop("%s has another type than in the original, or a default argument" % n)
        if i.cond != (was[0][1][:-1] if halves else was[0][1]):
            return stop("%s is under other #if conditions than in the original" % n)
        there = [(p, g, c) for p, fs in its_code.items() for g, c in fs if g.name.split("::")[-1] == n]
        if [(g.text, c) for _, g, c in there] != [(now, c) for now, (_, c) in zip(nows, was)] or len({p for p, _, _ in there}) != 1:
            return stop("%s has to be in one file of the split, unchanged but for `static`" % n)
        if len(set(nows)) != len(nows):
            return stop("%s is the same in both halves of the #if" % n)
        if any(n in o.names or o.kind == "other" and re.search(r"\b%s ?\(" % n, cppscan.blank(o.text)) for o in others):
            return stop("%s is declared a second time, outside the header" % n)
        home = there[0][0]
        if not any(n in used_names(t) for p, t in parts.items() if p != home):
            return stop("only %s uses %s: it keeps its `static`" % (os.path.basename(home), n))
        if any(not re.search(r'(?m)^[ \t]*#[ \t]*include\s*"%s"' % re.escape(name), t) for p, t in parts.items() if p == home or n in used_names(t)):
            return stop("a file that has or calls %s does not include it" % n)
        for now, (f, _) in zip(nows, was):
            parts[home] = parts[home].replace("\r\n", "\n").replace(now, f.text)  # `now` is there once, see `there`
        head[i.start - 1:i.end] = [""] * (i.end - i.start + 1)
    return "\n".join(head), parts, found, None


def new_prototypes(original, old, parts, tip=None, taken=None):
    """(the .cpp files without the new lines that only declare a function of the original, their names, problem or None).
    Such a function has external linkage already, so the line tells the compiler what the original showed it. It has to say exactly
    that, and no variable may leave the original then: the order in which variables are set up stays as it was."""
    before, own = items(old), conditions(old)
    known, found, out = {(i.kind, bare(i.text)) for i in before}, [], dict(parts)
    stop = lambda f, why: (parts, sorted(set(found)), "%s: %s" % (os.path.basename(f), why))  # noqa: E731
    for f, text in sorted(parts.items()):
        lines, here = text.replace("\r\n", "\n").split("\n"), set()
        for i in items(text):
            m = PROTOTYPE.match(squeeze(i.text)) if i.kind == "other" and (i.kind, bare(i.text)) not in known else None
            if not m:
                continue
            n = m.group(1)
            was = [(g, c) for g, c in own if g.name.split("::")[-1] == n]
            if len(was) != 1 or "::" in was[0][0].name or re.match(r"static\b", was[0][0].text) or re.match(INLINE, was[0][0].text):
                continue  # pure_move() refuses the line
            g, cond = was[0]
            head = lambda t: re.sub(r" ?([*&(),;]) ?", r"\1", squeeze(cppscan.blank(t)))  # noqa: E731
            if head(g.text[:cppscan.blank(g.text).index("{")] + ";") != head(i.text):
                return stop(f, "%s has another type than in the original" % n)
            if i.cond != cond:
                return stop(f, "%s is under other #if conditions than in the original" % n)
            if any(n in o.names and o.kind != "function" for o in before):
                return stop(f, "the original declares %s itself: use that line" % n)
            if n in here:
                return stop(f, "%s is declared twice" % n)
            homes = [p for p, t in parts.items() for h, c in conditions(t) if h.name == g.name and h.text == g.text and c == cond]
            if len(homes) != 1 or homes[0] == f:
                return stop(f, "%s has to stand in one other file of the split, unchanged" % n)
            users = [h for h in functions(text) if n in used_names(h.text)]
            if not users:
                return stop(f, "nothing here uses %s" % n)
            if any(h.start < i.start for h in users):
                return stop(f, "%s is used above its declaration" % n)
            early = [h.name for h in users for x, _ in own if x.name == h.name and x.text == h.text and x.start < g.start]
            if early:
                return stop(f, "%s stands above %s in the original and meant another one" % (early[0], n))
            here.add(n)
            found.append(n)
            lines[i.start - 1:i.end] = [""] * (i.end - i.start + 1)
        out[f] = "\n".join(lines)
    if not found:
        return parts, [], None
    problem = (taken or name_is_taken)(sorted(set(found)), set(parts), tip)
    if problem:
        return parts, sorted(set(found)), problem
    for i in before:
        if i.kind == "other" and not re.match(r"(extern|const|static const)\b", i.text) and not PROTOTYPE.match(squeeze(i.text)) and \
                (i.kind, bare(i.text)) not in {(o.kind, bare(o.text)) for o in items(parts[original])}:
            return stop(original, "with a new declaration, every variable has to stay in it: %s" % squeeze(i.text)[:70])
    return out, sorted(set(found)), None


def used_elsewhere(names, family, tip=None, find=grep, vendor=None):  # family: best with the texts, as in elsewhere()
    """Where else in src/ or vendor/ one of the names stands at all, or None. Stricter than for variables: a call
    that meets a function of the same name does not always fail to compile."""
    there, apart = (vendor or vendor_words)(tuple(names)), is_apart(family, tip, find)
    for n in names:
        found = [there[n]] if n in there else [f for f, t in sorted(find(n, tip).items()) if f not in family and n in used_names(t) and not apart(f, t)]
        if found:
            return "%s is a name in %s, too: a function that loses `static` needs one of its own" % (n, found[0])
    return None


@functools.lru_cache(maxsize=None)
def vendor_files():
    """[(path, its bytes)] of the C and C++ files of vendor/"""
    out = []
    for folder, dirs, files in os.walk(os.path.join(machine.REPO, "vendor")):
        dirs[:] = sorted(d for d in dirs if d not in (".git", "build", "bin", "lib"))
        for f in sorted(files):
            if f.lower().endswith((".h", ".hpp", ".c", ".cpp", ".inl")):
                with open(os.path.join(folder, f), "rb") as fh:
                    out.append((os.path.relpath(os.path.join(folder, f), machine.REPO).replace("\\", "/"), fh.read()))
    return out


@functools.lru_cache(maxsize=None)
def vendor_words(names):
    """{name: a file of vendor/ that uses it as an identifier} of these names"""
    out = {}
    for path, data in vendor_files():
        for n in names:
            if n not in out and n.encode() in data and n in used_names(data.decode("latin-1")):
                out[n] = path
    return out


def name_is_taken(names, family, tip=None, find=grep, vendor=vendor_words):
    """What else in the program has one of the names, which are visible everywhere now, or None. `family`: the files
    of the split. A static variable, or a local one, in a file that does not include the header is its own business."""
    there, apart = vendor(tuple(names)), is_apart(family, tip, find)
    for n in names:
        if n in there:
            return "%s is a name in %s, too" % (n, there[n])
        for f, t in sorted(find(n, tip).items()):
            if f in family or apart(f, t):
                continue
            for o in items(t):
                if n in o.names and not (o.kind in ("other", "function") and re.match(r"static\b", o.text) and f.endswith((".cpp", ".c"))):
                    return "%s is declared in %s, too" % (n, f)
            if re.search(r"\bextern\b[^;{}]*\b%s\b" % n, cppscan.blank(t)) or re.search(r"(?m)^[ \t]*#[ \t]*define[ \t]+%s\b" % n, cppscan.blank(t)):
                return "%s is declared in %s, too" % (n, f)
    return None


def split_problem(original, before, after, new, tip=None):
    """The whole check of one split. `new`: {new file: text}, at most one header among them."""
    SHARED[:], CALLED[:], DECLARED[:] = [], [], []
    headers = [f for f in new if f.endswith(".h")]
    parts = {original: after}
    parts.update((f, t) for f, t in new.items() if f not in headers)
    if len(headers) > 1 or len(parts) < 2:
        return "a split makes new .cpp files and at most one new header"
    parts, found, problem = new_prototypes(original, before, parts, tip) if NEW_LINES or trial.allows(trial.DECLARATION, tip) else (parts, [], None)
    if problem:
        return problem
    if len(found) > 1 and not NEW_LINES:
        return "one new line may declare a function in this trial, not %d: %s" % (len(found), ", ".join(found))
    DECLARED[:] = found
    inner = []
    for h in headers:
        if os.path.dirname(h) != os.path.dirname(original) or any(os.path.dirname(f) != os.path.dirname(h) for f in parts):
            return "%s and the files of the split have to be in one folder" % h
        text, parts, called, problem = shared_functions(h, new[h], before, parts)
        problem = problem or called and used_elsewhere(called, {**parts, h: text}, tip)
        if problem:
            return problem
        text, parts[original], found, problem = shared_variables(h, text, before, parts[original], parts, tip)
        if found and not problem:
            problem = name_is_taken(found, {**parts, h: text}, tip)
        problem = problem or shared_header(h, text, before, parts, found + called) or elsewhere(h, text, parts, tip)
        if problem:
            return problem
        SHARED[:], CALLED[:] = found, called
        inner.append(without_guard(text)[0])
    parts = list(parts.values()) + inner
    if trial.allows(trial.DECLARATION, tip):
        before, parts = trial.joined(before), [trial.joined(t) for t in parts]
    return pure_move(before, parts)


def check_split(files):
    """-> (problem or None, summary). Sets PENDING when the changed files are a proper split."""
    new = [f for f in files if guard.git("cat-file", "-e", "HEAD:" + f) is None]
    old = [f for f in files if f not in new and f.endswith((".cpp", ".c"))]
    if len(old) != 1 or not new or not all(f.endswith((".cpp", ".c", ".h")) for f in new):
        return "Recipe S splits one .cpp file into itself and new .cpp files, with one new header if they share declarations", None
    for h in files:
        if h.endswith(".h") and h not in new and outside(guard.before_after(h)[0]) - outside(guard.before_after(h)[1]):
            return "%s: a split may only add lines to a header" % h, None
    before, after = guard.before_after(old[0])
    parts = [text_of(f) for f in new]
    problem = split_problem(old[0], before, after, dict(zip(new, parts)))
    if problem:
        return problem, None
    head = guard.git("rev-parse", "--short=10", "HEAD").strip()
    PENDING.update({f: {"new_file": f, "original": old[0], "before": head} for f in new})
    kept = names(after)
    text = []
    for f, t in zip(new, parts):
        if f.endswith(".h"):
            text.append("%d shared declarations moved to %s" % (sum(i.kind in ("type", "define", "function") for i in items(without_guard(t)[0])), f))
            if SHARED:
                text[-1] += ", which declares %d variables that were static: %s" % (len(SHARED), ", ".join(SHARED))
            if CALLED:
                text[-1] += ", which declares %d functions that were static: %s" % (len(CALLED), ", ".join(CALLED))
            continue
        both = sorted(names(t) & kept)
        text.append("%d functions moved to %s%s" % (len(functions(t)) - len(both), f,
                                                  " (in both files: %s)" % ", ".join(both) if both else ""))
    if DECLARED:
        text.append("a new line declares %s" % ", ".join(DECLARED))
    return None, ", ".join(text)


def make_says(text, rel, run=subprocess.run):
    """What the compiler of a gmake build (the Mac) says about this text in the place of the file `rel`, or None. The
    text is compiled beside the file, so that it finds the same headers, with the command that make would use."""
    said = run(["make", "-n", "-B", "config=" + machine.MAC_CONFIG], cwd=os.path.join(machine.REPO, "build"), stdout=subprocess.PIPE,
               stderr=subprocess.DEVNULL, universal_newlines=True, errors="replace").stdout
    commands = [l.strip() for l in said.splitlines() if re.search(r'-c "?(?:\.\./)?%s"?\s*$' % re.escape(rel), l)]
    if len(commands) != 1:
        return None
    folder, name = os.path.split(rel)
    other = os.path.join(folder, "before_split_" + name).replace("\\", "/")
    words = shlex.split(commands[0])
    for w in ("-o", "-MF"):
        if w in words:
            del words[words.index(w):words.index(w) + 2]
    words = [w for w in words if w not in ("-MD", "-MP", "-MMD")][:-1] + ["-fsyntax-only", "../" + other]
    path = os.path.join(machine.REPO, *other.split("/"))
    if os.path.exists(path):
        return None
    try:
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        p = run(words, cwd=os.path.join(machine.REPO, "build"), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True, errors="replace")
    finally:
        if os.path.exists(path):
            os.remove(path)
    return None if p.returncode else p.stdout.replace(other, rel)


def warnings_before(commit, rel, message):
    """How often the compiler gives this warning for a file as it was in `commit`."""
    import identical
    import unset
    if not machine.WINDOWS:
        said = make_says(text_of(rel, commit), rel)
        found = {(machine.warning_key(l), re.search(r"[:(](\d+)", l).group(1)) for l in (said or "").splitlines() if machine.warning_key(l)}
        return max(1, sum(k == rel + " " + message for k, _ in found))  # the list names it, so there is one at least
    text, _ = unset.compiled(identical.Compiler(), identical.snapshot(commit), rel, "", False)
    keys = {(machine.warning_key(l), l.split(")")[0]) for l in text.splitlines() if machine.warning_key(l)}
    return sum(k.replace("\\", "/").partition(" C")[0].lower().endswith(rel.lower()) and k.endswith(" " + message) for k, _ in keys)


def new_warnings(fresh, said, known, tip=None, count=warnings_before):
    """Those of `fresh` that did not come along with a line that a split moved. A warning in a
    split-off file is old if the original is listed with it, the line it points at stands word for
    word in the original before the split, and all files of the split together have no more of it than
    the original had: `count` compiles that. `said`: machine.SAID, `known`: the list."""
    rows, out = load(tip), []
    for w in fresh:
        rel, _, message = w.partition(" ")
        lines = {n for k, n in said if k == w}
        files, old, had = {rel}, None, 0
        while rel in rows and rows[rel]["original"] not in files:
            row = rows[rel]
            rel = row["original"]
            files.add(rel)
            if rel + " " + message in known:
                old, had = guard.git("show", "%s:%s" % (row["before"], rel)), count(row["before"], rel, message)
                files |= {f for f in rows if rows[f]["original"] in files}
                break
        total = sum(k.partition(" ")[0] in files and k.partition(" ")[2] == message for k, _ in said)
        text = text_of(w.partition(" ")[0], tip).replace("\r\n", "\n").split("\n")
        before = {l.strip() for l in (old or "").replace("\r\n", "\n").split("\n")}
        if not 1 <= total <= had or not all(n <= len(text) and text[n - 1].strip() in before for n in lines):
            out.append(w)
    return out


def recheck(commit):
    """The pure-move check of a committed split: the problem, or None."""
    show = lambda ref, f: (guard.git("show", ref + ":" + f) or "").replace("\r\n", "\n")  # noqa: E731
    rows = lambda ref: {r["new_file"]: r["original"] for r in rows_at(ref)}  # noqa: E731
    before, after = rows(commit + "^"), rows(commit)
    new = {f: o for f, o in after.items() if f not in before}
    if not new:
        return "it lists no new file in " + FOLDER
    for o in sorted(set(new.values())):
        problem = split_problem(o, show(commit + "^", o), show(commit, o), {f: show(commit, f) for f in new if new[f] == o}, commit)
        if problem:
            return problem
    return None


def new_header(commit):
    """Whether this commit is a split that made a header or declares a function anew: its compiled code is always compared."""
    added = (guard.git("diff", "--name-only", "--no-renames", "--diff-filter=A", commit + "^", commit, "--", "src") or "").split()
    return any(f.endswith(".h") for f in added) or not recheck(commit) and bool(DECLARED)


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
