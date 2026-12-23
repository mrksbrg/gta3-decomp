#!/usr/bin/env python
"""Do the harness runs execute every line of code that a step changes or adds?

    python tools/refactoring/replayed.py [COMMIT...]      # default: the working tree against HEAD

This is the evidence "replayed lines" (PLAYBOOK.md): where runs execute every line, all of them
passing is enough, and the compiled code may differ. One line that no run executes, or of which
that is not known, and the step needs identical code.

Changed and removed lines are looked up in the coverage map. The map belongs to an older version
(tested.SOURCE), so the lines are followed from there through every commit since, one by one. It
knows nothing about added lines, those of new helper functions for example. For them it has to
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
  - a branch that leaves the block (a guard clause) is executed in a run that reaches its
    condition but never the statement after it
  - a helper is executed when its call is, and the other way around

Nothing else counts. `SWITCH` turns this kind of evidence off for all machines.
"""

import collections
import difflib
import functools
import re
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import reach  # noqa: E402
import ready  # noqa: E402
import splits  # noqa: E402
import tested  # noqa: E402

SWITCH = True
EVIDENCE = "Evidence: replayed lines"  # in the commit message
OFF = "\x01"
FEW = 0.25  # of the planted faults noticed: such a function gets a closer look

Line = collections.namedtuple("Line", "file line function runs why text")
Known = collections.namedtuple("Known", "runs exact")  # exact: no other run executes the line
NOTHING = Known(frozenset(), False)


# ---------------------------------------------------------------------------
# the statements of a function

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
        return self.statement()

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


def code_lines(function):
    """{line: text} of a function's lines that hold code. Those between #if and #endif start with
    OFF, so that they are never taken for a line outside: the build may leave them out."""
    out, depth = {}, 0
    for i, l in enumerate(cppscan.blank(function.text, True).split("\n")):
        l = l.strip()
        if l.startswith("#"):
            depth += bool(re.match(r"#\s*if", l)) - bool(re.match(r"#\s*endif", l))
        elif re.search(r"\w", l) and l != "else":
            out[function.start + i] = (OFF if depth else "") + l
    return out


DECLARATION = re.compile(r"(?:(?:static|const|unsigned|struct)\s+)*[A-Za-z_][\w:<>]*(?:\s*[*&]+\s*|\s+)[A-Za-z_]\w*(?:\[[^\]]*\])?\s*(?:[=;,(]|$)")
SHORT = re.compile(r"&&|\|\||\?")


def says_nothing(line):
    """May this line be executed less often than before, when it moves? A declaration, a jump, a condition."""
    return bool(DECLARATION.match(line) or re.match(r"(return|break|continue|goto|case|default|else|if|for|while|switch|do|[&|?:})])", line.lstrip("}{ ")))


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
                    out[b[j + k]] = Known(was.runs, was.exact and n_new[y[j + k]] == n_old[y[j + k]])
        elif op == "replace" and i2 - i == j2 - j == 1 and OFF not in old[a[i]] + new[b[j]] and 0 < i and i2 < len(a) and 0 < j and j2 < len(b) \
                and bool(reach.JUMPS.search(old[a[i]])) == bool(reach.JUMPS.search(new[b[j]])):
            out[b[j]] = Known(state.get(a[i], NOTHING).runs, False)
    return out


def settle(trees, known, calls):
    """Spreads what is known about lines over the statements, until nothing changes. `trees`:
    {function: its block}, `known`: {line: Known}, `calls`: {helper: [(Node, certain)]}."""
    nodes = [n for t in trees.values() for n in t.walk()]
    claims = {}
    for n in nodes:
        some = [known[l] for l in range(n.first, n.last + 1) if l in known]
        if some and n.kind not in ("block", "off"):
            if SHORT.search(n.text):  # the first line is reached first; what is behind it, perhaps not
                some = [known[n.first]] if n.first in known and n.first != n.last else []
        if some and n.kind not in ("block", "off"):
            claims[id(n)] = set.intersection(*[set(k.runs) for k in some])
            if n.first == n.last and some[0].exact:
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


def carry(rel, before, after, state):
    """-> ({line of `after`: Known}, [Line] of the added lines). `state`: {line of `before`: Known}."""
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
    now = {g.name for g in gs}
    was = {}
    for f in fs:
        if f.name not in now or any(g.name == f.name for g in changed):
            was.update(code_lines(f))
    known, trees, problems, kept, mine = {}, {}, {}, set(), {}
    for g in changed:
        mine.update(code_lines(g))
    known.update(match(was, mine, state))
    for g in changed:
        here = code_lines(g)
        if count[g.name] == 1 and g.name in old:
            theirs = code_lines(old[g.name])
            a, b = sorted(theirs), sorted(here)
            for i, j, n in difflib.SequenceMatcher(None, [theirs[k] for k in a], [here[k] for k in b], autojunk=False).get_matching_blocks():
                kept.update(b[j:j + n])
            known.update(match(theirs, here, state))
        try:
            trees[g.name] = Parser(g.text, g.start).body()
        except (Unreadable, ValueError, StopIteration, IndexError) as e:
            problems[g.name] = "its statements cannot be read (%s)" % e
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
    settle(trees, known, calls)
    by_line = {}
    for tree in trees.values():
        for n in tree.walk():
            if n.kind not in ("block", "off"):
                whole = n.runs
                if SHORT.search(n.text):  # the head is reached, but is all of it evaluated?
                    whole = n.parts[0].runs if n.kind == "if" and not re.search(r"\|\||\?|!\s*\(", n.text) else set()
                for l in range(n.first, n.last + 1):
                    here = whole | (known[l].runs if whole is not n.runs and l in known else set())
                    by_line[l] = by_line[l] & here if l in by_line else set(here)
    new = []
    for g in changed:
        for n, t in sorted(code_lines(g).items()):
            if n <= heads[g.name] and not re.search(r"\{.*\w", t):  # its head: executed when it is entered
                r = trees[g.name].runs if g.name in trees else known.get(n, NOTHING).runs
            else:
                r = by_line[n] if n in by_line else known.get(n, NOTHING).runs
            r, t = frozenset(r), t.lstrip(OFF)
            out[n] = Known(r, n in known and known[n].exact and known[n].runs == r)
            if n not in kept:
                new.append(Line(rel, n, g.name, r, "" if r else problems.get(g.name, "it is not certain that a run executes it"), t))
    return out, new


# ---------------------------------------------------------------------------
# the history of a file since the coverage map

def clean(text):
    return (text or "").replace("\r\n", "\n")


@functools.lru_cache(None)
def show(commit, rel):
    return clean(guard.git("show", "%s:%s" % (commit, rel)))


@functools.lru_cache(None)
def coverage():
    import covmap
    return covmap.load()["files"], reach.load()


def measured(rel):
    """The state of a file at tested.SOURCE, as the runs recorded it."""
    source = show(tested.SOURCE, rel)
    rows = source.split("\n")
    for f in splits.functions(source):
        rows[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
    cov, regions = coverage()
    here = {n: n for n in range(1, len(rows) + 1)}
    found = reach.look(rel, source, "\n".join(rows), source, cov.get(rel, {}), regions.get(rel, {}), here)
    return {l.line: Known(frozenset(l.runs), l.why != "not in this build") for l in found}


@functools.lru_cache(None)
def history(rel, start, tip):
    return tuple((guard.git("log", "--reverse", "--topo-order", "--format=%H", "%s..%s" % (start, tip), "--", rel) or "").split())


@functools.lru_cache(None)
def state(rel, tip):
    """{line of `rel` at `tip`: Known}."""
    row = splits.load(tip).get(rel)
    if row and not show(tested.SOURCE, rel):
        commits = history(rel, tested.SOURCE, tip)
        if not commits:
            raise splits.Unmatched("%s has no commit" % rel)
        before, text = show(row["before"], row["original"]), show(commits[0], rel)
        now, _ = carry(rel, before, text, state(row["original"], row["before"]))
        commits = commits[1:]
    else:
        text, now, commits = show(tested.SOURCE, rel), measured(rel), history(rel, tested.SOURCE, tip)
    for c in commits:
        after = show(c, rel)
        if after != text:
            now, _ = carry(rel, text, after, now)
            text = after
    if text != show(tip, rel):
        now, _ = carry(rel, text, show(tip, rel), now)
    return now


def outside(before, after):
    """A changed line outside functions that is more than a declaration, or None."""
    import identical
    return identical.first_change(identical.outside(before), identical.outside(after))


def check(files, base="HEAD", tip=None):
    """-> (problems, [Line] changed or removed, [Line] added). No problems: runs execute every line."""
    problems, gone, new = [], [], []
    base = guard.git("rev-parse", base).strip()
    for f in files:
        before, after = show(base, f), clean(splits.text_of(f, tip))
        if not before or not after:
            problems.append("%s is new or gone" % f)
            continue
        odd = outside(before, after)
        if odd:
            problems.append("%s:%d is outside functions and no plain declaration: %s" % ((f,) + tuple(odd)))
        now = state(f, base)
        for n, x, text in reach.changed_in_functions(before, after):
            r = now.get(n, NOTHING).runs
            gone.append(Line(f, n, x.name, r, "" if r else "no run is known to execute it", text))
        new += carry(f, before, after, now)[1]
    for l in gone + new:
        if not l.runs:
            problems.append("%s:%d %s: %s: %s" % (l.file, l.line, l.function, l.why, l.text[:70]))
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
