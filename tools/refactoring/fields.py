"""A new struct that only carries arguments, read as the arguments themselves.

    struct CDoorParts { int32 component; eDoors door; };
    static bool DamageDoor(CAutomobile *car, const CDoorParts &parts)   { ... parts.door ... }
    DamageDoor(this, { CAR_DOOR_LF, DOOR_FRONT_LEFT });

says the same as

    static bool DamageDoor(CAutomobile *car, int32 parts__component, eDoors parts__door)  { ... parts__door ... }
    DamageDoor(this, CAR_DOOR_LF, DOOR_FRONT_LEFT);

logic.py knows the second form: apart() gives it to it, line by line where it was. It does so only if nothing
else can be done with the struct: it is new, the only users are new functions of this file that take it as
`const NAME &` and read single fields, and every call writes all the fields between braces, as values
without calls or changes in them. So every field is set at each call, before anything reads it. In every
other case the text stays as it is, and logic.py will not follow it.

A field may have another type than the value. Between braces the compiler refuses a value that does not fit
(C2397: a constant out of range, any other value of a wider type), so a whole number of at most 32 bits
stays what it was. But 5 in a `float` or `uint32` field, or 0.1 in a `float`, fits and then calculates in
another way than before: keeps() lets those types only have values of their own type.
"""

import re

import cppscan
import replayed

SIMPLE = re.compile(r"(?!.*(?:\+\+|--|[^=!<>]=[^=]))[^(){};,\"'?]+", re.S)


def closing(text, at):
    """The index of the bracket that closes the one at `at`."""
    depth = 0
    for i in range(at, len(text)):
        depth += (text[i] in "([{") - (text[i] in ")]}")
        if not depth:
            return i
    raise ValueError("no end of the brackets")


def arguments(text, first, last):
    """[(start, end)] of what the commas between first and last divide."""
    out, depth, start = [], 0, first
    for i in range(first, last):
        depth += (text[i] in "([{") - (text[i] in ")]}")
        if text[i] == "," and not depth:
            out.append((start, i))
            start = i + 1
    return out + [(start, last)]


def fields_of(body, references=False):
    """[(type, name)] of a struct's fields, or None if one of them is an array, or a reference unless these are asked for."""
    out = []
    for x in body.split(";")[:-1]:
        m = re.fullmatch(r"\s*([\w\s*&]*[\w*&\s])\b(\w+)\s*" if references else r"\s*([\w\s*]*[\w*\s])\b(\w+)\s*", x)
        if not m or not m.group(1).strip():
            return None
        out.append((" ".join(m.group(1).split()), m.group(2)))
    return out or None


def in_place(text, start, end, new):
    """`new` for text[start:end], with as many line ends."""
    return text[:start] + new + "\n" * text[start:end].count("\n") + text[end:]


FIELDS = True  # may a value be a field of another object? The owner allowed it on 30 December 2026
WHOLE = {"bool", "char", "signed char", "unsigned char", "short", "unsigned short", "int", "int8", "uint8", "int16", "uint16", "int32"}
SAME = {"unsigned": "uint32", "unsigned int": "uint32", "RwUInt32": "uint32", "RwReal": "float", "RwInt32": "int32", "RwBool": "int32"}
OTHER = {"float", "double", "uint32", "int64", "uint64", "long", "unsigned long", "CVector", "CVector2D"}


def keeps(kind, value, seen):
    """Does a field of this type give back what the value was, so that everything calculated with it stays the same?"""
    kind, value = SAME.get(kind.replace("const ", ""), kind.replace("const ", "")), value.strip()
    if "*" in kind:
        return bool(re.fullmatch(r"&?\w+", value))
    if re.fullmatch(r"-?[\d.]+(?:e[+-]?\d+)?f", value, re.I) and "x" not in value.lower():
        return kind == "float"
    if re.match(r"-?\.?\d", value):
        return kind in WHOLE and bool(re.fullmatch(r"-?(?:\d+|0[xX][0-9a-fA-F]+)", value))  # no 5u, 5L or 0.5
    if kind not in OTHER:
        return True  # an enum too: only its own values fit in
    if FIELDS and re.search(r"\.|->", value):  # `corners.rightRearPos`, the field of another object
        import classes
        its = (classes.of_value(value, seen) or "").replace("const ", "")
        return SAME.get(its, its) == kind
    if not re.fullmatch(r"\w+", value):
        return False
    declared = {" ".join(m.group(1).split()) for m in re.finditer(r"(?<!\w)((?:unsigned\s+)?[A-Za-z_]\w*)\s*[*&]*\s*\b%s\s*(?=[=;,()\[])" % re.escape(value), seen)
                if seen[:m.start()].rstrip()[-1:] not in tuple("+-*/%=!|?.^~")  # `x*step*dir;` is no `step *dir;`
                and not seen[:m.start()].rstrip().endswith("->")}  # nor is `A->mass*dir;` a `mass *dir;`
    return {SAME.get(d, d) for d in declared - {"return", "else", "case"}} == {kind}


def one(before, text, struct):
    """The text without this struct, or None if it is used in any other way."""
    seen = cppscan.blank(text)
    name, fields = struct.group(1), fields_of(struct.group(2))
    if not fields or re.search(r"\b%s\b" % name, before):
        return None
    uses = [m for m in re.finditer(r"\b%s\b" % name, seen) if not struct.start() <= m.start() < struct.end()]
    changes, helpers = [], set()
    for m in uses:
        m = next((u for u in re.finditer(r"\bconst\s+%s\s*&\s*(\w+)" % name, seen) if u.start() < m.start() < u.end()), None)
        at = m and seen.rfind("(", 0, m.start())
        head = m and re.search(r"(\w+)\s*$", seen[:at])
        if not m or not head or re.search(r"\b%s\s*\(" % head.group(1), before) or head.group(1) in helpers:
            return None  # a prototype too: then the function has two heads
        end = closing(seen, at)
        body = re.match(r"\s*\{", seen[end + 1:])
        if not body:
            return None
        start, stop = end + body.end(), closing(seen, end + body.end())
        helpers.add(head.group(1))
        x = m.group(1)
        if re.search(r"\b%s\b" % x, seen[at:m.start()] + seen[m.end():end]) or x + "__" in seen:
            return None
        changes.append((m.start(), m.end(), ", ".join("%s %s__%s" % (t, x, n) for t, n in fields)))
        for r in re.finditer(r"\b%s\b" % x, seen[start:stop]):
            n = re.match(r"\.(\w+)\b", seen[start + r.end():])
            if not n or n.group(1) not in [f for _, f in fields] or seen[start + r.start() - 1] in ".>":
                return None
            changes.append((start + r.start(), start + r.end() + 1, x + "__"))
        k = len(arguments(seen, at + 1, m.start())) - 1  # which argument it is
        a, b = arguments(seen, at + 1, end)[k]
        if seen[a:m.start()].strip() or seen[m.end():b].strip():
            return None
        for c in re.finditer(r"\b%s\b" % head.group(1), seen):
            if c.start() == head.start():
                continue
            p = re.match(r"\s*\(", seen[c.end():])
            line = seen[seen.rfind("\n", 0, c.start()) + 1:c.start()]
            if not p or line.lstrip().startswith("#"):
                return None
            p = c.end() + p.end() - 1
            given = arguments(seen, p + 1, closing(seen, p))
            if len(given) <= k:
                return None
            a, b = given[k]
            braces = re.fullmatch(r"\s*\{(.*)\}\s*", seen[a:b], re.S)
            if not braces:
                return None
            values = arguments(seen, a + braces.start(1), a + braces.end(1))
            if len(values) != len(fields) or not all(SIMPLE.fullmatch(seen[i:j]) and seen[i:j].strip() and keeps(t, seen[i:j], seen)
                                                     for (i, j), (t, _) in zip(values, fields)):
                return None
            changes.append((a + braces.start(1) - 1, a + braces.start(1), ""))
            changes.append((a + braces.end(1), a + braces.end(1) + 1, ""))
    if not helpers:
        return None
    for start, end, new in sorted(changes + [(struct.start(), struct.end(), "")], reverse=True):
        text = in_place(text, start, end, new)
    return text


def apart(before, after):
    """The text after a step, its new argument structs taken apart where that is certain."""
    before = cppscan.blank(before or "")
    for m in reversed(list(replayed.STRUCT.finditer(cppscan.blank(after or "")))):
        try:
            after = one(before, after, m) or after
        except ValueError:
            pass
    return after
