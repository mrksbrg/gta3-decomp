#!/usr/bin/env python
"""deadblock.py [COMMIT]   Recipe GG, A Block That No Path Reaches. IT IS OFF (ON): it waits for the owner.

    if(...){ ...; if(!ok){ ...; return false; } }else{ ...; if(!ok){ ...; return false; } }
    Close(file);
    if(!ok){ ... }          <- this can go: each way to it has just asked the same and left

What is asked:
  * the step takes away one `if(!v){ ... }` without an else, at the top level of one function, and changes nothing else in the program
  * `v` is a `bool` of the function itself, and no reference, pointer or macro ever gets hold of it: nobody writes it but `v = ...;`
  * the last statement at the top level in front of it that names `v` is an `if ... else ...` whose every arm ends in `if(!v){ ... return ...; }`
  * there is no #if, label, goto or loop around or between these places

Whatever this tool cannot read, it refuses."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "GG"
ON = False  # the owner's decision is still to come
SHARP = "__sharp__"


def tokens(text):
    """The tokens of a function, each #-line as one"""
    out = []
    for l in cppscan.blank(text, True).split("\n"):
        out += [SHARP] if l.lstrip().startswith("#") else split(l)
    return out


def statements(t):
    """[the tokens of each statement] of the inside of a block"""
    out, i = [], 0

    def one(i):
        if t[i] == SHARP:
            return i + 1
        if t[i] == "{":
            return closing(t, i) + 1
        if t[i] in ("if", "for", "while", "switch"):
            i = one(closing(t, i + 1) + 1)
            return one(i + 1) if t[i:i + 1] == ["else"] else i
        if t[i] in ("do", "case", "default", "goto") or t[i + 1:i + 2] == [":"]:
            raise Refused("a loop or a label that can't be read: " + " ".join(t[i:i + 4]))
        depth = 0
        while t[i] != ";" or depth:
            depth += (t[i] in "([{") - (t[i] in ")]}") if len(t[i]) == 1 else 0
            if t[i] == SHARP:
                raise Refused("an #if in the middle of a statement")
            i += 1
        return i + 1
    while i < len(t):
        k = one(i)
        out.append(t[i:k])
        i = k
    return out


def asks(s, v):
    """Is the statement `if(!v){ ... return ...; }` without an else?"""
    if s[:5] != ["if", "(", "!", v, ")"] or SHARP in s:
        return False
    inner = s[5:]
    if inner[0] == "{":
        if closing(inner, 0) != len(inner) - 1:
            return False
        last = statements(inner[1:-1])
        return bool(last) and last[-1][0] == "return"
    return inner[0] == "return"


def arms(s):
    """[the inside of each arm] of an `if ... else ...`, or Refused"""
    out = []
    while True:
        k = closing(s, 1) + 1
        if s[0] != "if" or s[k] != "{":
            raise Refused("the question in front of the block has an arm without brackets")
        end = closing(s, k)
        out.append(s[k + 1:end])
        if s[end + 1:end + 2] != ["else"]:
            raise Refused("the question in front of the block has no last else")
        s = s[end + 2:]
        if s[0] == "{":
            if closing(s, 0) != len(s) - 1:
                raise Refused("an else that can't be read")
            return out + [s[1:-1]]


def plain_use(t, i):
    """Is t[i] the variable in `v = ...;`, `if(v)`, `if(!v)` or `return v;`?"""
    if t[i + 1] == "=":
        return t[i - 1] in (";", "{", "}", SHARP)
    k = i - 1 if t[i - 1] == "!" else i
    return t[k - 1] == "return" and t[i + 1] == ";" or t[k - 2:k] == ["if", "("] and t[i + 1] == ")"


def function(old, new):
    a, b = tokens(old), tokens(new)
    k, m = a.index("{"), b.index("{")
    if a[:k] != b[:m]:
        raise Refused("the head has changed")
    was, now = statements(a[k + 1:-1]), statements(b[m + 1:-1])
    gone = next((i for i, s in enumerate(was) if i >= len(now) or now[i] != s), None)
    if gone is None or was[:gone] + was[gone + 1:] != now:
        raise Refused("more than one statement at the top level has changed")
    block = was[gone]
    if block[:3] != ["if", "(", "!"] or block[4:5] != [")"]:
        raise Refused("the block that goes is no `if(!v){ ... }`")
    v = block[3]
    if not asks(block, v):
        raise Refused("the block that goes has an else, an #if, or does not end with a return")
    if sum(s in (["bool", v, ";"], ["bool", v] + s[2:]) and s[:2] == ["bool", v] for s in was) != 1:
        raise Refused("%s is no bool of the function itself" % v)
    for i, w in enumerate(a):
        if w == v and a[i - 1] != "bool" and not plain_use(a, i):
            raise Refused("%s stands in another place than `if(!v)`, `if(v)`, `return v;` and `v = ...;`: %s" % (v, " ".join(a[max(0, i - 3):i + 3])))
    at = next((i for i in range(gone - 1, -1, -1) if v in was[i]), None)
    if at is None or was[at][0] != "if" or [SHARP] in was[at + 1:gone]:
        raise Refused("no question for %s in front of the block, or an #if between them" % v)
    depth = 0
    for l in cppscan.blank(old).split("\n"):
        d = re.match(r"\s*#\s*(\w+)", l)
        depth += {"if": 1, "ifdef": 1, "ifndef": 1, "endif": -1}.get(d.group(1), 0) if d else 0
        if depth and re.match(r"\s*if\s*\(\s*!\s*%s\s*\)" % re.escape(v), l):
            raise Refused("a question for %s stands under an #if" % v)
    for arm in arms(was[at]):
        inside = statements(arm)
        if not inside or not asks(inside[-1], v):
            raise Refused("an arm in front of the block does not end with `if(!%s){ ... return ...; }`" % v)
    return v


def compare(both):
    if len(both) != 1:
        raise Refused("one file at a time")
    (f, (a, b)), = both.items()
    a, b = (a or "").replace("\r\n", "\n"), (b or "").replace("\r\n", "\n")
    old, new = cppscan.functions(a), cppscan.functions(b)
    pairs = [(x, y) for x, y in zip(old, new) if x.text != y.text]
    if len(old) != len(new) or len(pairs) != 1:
        raise Refused("one function has to change, and it alone")
    x, y = pairs[0]
    if a.split("\n")[:x.start - 1] != b.split("\n")[:y.start - 1] or a.split("\n")[x.end:] != b.split("\n")[y.end:]:
        raise Refused("something outside the function has changed")
    if re.search(r"(?m)^\s*#\s*define\b|\\$", x.text):
        raise Refused("the function has a #define")
    return f, x.name, function(x.text, y.text)


def check(both, tip=None):
    """[(file, problem or "", what was compared)]"""
    try:
        f, name, v = compare(both)
    except (Refused, ValueError, IndexError) as e:
        return [(sorted(both)[0] if both else "the step", str(e) if isinstance(e, Refused) else "can't be read: %r" % e, "")]
    return [(f, "", "%s: each way to the block that went has just asked for %s and left" % (name, v))]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)}, tip)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
