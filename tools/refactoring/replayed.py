#!/usr/bin/env python
"""Do the harness runs execute every line of code that a step changes or adds?

    python tools/refactoring/replayed.py [COMMIT...]      # default: the working tree against HEAD

This is the evidence "replayed lines" (PLAYBOOK.md): where runs execute every line, all of them
passing is enough, and the compiled code may differ. One line that no run executes, or of which
that is not known, and the step needs identical code.

Changed and removed lines are looked up in the coverage map. The map belongs to an older version,
so the lines are followed from there through every commit since, one by one. There are two maps:
the newer one (NEWER, measured by replay_harness/measure.py) serves every version that contains its
commit, the first one (tested.SOURCE) all others. A map knows nothing about added lines, those of new helper functions for example. For them it has to
follow from the lines around them, run by run:

  - a statement that is the same as one of the function before the step, apart from the object it
    works on (`m_x` and `car->m_x`) and the indentation, is executed as often as that one was,
    and so is a line that stands for one other line between two such lines. A declaration, a
    `return` or a condition may have moved to where it is executed less often: it says nothing,
    unless it is still between the same lines
  - a statement is executed when a later one of the same block is, or the one before it, if
    that one cannot leave the block. If two such statements say different things, only the runs
    that both name count
  - the part of a condition behind `&&`, `||` or `?` counts only if it stood on a line of its own
    before, or if it has only `&&` and what depends on it is executed
  - it also counts, in a helper or a caller, where the same condition stood before the step and
    the run evaluated all of it, each operand, not just the first; and it is reached now
  - it also counts in a helper whose parameters have other names (`return f > min && f < max;`), if
    every call of it, with its arguments filled in, is word for word a condition that stood in the
    same function before, as often as before, and at each of those places a run evaluated all of it
  - whole statements that became one call: it is executed when the first of them was, if it stands
    right after the same line, and that line stands only once
  - a block that moved unchanged into a new helper: each of its lines is executed as before, also
    single ones such as `continue;`, if the block stood there once and unbroken, no jump leaves it,
    and the caller is the old function with one call in its place
  - a branch that leaves the block (a guard clause) is executed in a run that reaches its
    condition but never the statement after it
  - the jump of a new guard clause is also executed in a run where the old condition went the other way at
    least once, if the logic is the same and the condition stands once in the function (ways.py)
  - a helper is executed when its call is, and the other way around
  - where the logic of old and new is the same (logic.py), a run that executed an old statement
    executes the new one that stands at its place, also inside a helper and under another text:
    `Walk(x, y1, y2)` for five loops. If it can stand at several places, only what they share counts,
    and each of the old statements that it replaces has to be executed by some run
  - `return true;` or another jump alone behind `if(Helper(x))`: executed by the runs that execute a
    `return true;` of the helper, if it is static and called at no other place
  - a whole case that became a member function (Recipe C, compared word by word by cases.py): a line is
    executed by the runs that executed the line it was. So is a jump that is alone on its line, `return true;` for
    `break;` or `return false;` for `return;`, if the one it stands for was alone on its line, too
  - a `case` label, alone on its line and only once in the function, is reached as before, if the same
    `switch` holds it, that is reached, and the statement in front of the label leaves the switch in
    both versions, so that nothing falls through into it

A line of docs/refactoring/weak-lines.csv counts as not executed: a run executes it, but noticed no planted fault in it.

Three kinds of lines cannot be executed themselves:

  - an `#ifdef` or `#endif` that has moved: the code lines on both sides of it have to be executed by the same run.
    In every step each statement has to stand under the same #ifs as before, or be called under them
  - an `else` without a condition: the code lines before and after it have to be executed instead,
    so that runs take both ways
  - a declaration without a value that the compiler makes no code for (unset.py), if the function
    declares the name once, all lines with the variable are executed, and, where the declaration
    is new or has moved into a helper or a loop, nothing can read the variable before it is set

A function that may read a variable before it is set (unset.py) needs identical code, as the value
depends on the code around it: a step that changes such a function has no evidence here.

Nothing else counts. `SWITCH` turns this kind of evidence off for all machines.
"""

import collections
import csv
import difflib
import functools
import hashlib
import json
import re
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import copies  # noqa: E402
import cppscan  # noqa: E402
import enums  # noqa: E402
import guard  # noqa: E402
import randoms  # noqa: E402
import reach  # noqa: E402
import ready  # noqa: E402
import splits  # noqa: E402
import tested  # noqa: E402
import unset  # noqa: E402
import ways  # noqa: E402
import wrapped  # noqa: E402

SWITCH = True
EVIDENCE = "Evidence: replayed lines"  # in the commit message
OFF = "\x01"
NEWER, BEFORE = [tuple(os.path.join(guard.REPO, "docs", "refactoring", "%s-%s.json.gz" % (n, when)) for n in ("covmap", "covregions")) for when in ("newer", "before")]
KEPT = os.path.join(guard.REPO, "build")  # results that are kept for the next call; the tests have a folder of their own
FEW = 0.25  # of the planted faults noticed: such a function gets a closer look

Line = collections.namedtuple("Line", "file line function runs why text")
# exact: no other run executes the line; every: runs that evaluate all of it, also behind || and &&
# ways: which way the single conditions that begin on the line went (ways.py)
Known = collections.namedtuple("Known", "runs exact every ways")
Known.__new__.__defaults__ = (frozenset(), ())
NOTHING = Known(frozenset(), False)


# ---------------------------------------------------------------------------
# the statements of a function

MACRO = re.compile(r"(?:INITSAVEBUF|VALIDATESAVEBUF\s*\([^()\n]*\))[ \t]*(?=\n)")
LOCAL_TYPE = re.compile(r"(?:enum|struct)\b(?:\s*\w+)?(?:\s*\{[^(){}]*\}[^(){};]*|\s+\**\w+[^(){};]*);")


class Unreadable(Exception):
    pass


class Node:
    """kind: "simple", "if", "loop", "switch", "block", "label" or "off" (between #if and #endif).
    first..last: lines of a simple statement or of the head of the others; parts: what they hold."""

    def __init__(self, kind, first, last, parts=(), text=""):
        self.kind, self.first, self.last, self.parts, self.text = kind, first, last, list(parts), text
        self.runs = set()    # certainly executed by these
        self.exact = None    # executed by exactly these, if known

    def leaves(self, loops=0, switches=0):
        """Can it end the block around it (or the function) early?"""
        if self.kind == "off":
            return True
        if self.kind in ("simple", "label"):
            if self.kind == "simple" and re.match(r"(return|goto|throw)\b", self.text):
                return True
            return bool(re.match(r"continue\b", self.text) and not loops or re.match(r"break\b", self.text) and not (loops or switches))
        return any(p.leaves(loops + (self.kind == "loop"), switches + (self.kind == "switch")) for p in self.parts)

    def ends_away(self):
        """Does control never come out at its end?"""
        if self.kind == "simple":
            return bool(re.match(r"(return|goto|throw|continue|break)\b", self.text))
        if self.kind == "block":
            return bool(self.parts) and self.parts[-1].ends_away()
        return self.kind == "if" and len(self.parts) == 2 and all(p.ends_away() for p in self.parts)

    def walk(self):
        yield self
        for p in self.parts:
            yield from p.walk()


def branches(lines):
    """[(line, first, last, text)] of each branch of the preprocessor in `lines`, counted from 0:
    the line of its directive, the lines it holds, and its condition."""
    out, open_ = [], []
    for i, l in enumerate(lines):
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)", l)
        if not m:
            continue
        if not m.group(1).startswith("if"):
            if not open_:
                return []  # it starts before the function
            at, text = open_.pop()
            out.append((at, at + 1, i - 1, text))
        if m.group(1) != "endif":
            word = " ".join(re.sub(r"//.*|/\*.*?\*/", "", m.group(2)).split())
            open_.append((i, "%s %s" % (m.group(1), word) if m.group(1).startswith("if") else "%s %s, after %s" % (m.group(1), word, text)))
    return out if not open_ else []


def used(rel, source, regions):
    """{condition: does the measured build compile what it holds?} for a file; those that differ from
    place to place are left out."""
    rows, out = cppscan.blank(source).split("\n"), collections.defaultdict(set)
    fs = {(f.name, f.start): f for f in splits.functions(source)}
    for key, (code, off) in regions.items():
        name = key.split("@")[0]
        f = next((f for (n, s), f in fs.items() if n == name and s <= code[0][0] <= f.end), None)
        if not f:
            continue
        every = branches(rows[f.start - 1:f.end])
        for at, a, b, text in every:
            if any(r[0] < f.start + at < r[2] for r in off):
                continue  # within a branch that is switched off
            held = [n for n in range(f.start + a, f.start + b + 1) if rows[n - 1].strip() and not rows[n - 1].strip().startswith("#")]
            inner = {n for i, c, d, _ in every if a <= i <= b for n in range(f.start + c, f.start + d + 1)}
            own = [n for n in held if n not in inner]  # an #if within it that is off says nothing about the branch itself
            skipped = [any(r[0] <= n < r[2] or n == r[2] and r[3] > len(rows[n - 1].rstrip()) for r in off) for n in held]
            if own:
                skipped = [s for n, s in zip(held, skipped) if n in own]
                out[text].add(True if not any(skipped) else False if all(skipped) else None)
            elif held:  # nothing but other #ifs: compiled if any of it is
                out[text].add(None if all(skipped) else True)
    return {t: next(iter(v)) for t, v in out.items() if len(v) == 1 and None not in v}


@functools.lru_cache(None)
def switches():
    """({file: used()}, the same for all files together), from the newer map. It takes half a minute, so
    build/ keeps it for this map and these tools. Without a map there is nothing to keep."""
    commit, _, regions = newer()
    if not commit or not regions:
        return {}, {}
    key = hashlib.sha1()
    for path in list(NEWER) + [m.__file__ for m in (sys.modules[__name__], cppscan, splits)]:
        if os.path.exists(path):
            with open(path, "rb") as f:
                key.update(hashlib.sha1(f.read()).digest())
    kept = os.path.join(KEPT, "switches-%s.json" % key.hexdigest()[:16])
    try:
        with open(kept, encoding="utf-8") as f:
            return tuple(json.load(f))
    except (OSError, ValueError):
        pass
    each, both = {}, collections.defaultdict(set)
    for rel, r in regions.items():
        each[rel] = used(rel, show(commit, rel), r)
        for t, v in each[rel].items():
            both[t].add(v)
    out = each, {t: next(iter(v)) for t, v in both.items() if len(v) == 1}
    os.makedirs(os.path.dirname(kept), exist_ok=True)
    with open("%s.%d" % (kept, os.getpid()), "w", encoding="utf-8") as f:
        json.dump(out, f)
    try:
        os.replace("%s.%d" % (kept, os.getpid()), kept)
    except OSError:  # Windows: another process reads or writes the same results just now
        os.remove("%s.%d" % (kept, os.getpid()))
    return out


def compiled_text(text, rel):
    """A function's text without the preprocessor's branches of which it is known whether this build
    compiles them: the directives go, and what they switch off."""
    if not re.search(r"(?m)^[ \t]*#", text):
        return text
    each, both = switches()
    here, lines = {**both, **each.get(rel, {})}, text.split("\n")
    code = cppscan.blank(text).split("\n")
    groups, open_ = [], []
    for i, l in enumerate(code):  # each #if with its #elif, #else and #endif
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b", l)
        if m and m.group(1).startswith("if"):
            open_.append([i])
        elif m and open_:
            open_[-1].append(i)
            if m.group(1) == "endif":
                groups.append(open_.pop())
    known = {at: (a, b, here.get(t)) for at, a, b, t in branches(code)}
    for g in groups:
        parts = [known.get(at, (0, 0, None)) for at in g[:-1]]
        parts = [(a, b, on if any(l.strip() for l in code[a:b + 1]) else bool(on)) for a, b, on in parts]
        if not any(on for _, _, on in parts) and any(on is None for _, _, on in parts):
            continue
        for at in g:
            lines[at] = ""
        for a, b, on in parts:
            if not on:  # also where another branch of the same #if is known to be compiled
                lines[a:b + 1] = [""] * (b + 1 - a)
    return "\n".join(lines)


class Parser:
    def __init__(self, text, first):
        """`text` of a function, `first` its first line."""
        lines, off, depth, self.off = cppscan.blank(text).split("\n"), [], 0, []
        for i, l in enumerate(lines):  # what #if surrounds is one thing nothing is known about
            m = re.match(r"\s*#\s*(if|ifdef|ifndef|endif)\b", l)
            if m and m.group(1) != "endif":
                if not depth:
                    off.append(i)
                depth += 1
            elif m:
                depth -= 1
                if not depth:
                    a = off.pop()
                    self.off.append((a + first, i + first))
                    lines[a:i + 1] = ["\x01;"] + [""] * (i - a)
        self.t = re.sub(r"(?m)^[ \t]*#.*$", "", "\n".join(lines))
        self.first, self.i = first, 0
        self.starts = [0] + [m.end() for m in re.finditer("\n", self.t)]

    def line(self, i):
        import bisect
        return self.first + bisect.bisect_right(self.starts, i) - 1

    def space(self):
        while self.i < len(self.t) and self.t[self.i].isspace():
            self.i += 1

    def word(self):
        self.space()
        m = re.compile(r"[A-Za-z_]\w*").match(self.t, self.i)
        return m.group(0) if m else ""

    def bracket(self):
        self.space()
        if self.t[self.i:self.i + 1] != "(":
            raise Unreadable("no condition")
        self.close("(", ")")

    def close(self, a, b):
        depth = 0
        while self.i < len(self.t):
            c = self.t[self.i]
            depth += (c == a) - (c == b)
            self.i += 1
            if not depth:
                return
        raise Unreadable("unbalanced")

    def body(self):
        """The function's block."""
        i = self.t.index("{")
        head = self.t[:i]
        if head.count("(") != head.count(")"):
            raise Unreadable("no head")
        self.i = i
        out = self.statement()
        if self.t[self.i:].strip(" \t\n;"):  # both ways of an #if open a block that is closed after the #endif
            raise Unreadable("it goes on after its end")
        return out

    def statement(self):
        self.space()
        if self.i >= len(self.t):
            raise Unreadable("ends early")
        at, c, w = self.i, self.t[self.i], self.word()
        if c == "}":
            raise Unreadable("a bracket too many")
        if c == "\x01":
            self.i += 2
            line = self.line(at)
            return Node("off", line, next(b for a, b in self.off if a == line))
        if c == "{":
            self.i += 1
            parts = []
            while True:
                self.space()
                if self.t[self.i:self.i + 1] == "}":
                    self.i += 1
                    return Node("block", self.line(at), self.line(at), parts)
                parts.append(self.statement())
        if w in ("if", "while", "for", "switch"):
            self.i += len(w)
            self.bracket()
            head = self.line(at), self.line(self.i - 1)
            text = self.t[at:self.i]
            parts = [self.statement()]
            if w == "if" and self.word() == "else":
                self.i += 4
                parts.append(self.statement())
            return Node({"if": "if", "switch": "switch"}.get(w, "loop"), head[0], head[1], parts, text)
        if w == "do":
            self.i += 2
            parts = [self.statement()]
            if self.word() != "while":
                raise Unreadable("do without while")
            self.i += 5
            self.bracket()
            self.space()
            self.i += 1
            return Node("loop", self.line(at), self.line(at), parts, "do")
        if w in ("case", "default") or re.compile(r"\w+\s*:(?!:)").match(self.t, self.i) and w:
            m = re.compile(r"(?:::|[^:;{}])*:").match(self.t, self.i)
            if not m:
                raise Unreadable("a label")
            self.i = m.end()
            return Node("label", self.line(at), self.line(self.i - 1), (), w)
        m = MACRO.match(self.t, self.i)
        if m:  # a whole statement without a semicolon
            self.i = m.end()
            return Node("off", self.line(at), self.line(self.i - 1))
        m = LOCAL_TYPE.match(self.t, self.i)
        if m:  # a type without functions, or a variable of one
            self.i = m.end()
            return Node("simple", self.line(at), self.line(self.i - 1), (), self.t[at:self.i])
        if w in ("else", "try", "catch", "struct", "class", "union", "enum"):
            raise Unreadable(w)
        depth = 0
        while self.i < len(self.t):
            c = self.t[self.i]
            depth += (c in "([{") - (c in ")]}")
            if depth < 0:
                raise Unreadable("a statement without an end")
            self.i += 1
            if c == ";" and not depth:
                return Node("simple", self.line(at), self.line(self.i - 1), (), self.t[at:self.i])
        raise Unreadable("a statement without an end")


# ---------------------------------------------------------------------------
# which runs execute the added lines

def plain(line):
    """A line without its indentation and without the objects that members belong to."""
    line = re.sub(r"\b\w+(?:\[\w+\])?(?:->|\.)(?=[A-Za-z_])", "", re.sub(r"\bthis\b", "self", line))
    return re.sub(r"[\s*&()]", "", re.sub(r"\b(?:\w+::)+", "", line))


def code_lines(function, rel=None):
    """{line: text} of a function's lines that hold code. Those between #if and #endif start with
    OFF, so that they are never taken for a line outside: the build may leave them out. With the file
    `rel`, not those that the build is known to compile: they are lines like any other."""
    out, depth = {}, 0
    sure = compiled_text(function.text, rel).split("\n") if rel else []
    certain = set()  # compiled, and not within an #if of which that is not known
    for i, l in enumerate(sure):
        if re.match(r"\s*#\s*(?:if|endif)", l):
            depth += 1 if re.match(r"\s*#\s*if", l) else -1
        elif not depth and l.strip():
            certain.add(i)
    depth = 0
    for i, l in enumerate(cppscan.blank(function.text, True).split("\n")):
        l = l.strip()
        if l.startswith("#"):
            depth += bool(re.match(r"#\s*if", l)) - bool(re.match(r"#\s*endif", l))
        elif re.search(r"\w", l) and l != "else":
            out[function.start + i] = (OFF if depth and i not in certain else "") + l
    return out


DECLARATION = re.compile(r"(?:(?:static|const|unsigned|struct)\s+)*[A-Za-z_][\w:<>]*(?:\s*[*&]+\s*|\s+)[A-Za-z_]\w*(?:\[[^\]]*\])?\s*(?:[=;,(]|$)")
SHORT = re.compile(r"&&|\|\||\?")
# a line whose end may never run although the line is reached: `if(a) one();`, `for(i = 0; i < n; i++)`
PARTLY = re.compile(r"\bfor\s*\(|\b(?:if|while|switch)\s*\(.*;[\s}]*$")


def says_nothing(line):
    """May this line be executed less often than before, when it moves? A declaration, a jump, a condition."""
    return bool(DECLARATION.match(line) or re.match(r"(return|break|continue|goto|case|default|else|if|for|while|switch|do|[&|?:})])", line.lstrip("}{ ")))


def condition(text, objects=False):
    """The condition in a statement (`if(...)`, `return ...;`, `x = ...;`), without spaces and
    without the objects that members belong to, or "" if it has none that can be compared.
    `objects`: word for word, only without `this->`."""
    if objects:
        text = re.sub(r"\bthis\s*->\s*", "", text)
    else:
        text = re.sub(r"\b\w+(?:\[\w+\])?(?:->|\.)(?=[A-Za-z_])", "", re.sub(r"\bthis\b", "self", text))
    text = re.sub(r"\s+", " ", text).strip()
    m = re.match(r"(?:else )?(?:if|while) ?\((.*)\)$|return\b(.*);$|[^=<>!&|?]*[^=<>!&|?+*/%^-]=(?!=)([^;]*);$", text)
    text = next((g for g in m.groups() if g), "") if m else ""
    text = re.sub(r" ?([^\w ]) ?", r"\1", text).strip()
    return canon(text) if SHORT.search(text) and "?" not in text and "\x01" not in text else ""


def canon(text):
    """The condition with only the brackets that matter: `(a||(b||c))&&(d==1)` is `(a||b||c)&&d==1`."""
    while text.startswith("(") and closes(text, 0) == len(text) - 1:
        text = text[1:-1]
    for op in ("||", "&&"):
        parts, depth, last = [], 0, 0
        for i, c in enumerate(text):
            depth += (c in "([{") - (c in ")]}")
            if not depth and text[i:i + 2] == op:
                parts.append(text[last:i])
                last = i + 2
        if parts:
            parts = [canon(p) for p in parts + [text[last:]]]
            return op.join("(%s)" % p if op == "&&" and "||" in level(p) else p for p in parts)
    if text.startswith("!(") and closes(text, 1) == len(text) - 1:
        return "!(%s)" % canon(text[2:-1]) if SHORT.search(text) else text
    return text


def closes(text, i):
    depth = 0
    for k in range(i, len(text)):
        depth += (text[k] in "([{") - (text[k] in ")]}")
        if not depth:
            return k
    return -1


def level(text):
    """The operators && and || outside brackets."""
    out, depth = set(), 0
    for i, c in enumerate(text):
        depth += (c in "([{") - (c in ")]}")
        if not depth and text[i:i + 2] in ("&&", "||"):
            out.add(text[i:i + 2])
    return out


def part_of(part, whole):
    """Where the condition `part` stands in `whole`: the number of operands before it, for each
    place. `b||c` is no condition within `a&&b||c`."""
    out, i = [], whole.find(part)
    while i >= 0:
        left, right = whole[:i], whole[i + len(part):]
        inside = left.endswith("(") and not re.search(r"\w\($", left) and right.startswith(")")
        if (not left or left.endswith(("&&", "||")) or inside) and (not right or right.startswith(("&&", "||")) or inside):
            if inside or "||" not in level(part) or not (left.endswith("&&") or right.startswith("&&")):
                out.append(len(re.findall(r"&&|\|\|", left)))
        i = whole.find(part, i + 1)
    return out


def operands(node):
    """[(first line, last line)] of the operands of && and || in a statement, or None if its
    condition cannot be compared."""
    text = condition(node.text)
    pieces, line, out = re.split(r"&&|\|\|", node.text), node.first, []
    if not text or len(pieces) != len(re.split(r"&&|\|\|", text)):
        return None
    for p in pieces:
        out.append((line + p[:len(p) - len(p.lstrip())].count("\n"), line + p.rstrip().count("\n")))
        line += p.count("\n")
    return out


def compiled_nodes(function, rel):
    """The statements of a function of file `rel` as the measured build compiles it, only to find the
    runs that evaluated them. Left out: those with a directive between their lines, as their text
    depends on the build. That a branch which is switched off did not change is for the other checks."""
    try:
        nodes = list(Parser(compiled_text(function.text, rel), function.start).body().walk())
    except (Unreadable, ValueError, StopIteration, IndexError):
        return []
    marks = [function.start + i for i, l in enumerate(cppscan.blank(function.text).split("\n")) if l.lstrip().startswith("#")]
    return [n for n in nodes if not any(n.first <= m <= n.last for m in marks)]


def conditions(functions, state, rel):
    """[(condition, [runs that evaluated its operand and all else on the operand's lines])]. `rel`: the
    file that these functions are in, as each file has its own switches."""
    out = []
    for f in functions:
        nodes = compiled_nodes(f, rel)
        for n in nodes:
            places = operands(n) if n.kind in ("simple", "if", "loop") else None
            if places:
                out.append((condition(n.text), [frozenset.intersection(*[frozenset(state.get(l, NOTHING).every) for l in range(a, b + 1)])
                                                for a, b in places]))
    return out


def filled_in(node, trees, helpers):
    """The condition of a statement with the conditions of the new helpers in it instead of their
    calls. -> (text, {operand of `node`: (its first operand in the text, helper or None)})"""
    text, at, extra = condition(node.text), {}, 0
    pieces, whole = re.split(r"(&&|\|\|)", re.sub(r"\s+", " ", node.text)), ""
    for i, p in enumerate(pieces):
        if i % 2 == 0:
            at[i // 2] = i // 2 + extra, None
            for h in helpers:
                m = re.search(r"(?:\b\w+(?:->|\.|::))*\b%s ?\(" % re.escape(h.split("::")[-1]), p)
                end = closes(p, m.end() - 1) if m else -1
                inner = trees[h].parts[0] if h in trees and len(trees[h].parts) == 1 else None
                inner = condition(inner.text) if inner and inner.kind == "simple" and inner.text.startswith("return") else ""
                if end > 0 and inner:
                    p = p[:m.start()] + "(" + inner + ")" + p[end + 1:]
                    at[i // 2] = i // 2 + extra, h
                    extra += len(re.findall(r"&&|\|\|", inner))
                    break
        whole += p
    return (condition(whole), at) if extra else (text, at)


def entered(node, before, trees, helpers):
    """({line: runs}, {helper: runs}) for a condition that calls helpers which hold a part of an
    old condition: what evaluated that part enters the helper."""
    lines, into, places = {}, {}, operands(node) or [(node.first, node.last)]
    text, at = filled_in(node, trees, helpers)
    if not any(h for _, h in at.values()):
        return {}, {}
    if len(at) != len(places):
        return {}, {}
    size = len(re.split(r"&&|\|\|", text))
    found = [runs[k:k + size] for whole, runs in before for k in part_of(text, whole)] if text else []
    for i, (k, h) in at.items() if found else ():
        runs = frozenset.intersection(*[f[k] for f in found])
        if h:
            into[h] = into[h] & runs if h in into else runs
        for l in range(places[i][0], places[i][1] + 1):
            lines[l] = lines.get(l, runs) & runs
    return lines, into


def exact_conditions(function, state, rel):
    """{condition, word for word: [for each place the runs that evaluated all of it]}"""
    out = collections.defaultdict(list)
    for n in compiled_nodes(function, rel):
        text = condition(n.text, True) if n.kind in ("simple", "if", "loop") else ""
        if text:
            out[text].append(frozenset.intersection(*[frozenset(state.get(l, NOTHING).every) for l in range(n.first, n.last + 1)]))
    return out


def with_arguments(helper, tree, text):
    """A statement with the condition that `helper` returns in it instead of its one call, or None."""
    name = r"(?<![\w.>:])%s\s*\(" % re.escape(helper.name)
    calls = list(re.finditer(name, text))
    if len(calls) != 1 or len(tree.parts) != 1 or tree.parts[0].kind != "simple":
        return None
    m = re.match(r"return\b(.*);$", tree.parts[0].text.strip(), re.S)
    end = closes(text, calls[0].end() - 1)
    try:
        words = [re.search(r"(\w+)\s*$", p) for p in reach.parameters(helper)]
        given = [g.strip() for g in reach.pieces(text, calls[0].end())]
    except (ValueError, IndexError):
        return None
    if not m or end < 0 or not all(words) or len(words) != len(given) or not words:
        return None
    if not all(re.fullmatch(r"\w+(?:(?:->|\.)\w+|\[\w+\])*", g) for g in given):
        return None  # a call or a sum as an argument is evaluated once now
    put = {w.group(1): g for w, g in zip(words, given)}
    inner = re.sub(r"(?<![\w.>:])(?:%s)\b" % "|".join(put), lambda w: put[w.group(0)], m.group(1).strip())
    if any(re.search(r"->|\[", g) and not re.search(r"(?<![\w.>:])%s(?!\w)" % re.escape(g), SHORT.split(inner)[0]) for g in given):
        return None  # `p && p->x > 1`: as an argument, p->x is read before p is tested
    return text[:calls[0].start()] + "(" + inner + ")" + text[end + 1:]


def renamed(helper, trees, before, old):
    """The runs that evaluated all of the condition a new helper returns, where its parameters have
    names of their own. `before`: {function: exact_conditions()}. Nothing, unless every call is one
    of the old conditions, each stands as often as before, and a run evaluated all of each."""
    short, out = helper.name, set()
    used = False
    for name, tree in trees.items():
        nodes = [n for n in tree.walk() if n.kind not in ("block", "off")]
        if not any(re.search(r"\b%s\b" % re.escape(short), n.text) for n in nodes):
            continue
        if name not in old:
            return set()
        now, wanted = collections.Counter(), set()
        for n in nodes:
            text = n.text
            if re.search(r"\b%s\b" % re.escape(short), text):
                text = with_arguments(helper, trees[helper.name], text) if n.kind in ("simple", "if") else None
                if not text or not condition(text, True):
                    return set()
                wanted.add(condition(text, True))
            now[condition(text, True)] += 1
        for w in wanted:
            places = before[name].get(w, [])
            if len(places) != now[w] or not all(places):
                return set()
            out |= set().union(*places)
            used = True
    return out if used else set()


def evaluated(node, before):
    """{line: runs that evaluated every operand on it}, from where the same condition stood before."""
    places, text, out = operands(node), condition(node.text), {}
    found = [runs[k:k + len(places)] for whole, runs in before for k in part_of(text, whole)] if places else []
    for i, (a, b) in enumerate(places if found else ()):
        runs = frozenset.intersection(*[f[i] for f in found])
        for l in range(a, b + 1):
            out[l] = out.get(l, runs) & runs
    return out


def match(old, new, state):
    """{line of `new`: Known}. `old`, `new`: {line: text}; `state`: {line of `old`: Known}. A line
    that stands more often than before says nothing by itself: it may be a copy in another branch."""
    a, b, out = sorted(old), sorted(new), {}
    x, y = [plain(old[n]) for n in a], [plain(new[n]) for n in b]
    n_old, n_new = collections.Counter(x), collections.Counter(y)
    places = collections.defaultdict(list)
    for n, t in zip(a, x):
        places[t].append(state.get(n, NOTHING).runs)
    for n, t in zip(b, y):
        if len(t) > 3 and n_new[t] <= n_old[t] and not says_nothing(new[n].lstrip(OFF)):
            out[n] = Known(frozenset.intersection(*map(frozenset, places[t])), False)
    for op, i, i2, j, j2 in difflib.SequenceMatcher(None, x, y, autojunk=False).get_opcodes():
        if op == "equal":  # in order: the right one of several
            for k in range(i2 - i):
                if DECLARATION.match(new[b[j + k]].lstrip(OFF)):
                    continue
                if says_nothing(new[b[j + k]].lstrip(OFF)) and i2 - i < 3:
                    continue
                if n_new[y[j + k]] <= n_old[y[j + k]] or i2 - i >= 3:
                    was = state.get(a[i + k], NOTHING)
                    out[b[j + k]] = Known(was.runs, was.exact and n_new[y[j + k]] == n_old[y[j + k]], was.every)
        elif op == "replace" and i2 - i == j2 - j == 1 and OFF not in old[a[i]] + new[b[j]] and 0 < i and i2 < len(a) and 0 < j and j2 < len(b) \
                and bool(reach.JUMPS.search(old[a[i]])) == bool(reach.JUMPS.search(new[b[j]])):
            out[b[j]] = Known(state.get(a[i], NOTHING).runs, False)
        elif op == "replace" and i2 - i > 1 and j2 - j == 1 and 0 < i and 0 < j and one_call(new[b[j]], [old[k] for k in a[i:i2]]) \
                and n_old[x[i - 1]] == n_new[y[j - 1]] == 1 and state.get(a[i - 1], NOTHING).runs:
            # whole statements became one call, right after the same line, which stands only once: the
            # call is reached exactly when the first of them was
            out[b[j]] = Known(state.get(a[i], NOTHING).runs, False)
    return out


def one_call(line, gone):
    """Is the line one plain call, and were these lines whole statements that cannot leave their block?"""
    text = "\n".join(gone)
    return bool(re.fullmatch(r"\s*[\w:.>\-]+\(.*\);\s*", line)) and not SHORT.search(line) and OFF not in text \
        and not re.match(r"\s*([{}]|(else|case|default)\b|\w+\s*:(?!:))", gone[0]) and not re.search(r"\b(return|goto|break|continue|case|default)\b", text) \
        and text.count("{") == text.count("}") and text.count("(") == text.count(")") and text.rstrip().endswith((";", "}"))


# a jump without a value, or with a constant one, leaves nothing to compare: `if(a) return;` in one line
JUMP = re.compile(r"\b(?:break|continue|goto)\b|\breturn\b\s*(?:\(?\s*(?:true|false|TRUE|FALSE|nil|NULL|nullptr|[-\d.]+f?)\s*\)?\s*)?;")


def same_place(rel, before, after, state, why=None, unread=None, beside=None):
    """{line of `after`: runs that execute all of it}, from the old statements that stand at the same
    place in the logic (logic.executed). Nothing for a function whose logic is not certainly the same; the
    reasons go into the list `why`, and the file into `unread` if it could not be compared. `beside`: {file:
    (before, after)} of the other files of the step, whose new structs the arguments may be packed into."""
    import logic
    found, rows = {}, cppscan.blank(after).split("\n")
    try:
        reasons = logic.check([rel], texts_of={rel: (before, after)}, runs_of=lambda l: state.get(l, NOTHING).every, lines=found, beside=beside)
        if why is not None:
            why.extend(reasons)
    except (ValueError, IndexError, KeyError, RecursionError):
        if unread is not None:
            unread.append(rel)
        return {}
    out = {l: frozenset().union(*r) for l, r in found.items() if not isinstance(l, tuple) and
           (not JUMP.search(rows[l - 1]) or re.fullmatch(r"\s*return\b[^;]*;\s*", rows[l - 1]))}
    for key, claims in found.items():  # `if(f()) return x;`: only if each `return` in it is accounted for
        row = rows[key[1] - 1] if isinstance(key, tuple) else ""
        if row and key[1] not in out and not JUMP.search(re.sub(r"\breturn\b[^;]+;", "", row)):
            runs = [r for n, r in claims if n == len(re.findall(r"\breturn\b", row))]
            if runs:
                out[key[1]] = frozenset().union(*runs)
    return out


def settle(trees, known, calls, more=None):
    """Spreads what is known about lines over the statements, until nothing changes. `trees`:
    {function: its block}, `known`: {line: Known}, `calls`: {helper: [(Node, certain)]}, `more`: see same_place()."""
    nodes = [n for t in trees.values() for n in t.walk()]
    claims = {}
    for n in nodes:
        some = [known[l] for l in range(n.first, n.last + 1) if l in known]
        if some and n.kind not in ("block", "off"):
            if SHORT.search(n.text):  # the first line is reached first; what is behind it, perhaps not
                some = [known[n.first]] if n.first in known and n.first != n.last else []
        if some and n.kind not in ("block", "off"):
            claims[id(n)] = set.intersection(*[set(k.runs) for k in some])
            # `if(x) return;` in one line: its runs are those that return, not all that get there
            if n.first == n.last and some[0].exact and not any(p.first <= n.last for p in n.parts):
                n.exact = claims[id(n)]
    for n in nodes:
        group = []  # statements that are executed together
        for p in (n.parts if n.kind == "block" else []) + [None]:
            if p is None or p.kind == "label":
                here = [claims[id(q)] for q in group if id(q) in claims]
                for q in group if here else ():
                    q.runs = set.intersection(*here)
                    if q.exact is not None and q.exact != q.runs:
                        q.exact = None
                group = []
            if p is not None:
                group.append(p)
                if p.kind != "label" and p.leaves():
                    here = [claims[id(q)] for q in group if id(q) in claims]
                    for q in group if here else ():
                        q.runs = set.intersection(*here)
                        if q.exact is not None and q.exact != q.runs:
                            q.exact = None
                    group = []
        if n.kind != "block":
            for p in n.parts:
                if id(p) in claims:
                    p.runs = set(claims[id(p)])
    for n in nodes if more else ():
        if n.kind not in ("block", "off"):
            n.runs = n.runs.union(*[more.get(l, ()) for l in range(n.first, n.last + 1)])
    changed = True

    def add(node, runs):
        nonlocal changed
        if not runs <= node.runs:
            node.runs, changed = node.runs | runs, True
    while changed:
        changed = False
        for n in nodes:
            for p in n.parts:  # what is inside runs only if the head does
                if n.kind != "switch" and not (n.kind == "block" and any(q.kind == "label" for q in n.parts)):
                    add(n, p.runs)
            if n.kind == "block":
                for i, (a, b) in enumerate(zip(n.parts, n.parts[1:])):
                    if b.kind != "label":  # a label can be entered from elsewhere
                        if a.kind != "label" or i == 0 or n.parts[i - 1].ends_away():
                            add(a, b.runs)
                        if a.kind == "label" or not a.leaves():
                            add(b, a.runs)
                    if a.kind == "if" and len(a.parts) == 1 and a.parts[0].ends_away() and b.exact is not None:
                        add(a.parts[0], a.runs - b.exact)
                if n.parts and n.parts[0].kind not in ("label", "off"):
                    add(n.parts[0], n.runs)
            if n.kind == "loop" and n.text == "do":
                add(n.parts[0], n.runs)
        for name, places in calls.items():
            if name in trees:
                for node, certain in places:
                    if certain:
                        add(trees[name], node.runs)
                if len(places) == 1:
                    add(places[0][0], trees[name].runs)


def labels(tree, lines):
    """{text of a label: (its line, its switch)} for the `case` labels that only their switch leads to:
    alone on their line, once in the function, and nothing falls through into them. `lines`: code_lines()."""
    texts = {n: "".join(t.split()) for n, t in lines.items()}
    often, out = collections.Counter(texts.values()), {}
    for s in tree.walk():
        parts = s.parts[0].parts if s.kind == "switch" and s.parts[0].kind == "block" else []
        for i, p in enumerate(parts):
            t = texts.get(p.first, "")
            if p.kind != "label" or p.text != "case" or p.first != p.last or not t.startswith("case") or not t.endswith(":"):
                continue
            if often[t] == 1 and (i == 0 or parts[i - 1].ends_away()) and all(q.first > p.last for q in parts[i + 1:i + 2]):
                out[t] = p.first, s
    return out


def same_labels(old, new, rel, tree, state):
    """{line: Known} of the `case` labels of function `new` that are reached as in `old`, a function of
    file `rel`. `tree`: the
    statements of `new`, settled, so that the runs that certainly reach its switches are known."""
    try:
        before = Parser(compiled_text(old.text, rel), old.start).body()
    except (Unreadable, ValueError, StopIteration, IndexError):
        return {}
    was, out = labels(before, code_lines(old, rel)), {}
    for t, (n, s) in labels(tree, code_lines(new, rel)).items():
        if t in was and "".join(was[t][1].text.split()) == "".join(s.text.split()):
            runs = state.get(was[t][0], NOTHING).runs & frozenset(s.runs)
            if runs:
                out[n] = Known(runs, False)
    return out


def as_member(helper, texts):
    """The text of a new function with `this` instead of the parameter that every call gives
    `this` for: `foo(car)` in it was `foo(this)` before."""
    calls, name = [], helper.name.split("::")[-1]
    for text in texts:
        text = cppscan.blank(text)
        body = text.find("{")
        for m in re.finditer(r"\b%s\s*\(" % re.escape(name), text):
            if m.start() > body:
                calls.append(reach.pieces(text, m.end()))
    try:
        names = [re.search(r"(\w+)\s*$", p) for p in reach.parameters(helper)]
    except (ValueError, IndexError):
        return helper.text
    text, body = helper.text, helper.text.find("{")
    for i, n in enumerate(names):
        if n and calls and all(len(c) == len(names) and c[i] == "this" for c in calls):
            word = n.group(1)
            if not re.search(r"\b%s\s*(=(?!=)|\+\+|--|\+=|-=)|(\+\+|--|&)\s*%s\b(?!\s*(->|\.))|[*&\w]\s+[*&]*%s\s*[=;,]" % (word, word, word), text[body:]):
                text = text[:body] + re.sub(r"(?<![\w.>:])%s\b" % word, "this", text[body:])
    return text


FREE = re.compile(r"(?:(?:const|unsigned|struct)\s+)*[A-Za-z_][\w:<>]*(?:\s*[*]+\s*|\s+)[*\s]*\w+(?:\[[^\]]*\])*(?:\s*,\s*[*]*\w+(?:\[[^\]]*\])*)*\s*;")


def rows_of(function):
    """[(line number, text without white space, `this->` and class names)] of a function's body, without
    the declarations that set nothing at its top, and without enums, which make no code. Lines with
    only a bracket count."""
    text = enums.ENUM.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), cppscan.blank(function.text, True))
    rows = text.split("\n")
    head = next((i for i, l in enumerate(rows) if "{" in l), len(rows))
    out = [(function.start + i, l.strip()) for i, l in enumerate(rows) if i > head and l.strip()]
    while out and FREE.fullmatch(out[0][1]) and not re.match(r"(return|goto|delete)\b", out[0][1]):
        out.pop(0)
    return [(n, re.sub(r"\s+", "", re.sub(r"\bthis\s*->|\b(?:\w+::)+", "", re.sub(r"\b(else|return|case|new|delete|goto)\s+(?=\w)", r"\1~", l)))) for n, l in out]


def moved_blocks(fs, changed, seen, state):
    """{line: Known} for blocks that moved whole and unchanged into a new helper, and for the calls
    that took their places."""
    old, out = {f.name: f for f in fs}, {}
    for h in changed:
        short = h.name.split("::")[-1]
        call = re.compile(r"(?:(?:\w+(?:->|\.))*\w+=)?%s\(.*\);" % re.escape(short))
        places = [(g, len(re.findall(r"\b%s\s*\(" % re.escape(short), cppscan.blank(g.text)))) for g in changed if g is not h]
        places = [(g, n) for g, n in places if n]
        if h.name in old or len(places) != 1 or places[0][1] != 1 or places[0][0].name not in old:
            continue
        g = places[0][0]
        block, a, b = rows_of(seen[id(h)]), rows_of(old[g.name]), rows_of(g)
        if not block or block.pop()[1] != "}" or not block:
            continue
        if re.fullmatch(r"return~?[^;]*;", block[-1][1]):
            block.pop()
        try:
            parts = Parser(h.text, h.start).body().parts
        except (Unreadable, ValueError, StopIteration, IndexError):
            continue
        if not block or any(p.leaves() for p in parts if block[0][0] <= p.first <= block[-1][0]):
            continue
        texts, whole = [t for _, t in block], [t for _, t in a]
        at = [i for i in range(len(whole)) if whole[i:i + len(texts)] == texts]
        there = [i for i, (_, t) in enumerate(b) if call.fullmatch(t)]
        if len(at) != 1 or len(there) != 1 or any(t.startswith("#") for t in texts):
            continue
        i, j = at[0], there[0]
        if i != j or whole[:i] != [t for _, t in b[:j]] or whole[i + len(texts):] != [t for _, t in b[j + 1:]]:
            continue
        if i and whole[i - 1][-1] not in ";{}:":
            continue  # `if(x)` without brackets, or the middle of a statement
        first = state.get(a[i][0], NOTHING)
        out[b[j][0]] = Known(first.runs, False)
        for k, (n, _) in enumerate(block):
            out[n] = state.get(a[i + k][0], NOTHING)
    return out


def without_starts(rel, before, after, fs, changed):
    """(fs, changed) without the declarations whose constant start value a helper took along, if starts.py allows
    that; None if there are none. All other lines stay where they are."""
    import logic
    import starts
    values = functools.lru_cache(None)(lambda name, k: logic.takes_a_value(name, k, None))
    less = starts.without(before, after, values, rel, functools.lru_cache(None)(lambda name: starts.bodies(name, None)))
    if less == (before, after):
        return None
    sides = []
    for text, new, functions in zip((before, after), less, (fs, changed)):
        rows = [("" if a != b and FREE.fullmatch(b.strip()) else b) for a, b in zip(text.split("\n"), new.split("\n"))]
        sides.append([f._replace(text="\n".join(rows[f.start - 1:f.start - 1 + f.text.count("\n") + 1])) for f in functions])
    return sides


def signature(function):
    """The types of the parameters, or None if they cannot be read."""
    try:
        given = [re.sub(r"\s+", " ", p.split("=")[0]).strip() for p in reach.parameters(function)]
    except (ValueError, IndexError):
        return None
    given = [re.sub(r"(?<=[\s*&])[A-Za-z_]\w*(?=\s*(?:\[[^\]]*\])*$)", "", p) for p in given]
    return ",".join(re.sub(r"\s*([*&\[\]])\s*", r"\1", p).strip() for p in given)


def told_apart(fs, gs):
    """(fs, gs, {name: name in the file}, names that stand for several functions). Functions of one name
    get their parameters into it. Where these are the same too, for example under #if and #else, they
    get names that match nothing in the other version."""
    count = collections.Counter(f.name for f in fs) | collections.Counter(g.name for g in gs)
    plain, unclear = {}, set()

    def names(functions, side):
        out = [f if count[f.name] == 1 else f._replace(name="%s(%s)" % (f.name, signature(f))) for f in functions]
        return out, collections.Counter(f.name for f in out), side
    both = [names(fs, "before"), names(gs, "after")]
    result = []
    for (new, _, side), old in zip(both, (fs, gs)):
        here = []
        for k, (f, o) in enumerate(zip(new, old)):
            if count[o.name] > 1 and (max(n[f.name] for _, n, _ in both) > 1 or signature(o) is None):
                f = f._replace(name="%s %s %d" % (f.name, side, k))
                unclear.add(f.name)
            plain[f.name] = o.name
            here.append(f)
        result.append(here)
    return result[0], result[1], plain, unclear


UNCERTAIN = "it is not certain that a run executes it"
UNCLEAR = "another function in this file has the same name and parameters, so its lines cannot be followed"


def carry(rel, before, after, state, source=None, beside=None):
    """-> ({line of `after`: Known}, [Line] of the added lines). `state`: {line of `before`: Known},
    `source`: the file of `before`, if `rel` was split off from it; `beside`: see same_place()."""
    source = source or rel
    fs, gs = splits.functions(before), splits.functions(after)
    count = collections.Counter(f.name for f in fs) | collections.Counter(g.name for g in gs)
    old = {f.name: f for f in fs}
    out, changed = {}, []
    same = collections.defaultdict(list)
    for f in fs:
        same[f.name, f.text].append(f)
    for g in gs:
        if same[g.name, g.text]:
            f = same[g.name, g.text].pop(0)
            out.update((g.start + k, state[f.start + k]) for k in range(f.end - f.start + 1) if f.start + k in state)
        else:
            changed.append(g)
    if not changed:
        return out, []
    # from here on every function has a name of its own, also one of several overloads
    places = [f.start for f in changed]
    fs, gs, plain_name, unclear = told_apart(fs, gs)
    changed = [g for g in gs if g.start in places]
    count = collections.Counter(f.name for f in fs) | collections.Counter(g.name for g in gs)
    old = {f.name: f for f in fs}
    now = {g.name for g in gs}
    theirs = [f for f in fs if f.name not in now or any(g.name == f.name for g in changed)]
    was, asked = {}, conditions(theirs, state, source)
    exact = {f.name: exact_conditions(f, state, source) for f in theirs if count[f.name] == 1}
    for f in theirs:
        was.update(code_lines(f, source))
    known, trees, problems, kept, mine = {}, {}, {}, set(), {}
    texts = [g.text for g in changed]
    seen = {id(g): g if g.name in old else g._replace(text=as_member(g, texts)) for g in changed}  # as the old code would write it
    for g in changed:
        mine.update(code_lines(seen[id(g)], rel))
    known.update(match(was, mine, state))
    for g in changed:
        here = code_lines(g, rel)
        if count[g.name] == 1 and g.name in old:
            theirs = code_lines(old[g.name], source)
            a, b = sorted(theirs), sorted(here)
            for i, j, n in difflib.SequenceMatcher(None, [theirs[k] for k in a], [here[k] for k in b], autojunk=False).get_matching_blocks():
                kept.update(b[j:j + n])
            known.update(match(theirs, here, state))
        try:
            trees[g.name] = Parser(compiled_text(seen[id(g)].text, rel), g.start).body()
        except (Unreadable, ValueError, StopIteration, IndexError) as e:
            problems[g.name] = "its statements cannot be read (%s)" % e
    moved = moved_blocks(fs, changed, seen, state)
    if any(g.name not in old for g in changed):
        bare = without_starts(rel, before, after, fs, changed)
        if bare:
            members = {id(g): g if g.name in old else g._replace(text=as_member(g, [x.text for x in bare[1]])) for g in bare[1]}
            moved = {**moved_blocks(bare[0], bare[1], members, state), **moved}
    moved = {n: k for n, k in moved.items() if k.runs}
    known.update(moved)
    heads = {}
    for g in changed:
        heads[g.name] = g.start + cppscan.blank(g.text).split("{")[0].count("\n")
        if g.name in trees and g.name in old:  # entered as often as before
            trees[g.name].runs = set(state.get(old[g.name].start, NOTHING).runs)
    helpers = {g.name for g in changed if g.name not in old}
    calls = collections.defaultdict(list)
    for tree in trees.values():
        for n in tree.walk():
            for h in helpers:
                m = re.search(r"\b%s\s*\(" % re.escape(h.split("::")[-1]), n.text)
                if m:
                    calls[h].append((n, not re.search(r"&&|\|\||\?", n.text[:m.start()]) and n.kind != "loop"))
    behind, known_already = {}, set()  # what is known of conditions that call the helpers
    for tree in trees.values():
        for n in tree.walk():
            if n.kind in ("simple", "if") and helpers:
                lines, into = entered(n, asked, trees, helpers)
                behind.update({(id(n), l): r for l, r in lines.items()})
                for h, r in into.items():
                    trees[h].runs |= r
                    known_already.add(h)
    for g in changed:
        if g.name in helpers and g.name not in known_already and g.name in trees and "::" not in g.name and count[g.name] == 1 and \
                len(trees[g.name].parts) == 1 and condition(trees[g.name].parts[0].text):
            r = renamed(g, trees, exact, old) if len(trees) == len(changed) else set()
            if r:
                n = trees[g.name].parts[0]
                trees[g.name].runs |= r
                behind.update({(id(n), l): r for l in range(n.first, n.last + 1)})
    settle(trees, known, calls)
    reached = {}
    for g in changed:
        if count[g.name] == 1 and g.name in old and g.name in trees:
            reached.update(same_labels(old[g.name], g, source, trees[g.name], state))
    reached = {n: k for n, k in reached.items() if n not in known}
    if reached:
        known.update(reached)
        settle(trees, known, calls)
    first = follow(changed, trees, known, moved, kept, asked, behind, heads, unclear, problems, rel, plain_name, {})
    # the conditions of which it is known which way they went, for the functions that were there before
    answers = {}
    for _ in range(3):  # a helper may pass on the answer of another one
        answers_now = answered(after, trees, {**out, **first[0]})
        if all(runs <= first[0].get(l, NOTHING).runs for l, runs in answers_now.items()):
            break
        answers = {l: answers.get(l, frozenset()) | answers_now.get(l, frozenset()) for l in set(answers) | set(answers_now)}
        settle(trees, known, calls, answers)
        first = follow(changed, trees, known, moved, kept, asked, behind, heads, unclear, problems, rel, plain_name, answers)
    went = {g.name: ways.once(old[g.name], g, state) for g in changed if g.name in old and count[g.name] == 1} if source == rel else {}
    missing = source == rel and any(not l.runs and l.why != UNCLEAR for l in first[1])
    if missing or any(went.values()):
        why, unread = [], []
        more = same_place(rel, before, after, state, why, unread, beside)
        if why or unread:
            went = {}
    if missing:
        for name, conditions_ in went.items():
            for l, runs in ways.jumps(trees[name], conditions_).items() if conditions_ and name in trees else ():
                more[l] = more.get(l, frozenset()) | runs
        for l, runs in [*whole_case(before, after, changed, old, state).items(), *answers.items()]:
            more[l] = more.get(l, frozenset()) | runs
        if more:
            settle(trees, known, calls, more)
            first = follow(changed, trees, known, moved, kept, asked, behind, heads, unclear, problems, rel, plain_name, more)
        if why:  # what stands in the way, not only that something does
            first = first[0], [l._replace(why="%s; logic.py: %s" % (UNCERTAIN, why[0].split(" ", 1)[-1])) if l.why == UNCERTAIN else l for l in first[1]]
    out.update(first[0])
    for g in changed:
        for l, w in ways.carried(g, went[g.name]).items() if went.get(g.name) else ():
            if l in out:
                out[l] = out[l]._replace(ways=w)
    return out, first[1]


def answered(after, trees, known):
    """{line: runs} for the only line, a jump, behind `if(Helper(x))` or `if(!Helper(x))`: a run that executed a `return true;`
    (or `return false;`) of the helper went that way. Only for a static function that this one place calls, so the text of
    the jump may stand as often as it likes. `known`: {line of `after`: Known}."""
    text, out = cppscan.blank(after), {}
    rows, there = text.split("\n"), collections.defaultdict(list)
    for f in splits.functions(after):
        there[f.name.split("::")[-1]].append(f)
    for n in [n for tree in trees.values() for n in tree.walk()]:
        m = re.match(r"if\s*\(\s*(!?)\s*(\w+)\s*\(", n.text) if n.kind == "if" else None
        if not m or len(there[m.group(2)]) != 1 or not re.fullmatch(r"\s*\)\s*", n.text[randoms.closing(n.text, m.end()):]):
            continue
        helper, body = there[m.group(2)][0], n.parts[0].parts if n.parts[0].kind == "block" else n.parts[:1]
        head = cppscan.blank(helper.text).split("{")[0]
        if "::" in helper.name or not re.match(r"\s*(?:inline\s+)?static\s+(?:inline\s+)?bool\b", head) or len(re.findall(r"\b%s\b" % m.group(2), text)) != 2:
            continue
        if len(body) != 1 or body[0].kind != "simple" or not body[0].first == body[0].last > n.last or not JUMP_ALONE.fullmatch(rows[body[0].first - 1]):
            continue
        says = re.compile(r"[{}\s]*return\s+%s\s*;[{}\s]*" % ("false" if m.group(1) else "true"))
        runs = frozenset().union(*[known.get(l, NOTHING).runs for l in range(helper.start, helper.end + 1) if says.fullmatch(rows[l - 1])])
        if runs:
            out[body[0].first] = runs
    return out


JUMP_ALONE = re.compile(r"[{}\s]*(?:break|return(?:\s+(?:true|false))?)\s*;[{}\s]*")


def whole_case(before, after, changed, old, state):
    """{line: runs} for the lines of a whole case that became a member function (Recipe C). cases.py has compared every
    word of it and says which line stands for which. A line with the same text is executed by the same runs; of a
    condition only those count that evaluated all of it. And the `return true;` of a run is the `break;` that it
    took before, if both are alone on their lines: of `if(a) break;` the map does not know whether the jump was taken."""
    import cases
    out, was, now = {}, before.split("\n"), after.split("\n")
    for g in changed:
        if g.name in old or "::" not in g.name:
            continue
        try:
            pairs = cases.lines_from(before, after, g.name)
        except (cases.Refused, IndexError, ValueError):
            continue
        for n, theirs in pairs.items():
            line, k = cppscan.blank(now[n - 1]).strip(), min(theirs)
            other, known = cppscan.blank(was[k - 1]).strip(), state.get(k, NOTHING)
            if len(theirs) == 1 and (line.split() == other.split() or JUMP_ALONE.fullmatch(line) and JUMP_ALONE.fullmatch(other)):
                runs = frozenset(known.every if SHORT.search(line) or PARTLY.search(line) else known.runs)
                if runs:
                    out[n] = runs
    return out


def follow(changed, trees, known, moved, kept, asked, behind, heads, unclear, problems, rel, plain_name, more):
    """The last part of carry(): what the settled statements say about each line."""
    out, by_line, every, partly = {}, {}, {}, set()
    for tree in trees.values():
        for n in tree.walk():
            if re.match(r"for\b", n.text or ""):
                partly |= set(range(n.first, n.last + 1))
            if n.kind not in ("block", "off"):
                whole, full = n.runs, {}
                if SHORT.search(n.text):  # the head is reached, but is all of it evaluated?
                    whole = n.parts[0].runs if n.kind == "if" and not re.search(r"\|\||\?|!\s*\(", n.text) else set()
                    if n.kind in ("simple", "if"):
                        full = {l: n.runs & r for l, r in evaluated(n, asked).items()}
                        full.update({l: n.runs & behind[id(n), l] for l in range(n.first, n.last + 1) if (id(n), l) in behind})
                        every.update({l: full.get(l, ()) for l in range(n.first, n.last + 1)})
                for l in range(n.first, n.last + 1):
                    here = whole | full.get(l, set()) | (known[l].runs if SHORT.search(n.text) and l in known else set()) | set(more.get(l, ()))
                    by_line[l] = by_line[l] & here if l in by_line else set(here)
    new = []
    for g in changed:
        for n, t in sorted(code_lines(g, rel).items()):
            if g.name in unclear:
                out[n] = NOTHING
                new.append(Line(rel, n, plain_name[g.name], frozenset(), UNCLEAR, t.lstrip(OFF)))
                continue
            if t.startswith(OFF):  # between #if and #endif: only what is known of this very line
                r = known.get(n, NOTHING).runs
            elif n <= heads[g.name] and not re.search(r"\{.*\w", t):  # its head: executed when it is entered
                r = trees[g.name].runs if g.name in trees else known.get(n, NOTHING).runs
            else:
                r = by_line[n] if n in by_line else known.get(n, NOTHING).runs
            r, t = frozenset(r), t.lstrip(OFF)
            if n in partly or PARTLY.search(t):  # reached is not enough: what was known of this line, or nothing
                every[n] = every.get(n, known.get(n, NOTHING).every) if SHORT.search(t) else known.get(n, NOTHING).every
            if n in more:
                r |= more[n]
                every[n] = frozenset(every.get(n, ())) | more[n]
            if n in moved:
                r = moved[n].runs
                if SHORT.search(t) or n in partly or PARTLY.search(t):
                    every[n] = moved[n].every
            out[n] = Known(r, n in known and known[n].exact and known[n].runs == r,
                           frozenset(every.get(n, ())) & r if SHORT.search(t) or n in every else r)
            if n not in kept:
                new.append(Line(rel, n, plain_name[g.name], r, "" if r else problems.get(g.name, UNCERTAIN), t))
    return out, new


# ---------------------------------------------------------------------------
# the history of a file since the coverage map

def clean(text):
    return (text or "").replace("\r\n", "\n")


@functools.lru_cache(None)
def show(commit, rel):
    return clean(guard.git("show", "%s:%s" % (commit, rel)))


# The coverage builds are made with clang, and in these runs the first one plays otherwise than the
# build that is tested. What only they execute may never run there.
OTHERWISE = frozenset("s5_seed1 s5_seed2 s5_seed3 s64_seed1 s64_seed2 s91_seed1 s102_seed1".split())

# In these it plays the same game, but draws other 2D things: clang rounds a coordinate otherwise. They
# count for the game's logic, not for what draws.
DRAWN = frozenset(["s113_seed1"])
LOGIC = re.compile(r"src/(?:control|peds|vehicles|entities|objects|weapons|collision|animation|audio|modelinfo)/")
DRAWS = re.compile(r"render|draw|print|display|sprite|shadow|corona|visib|onscreen", re.I)


def may_draw(path, name):
    return not LOGIC.match(path) or bool(DRAWS.search(path[path.rfind("/"):]) or DRAWS.search(name))


def without(files, runs, drawn=()):
    """The files of a coverage map without some runs, and without those in `drawn` for what may draw."""
    def left(f, k, e):
        gone = set(runs) | set(drawn) if may_draw(f, k) else runs
        return dict(e, runs={r: m for r, m in e["runs"].items() if r not in gone})
    return {f: {k: left(f, k, e) for k, e in fs.items()} for f, fs in files.items()}


@functools.lru_cache(None)
def coverage():
    import covmap
    return without(covmap.load()["files"], OTHERWISE, DRAWN), reach.load()


@functools.lru_cache(None)
def newer(paths=None):
    """(commit, files, regions) of the newer map; the commit is "" if there is none."""
    import gzip
    paths = paths or NEWER
    if not all(map(os.path.exists, paths)):
        return "", {}, {}
    cov, regions = [json.load(gzip.open(p, "rt", encoding="utf-8")) for p in paths]
    if cov["commit"] != regions["commit"]:
        raise SystemExit("%s and %s belong to different commits" % paths)
    return cov["commit"], without(cov["files"], set(cov["otherwise"]), cov.get("drawn", ())), regions["files"]


def map_of(start):
    """(commit, files, regions) of the newer map or of the one before it, whichever was measured at `start`"""
    one = newer()
    return one if one[0] == start else newer(BEFORE)


@functools.lru_cache(None)
def newer_otherwise(paths=None):
    """The runs that the build of the newer map plays or draws otherwise than the build that is tested. Of
    conditions both are left out: they are few, and this is the careful side."""
    import gzip
    paths = paths or NEWER
    if not os.path.exists(paths[0]):
        return frozenset()
    cov = json.load(gzip.open(paths[0], "rt", encoding="utf-8"))
    return frozenset(cov["otherwise"]) | frozenset(cov.get("drawn", ()))


@functools.lru_cache(None)
def start_of(tip):
    """The measured version that the lines of `tip` are followed from. A step that was made before its lane had the
    newer map starts from the map before that one, as it did in its own lane."""
    for commit in (newer()[0], newer(BEFORE)[0]) if newer()[0] else ():
        if commit and guard.git("merge-base", "--is-ancestor", commit, tip) is not None:
            return commit
    return tested.SOURCE


def measured(rel, start):
    """The state of a file at the version `start`, as the runs recorded it."""
    source = show(start, rel)
    rows = source.split("\n")
    for f in splits.functions(source):
        rows[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
    cov, regions = coverage() if start == tested.SOURCE else map_of(start)[1:]
    here = {n: n for n in range(1, len(rows) + 1)}
    found = reach.look(rel, source, "\n".join(rows), source, cov.get(rel, {}), regions.get(rel, {}), here)
    went = {} if start == tested.SOURCE else ways.measured(source, ways.load(start).get(rel, {}), newer_otherwise(None if newer()[0] == start else BEFORE))
    return {l.line: Known(frozenset(l.runs), l.why != "not in this build", l.every, went.get(l.line, ())) for l in found}


@functools.lru_cache(None)
def history(rel, start, tip):
    return tuple((guard.git("log", "--reverse", "--topo-order", "--format=%H", "%s..%s" % (start, tip), "--", rel) or "").split())


@functools.lru_cache(None)
def beside_of(rel, commit):
    """{file: (before, after)} of the other files of a step"""
    files = (guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src") or "").split()
    return {f: (show(commit + "^", f), show(commit, f)) for f in files if f != rel and f.endswith((".cpp", ".h"))} if len(files) < 20 else {}


@functools.lru_cache(None)
def state(rel, tip):
    """{line of `rel` at `tip`: Known}."""
    row, start = splits.load(tip).get(rel), start_of(tip)
    if row and not show(start, rel):
        commits = history(rel, start, tip)
        if not commits:
            raise splits.Unmatched("%s has no commit" % rel)
        gone = [k for k, c in enumerate(commits) if not show(c, rel)]
        if gone and gone[-1] + 1 < len(commits):  # split, reverted, and split again: the last time counts
            commits = commits[gone[-1] + 1:]
        # the commit before the split; the record names one that is gone if the branch was rebased since
        parent = guard.git("rev-parse", "--verify", "--quiet", commits[0] + "^") or ""
        parent = parent.strip()
        before, text = show(parent, row["original"]), show(commits[0], rel)
        if not before:
            raise splits.Unmatched("%s: %s is not in the commit before its split" % (rel, row["original"]))
        now, _ = carry(rel, before, text, state(row["original"], parent), row["original"])
        commits = commits[1:]
    else:
        text, now, commits = show(start, rel), measured(rel, start), history(rel, start, tip)
    was = {text: now}
    for c in commits:
        after = show(c, rel)
        if after != text:
            # a revert brings back the text, and with it what was known of it
            now = was[after] if after in was else carry(rel, text, after, now, None, beside_of(rel, c))[0]
            text = after
            was[text] = now
    if text != show(tip, rel):
        now, _ = carry(rel, text, show(tip, rel), now)
    return now


def directives(text):
    return collections.Counter(" ".join(l.split()) for l in cppscan.blank(text).split("\n") if l.lstrip().startswith("#"))


def cut_in_two(more, before, after):
    """`more` without what an #if brings that is cut in two, one part in the caller and one in the helper: the same condition as a line of
    the old text, its #else and its #endif. A condition that the old text does not have stays, and so does every #define. Nothing goes
    if the new text has more #if lines with nothing behind them."""
    ifs = [k for k in more if re.match(r"#\s*(?:if|ifdef|ifndef)\b", k)]
    had = directives(before)
    empty = [len(re.findall(r"(?m)^[ \t]*#[ \t]*(?:if|ifdef|ifndef|else|elif)\b.*\n(?=\s*#[ \t]*(?:else|elif|endif)\b)", cppscan.blank(t))) for t in (before, after)]
    if empty[1] > empty[0] or not ifs or any(k not in had for k in ifs) or sum(n for k, n in more.items() if re.match(r"#\s*endif\b", k)) != sum(more[k] for k in ifs):
        return more
    return collections.Counter({k: n for k, n in more.items() if k not in ifs and not re.match(r"#\s*(?:else|endif)\b", k)})


# A field that runs no code when the struct is made or copied: numbers, vectors, pointers and references. RwRGBA is four uint8 with nothing
# around them (rwbase.h); CRGBA has constructors, so it is not here.
FIELD = re.compile(r"(?:[cC]onst\s+)?(?:(?:(?:unsigned|signed)\s+)?(?:bool|bool8|char|short|int|long|float|double|u?int(?:8|16|32|64)|RwBool|RwReal|RwInt32|RwUInt32|RwRGBA|CVector|CVector2D|unsigned)"
                   r"(?:\s+\w+(?:\s*,\s*\w+)*|\s*[*&]+\s*\w+)|\w+\s*[*&]+\s*\w+)(?:\[\w+\])*")
SIZES = True  # rule M, the owner's decision of 1 January 2027: a field may be a `size_t`
if SIZES:
    FIELD = re.compile(FIELD.pattern.replace("|RwBool|", "|size_t|RwBool|", 1))
STRUCT = re.compile(r"(?m)^struct\s+(\w+)\s*\{([^{}]*)\}\s*;[ \t]*\n?")


def without_plain_structs(before, after, elsewhere, enum=lambda name: False):
    """The text after a step without the new structs that only store: they make no code. `elsewhere`:
    is this name used in another file? Two structs of one name in a program get mixed up. `enum`: is
    this the name of an enum? Such a field is a number too."""
    import taken
    text = cppscan.blank(after)
    for m in reversed(list(STRUCT.finditer(text))):
        fields = [" ".join(x.split()) for x in m.group(2).split(";")]
        number = lambda x: re.fullmatch(r"(?:const\s+)?\w+\s+\w+", x) and enum(x.split()[-2])  # noqa: E731
        if fields.pop() or not fields or not all(FIELD.fullmatch(x) or number(x) for x in fields):
            continue
        if re.search(r"\b%s\b" % m.group(1), before) or elsewhere(m.group(1)):
            continue
        start, end = taken.with_its_if(text, m.start(), m.end())
        after = after[:start] + "\n" * after[start:end].count("\n") + after[end:]
    # with one constructor that only stores: its code is that of its calls, which logic.py reads with packed.py
    import packed
    text = cppscan.blank(after)
    for m in reversed(list(re.finditer(r"(?m)^struct\s+(\w+)\s*\{", text))):
        end = re.match(r"\s*;[ \t]*\n?", text[packed.fields.closing(text, m.end() - 1) + 1:])
        it = packed.struct(after, m)
        if not end or not it or it[1] is None or not all(FIELD.fullmatch("%s %s" % f) for f in it[0]) or re.search(r"\b%s\b" % m.group(1), before) or elsewhere(m.group(1)):
            continue
        stop = packed.fields.closing(text, m.end() - 1) + 1 + end.end()
        start, stop = taken.with_its_if(text, m.start(), stop)
        after = after[:start] + "\n" * after[start:stop].count("\n") + after[stop:]
    return after


def used_elsewhere(name, f, tip, base=None):
    """Is this new struct used in another file in a way that is more than handing over arguments (only_hands_over())?"""
    names = guard.git("grep", "-l", "-w", "-e", name, *([tip] if tip else []) + ["--", "src"]) or ""
    files = [n.split(":", 1)[-1] for n in names.split()]
    if all(n == f for n in files):
        return False
    if not base or re.search(r"\b%s\b" % re.escape(name), library_words()) or guard.git("grep", "-l", "-w", "-e", name, base, "--", "src"):
        return True  # a name that is there already, of whatever kind: some file could take the one for the other
    return not only_hands_over(name, {n: show(tip, n) if tip else clean(splits.text_of(n, None)) for n in sorted(set(files) | {f})})


@functools.lru_cache(None)
def library_words():
    """All words of the libraries' headers"""
    import machine
    words = set()
    for at, _, names in os.walk(os.path.join(machine.REPO, "vendor")):
        for n in names:
            if n.lower().endswith((".h", ".hpp", ".inl", ".inc")):
                with open(os.path.join(at, n), encoding="utf-8", errors="replace") as fh:
                    words.update(re.findall(r"[A-Za-z_]\w*", fh.read()))
    return " ".join(sorted(words))


def only_hands_over(name, texts):
    """Is this struct defined once in {file: text}, and is it otherwise only the parameter of a function that reads single fields
    of it or hands it on, and what a call writes there and then?"""
    import packed
    word, defined = re.compile(r"\b%s\b" % re.escape(name)), 0
    for text in texts.values():
        seen = cppscan.blank(text or "")
        if any(word.search(l) for l in re.findall(r"(?m)^[ \t]*#(?:.*\\\n)*.*$", seen)):
            return False
        own = [(s, s + len(g.text)) for g in splits.functions(seen) for s in [seen.find(g.text)]]
        for m in word.finditer(seen):
            left, right = seen[:m.start()].rstrip(), seen[m.end():].lstrip()
            inside = [(s, e) for s, e in own if s <= m.start() < e]
            if re.search(r"\bstruct$", left):
                if right[:1] == "{":
                    defined += 1
                elif right[:1] != ";":
                    return False
                continue
            if any(d.start() < m.start() < packed.fields.closing(seen, d.end() - 1) for d in re.finditer(r"\bstruct\s+%s\s*\{" % re.escape(name), seen)):
                continue  # its constructor: without_plain_structs() has looked at it
            if re.match(r"[({]", right) and re.search(r"[(,]$", left) and inside and "{" in seen[inside[0][0]:m.start()]:
                if re.search(r"\b(?:sizeof|decltype|alignof|offsetof)\s*\($", left):
                    return False
                continue  # what a call writes
            p = re.match(r"(?:&\s*)?(\w+)?\s*[,)]", right)
            if not p or not re.search(r"[(,]\s*(?:const)?$", left) or p.group(0).startswith("&") and not left.endswith("const") or re.search(r"\bsizeof\s*\($", left):
                return False
            if not inside or "{" in seen[inside[0][0]:m.start()]:
                if inside:
                    return False  # a cast, or a function's type
                continue  # a prototype
            if p.group(1):
                body = seen[seen.index("{", m.start()):inside[0][1]]
                for u in re.finditer(r"(?<![\w.>])%s\b" % re.escape(p.group(1)), body):
                    before, after = body[:u.start()].rstrip(), body[u.end():].lstrip()
                    if after[:1] == "." and not re.search(r"(?:^|[^&])&$", before):
                        continue
                    call = re.search(r"\b(\w+)\s*\((?:[^;{}()]|\([^;{}()]*\))*$", before)
                    if not re.search(r"[(,]$", before) or after[:1] not in (",", ")") or not call or call.group(1) in ("sizeof", "memcpy", "memcmp", "memset", "memmove", "if", "while", "switch", "for"):
                        return False
    return defined == 1


@functools.lru_cache(None)
def is_enum(name, base):
    """Does the code before the step declare this enum? git on a Mac knows no `\\s` and no `\\b` in a pattern: test_patterns.py"""
    return bool(guard.git("grep", "-l", "-E", "-e", r"^[[:space:]]*enum[[:space:]]+%s([^[:alnum:]_]|$)" % name, base, "--", "src"))


def outside(before, after):
    """A changed line outside functions that is more than a declaration, or None. A field of a struct
    and a global variable are more: their type and order decide what the code does."""
    import identical

    def data(text):
        inside = {n for f in cppscan.functions(text) for n in range(f.start, f.end + 1)}
        lines = [(n, " ".join(l.split())) for n, l in identical.one_line_each(cppscan.blank(text).split("\n"), inside)]
        return [(n, l) for n, l in lines if l.endswith(";") and "(" not in l and not re.match(r"extern\b|using\b|(class|struct|enum|union) \w+;", l)]
    return identical.first_change(identical.outside(before), identical.outside(after)) or identical.first_change(data(before), data(after))


ELSE = re.compile(r"[{}\s]*else[{}\s]*$")


def both_ways(lines, runs, n):
    """Are the code lines around an `else` executed? `lines`: {line: text} of the function."""
    before, after = [k for k in lines if k < n], [k for k in lines if k > n]
    return bool(before and after and runs(max(before)) and runs(min(after)))


def under(text, old=None):
    """{statement or condition, one line without white space: how often it stands under which #ifs}. `old`: the text
    before the step. A function that it does not have is also under the #ifs that all of its calls are under."""
    out, stack, rows = collections.defaultdict(collections.Counter), [], []
    for n, l in enumerate(cppscan.blank(text, True).split("\n"), 1):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", l)
        if not m:
            t = re.sub(r"\s+", "", l).lstrip("}{")
            if "(" in t or "=" in t:
                rows.append((n, t, frozenset(cppscan.branch(s) for s in stack)))
            continue
        kind, what = m.group(1), re.sub(r"\s*([^\w\s])\s*", r"\1", " ".join(m.group(2).split()))
        if kind in ("elif", "else", "endif") and stack:
            if kind == "endif":
                stack.pop()
            else:
                stack[-1] = stack[-1] + [("%s %s" % (kind, what)).strip()]
        elif kind in ("if", "ifdef", "ifndef"):
            stack.append(["%s %s" % (kind, what)])
    had, more = {f.name for f in splits.functions(old)} if old is not None else None, {}
    for f in splits.functions(text) if had is not None else ():
        if f.name not in had:
            call = re.compile(r"\b%s\(" % re.escape(f.name.split("::")[-1]))
            calls = [s for n, t, s in rows if not f.start <= n <= f.end and call.search(t)]
            more.update({n: frozenset.intersection(*calls) for n in range(f.start, f.end + 1) if calls})
    for n, t, s in rows:
        out[t][s | more.get(n, frozenset())] += 1
    return out


def other_ifs(before, after):
    """A statement that stands under other #ifs than before the step, or "". This build may not tell, others would."""
    a, b = under(before), under(after, before)
    for t in a:
        if t in b and a[t] != b[t] and sum(a[t].values()) == sum(b[t].values()):  # otherwise it was rewritten, too
            return t
    return ""


def around(text, runs, n):
    """The runs that execute the code lines on both sides of an `#ifdef` or `#endif` in line `n` that has moved: nothing can execute
    the line itself. A branch that is switched off has none."""
    lines = next((code_lines(f) for f in splits.functions(text) if f.start <= n <= f.end), {})
    before, after = [k for k in lines if k < n], [k for k in lines if k > n]
    return frozenset(runs(max(before))) & frozenset(runs(min(after))) if before and after else frozenset()


WEAK = os.path.join(guard.REPO, "docs", "refactoring", "weak-lines.csv")
PROVEN = os.path.join(guard.REPO, "docs", "refactoring", "weak-proofs.csv")  # step,line,proof: what else shows that this step keeps this line
ON_THE_LIST = "a run executes it but did not notice a planted fault in it (weak-lines.csv: %s)"


@functools.lru_cache(None)
def weak_lines():
    """[(row, the file that its file was first split off from, the functions that all files from there had at the row's
    commit)] of the lines that runs execute without noticing a fault in them. A row whose fault another run did notice
    (`shown_by`) no longer counts."""
    if not os.path.exists(WEAK):
        return ()
    with open(WEAK, encoding="utf-8", newline="") as f:
        rows = [r for r in csv.DictReader(f) if not r["shown_by"]]
    had = {}
    for r in rows:
        first = family(r["file"], r["commit"])
        if (r["commit"], first) not in had:
            files = [first] + [f for f in splits.load(r["commit"]) if family(f, r["commit"]) == first]
            had[r["commit"], first] = frozenset(f.name for g in files for f in splits.functions(show(r["commit"], g) or ""))
    return tuple((r, family(r["file"], r["commit"]), had[r["commit"], family(r["file"], r["commit"])]) for r in rows)


@functools.lru_cache(None)
def proofs():
    if not os.path.exists(PROVEN):
        return ()
    with open(PROVEN, encoding="utf-8", newline="") as f:
        return tuple((r["step"], weak_key(r["line"])) for r in csv.DictReader(f) if len(r["step"]) == 40 and (r["proof"] or "").strip())


def weak_key(line):
    """A line as the list knows it: also without the object whose address is the number of a lamp, `(uintptr)this + 1`."""
    return plain(re.sub(r"\(\s*uintptr\s*\)\s*\w+", "(uintptr)self", cppscan.blank(line, True))).strip("{}")


def spaced(text):
    return " ".join(cppscan.blank(text, True).split())


def spot(source, n):
    """(function, words of line n, the conditions around it from the outside in, each with the side it is on), or None"""
    f = next((f for f in splits.functions(source) if f.start <= n <= f.end), None)
    try:
        node, around_it = Parser(f.text, f.start).body() if f else None, []
    except (Unreadable, ValueError, IndexError):
        return None
    while node and node.parts:
        k = next((k for k, x in enumerate(node.parts) if min(y.first for y in x.walk()) <= n <= max(y.last for y in x.walk())), None)
        if k is None:
            break
        if node.kind != "block":
            around_it.append((node.kind, " ".join(node.text.split()), k))
        elif any(x.kind == "label" and x.text in ("case", "default") for x in node.parts):
            return None  # the case is not in the conditions
        node = node.parts[k]
    if not node or node.kind != "simple" or not node.first == n == node.last:
        return None
    return f.name, spaced(source.split("\n")[n - 1]), tuple(around_it)


@functools.lru_cache(None)
def look_alikes(file, commit, function, line, which):
    """The places in the listed function whose lines look like the listed one, the `which`-th with these words, but are not it."""
    source = clean(show(commit, file) or "")
    f = [f for f in splits.functions(source) if f.name == function]
    if len(f) != 1:
        return frozenset()
    rows, key = source.split("\n"), weak_key(line)
    alike = [n for n in range(f[0].start, f[0].end + 1) if weak_key(rows[n - 1].strip()) == key]
    same = [n for n in alike if spaced(rows[n - 1]) == spaced(line)]
    listed = spot(source, same[which - 1]) if 0 < which <= len(same) else None
    return frozenset(x for x in (spot(source, n) for n in alike) if x and x != listed) if listed else frozenset()


def on_the_list(f, function, text, tip=None, at=None):
    """Why this line has no evidence although a run executes it, or "". It is found by its text, in the function of the
    list or in one that is newer than the list: a helper that got the line, also in a file that was split off. The
    same text elsewhere in the function counts, too: which of them it was cannot be told once lines have moved. Only
    where the list says which one it is (`which`) and the line `at` = (source, number) is certainly another one, with
    the words and all conditions around it as in the listed version, does it not count."""
    code = cppscan.blank(text.lstrip(OFF), True).strip()
    line = weak_key(code)
    if not line or (tip, line) in proofs():
        return ""
    m = re.match(r"\}?\s*(?:else\s+)?if\s*(\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\))(?=.*\w)|\}?\s*else\b(?!\s*if\b)", code)
    lines = {line, weak_key(code[m.end():].strip())} if m else {line}  # a condition and its statement on one line
    for r, first, had in weak_lines():
        if weak_key(r["line"]) in lines and (function == r["function"] or function not in had) and family(f, tip) == first:
            if at and r.get("which") and (f, function) == (r["file"], r["function"]) and spot(*at) in look_alikes(r["file"], r["commit"], r["function"], r["line"], int(r["which"])):
                continue
            return ON_THE_LIST % r["reason"]
    return ""


@functools.lru_cache(None)
def family(f, tip):
    """The file that `f` was first split off from."""
    try:
        return splits.root(f, tip)
    except (splits.Unmatched, OSError):
        return f


def declared(text, name):
    """How often the function's text declares the variable, its parameters included."""
    return len(re.findall(r"(?<![\w.>])(?!(?:return|else|delete|new|goto|case|throw)\b)[A-Za-z_][\w:<>]*(?:\s*[*&]+\s*|\s+)(?:\w+\s*(?:\[[^\]]*\]\s*)*,\s*[*&]*\s*)*%s\s*(?=[=;,()\[])" % name, text))


def place(text, at):
    """How many loops are around this position?"""
    return len(copies.loops(text, at))


def free_declaration(names, f, n, theirs, runs, compiled):
    """Why a declaration without a value in line `n` of function `f` needs a run, or "". `theirs`:
    the changed functions of the other version, or None if the line is a removed one. `compiled`:
    does the compiler make code for it?"""
    text = cppscan.blank(f.text)
    lines, at = code_lines(f), sum(len(l) + 1 for l in text.split("\n")[:n - f.start])
    for v in names:
        if declared(text, v) != 1:
            return "`%s` is declared several times" % v
        use = copies.use(v)
        if any(use.search(t) and k != n and not runs(k) for k, t in lines.items() if k > f.start):
            return "not all lines with `%s` are executed" % v
        if theirs is None:
            continue
        others = [(g, cppscan.blank(g.text)) for g in theirs]
        if any(use.search(t[t.find("{"):]) and not declared(t, v) for _, t in others):
            return "`%s` was another variable" % v
        same = [t for g, t in others if g.name == f.name and declared(t, v) == 1]
        old = re.search(r"[\w>][\s*]+(?:\w+\s*,\s*[*]*\s*)*%s\s*[;,\[]" % v, same[0]) if same else None
        if not old or place(same[0], old.start()) != place(text, at):
            end = text.find(";", at) + 1
            if copies.reads(copies.onwards(text, end, len(text)), v):
                return "`%s` may be read before it is set" % v
    return "the compiler makes code for it" if compiled() else ""


def cannot_run(f, before, after, now, then, gone, new, roots):
    """The lines of `gone` and `new` that nothing can execute and that are fine without. `now`,
    `then`: {line: Known} before and after; `roots`: () -> (compiler, folder before, folder after)."""
    out = set()
    fs, gs = splits.functions(before), splits.functions(after)
    mine = [x for x in fs if not any(x.name == y.name and x.text == y.text for y in gs)]
    for lines, functions, state, theirs, side in ((gone, fs, now, None, 1), (new, gs, then, mine, 2)):
        runs = lambda k, state=state: state.get(k, NOTHING).runs  # noqa: E731
        for l in lines:
            if l.runs:
                continue
            g = next((g for g in functions if g.start <= l.line <= g.end), None)
            text, names = l.text.lstrip(OFF), unset.variables(l.text.lstrip(OFF))
            if g and ELSE.match(text):
                if both_ways(code_lines(g), runs, l.line):
                    out.add(l)
            elif g and names:
                def compiled(side=side, n=l.line):
                    found = roots()
                    return not found or not unset.idle(found[0], found[side], f, n)
                if not free_declaration(names, g, l.line, theirs, runs, compiled):
                    out.add(l)
    return out


def only_seemed_unset(cc, old, new, f, before, after, tip, whole):
    """Did the compiler warn of this function before the step, and no longer after it, only because it sees more now? If
    the function says the same at every place (the caller has to ask logic.py that) and the new one certainly sets
    each variable before it reads it, then so did the old one. The warning proves this only if nobody else gets at the
    variable: with its address or a reference to it handed over, the compiler no longer warns, set or not."""
    import logic
    name = before.name
    if name in unset.KNOWN or name in unset.functions(cc, new, f):
        return False
    return all(not logic.newly_handled(before, after, v, f, tip, whole) for v in unset.warned(cc, old, f).get(name, [None]) if v) and bool(unset.warned(cc, old, f).get(name))


def reads_unset(f, before, after, roots, every=True, tip=None, same=lambda: False, put_back=False):
    """[why] for the changed functions that may read a variable before it is set and do not keep
    their compiled code. `same`: does logic.py find both versions of the step the same? `put_back`: the
    code has to be the same with the new function put back, so variables that a person has checked are fine."""
    fs, gs = splits.functions(before), splits.functions(after)
    kept = {(x.name, x.text) for x in fs} & {(x.name, x.text) for x in gs}
    changed = {x.name for x in fs + gs if (x.name, x.text) not in kept}
    found = roots() if changed else None
    if not found:
        return []
    cc, old, new = found
    odd = dict(unset.functions(cc, new, f))
    odd.update(unset.functions(cc, old, f))
    odd = {k: v for k, v in odd.items() if k in changed and (every or k in unset.KNOWN)}
    if not odd:
        return []
    alone = lambda k, gs: [x for x in gs if x.name == k] if sum(x.name == k for x in gs) == 1 else []  # noqa: E731
    fine = {k for k in odd if alone(k, fs) and alone(k, gs) and only_seemed_unset(cc, old, new, f, alone(k, fs)[0], alone(k, gs)[0], tip, (before, after))}
    if fine and same():
        odd = {k: v for k, v in odd.items() if k not in fine}
    if put_back:
        odd = {k: v for k, v in odd.items() if not unset.checked(cc, old, new, f, k, fs, gs)}
    elif odd:
        odd = {k: v for k, v in odd.items() if not unset.checked_lines(cc, old, new, f, k, fs, gs, tip)}
    if not odd:
        return []
    a, b = (unset.code_of(cc, root, f) for root in (old, new))
    return ["%s %s: %s, so it needs identical code" % (f, k, why) for k, why in sorted(odd.items()) if not a.get(k) or a.get(k) != b.get(k)]


def folders(base, tip):
    """A function for (compiler, folder of `base`, folder of `tip`), or None where there is no build to ask."""
    @functools.lru_cache(None)
    def roots():
        import identical
        import machine
        try:
            cc = unset.compiler()
        except (RuntimeError, OSError):
            return None
        return cc, identical.snapshot(base), identical.snapshot(tip) if tip else machine.REPO
    return roots


def fewer_gotos(before, after):
    """"goto x" for a jump that a step turns into something else, or "". Recipe E allows that only with
    identical code: runs that execute a line do not show where a jump that was not taken would go."""
    old, new = [re.findall(r"\bgoto\s+\w+", cppscan.blank(t or "")) for t in (before, after)]
    left = collections.Counter(old) - collections.Counter(new)
    return sorted(left or old)[0] if len(new) < len(old) else ""


def other_logic(files, base, tip):
    """What logic.py can't show to be the same. It doesn't follow arguments that a struct holds now, but argmap.py does: it compares every
    word of all changed files with the arguments back in their places, which is more. A step that packs none is refused there."""
    import argmap
    import logic
    odd = logic.check(files, base, tip)
    return odd if odd and argmap.check(files, base, tip)[0] else []


def check(files, base="HEAD", tip=None, every_unset=True, executed=True, put_back=None, away=False, followed=(), branches=False, twins=False):
    """-> (problems, [Line] changed or removed, [Line] added). No problems: runs execute every line.
    `every_unset`: refuse also functions that read an unset variable only according to a warning.
    `executed`: False leaves out what putback.py answers in another way: do runs execute the lines, and is the logic the same?
    `away`: ask the same questions of a file that is empty in the played build, for a caller that compiles it with its own switch.
    `followed`: new structs with an #if inside, whose fields own.py has compared in every setting; structif.py says which lines they bring.
    `branches`: own.py, or for Recipe E logic.py, has compared the step in every way to choose the #if lines, so an #if may be cut in two (cut_in_two).
    `twins`: logic.py has compared a step of Recipe D so, and one of two equal helpers may go (everybranch.without_twins).
    `put_back`: will the code be shown to be the same with the new function put back? Not for unproven.py, which leaves out the same questions."""
    import argmap
    import callorder
    import everybranch
    import identical
    import members
    import leftout
    import unused
    problems, gone, new = leftout.of(files, base, tip) + unused.of(files, base, tip) if executed and not away else [], [], []
    base = guard.git("rev-parse", base).strip()
    whole = [f for f in files if f.endswith((".cpp", ".h"))]
    every_text = functools.lru_cache(None)(lambda: {f: (show(base, f), clean(splits.text_of(f, tip))) for f in whole} if 1 < len(whole) < 20 else {})
    try:
        files = members.without(files, base, tip)
    except members.Refused as e:
        problems.append(str(e))
    roots = folders(base, tip)
    headers = functools.lru_cache(None)(lambda: {f: t.replace("\r\n", "\n") for f, t in callorder.src_texts(tip).items() if f.endswith(".h")})

    @functools.lru_cache(None)
    def same():
        import logic
        return not logic.check(files, base, tip)
    for f in files:
        before, after = show(base, f), clean(splits.text_of(f, tip))
        if not before or not after:
            problems.append("%s is new or gone" % f)
            continue
        if identical.other_home(f, tip) and not away:
            problems.append("%s is empty in the played build: only identical code counts" % f)
            continue
        try:
            plain = wrapped.without(before, after) if f.endswith((".cpp", ".c")) else after
            why = wrapped.compare(*(roots() + (f, (before, after)))) if plain != after and roots() else ""
            if why and (wrapped.excused(tip) if tip else wrapped.excused_now(files, base)):
                why = ""
        except wrapped.Refused as e:
            plain, why = after, str(e)
        if followed:
            import structif
            plain = structif.without(plain, followed, before)
        if why:
            problems.append("%s, a helper inside an #if: %s" % (f, why))
        seen = without_plain_structs(before, plain, lambda name, f=f: used_elsewhere(name, f, tip, base), lambda name: is_enum(name, base))
        try:
            if f.endswith(".cpp") and enums.found(seen) and roots():
                seen = enums.hoisted(before, seen, enums.reader(roots()[0], roots()[1], f))
        except enums.Refused as e:
            problems.append("%s, %s" % (f, e))
        jump = fewer_gotos(before, after)
        if jump:
            problems.append("%s: `%s` became something else, so it needs identical code" % (f, " ".join(jump.split())))
        seen, plain = (argmap.without_struct_include(f, before, t, every_text(), headers) for t in (seen, plain))
        odd = outside(before, seen)
        if odd and twins and everybranch.COPIES and f.endswith(".cpp"):  # the #if of a copy that is gone
            odd = outside(everybranch.without_copies(before, after), seen)
        if odd:
            problems.append("%s:%d is outside functions and no plain declaration: %s" % ((f,) + tuple(odd)))
        more = directives(plain) - directives(before)
        more = cut_in_two(more, before, plain) if branches else more
        if more:
            problems.append("%s has a new preprocessor line: %s" % (f, sorted(more)[0]))
        odd = other_ifs(*everybranch.without_twins(before, after) if twins and f.endswith(".cpp") else (before, after))
        if odd:
            problems.append("%s: a line stands under other #ifs than before: %s" % (f, odd[:70]))
        now = state(f, base)
        here = []
        for n, x, text in reach.changed_in_functions(before, after):
            r = now.get(n, NOTHING).runs
            if not r and re.match(r"\s*#\s*(?:if|ifdef|ifndef|endif)\b", text):
                r = around(before, lambda k, now=now: now.get(k, NOTHING).runs, n)
            here.append(Line(f, n, x.name, r, "" if r else "no run is known to execute it", text))
        then, added = carry(f, before, after, now, None, {g: t for g, t in every_text().items() if g != f})
        fine = cannot_run(f, before, after, now, then, here, added, roots)
        for lines, out, source in ((here, gone, before), (added, new, after)):
            for l in lines:
                why = on_the_list(f, l.function, l.text, tip, (source, l.line)) if executed and l.runs else ""
                if l not in fine:
                    out.append(l._replace(runs=frozenset(), why=why) if why else l)
        if executed and fine and len(fine) == len(here) + len(added):
            problems.append("%s: nothing changed that a run can execute, so it needs identical code" % f)
        if not executed or all(l.runs for l in gone + new):  # it takes a few seconds to compile
            if unset.has_rule(tip) and roots():
                problems += unset.handed_over(*(roots() + (f,)))
            problems += reads_unset(f, before, after, roots, every_unset, tip, same, put_back=not executed if put_back is None else put_back)
    for l in gone + new:
        if executed and not l.runs:
            problems.append("%s:%d %s: %s: %s" % (l.file, l.line, l.function, l.why, l.text[:70]))
    if executed and not problems and gone + new:  # executed is not enough: it also has to say the same
        import logic
        if not logic.was_read(tip):
            problems += ["the logic is not certainly the same: " + d for d in other_logic(whole, base, tip)]
    return problems, gone, new


def rests_on_it(message):
    return ("\n" + EVIDENCE) in message


def few_noticed(files, functions):
    """"4 of 24 faults noticed in F" for functions whose tests notice few faults, or ""."""
    results = ready.measure()
    for f in files:
        for name in functions:
            n, k, _ = ready.score([results.get(splits.root(f), {}).get(name, collections.Counter())])
            if n >= ready.AT_LEAST and k / n < FEW:
                return "%d of %d faults noticed in %s" % (k, n, name)
    return ""


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        files = guard.git("diff", "--name-only", c + "^", c, "--", "src").split() if c else guard.changed_files()
        problems, gone, new = check(files, *((c + "^", c) if c else ()))
        bad += bool(problems)
        print("%s%d changed and %d added lines: %s" % (c + " " if c else "", len(gone), len(new), "runs execute all" if not problems else "%d not" % len(problems)))
        for p in problems[:200 if not c else 6]:
            print("  " + p)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
