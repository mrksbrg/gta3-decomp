#!/usr/bin/env python
"""vectorform.py [COMMIT]   Recipe EE, The Form with the Vector Holds the Code. IT IS OFF (ON): it waits for the owner.

A function has two forms of one name: one takes loose numbers and holds the code, and one in the header takes a vector and hands its parts on.
The step turns this round, so that the code stands in the form with the vector. No call changes. What is asked:

  * every function that changes in the .cpp file is such a function. In its new body each `v.x`, `v.y`, `v.z` is read as the old number, and `v`
    by itself as `CVector(x, y, z)`. Then old and new body are the same, word for word
  * the header loses two lines for it, `F(float, float, float, rest);` and `F(CVector v, rest) { return F(v.x, v.y, v.z, rest); }`, and gets
    two: `F(vector, rest);` and `F(float x, float y, float z, rest) { return F(CVector(x, y, z), rest); }`. Where there was no form
    with a vector, only the first line goes. Nothing else changes anywhere
  * the numbers were copies. A `const CVector &` is none, so nothing may be written in the body before the vector was read for the last time, but
    variables of the body itself. With a vector by value there is no such question
  * a call between two reads of a `const CVector &` is named, and somebody reads whether it could write the vector

Whatever this tool cannot read, it refuses."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "EE"
ON = False  # the owner's decision is still to come
PARTS = ("x", "y", "z")


def parameters(t):
    """[(the words of the type, the name)] of the tokens between the brackets of a head; a default value is refused"""
    out, now, depth = [], [], 0
    for w in t + [","]:
        depth += (w in "([{<") - (w in ")]}>") if len(w) == 1 else 0
        if w == "," and not depth:
            if now == ["void"] or not now:
                now = []
                continue
            if "=" in now or not re.match(r"[A-Za-z_]\w*$", now[-1]) or len(now) < 2:
                raise Refused("a parameter that can't be read: " + " ".join(now))
            out.append((tuple(now[:-1]), now[-1]))
            now = []
        else:
            now.append(w)
    return out


def head_and_body(text):
    t = split(cppscan.blank(text, True))
    a = t.index("(")
    b = closing(t, a)
    if t[b + 1:b + 2] != ["{"]:
        raise Refused("a head that can't be read: " + " ".join(t[:b + 2]))
    return t[:a], parameters(t[a + 1:b]), t[b + 1:]


def is_vector(kind):
    """"value", "reference" or "" """
    return {("CVector",): "value", ("const", "CVector"): "value", ("const", "CVector", "&"): "reference"}.get(tuple(kind), "")


def groups(old, new):
    """[(the name of the vector, its type, the three numbers)], if the new parameters are the old ones with a vector for three floats each time"""
    out, i = [], 0
    for kind, name in new:
        if is_vector(kind):
            three = old[i:i + 3]
            if len(three) != 3 or any(k != ("float",) for k, _ in three):
                raise Refused("the vector %s does not stand for three floats" % name)
            out.append((name, tuple(kind), tuple(n for _, n in three)))
            i += 3
        elif old[i:i + 1] == [(kind, name)]:
            i += 1
        else:
            raise Refused("the parameter %s was not there in this place" % name)
    if i != len(old) or not out:
        raise Refused("the parameters do not fit")
    return out


def as_before(body, names):
    """The new body with the old numbers in it; and the places of the vectors"""
    out, places, i = [], {n: [] for n in names}, 0
    while i < len(body):
        w = body[i]
        if w in names and (i == 0 or body[i - 1] not in (".", "->", "::")):
            places[w].append(i)
            if body[i + 1:i + 2] == ["."]:
                if body[i + 2] not in PARTS or body[i + 3] in ("=", "+=", "-=", "*=", "/=", "++", "--") or body[i - 1] in ("&", "++", "--") and body[i - 2] in ("(", ",", "=", ";", "{", "}"):
                    raise Refused("more than a read of %s: %s" % (w, " ".join(body[i - 1:i + 4])))
                out.append(names[w][PARTS.index(body[i + 2])])
                i += 3
                continue
            if body[i - 1] in ("&", "=") and body[i - 2] in ("(", ",", "&", "=") or body[i + 1] in ("=", "+=", "-=", "*=", "/=", "[", "->", "("):
                raise Refused("more than a read of %s: %s" % (w, " ".join(body[i - 1:i + 2])))
            x, y, z = names[w]
            out += ["CVector", "(", x, ",", y, ",", z, ")"]
            i += 1
            continue
        out.append(w)
        i += 1
    return out, places


def written_before(body, last, own):
    """[what the body writes, besides its own variables, in a statement that ends before the last read of a vector], and [what it calls there]"""
    starts = [i for i, w in enumerate(body[:last]) if w in ";{}"]
    until = starts[-1] if starts else 0  # the statement of the last read takes effect after it has read
    wrote, called = [], []
    for i, w in enumerate(body[:until]):
        if w in ("=", "+=", "-=", "*=", "/=", "%=", "|=", "&=", "^=", "<<=", ">>=", "++", "--"):
            k = i - 1
            near = body[max(0, i - 12):i]
            first = re.split(r" (?:[;{}]) ", " ; " + " ".join(near) + " ")[-1].split()
            name = next((x for x in first if x in own), None) if first else None
            if w in ("++", "--") and body[i + 1] in own or name and "->" not in first and "*" not in first[:1]:
                continue
            wrote.append(" ".join(body[max(0, k - 3):i + 2]))
        elif w == "(" and re.match(r"[A-Za-z_]\w*$", body[i - 1]) and body[i - 1] not in ("if", "for", "while", "switch", "return", "sizeof", "float", "int", "int32", "uint32", "CVector"):
            called.append(body[i - 1])
    return wrote, called


def function(f, g):
    """(short name, groups, what somebody reads) of one function that has changed"""
    (a, p, was), (b, q, now) = head_and_body(f.text), head_and_body(g.text)
    if a != b:
        raise Refused("%s has another type or name" % g.name)
    found = groups(p, q)
    names = {n: three for n, _, three in found}
    same, places = as_before(now, names)
    if same != was:
        k = next((i for i, (x, y) in enumerate(zip(same, was)) if x != y), min(len(same), len(was)))
        raise Refused("%s: not the same words: `%s` was `%s`" % (g.name, " ".join(same[max(0, k - 3):k + 4]), " ".join(was[max(0, k - 3):k + 4])))
    own = trial.declared(" ".join(now)) if isinstance(trial.declared(" ".join(now)), (set, dict)) else set()
    read = []
    for n, kind, _ in found:
        if is_vector(kind) != "reference" or not places[n]:
            continue
        wrote, called = written_before(now, places[n][-1], set(own))
        if wrote:
            raise Refused("%s writes `%s` before it has read %s for the last time, and %s is no copy" % (g.name, wrote[0], n, n))
        first = [c for c in called]
        if first:
            read.append("%s reads %s after it has called %s" % (g.name, n, ", ".join(sorted(set(first)))))
    return g.name, p, q, found, read


def declarations(text, short):
    """[(the words before the name, the parameters, the body or [])] of each line of the header that declares or defines the function"""
    out = []
    for l in cppscan.blank(text, True).split("\n"):
        t = split(l) if re.search(r"\b%s\s*\(" % re.escape(short), l) else []
        if not t or t[0] == "#":
            continue
        a = t.index(short)
        b = closing(t, a + 1)
        out.append((tuple(t[:a]), parameters(t[a + 2:b]), t[b + 1:]))
    return out


def hands_on(short, mine, other, body, to_vector):
    """Does this body only hand on to the other form?"""
    args, i = [], 0
    if to_vector:
        for kind, _ in other:
            if is_vector(kind):
                args.append("CVector ( %s )" % " , ".join(n for _, n in mine[i:i + 3]))
                i += 3
            else:
                args.append(mine[i][1])
                i += 1
    else:
        for kind, name in mine:
            args += ["%s . %s" % (name, c) for c in PARTS] if is_vector(kind) else [name]
    call = "%s ( %s ) ; }" % (short, " , ".join(args))
    return " ".join(body) in ("{ return " + call, "{ " + call)


def header(before, after, changed):
    for name, p, q, found, _ in changed:
        short = name.split("::")[-1]
        old, new = declarations(before, short), declarations(after, short)
        kinds = lambda ps: [k for k, _ in ps]  # noqa: E731
        was = [d for d in old if d not in new]
        now = [d for d in new if d not in old]
        fresh = len(old) == 1 and len(was) == 1  # there was no form with a vector: it comes, and no call can mean it yet
        if len(now) != 2 or not fresh and (len(was) != 2 or len(old) != len(new)):
            raise Refused("the header does not change just the two lines of %s" % short)
        loose = lambda ds: [d for d in ds if kinds(d[1]) == kinds(p)]  # noqa: E731
        vector = lambda ds: [d for d in ds if [is_vector(k) or k for k in kinds(d[1])] == [is_vector(k) or k for k in kinds(q)]]  # noqa: E731
        if [len(x(y)) for x in (loose, vector) for y in (was, now)] != [1, 1, 0 if fresh else 1, 1]:
            raise Refused("the two forms of %s are not one with three floats and one with a vector of the same kind as before" % short)
        a, c, d = loose(was)[0], loose(now)[0], vector(now)[0]
        b = None if fresh else vector(was)[0]
        if len({x[0] for x in (a, b, c, d) if x}) != 1 or "virtual" in a[0]:
            raise Refused("the two forms of %s have different types" % short)
        if a[2] != [";"] or b and not hands_on(short, b[1], p, b[2], False):
            raise Refused("the form of %s with a vector did more than hand on" % short)
        if d[2] != [";"] or not hands_on(short, c[1], d[1], c[2], True):
            raise Refused("the form of %s with loose numbers does more than hand on" % short)
        if kinds(d[1]) != kinds(q):
            raise Refused("%s is declared with other types than it has" % short)
    names = "|".join(re.escape(x[0].split("::")[-1]) for x in changed)
    rest = [[l for l in cppscan.blank(t, True).split("\n") if l.strip() and not re.search(r"\b(?:%s)\s*\(" % names, l)] for t in (before, after)]
    if rest[0] != rest[1]:
        raise Refused("the header changes more than these lines")


def compare(both):
    both = {f: tuple((t or "").replace("\r\n", "\n") for t in ab) for f, ab in both.items()}
    code, heads = [f for f in both if f.endswith(".cpp")], [f for f in both if f.endswith(".h")]
    if len(code) != 1 or len(heads) != 1 or not all(both[code[0]]) or not all(both[heads[0]]):
        raise Refused("one .cpp file and its header change, both were there")
    a, b = both[code[0]]
    old, new = cppscan.functions(a), cppscan.functions(b)
    if [f.name for f in old] != [f.name for f in new]:
        raise Refused("the file has other functions than before")
    pairs = [(f, g) for f, g in zip(old, new) if f.text != g.text]
    if not pairs:
        raise Refused("no function has changed")

    def outside(text, fs):
        lines = text.split("\n")
        for f in fs:
            lines[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
        return [l for l in lines if l.strip()]
    if outside(a, old) != outside(b, new):
        raise Refused("something outside the functions has changed")
    for f, g in pairs:
        if "::" not in g.name or re.search(r"(?m)^\s*#", g.text):
            raise Refused("%s is no member function, or it has an #if" % g.name)
    changed = [function(f, g) for f, g in pairs]
    header(both[heads[0]][0], both[heads[0]][1], changed)
    return code[0], [n for n, _, _, _, _ in changed], [r for x in changed for r in x[4]]


def check(both, tip=None):
    """[(file, problem or "", what was compared)]"""
    try:
        f, names, read = compare(both)
    except (Refused, ValueError, IndexError) as e:
        return [(sorted(both)[0] if both else "the step", str(e) if isinstance(e, Refused) else "can't be read: %r" % e, "")]
    return [(f, "", "%s: the same words with the parts of the vector, and the two forms only hand on%s" % (", ".join(names), "".join("; to read: " + r for r in read)))]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    found = check({f: trial.texts(f, tip + "^" if tip else "HEAD", tip) for f in trial.files_of(tip + "^" if tip else "HEAD", tip)}, tip)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
