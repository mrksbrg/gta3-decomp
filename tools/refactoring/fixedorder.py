#!/usr/bin/env python
"""Does a step only write down the order in which one statement draws its random numbers?

    python tools/refactoring/fixedorder.py                # the working tree against HEAD
    python tools/refactoring/fixedorder.py COMMIT...      # commits against their parents

The check of Recipe K (PLAYBOOK.md), in force since 30 December 2026 by the owner's decision. Only a Windows computer can ask it whole:
drawn.py hands such a step over to it, and own.py asks the text on any computer.

C++ leaves open which of two calls in `CVector v(random(1), random(2))` runs first. The compiler decides, and may decide
otherwise once the code around it changes (randoms.py), so nearly every step in such a function is refused (drawn.py).
This step gives each call a variable of its own, right in front of the statement:

    float y = random(2);
    float x = random(1);
    CVector v(x, y);

Then the language says the order, and later steps cannot change it. The step passes if

  - with the variables put back into the statement, the whole file has the same words as before (braces around a single
    statement may be new),
  - the variables stand in the order in which the played build of the old code calls them, at every place where the compiler
    put the statement; it is read from the machine code (drawn.look),
  - each has the type that its function returns, its name is new in the file, and it is used once, in that statement,
  - nothing in the statement decides whether a call runs (`?`, `&&`, `||`, `if`), and nothing else in it could draw a number,
  - the other such statements of the file keep their order.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import drawn  # noqa: E402
import guard  # noqa: E402
import randoms  # noqa: E402

HARMLESS = {"CVector", "CVector2D", "CRGBA", "RwRGBA", "Min", "Max", "Abs", "Sin", "Cos", "Sqrt", "float", "int", "uint8", "int32", "uint32"}
KEYWORDS = {"if", "for", "while", "switch", "do", "else", "case", "default", "static", "goto", "return", "const"}
NUMBER = re.compile(r"(?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?[fF]$|\d+$")


RECIPE = "K"


class Refused(Exception):
    pass


def closing(ws, i):
    """The place of the bracket that closes the one at i"""
    depth = 0
    for k in range(i, len(ws)):
        depth += {"(": 1, "[": 1, "{": 1, ")": -1, "]": -1, "}": -1}.get(ws[k], 0)
        if not depth:
            return k
    raise Refused("a bracket is not closed")


def kind_of(call):
    """The type that a call of the random generator returns, from its words"""
    ws = call[2:] if call[:2] == ["CGeneral", "::"] else call
    name, given = ws[0], ws[2:-1]
    if name == "GetRandomNumber" and not given:
        return "uint16"
    if name == "GetRandomTrueFalse" and not given:
        return "bool"
    if name == "GetRandomNumberInRange" and given.count(",") == 1:
        k = given.index(",")
        kinds = set()
        for part in (given[:k], given[k + 1:]):
            part = part[1:] if part[:1] == ["-"] else part
            if len(part) != 1 or not NUMBER.match(part[0]):
                raise Refused("the type of `%s` is not plain: its limits have to be numbers" % " ".join(call))
            kinds.add("int32" if part[0].isdigit() else "float")
        if len(kinds) == 1:
            return kinds.pop()
    raise Refused("`%s` is no call that this check knows" % " ".join(call))


def declaration(ws, i):
    """(type, name, words of the call, where the next statement begins) if a variable for one random call is declared at i"""
    if i + 4 >= len(ws) or not re.match(r"[A-Za-z_]\w*$", ws[i]) or not re.match(r"[A-Za-z_]\w*$", ws[i + 1]) or ws[i + 2] != "=":
        return None
    k = i + 3
    if ws[k:k + 2] == ["CGeneral", "::"]:
        k += 2
    if not re.match(randoms.CALL + "$", ws[k]) or ws[k + 1] != "(":
        return None
    end = closing(ws, k + 1)
    return (ws[i], ws[i + 1], ws[i + 3:end + 1], end + 2) if ws[end + 1:end + 2] == [";"] else None


def statement_end(ws, i):
    k = i
    while k < len(ws) and ws[k] != ";":
        if ws[k] in ("(", "[", "{"):
            k = closing(ws, k)
        elif ws[k] in (")", "]", "}"):
            break
        k += 1
    if k >= len(ws) or ws[k] != ";":
        raise Refused("the variables stand in front of no plain statement")
    return k


def check_statement(s, names):
    """Raises Refused if something in the statement `s` decides whether a call runs, or may draw a number of its own."""
    bad = [w for w in s if w in ("?", "&&", "||", "{") or w in KEYWORDS or w.startswith("#")]
    if bad:
        raise Refused("`%s` stands in the statement" % bad[0].split("\n")[0])
    if any(re.match(randoms.CALL + "$", w) for w in s):
        raise Refused("the statement still draws a random number itself")
    for n in names:
        if s.count(n) != 1:
            raise Refused("`%s` is not used once in the statement behind it" % n)
    where = [s.index(n) for n in names]
    for k, w in enumerate(s[:-1]):
        if s[k + 1] == "(" and re.match(r"[A-Za-z_]\w*$", w) and w not in HARMLESS:
            end = closing(s, k + 1)
            if all(k < at < end for at in where):
                continue  # it runs after all its arguments
            if k and re.match(r"[A-Za-z_]\w*$|>$|\*$", s[k - 1]) and k == 1:
                continue  # `CVector dir(...)`: the variable that is made
            raise Refused("`%s()` is called beside the random numbers" % w)


def put_back(old, new):
    """-> [(line of the statement in the old text, [place of each variable's call in the statement, in the order of the variables])].
    Raises Refused if the words are not the old ones with the variables put back."""
    before, after = argmap.words(old), argmap.words(new)
    ow, nw = [w for w, _ in before], [w for w, _ in after]
    out, sites, drop, i = [], [], set(), 0
    while i < len(nw):
        if i in drop:
            i += 1
            continue
        start = not out or nw[i - 1] in (";", "{", "}", ")", "else") or nw[i - 1].startswith("#")
        found, k = [], i
        while start:
            d = declaration(nw, k)
            if not d or d[1] in ow:
                break
            found.append(d)
            k = d[3]
        if not found:
            out.append(nw[i])
            i += 1
            continue
        if nw[i - 1] in (")", "else"):
            raise Refused("the variables stand where only one statement may be")
        names = [d[1] for d in found]
        if len(found) < 2 or len(set(names)) != len(names):
            raise Refused("one variable alone, or two with one name")
        end = statement_end(nw, k)
        s = nw[k:end + 1]
        check_statement(s, names)
        for kind, name, call, _ in found:
            if kind != kind_of(call):
                raise Refused("`%s` is %s, its call returns %s" % (name, kind, kind_of(call)))
            if nw[k:end + 1].count(name) + 1 != sum(1 for w in nw[i:end + 1] if w == name):
                raise Refused("`%s` is used by another variable" % name)
        if out and out[-1] == "{" and ow[len(out) - 1:len(out)] != ["{"]:
            if nw[end + 1:end + 2] != ["}"]:
                raise Refused("new braces hold more than the one statement")
            out.pop()
            drop.add(end + 1)
        elif out and out[-1] == "{" and nw[end + 1:end + 2] != ["}"]:
            pass
        at = len(out)
        calls = {d[1]: d[2] for d in found}
        for w in s:
            out += calls.get(w, [w])
        if out != ow[:len(out)]:
            raise Refused("with the variables put back, the statement in line %d is not the old one" % after[k][1])
        in_text = sorted(names, key=s.index)
        sites.append((before[at][1], [in_text.index(n) for n in names], len(names)))
        rest = nw[end + 1:]
        depth = 0
        for w in rest:  # to the end of the block that has them
            depth += {"{": 1, "}": -1}.get(w, 0)
            if depth < 0:
                break
            if w in names:
                raise Refused("`%s` is used after the statement" % w)
        i = end + 1
    if out != ow:
        k = next((k for k, (a, b) in enumerate(zip(out, ow)) if a != b), min(len(out), len(ow)))
        raise Refused("another change, near line %d of the old file" % (before[k][1] if k < len(before) else before[-1][1]))
    if not sites:
        raise Refused("no random number got a variable")
    return sites


def compare(old, new, was, now, runs=lambda line: True):
    """[what is wrong]. `was` and `now`: the expressions of drawn.look() for the two texts"""
    try:
        sites = put_back(old, new)
    except Refused as e:
        return [str(e)]
    out, done = [], []
    for line, order, count in sites:
        here = [e for e in was if e.first <= line <= e.last or line <= e.first <= line]
        if len(here) != 1:
            out.append("line %d: the played build has not exactly one such statement there" % line)
            continue
        e = here[0]
        done.append(e)
        if e.why or not e.places:
            out.append("line %d: the order is not known: %s" % (line, e.why or "not found in the compiled code"))
        elif len(e.orders()) != 1:
            out.append("line %d: the compiler put the statement at several places, with several orders" % line)
        elif len(e.calls) != count or list(e.orders())[0] != tuple(order):
            out.append("line %d: the played build calls them in the order %s, the variables stand in the order %s" % (line, list(e.orders())[0], tuple(order)))
    rest = [e for e in was if not any(e is d for d in done)]
    return out + drawn.compare(rest, now, {e.function for e in was}, runs)


def is_one(old, new):
    """Do these two texts of a file differ by such a step only?"""
    try:
        return bool(put_back(old.replace("\r\n", "\n"), new.replace("\r\n", "\n")))
    except (Refused, IndexError, ValueError):
        return False


def check(both):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}: the texts only, without the order"""
    out = []
    for f, (a, b) in sorted(both.items()):
        try:
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only a .cpp file that was there may change")
            sites = put_back(a.replace("\r\n", "\n"), b.replace("\r\n", "\n"))
            out.append((f, "", "%d statement%s, with the variables put back the file has its old words" % (len(sites), "s" * (len(sites) != 1))))
        except (Refused, ValueError, IndexError) as e:
            out.append((f, str(e) if isinstance(e, Refused) else "can't be read: %r" % e, ""))
    return out if len(out) == 1 else out + [("the step", "one file at a time", "")]


def problems(files, base="HEAD", tip=None):
    """[why this step is not shown to keep the order], for the files that it changes"""
    import identical
    import replayed
    import splits
    roots = replayed.folders(guard.git("rev-parse", base).strip(), tip)()
    if not roots:
        return ["only a Windows computer sees the order of the random numbers"]
    out = []
    for f in files:
        old, new = [(t or "").replace("\r\n", "\n") for t in (guard.git("show", "%s:%s" % (base, f)), splits.text_of(f, tip))]
        try:
            (was, silent), (now, still) = [drawn.look(roots[0], r, f) for r in roots[1:]]
        except (drawn.Unmatched, identical.Refused) as e:
            out.append("%s: %s" % (f, e))
            continue
        if silent != still:
            out.append("%s: a statement that an #if switches off in the played build changes" % f)
        out += ["%s: %s" % (f, p) for p in compare(old, new, was, now)]
    return out


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        base, tip = (c + "^", c) if c else ("HEAD", None)
        files = [f for f in guard.git(*["diff", "--name-only", base] + ([tip] if tip else []) + ["--", "src"]).split() if f.endswith((".cpp", ".h"))]
        found = problems(files, base, tip)
        bad += bool(found)
        print("%s %s" % (c or "working tree", "ok" if not found else "\n  ".join(["REFUSED"] + found)))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
