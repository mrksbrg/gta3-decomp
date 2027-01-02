#!/usr/bin/env python
"""familystruct.py [COMMIT]   Recipe FF, One Struct for a Family of Functions. IT IS OFF (ON): it waits for the owner.

Recipe A gives the arguments of ONE function a struct. A virtual function, and the functions whose addresses stand in a table, can only change all
together: they are called in one way. Here they do, in one step. What is asked:

  * the step adds one struct of plain fields, `struct Name { int line; int field; };`, and nothing else in the program has this name
  * with the struct written out again, each file is the old one, word for word: `const Name &p` is read as `int line, int field`, `p.line` in that
    function as `line`, and `{ a, b }` in a call through the family as `a, b`. So no value, no type and no order can change unnoticed
  * the values in the brackets of a call are names and constants, so it does not matter in which order they are read. They make a new object that
    nothing else knows, so the reference to it is as good as the copies were
  * the family is complete: functions of a table are `static`, or the classes of a virtual function are named as a base in no other file

Whatever this tool cannot read, it refuses."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import splits  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "FF"
ON = False  # the owner's decision is still to come
PLAIN = {"int", "int8", "int16", "int32", "uint8", "uint16", "uint32", "float", "bool", "bool8", "char", "short"}
VALUE = re.compile(r"(?:- )?(?:[A-Za-z_]\w*(?: (?:\.|->|::) [A-Za-z_]\w*)*|\d[\w.]*)$")


def tokens(text):
    """All tokens, the #-lines as one each"""
    out = []
    for part in re.split(r"(?m)^([ \t]*#(?:.*\\\n)*.*)$", cppscan.blank((text or "").replace("\r\n", "\n"), True)):
        out += [" ".join(part.split())] if part.lstrip().startswith("#") else split(part)
    return out


def struct_that_comes(old, new):
    """(its name, [(type, field)])"""
    had = {t[i + 1] for t in old for i, w in enumerate(t) if w in ("struct", "class")}
    found = []
    for t in new:
        for i, w in enumerate(t):
            if w == "struct" and t[i + 1] not in had and t[i + 2] == "{":
                end = closing(t, i + 2)
                inside = t[i + 3:end]
                if len(inside) % 3 or t[end + 1] != ";" or any(inside[k] not in PLAIN or inside[k + 2] != ";" for k in range(0, len(inside), 3)):
                    raise Refused("the struct %s has more than plain fields" % t[i + 1])
                found.append((t[i + 1], [(inside[k], inside[k + 1]) for k in range(0, len(inside), 3)]))
    if len(found) != 1 or len(found[0][1]) < 2:
        raise Refused("the step has to add one struct with two or more fields, and adds %d" % len(found))
    return found[0]


def opener(t, i):
    """The bracket that t[i] stands in"""
    depth = 0
    for k in range(i - 1, -1, -1):
        if t[k] in (")", "]", "}"):
            depth += 1
        elif t[k] in ("(", "[", "{"):
            if not depth:
                return t[k]
            depth -= 1
    return ""


def written_out(t, name, fields):
    """(the tokens without the struct, [the functions or types that take it], the number of calls)"""
    out, i, family, calls = [], 0, [], 0
    inside = None  # (the parameter, where its function ends)
    flat = [w for k, n in fields for w in (k, n, ",")][:-1]
    while i < len(t):
        if inside and i > inside[1]:
            inside = None
        w = t[i]
        if w == "struct" and t[i + 1] == name:
            i = closing(t, i + 2) + 2
            continue
        if t[i:i + 2] == ["const", name]:
            if t[i + 2] != "&" or inside:
                raise Refused("%s is taken in another way than as `const %s &`" % (name, name))
            p = t[i + 3]
            k = i  # back to the bracket of this head
            while t[k] != "(":
                k -= 1
            end = closing(t, k)
            if t[i + 4] not in (",", ")") or t[end + 1] not in ("{", ";", "="):
                raise Refused("a head that can't be read: " + " ".join(t[k - 1:end + 2]))
            family.append(" ".join(t[max(0, k - 3):k]))
            if t[end + 1] == "{":
                inside = (p, closing(t, end + 1))
                used = set(t[end + 1:inside[1]]) & {n for _, n in fields}
                for n in used:  # a field's name by itself in the body would be taken for the old argument
                    if any(t[m] == n and t[m - 1] not in (".", "->") for m in range(end + 1, inside[1])):
                        raise Refused("%s stands in the body of %s, too" % (n, family[-1]))
            out += flat
            i += 4
            continue
        if w == name:
            raise Refused("%s is used for more than an argument: %s" % (name, " ".join(t[max(0, i - 3):i + 4])))
        if inside and w == inside[0] and t[i - 1] not in (".", "->", "::"):
            if t[i + 1] != "." or t[i + 2] not in [n for _, n in fields]:
                raise Refused("%s is used as a whole" % w)
            if t[i + 3] in ("=", "++", "--") or re.match(r"[-+*/|&^%]=$", t[i + 3]):
                raise Refused("%s.%s changes" % (w, t[i + 2]))
            out.append(t[i + 2])
            i += 3
            continue
        if w == "{" and t[i - 1] in ("(", ",") and opener(t, i) == "(":
            end = closing(t, i)
            values, now, depth = [], [], 0
            for x in t[i + 1:end] + [","]:
                depth += (x in "([{") - (x in ")]}") if len(x) == 1 else 0
                if x == "," and not depth:
                    values.append(now)
                    now = []
                else:
                    now.append(x)
            if len(values) == len(fields) and t[end + 1] in (",", ")") and all(VALUE.match(" ".join(v)) for v in values):
                calls += 1
                out += [x for v in values for x in v + [","]][:-1]
                i = end + 1
                continue
        out.append(w)
        i += 1
    return out, family, calls


def complete(family, both, tip, grep):
    """Is every function of the family in these files?"""
    classes = set()
    for t in (tokens(ab[1]) for ab in both.values()):
        here = None
        for i, w in enumerate(t):
            if w in ("class", "struct") and i + 2 < len(t) and t[i + 2] in ("{", ":"):
                here = t[i + 1]
            elif i + 1 < len(t) and w == "virtual":
                if here:
                    classes.add(here)
        grown = True
        while grown:  # and the classes that come from them
            grown = False
            for i, w in enumerate(t):
                if w == "class" and t[i + 2:i + 4] == [":", "public"] and t[i + 4] in classes and t[i + 1] not in classes:
                    classes.add(t[i + 1])
                    grown = True
    for c in sorted(classes):
        for f, text in grep(c, tip).items():
            if f not in both and re.search(r"\b(?:public|protected|private)\s+%s\b" % re.escape(c), cppscan.blank(text)):
                raise Refused("%s is a base in %s, which does not change" % (c, f))
    return sorted(classes)


def compare(both, tip=None, grep=splits.grep, taken=splits.name_is_taken):
    if not all(a and b for a, b in both.values()):
        raise Refused("a file comes or goes")
    old, new = {f: tokens(a) for f, (a, b) in both.items()}, {f: tokens(b) for f, (a, b) in both.items()}
    name, fields = struct_that_comes(list(old.values()), list(new.values()))
    why = taken([name], sorted(both), tip)
    if why:
        raise Refused(why)
    family, calls = [], 0
    for f in sorted(both):
        t, heads, n = written_out(new[f], name, fields)
        shorts = {h.split()[-1] for h in heads} | {h.split()[-2] for h in heads if h.split()[-1] == ")"}
        flat = [w for k, v in fields for w in (k, v, ",")][:-1]
        for i, w in enumerate(new[f]):  # a head that kept the old arguments is a function outside of the family
            if w == "(" and new[f][i - 1] in shorts and any(new[f][k:k + len(flat)] == flat for k in range(i, closing(new[f], i))):
                raise Refused("%s: a head of %s keeps the old arguments" % (f, new[f][i - 1]))
        if t != old[f]:
            k = next((i for i, (x, y) in enumerate(zip(t, old[f])) if x != y), min(len(t), len(old[f])))
            raise Refused("%s: with the struct written out it is not the old file: `%s` was `%s`" % (f, " ".join(t[max(0, k - 4):k + 4]), " ".join(old[f][max(0, k - 4):k + 4])))
        family += heads
        calls += n
    if not calls or len(family) < 3:
        raise Refused("%d heads and %d calls: no family" % (len(family), calls))
    classes = complete(family, both, tip, grep)
    if not classes:
        loose = [h for h in family if "::" in h]
        text = "\n".join(cppscan.blank(b) for _, b in both.values())
        if loose or not re.search(r"\btypedef\b[^;]*\bconst %s &" % name, text):
            raise Refused("neither a virtual function nor the functions of a table")
        for g in (g for _, b in both.values() for g in cppscan.functions(b.replace("\r\n", "\n"))):
            if re.search(r"\bconst %s &" % name, g.text.split("{")[0]) and not re.match(r"\s*static\b", g.text):
                raise Refused("%s is not static: another file could call it" % g.name)
    return name, family, calls


def check(both, tip=None, grep=splits.grep, taken=splits.name_is_taken):
    """[(file, problem or "", what was compared)]"""
    try:
        name, family, calls = compare(both, tip, grep, taken)
    except (Refused, ValueError, IndexError) as e:
        return [(sorted(both)[0] if both else "the step", str(e) if isinstance(e, Refused) else "can't be read: %r" % e, "")]
    return [(sorted(both)[0], "", "%d heads and %d calls with %s: written out, every file is the old one word for word" % (len(family), calls, name))]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)}, tip)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
