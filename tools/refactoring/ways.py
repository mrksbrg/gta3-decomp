#!/usr/bin/env python
"""Which way did a condition go? Evidence for the jump of a new guard clause (replayed.py).

A step turns `if(a){ ... }` into `if(!a) continue; ...`. The jump has no old line, so nothing says that a
run executes it. But the coverage build also counted, for every single condition, how often it was true
and how often false. The jump is executed in the runs where the old condition was false, if

  - the logic of old and new is the same (logic.py): replayed.py asks here only then
  - the condition stands once in the old function and once in the new one, apart from a `!` in front, or
    `!=` for `==`. `a < b` and `a >= b` are two different conditions here
  - the guard is one single condition, or several with only `||` between them once a `!` in front of the
    brackets is resolved: then one that was true is enough. With `&&` the counts do not say whether all of
    them were true at the same time, so that is no evidence. Splitting it into two guards is.

The counts belong to the newer coverage map and are in covbranches-newer.json.gz. They are followed from there
through every commit since: as long as the function does not change, or changes by a step of the same logic.
A condition that moves into a helper function is lost.
"""

import functools
import gzip
import json
import os
import re

import cppscan
import guard

FILE = os.path.join(guard.REPO, "docs", "refactoring", "covbranches-newer.json.gz")
BEFORE = FILE.replace("-newer", "-before")  # of the map before that one, see replayed.start_of()
SPLIT = re.compile(r"&&|\|\|")


def bare(text):
    """Without white space, `this->` and brackets around everything."""
    text = re.sub(r"\bthis\s*->\s*", "", text)
    text = re.sub(r"\s+", " ", text).strip()
    text = re.sub(r" ?([^\w ]) ?", r"\1", text)
    while text.startswith("(") and closing(text, 0) == len(text) - 1:
        text = text[1:-1]
    return text


def closing(text, i):
    depth = 0
    for k in range(i, len(text)):
        depth += (text[k] in "([{") - (text[k] in ")]}")
        if not depth:
            return k
    return -1


def outer(text, op):
    """The parts of `text` between the operators `op` outside brackets."""
    parts, depth, last, i = [], 0, 0, 0
    while i < len(text):
        depth += (text[i] in "([{") - (text[i] in ")]}")
        if not depth and text.startswith(op, i):
            parts.append(text[last:i])
            i += len(op)
            last = i
        else:
            i += 1
    return parts + [text[last:]]


def single(text):
    """(the condition without a `!` in front and with `==` for `!=`, is it the other way around?)"""
    text, turned = bare(text), False
    while text.startswith("!") and not text.startswith("!="):
        rest = text[1:]
        if rest.startswith("(") and closing(rest, 0) == len(rest) - 1 or re.fullmatch(r"[\w:.>\-]*\w(?:[(\[].*[)\]])?", rest) and (
                not re.search(r"[(\[]", rest) or closing(rest, re.search(r"[(\[]", rest).start()) == len(rest) - 1):
            text, turned = bare(rest), not turned
        else:
            break
    parts = outer(text, "!=")
    if len(parts) == 2 and all(p and not re.search(r"==|&&|\|\||\?|(?<![<>\-])[<>](?![<>])|=", re.sub(r"\(.*?\)|->", "", p)) for p in parts):
        text, turned = "==".join(parts), not turned
    return text, turned


def anyone(text, turned=False):
    """[(condition, turned)] of which one true one makes the whole condition true, or None if that is not enough."""
    text = bare(text)
    if "?" in text:
        return None
    if not SPLIT.search(text):
        name, other = single(text)
        return [(name, turned != other)]
    if text.startswith("!(") and closing(text, 1) == len(text) - 1:
        return anyone(text[2:-1], not turned)
    parts = outer(text, "||")
    if len(parts) == 1:
        parts, needs = outer(text, "&&"), not turned  # not(a && b) is not a || not b
    else:
        needs = turned
    if needs or len(parts) == 1:
        return None
    found = [anyone(p, turned) for p in parts]
    return None if None in found else sum(found, [])


@functools.lru_cache(None)
def load(commit):
    """{file: {function: [[places], {run: mask}]}}, or nothing if the counts belong to another version."""
    for path in (FILE, BEFORE):
        if os.path.exists(path):
            data = json.load(gzip.open(path, "rt", encoding="utf-8"))
            if data["commit"] == commit:
                return data["files"]
    return {}


def cut(rows, place):
    a, x, b, y = place
    if a == b:
        return rows[a - 1][x - 1:y - 1]
    return "\n".join([rows[a - 1][x - 1:]] + rows[a:b - 1] + [rows[b - 1][:y - 1]])


def measured(source, functions, without=()):
    """{first line of a condition: ((condition, runs where it was true, runs where it was false), ...)}. `functions`: load()[file].
    `source`: its text, tabs as the compiler counts them: one column each."""
    rows, out = cppscan.blank(source, True).split("\n"), {}
    for places, runs in functions.values():
        for i, place in enumerate(places):
            if place[2] > len(rows):
                return {}
            text, turned = single(cut(rows, place))
            way = [frozenset(r for r, m in runs.items() if r not in without and int(m, 16) >> 2 * i + k & 1) for k in (0, 1)]
            if turned:
                way.reverse()
            if text and "\x01" not in text and not SPLIT.search(text):
                out[place[0]] = out.get(place[0], ()) + ((text, way[0], way[1]),)
    return out


def stands(function, text):
    """The lines, counted from 0, where `text` stands as a whole condition or value, but not where it is just
    an argument of a call. One that goes on over several lines is not found."""
    sides = [text] + (["!=".join(outer(text, "=="))] if len(outer(text, "==")) == 2 else [])
    whole = re.compile("(?:^|(?<=[(!&|?:;=,{}]))(?:%s)(?=[)&|?:;,]|$)" % "|".join(re.escape(re.sub(r"\s+", "", t)) for t in sides))
    argument = lambda row, m: re.search(r"[\w,]\($|,$", row[:m.start()]) and re.match(r"[),]|$", row[m.end():])  # noqa: E731
    out = []
    for i, row in enumerate(cppscan.blank(function.text, True).split("\n")):
        row = re.sub(r"\s+", "", re.sub(r"\bthis\s*->", "", re.sub(r"\b(if|while|for|switch|return|else|case)\b", ";", row)))
        out += [i for m in whole.finditer(row) if not argument(row, m)]
    return out


def once(old, new, state):
    """{condition: (true, false)} for those that stand once in the function before and once after. `state`: {line: Known}"""
    known, often = {}, {}
    for n in range(old.start, old.end + 1):
        for text, yes, no in getattr(state.get(n), "ways", ()):
            known[text], often[text] = (yes, no), often.get(text, 0) + 1
    return {t: w for t, w in known.items() if often[t] == 1 and len(stands(old, t)) == len(stands(new, t)) == 1}


def carried(new, known):
    """{line: ways} for a changed function."""
    out = {}
    for text, (yes, no) in known.items():
        n = new.start + stands(new, text)[0]
        out[n] = out.get(n, ()) + ((text, yes, no),)
    return out


def jumps(tree, known):
    """{line of a jump: the runs that execute it} for the guard clauses in the statements `tree`."""
    out = {}
    for n in tree.walk():
        if n.kind != "if" or len(n.parts) != 1:
            continue
        inner = n.parts[0].parts if n.parts[0].kind == "block" else n.parts
        if len(inner) != 1 or inner[0].kind != "simple" or not inner[0].ends_away() or inner[0].first <= n.last or inner[0].first != inner[0].last:
            continue
        head = re.match(r"if\s*(\(.*\))\s*$", n.text, re.S)
        parts = anyone(head.group(1)) if head else None
        if parts and all(name in known for name, _ in parts):
            runs = frozenset().union(*[known[name][1 if turned else 0] for name, turned in parts])
            if runs:
                out[inner[0].first] = runs
    return out
