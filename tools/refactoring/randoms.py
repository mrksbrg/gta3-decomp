#!/usr/bin/env python
"""Finds functions where a change elsewhere can alter the order of random numbers.

    python tools/refactoring/randoms.py src/renderer/Weather.cpp    # list its expressions

C++ does not say which of two calls in one expression, such as
`(GetRandomNumberInRange(a, b) + x) * GetRandomNumberInRange(c, d)`, or which function
argument, is evaluated first. The compiler decides, and may decide otherwise when the code
around it changes or moves: on 2026-12-23 the rain changed after two textually identical
loops of CWeather::AddRain were merged, because it had compiled them in different orders.
So a step that changes a function with such an expression is replayed at once.

An expression here is a statement with two or more calls of the random generator, over any
number of lines, also through functions of the same file that call it.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402

CALL = r"(?:\w*GetRandom\w*|my_?rand|rand)"


def closing(text, i):
    """The position after the bracket that closes the one before i."""
    depth = 1
    while i < len(text) and depth:
        depth += {"(": 1, ")": -1}.get(text[i], 0)
        i += 1
    return i


def unordered(statement, call):
    """How many calls have another beside them. An argument is always evaluated before the
    function it is passed to runs, so f(random()) has a fixed order even if f draws too."""
    spans = [(m.start(), closing(statement, m.end())) for m in call.finditer(statement)]
    return sum(1 for a in spans if any(a[1] <= b[0] or b[1] <= a[0] for b in spans))


def statements(text):
    """(line within text, statement) with comments, strings and directives blanked."""
    text = re.sub(r"(?m)^[ \t]*#.*$", "", cppscan.blank(text.replace("\r\n", "\n")))
    ends = {m.end() for m in re.finditer(r"[;{}]", text)} | {len(text)}
    for m in re.finditer(r"\b(?:if|while|for|switch)\s*\(", text):  # a condition is done before what follows
        ends.add(closing(text, m.end()))
    at = 0
    for end in sorted(ends):
        s = text[at:end]
        yield text.count("\n", 0, at + len(s) - len(s.lstrip())) + 1, s
        at = end


def body(function):
    i = function.text.find("{")
    return function.text[i:] if i >= 0 else ""


def find(text, names=None):
    """[(function, line, number of calls, expression)] of a file, or of the named functions."""
    fs = cppscan.functions(text.replace("\r\n", "\n"))
    direct = re.compile(r"\b%s\s*\(" % CALL)
    local = {f.name.split("::")[-1] for f in fs if direct.search(cppscan.blank(body(f)))}
    call = re.compile(r"(?<![\w~])(?:%s)\s*\(" % "|".join([CALL] + sorted(map(re.escape, local))))
    out = []
    for f in fs:
        if names is None or f.name in names:
            skip = f.text[:f.text.find("{")].count("\n")
            for line, s in statements(body(f)):
                n = unordered(s, call)
                if n > 1:
                    out.append((f.name, f.start + skip + line - 1, n, re.sub(r"\s+", " ", s).strip()))
    return out


def in_change(before, after):
    """The same for the functions, old and new, that a change touches."""
    names, _ = cppscan.changed_functions(before, after)
    return find(before, set(names)) + find(after, set(names))


def main():
    for path in sys.argv[1:]:
        with open(path, "rb") as f:
            for name, line, n, s in find(f.read().decode("utf-8", "replace")):
                print("%s:%d %s, %d calls: %s" % (path, line, name, n, s[:110]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
