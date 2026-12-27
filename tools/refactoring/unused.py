"""Removing a local variable that nothing uses.

It cleans up after a helper has moved out, and the score need not rise for it. The compiled code has to stay the same: step.py asks the
compiler, or on a Mac promises that a Windows computer will, and a round undoes the step if the code differs. Neither
replayed lines nor "not proven" are enough here.

The name may not occur anywhere else in the function, whatever the #ifs say: a variable that the played build does not use may be used
with another setting. The type is a plain number, truth value or pointer, and the value contains no call and changes
nothing. A class may have a constructor that does something, so it stays.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402

PLAIN = r"(?:(?:const|unsigned|signed)\s+)*(?:u?int(?:8|16|32|64)?|u?intptr|bool8?|float|double|char|wchar|short|long|size_t|Rw(?:U?Int(?:8|16|32)|Real|Bool))"
ONE = re.compile(r"^\s*(?:%s\s*\**|(?:const\s+)?(?:struct\s+)?\w+\s*\*+)\s*(\w+)\s*(?:=([^;]*))?;\s*$" % PLAIN)
SAID = "takes out a variable that nothing uses, so it needs equal machine code"


def removed(before, after):
    """[(function, variable)] if the change does nothing but this, otherwise []"""
    import splits
    old, new = [(t or "").replace("\r\n", "\n").split("\n") for t in (before, after)]
    code = cppscan.blank("\n".join(old)).split("\n")
    gone, j = [], 0
    for i, l in enumerate(old):
        if j < len(new) and l == new[j]:
            j += 1
        else:
            gone.append(i + 1)
    if j != len(new) or not gone:
        return []
    functions, out = splits.functions("\n".join(old)), []
    for n in gone:
        if not old[n - 1].strip():
            continue
        f, m = next((f for f in functions if f.start < n < f.end), None), ONE.match(code[n - 1])
        if not f or not m or m.group(1) in ("return", "delete") or re.search(r"\(|\{|\+\+|--|(?<![=!<>])=(?!=)", m.group(2) or ""):
            return []
        if len(re.findall(r"\b%s\b" % re.escape(m.group(1)), "\n".join(code[f.start - 1:f.end]))) != 1:
            return []
        out.append((f.name, m.group(1)))
    return out


def of(files, base="HEAD", tip=None):
    """["src/a.cpp F: `x` ..."] if the step does nothing but take such variables out, otherwise []"""
    import replayed
    import splits
    out = []
    for f in files:
        found = removed(replayed.show(base, f), splits.text_of(f, tip)) if f.endswith(".cpp") else []
        if not found:
            return []
        out += ["%s %s: `%s` %s" % (f, name, x, SAID) for name, x in found]
    return out
