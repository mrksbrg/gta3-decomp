"""Recipe A with a struct that an earlier step has made: the step is read as if it had made a struct of its own.

    the step     Hit(const Spot &spot, CEntity *who)     Hit({ &p, &a.size }, m_who)       Spot stands there already, and others use it
    read as      struct SpotOfThisStep { the fields of Spot };   Hit(const SpotOfThisStep &spot, CEntity *who)

argmap.py then compares it as any other step of Recipe A, with pointed.py for the addresses of what was a reference. The copy has the same
fields in the same order, so a call in braces fills both alike, and a function that only reads the fields reads the same.

  * there is one definition of the struct in src/, and the step leaves it word for word as it was;
  * only the functions whose parameters change get the copy, and the calls that make the struct there and then. A call that hands on a struct
    somebody else has made is not read here: it has another type then, and argmap.py refuses it;
  * no name of src/ ends in "OfThisStep".

Anything else stays refused. The owner's decision of 1 January 2027.
"""
import re

import cppscan
import fields
import pointed

SWITCH = True
SUFFIX = "OfThisStep"


def definitions(texts, name):
    """[its text] of each `struct name { ... };` in these texts"""
    out = []
    for t in texts:
        if name not in t:
            continue
        seen = cppscan.blank(t)
        for m in re.finditer(r"\b(?:struct|class|union)\s+%s\b[^;{}()]*\{" % name, seen):
            end = fields.closing(seen, m.end() - 1) + 1
            tail = re.match(r"\s*;", seen[end:])
            out.append(seen[m.start():end + tail.end()] if tail else "")
    return out


def taken(old, new):
    """{struct: {short names of the functions that take it now, and did not before}}"""
    import argmap
    out = {}
    was, now = ({}, {})
    for side, texts in ((was, old), (now, new)):
        for t in texts.values():
            side.update({n: h for n, h in argmap.heads(t).items() if h})
    for name, head in now.items():
        if name not in was or was[name] == head or "?" in (was[name][0], head[0]):
            continue
        for kind, n in head[0]:
            m = re.fullmatch(r"const (\w+) &", kind)
            if m and (kind, n) not in was[name][0]:
                out.setdefault(m.group(1), set()).add(name.split("::")[-1])
    return out


def renamed(text, name, shorts):
    """The text with the copy's name for the struct's in the brackets of these functions: in `const name &`, and where one is made, `name(` or `name{`"""
    t, edits = pointed.tokens(text), {}
    for i, (w, _, _) in enumerate(t):
        if w not in shorts or t[i + 1:i + 2] == [] or t[i + 1][0] != "(":
            continue
        for a, b in pointed.parts(t, i + 2, pointed.closing(t, i + 1)):
            w = [x[0] for x in t[a:b]]
            k = a + 1 if w[:3] == ["const", name, "&"] else a if w[:1] == [name] and w[1:2] in (["("], ["{"]) else None
            if k is not None:
                edits[t[k][1]] = t[k][2]
    for a in sorted(edits, reverse=True):
        text = text[:a] + name + SUFFIX + text[edits[a]:]
    return text


def with_copies(old, new, others):
    """The new texts with a struct of their own for each that was there, or None if there is none"""
    old, new = ({f: (t or "").replace("\r\n", "\n") for f, t in x.items()} for x in (old, new))
    if any(SUFFIX in t for x in (old, new, others) for t in x.values()):
        return None
    found = False
    for name, shorts in sorted(taken(old, new).items()):
        rest = [t for t in others.values() if name in t]
        was, now = definitions(list(old.values()) + rest, name), definitions(list(new.values()) + rest, name)
        if len(was) != 1 or was != now or not re.match(r"struct\s+%s\s*\{" % name, now[0]) or "#" in now[0]:
            continue
        new = {f: renamed(t, name, shorts) for f, t in new.items()}
        home = next(f for f in new if re.search(r"\b%s%s\b" % (name, SUFFIX), new[f]))
        new[home] = new[home].rstrip("\n") + "\n\n" + re.sub(r"^struct\s+%s\b" % name, "struct " + name + SUFFIX, now[0]) + "\n"
        found = True
    return new if found else None
