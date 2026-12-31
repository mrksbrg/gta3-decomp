#!/usr/bin/env python
"""Writes out the `goto`s that end a case of a switch, for Recipe L. On since 31 December 2026 by the owner's decision (rowtable.GOTOS).

    case A:
        x = 1;                      case A:
        goto Shared;                    x = 1;
    case B:                 is          y = 5;
        x = 2;                          break;
    Shared:                         case B:
        y = 5;                          x = 2;
        break;                          y = 5;
                                        break;

The jump is replaced by the plain statements between its label and the `break;` or `return;` behind them, which is what the
program does. rowtable.py then compares the table with that. One of the variables of HOLDS that was just set to a constant may be
read as the constant: `x = SFX_A; y = Length(x);` is `y = Length(SFX_A);`, as long as only assignments stand between them.

Refused: a label outside the switch of the `goto` or inside a block, a `goto` inside a block, code between the `goto` and the next
case, anything but plain statements behind the label (no `if`, no loop, no second jump, no declaration, no #if line)."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
from commandtable import Refused  # noqa: E402

PLAIN = re.compile(r"(?:\w+(?:(?:\.|->|::)\w+)*|\w+(?:(?:\.|->|::)\w+)*\[\w+\]) = [^;{}]+;$|(?:\w+(?:\.|->|::))*\w+\([^;{}]*\);$")
HOLDS = {"m_sQueueSample.m_nSampleIndex"}  # each holds every constant that it is given (32 bits), and no other name leads to it: read on 31 December 2026
JUMP = re.compile(r"\bgoto\b")


def lines_of(function):
    return function.text.split("\n"), [l.rstrip() for l in cppscan.blank(function.text).split("\n")]


def depths(bare):
    """How deep each line begins inside brackets"""
    out, n = [], 0
    for l in bare:
        out.append(n - (1 if l.strip().startswith("}") else 0))
        n += l.count("{") - l.count("}")
    return out


def home(bare, depth, i):
    """The line of the innermost bracket that is open at line i"""
    j = i - 1
    while j >= 0 and not (depth[j] < depth[i] and bare[j].count("{") > bare[j].count("}")):
        j -= 1
    return j


def is_switch(bare, j):
    """Does the bracket in line j open a switch?"""
    if bare[j].strip() == "{":
        j -= 1
    return bool(re.match(r"\s*switch\b", bare[j]))


def labels(bare):
    out = {}
    for i, l in enumerate(bare):
        m = re.match(r"\s*(\w+)\s*:(?!:)\s*(.*)$", l)
        if m and m.group(1) not in ("default", "public", "private", "protected"):
            if m.group(2):
                raise Refused("code in the line of the label " + m.group(1))
            if m.group(1) in out:
                raise Refused("the label %s twice" % m.group(1))
            out[m.group(1)] = i
    return out


def behind(full, bare, i):
    """The lines from the label in line i to the end of its case"""
    out, j = [], i + 1
    while True:
        l = bare[j].strip()
        if l in ("break;", "return;"):
            return out + [full[j]]
        if l and (not PLAIN.match(l) or re.match(r"(return|delete|throw|goto|new)\b", l)):
            raise Refused("no plain statement behind the label: " + l)
        if l:
            out.append(full[j])
        j += 1


def constants_read(lines):
    """The lines, with a value that was just set to a constant read as that constant"""
    out, known = [], {}
    for l in lines:
        m = re.match(r"(\s*)([\w.]+(?:->\w+)*) = ([^;=]+);(\s*(?://.*)?)$", l)
        if not m:
            known = {}
            out.append(l)
            continue
        right = m.group(3)
        for name, value in known.items():
            right = re.sub(r"(?<=[(\s,])%s(?=[),\s])" % re.escape(name), value, " " + right + " ")[1:-1]
        out.append("%s%s = %s;%s" % (m.group(1), m.group(2), right, m.group(4)))
        known.pop(m.group(2), None)
        if "(" in right:  # the call may set anything
            known = {}
        elif m.group(2) in HOLDS and re.match(r"[A-Z][A-Z0-9_]*$", right):
            known[m.group(2)] = right
    return out


def without_jumps(function):
    full, bare = lines_of(function)
    depth, at, out = depths(bare), labels(bare), []
    for i, l in enumerate(bare):
        if not JUMP.search(l):
            continue
        m = re.match(r"\s*goto (\w+);$", l)
        if not m or m.group(1) not in at:
            raise Refused("a goto that can't be read: " + l.strip())
        here, there = home(bare, depth, i), home(bare, depth, at[m.group(1)])
        if here < 0 or here != there or not is_switch(bare, here):
            raise Refused("the goto and its label %s do not both stand in the cases of one switch" % m.group(1))
        n = next(j for j in range(i + 1, len(bare)) if bare[j].strip())
        if not re.match(r"\s*(case\b|default\s*:|\})", bare[n]):
            raise Refused("code stands behind the goto: " + bare[n].strip())
        out.append((i, behind(full, bare, at[m.group(1)])))
    for i, part in out:
        full[i] = "\n".join(part)
    return "\n".join(constants_read("\n".join(l for i, l in enumerate(full) if i not in at.values()).split("\n")))


def written_out(old, new):
    """The old text without the jumps of those functions that have none in the new one"""
    left = {f.name for f in cppscan.functions(new) if JUMP.search(cppscan.blank(f.text))}
    for f in reversed(cppscan.functions(old)):
        if JUMP.search(cppscan.blank(f.text)) and f.name not in left:
            i = old.index(f.text)
            if old.count(f.text) != 1:
                raise Refused("the function %s twice" % f.name)
            old = old[:i] + without_jumps(f) + old[i + len(f.text):]
    return old
