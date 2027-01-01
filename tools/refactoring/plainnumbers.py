#!/usr/bin/env python
"""How far is a file from losing the finding "Primitive Obsession"?

    python tools/refactoring/plainnumbers.py src/core/A.cpp ...

The scoring tool counts the parameters with a built-in type (`int`, `float`, `bool`, `char`, also as a pointer or a reference). The game's own names
for numbers, `int32` or `uint8`, do not count, nor does a parameter without a name. Measured with made-up files on 2027-01-01: the finding is there
if a file has 7 functions or more, 11 such parameters or more, and they are more than 30 % of all. For 981 files of the game this gives the tool's
own answer 971 times; for nine of the other ten it says "flagged" where the tool does not. `score.py` has the last word.

This is a guide for choosing helpers whose values belong together (Recipes A and V). Turning an `int` into an `int32` would silence the finding too,
and make nothing better: no step may do that.
"""
import re
import sys

FUNCTIONS, NUMBERS, SHARE = 7, 11, 0.3
BUILT_IN = re.compile(r"(const\s+)?(unsigned\s+|signed\s+)?(int|float|bool|char|double|short|long|unsigned|wchar_t)\b[\s*&]*\w")
HEAD = re.compile(r"(?m)^\s*(?:[\w:<>]+[\s*&]+)*([\w:~]+)\s*\(([^){};]*)\)\s*(?:const)?\s*(?::[^{;]*)?\{")


def functions(text):
    """[(name, built-in parameters, all parameters, the parameters as written)]"""
    text = re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)
    out = []
    for m in HEAD.finditer(text):
        if m.group(1) in ("if", "for", "while", "switch", "else", "return", "catch"):
            continue
        given = [p.split("=")[0].strip() for p in m.group(2).split(",") if p.strip() not in ("", "void")]
        out.append((m.group(1), sum(bool(BUILT_IN.match(p)) for p in given), len(given), ", ".join(" ".join(p.split()) for p in given)))
    return out


def flagged(found):
    numbers, every = sum(f[1] for f in found), sum(f[2] for f in found)
    return len(found) >= FUNCTIONS and numbers >= NUMBERS and numbers > SHARE * every


def report(name, found):
    numbers, every = sum(f[1] for f in found), sum(f[2] for f in found)
    lines = ["%s: %d functions, %d of %d parameters are plain numbers: %s" % (name, len(found), numbers, every, "flagged" if flagged(found) else "not flagged")]
    return lines + ["  %d of %d  %s(%s)" % (f[1], f[2], f[0], f[3]) for f in sorted(found, key=lambda f: -f[1]) if f[1] > 1]


if __name__ == "__main__":
    if not sys.argv[1:]:
        sys.exit(__doc__)
    for path in sys.argv[1:]:
        with open(path, encoding="latin-1") as h:
            print("\n".join(report(path, functions(h.read()))))
