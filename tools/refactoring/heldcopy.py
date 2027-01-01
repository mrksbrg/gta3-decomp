#!/usr/bin/env python
"""Recipe A: may a struct hold a copy of what the function got as `const T &`?

A copy and a reference differ in one case only: something writes to the object while the function still reads it. So this file looks at the
function and at everything that it can call, by name, and refuses if any of them may write to an object of that type that is not a
plain local variable of its own. It asks for the type and its fields and not for the object, so it does not matter where the callers
have the object from. Whatever it cannot follow, it refuses: a pointer that is written through, a function by its address, memcpy,
a function that src/ does not have (those of RenderWare get no such object to write to), a class with a destructor.

Only for the types in FIELDS, whose copy is their numbers and nothing else.
"""
import collections
import functools
import re

import callorder
import cppscan

COPIED = True  # the owner allowed it on 30 December 2026
COLOR, RECT, VECTOR = "r g b a red green blue alpha rwRGBA color32".split(), "left right top bottom x y w h".split(), "x y z".split()
FIELDS = {"CRGBA": COLOR, "RwRGBA": COLOR, "CRect": RECT, "RwRect": RECT, "CVector": VECTOR, "CVector2D": VECTOR, "RwV3d": VECTOR, "RwV2d": VECTOR}
PLAIN = frozenset("float int bool int8 int16 int32 uint8 uint16 uint32".split())  # only for a function that does_something() finds nothing in
SAME = [("CRGBA", "RwRGBA"), ("CRect", "RwRect"), ("CVector", "RwV3d", "CVector2D", "RwV2d")]  # a cast may turn one into the other
OUTSIDE = re.compile(r"(?:Rw|Rp|Rt|rw|rp|HARNESS_|gHarness)\w+$|(?:sprintf|printf|assert|Assert|ASSERT|debug|Error)$")
MEMORY = re.compile(r"\b(?:memcpy|memmove|memset|memcpy_s|CopyMemory|ZeroMemory|new|delete|const_cast|reinterpret_cast|asm|__asm|goto)\b")
WORD = r"[A-Za-z_]\w*"


def value_type(kind):
    """T, if a parameter of this type may be a field of type T: `const T &`"""
    m = re.fullmatch(r"const (\w+) &", kind)
    return m.group(1) if COPIED and m and (m.group(1) in FIELDS or m.group(1) in PLAIN) else None


def does_something(words, quiet):
    """What a function does besides working out a value, or None. Any function may write to a plain number, and no name tells which one it is, so a
    `const float &` is copied only for a function that writes nothing and calls nothing. `words`: its body; `quiet`: what it may call."""
    for i, w in enumerate(words):
        if re.fullmatch(r"(?:[-+*/%&|^]|<<|>>)?=|\+\+|--", w):
            return "it writes with `%s`" % w
        if w.startswith("#") or w in ("new", "delete", "asm", "__asm", "goto", "throw"):
            return "it has `%s`" % w
        if w == "(" and i and (re.fullmatch(WORD, words[i - 1]) and words[i - 1] not in quiet or words[i - 1] in (")", "]")):
            return "it calls `%s`" % words[i - 1]
    return None


@functools.lru_cache(maxsize=None)
def declared(texts, kinds):
    """All names that src/ declares with one of these types, also as a pointer, a reference, an array or a member"""
    out = set()
    for t in texts:
        if any(k in t for k in kinds):
            for m in re.finditer(r"\b(?:%s)\b[\s*&]*((?:%s)[^;(){}]*)" % ("|".join(kinds), WORD), t):
                for k, part in enumerate(callorder.parts(re.sub(r"\[[^\]]*\]|=[^,]*", "", m.group(1)))):
                    if k and not re.fullmatch(r"[\s*&]*%s\s*" % WORD, part):
                        break  # the next parameter, of another type
                    out |= set(re.findall(WORD, part)[:1])
    return frozenset(out)


@functools.lru_cache(maxsize=None)
def with_destructor(texts):
    return frozenset(n for t in texts for n in re.findall(r"~\s*(%s)\s*\(" % WORD, t))


@functools.lru_cache(maxsize=None)
def byte_pointers(texts):
    """The names of pointers to bytes, which may point into anything"""
    return frozenset(n for t in texts for n in re.findall(r"\b(?:char|int8|uint8|Int8|RwUInt8|RwInt8|void)\s*\*+\s*(%s)\s*[=;,)\[]" % WORD, t))


def values_of_its_own(body):
    """The local variables of a body that are values: not static, no pointer, no reference, and declared once"""
    seen = collections.Counter()
    bad = set()
    for m in re.finditer(r"[;{}(]\s*((?:static|const|unsigned|struct)\s+)*(?!(?:return|delete|else|new|goto|case|do|throw|sizeof|using)\b)(%s(?:::%s)*)(\s*[*&]+\s*|\s+)([^;{}]*)" % (WORD, WORD), body):
        names = [re.match(r"([\s*&]*)(%s)\s*(.*)" % WORD, p.strip(), re.S) for p in callorder.parts(re.sub(r"\([^()]*\)", "", m.group(4)))]
        if not names or not names[0] or names[0].group(3)[:1] not in ("", "=", "[", "(", ")", ":"):
            continue
        for n in names:
            if n:
                seen[n.group(2)] += 1
                if "static" in m.group(0) or re.search(r"[*&]", m.group(3) + n.group(1)):
                    bad.add(n.group(2))
    return {n for n in seen if n not in bad}


def elsewhere(path, stars, parameter, group):
    """Does `p[i] = ` or `*p = ` write something that no object of the group has in it, by the type of the parameter p? A pointer,
    or a whole number where the object has only floats. A pointer to bytes may point into anything, so it does not count here."""
    m = re.fullmatch(r"(?:const\s+)?(%s)\s*((?:\*\s*)+)(?:const\s+)?(%s)\s*(\[\s*\])?" % (WORD, WORD), parameter.strip())
    if not m or not re.fullmatch(r"\*" if stars else r"%s\s*\[[^\[\]]*\]" % WORD, stars or path) or stars and path != m.group(3):
        return False
    deep = m.group(2).count("*") + bool(m.group(4))
    return deep == 2 or deep == 1 and m.group(1) in ("int16", "uint16", "int32", "uint32") and "CVector" in group


NUMBER = "float|bool|bool8|(?:u?int(?:8|16|32)?)|(?:%s)\\s*\\*+\\s*" % WORD


def number_of_a_struct(words, parameter, texts):
    """Is `p.f` a number or a pointer of its own in a struct T, for a parameter `T &p`? Then no vector, colour or rectangle has it in it, whatever
    else is called f. T is defined once in src/, with nothing but plain fields: no union, no base class, no function"""
    m = re.fullmatch(r"(%s)\s*&\s*(%s)" % (WORD, WORD), parameter.strip())
    if not m or len(words) != 2 or words[0] != m.group(2):
        return False
    found = [x.group(1) for t in texts if m.group(1) in t for x in re.finditer(r"\b(?:struct|class|union)\s+%s\b([^;{}]*\{[^{}]*\})?" % m.group(1), t) if x.group(1)]
    if len(found) != 1 or any(re.search(r"\btypedef\b[^;]*\b%s\s*;" % m.group(1), t) for t in texts if m.group(1) in t):
        return False
    head, _, body = found[0].partition("{")
    fields = [f.strip() for f in body.rstrip("}").split(";") if f.strip()]
    return not head.strip() and not re.search(r"[(:]", body) and sum(bool(re.fullmatch(r"(?:%s)(?<=[\s*])%s|(?:%s)\s+%s" % (NUMBER, words[1], NUMBER, words[1]), f)) for f in fields) == 1


def after_the_last_read(text, at, readers):
    """Does nothing read the reference after the write at this place? `readers`: how the body calls it, or its field of the struct.
    `x = color;` reads it before it writes. A body with a loop has no last read."""
    if re.search(r"\b(?:for|while|do)\b", text):
        return False
    end = text.find(";", at)
    here = re.fullmatch(r"=\s*(?:%s\s*\.\s*)?(%s)\s*" % (WORD, WORD), text[at:end])
    there = set(re.findall(WORD, text[at:end])) & set(readers)
    return end > 0 and (not there or bool(here) and there == {here.group(1)}) and not set(re.findall(WORD, text[end:])) & set(readers)


def writes(body, parameters, kind, names, readers=None, bytes_=(), texts=(), fresh=False):
    """What this body may write to an object of the type, or None. `readers`: see after_the_last_read(), for the function itself.
    `fresh`: it is a constructor, so `this->` is an object that nobody has a reference to yet"""
    fields = {f for group in SAME if kind in group for k in group for f in FIELDS[k]}
    text = re.sub(r"\boperator\b[^({]*", " ", body)
    if MEMORY.search(text):
        return "it has `%s`" % MEMORY.search(text).group()
    mine = values_of_its_own(text)
    given = {}
    for p in callorder.parts(parameters):
        m = re.search(r"(%s)\s*(\[.*\])?\s*(?:=.*)?$" % WORD, p.strip())
        if m:
            given[m.group(1)] = p
            mine -= {m.group(1)}
            if not re.search(r"[*&\[]", p):
                mine.add(m.group(1))
    group = next(g for g in SAME if kind in g)
    for n, p in given.items():
        if re.search(r"\b(?:%s)\b\s*&" % "|".join(group), p) and re.search(r"(?<!&)&\s*%s\b(?!\s*(?:\.|->))" % n, text):
            return "it takes the address of %s" % n
    for m in callorder.CHANGE.finditer(text):
        left, right = text[:m.start()], text[m.end():]
        behind = m.group(1) and re.match(r"\s*[A-Za-z_(*]", right) and not re.search(r"[\w)\]]\s*$", left)
        at = re.match(r"\s*(\**)\(?(%s)" % callorder.PATH, right) if behind else re.search(r"((?:\*\s*)*)(%s)\s*$" % callorder.PATH, left[-callorder.TOO_FAR:])
        if not at:
            return "it sets something that cannot be read"
        path = at.group(2)
        words = re.findall(WORD, re.sub(r"\[[^\[\]]*\]|\([^()]*\)", "", path))
        words = words[1:] if words[0] == "this" and len(words) > 1 else words
        before = left[-callorder.TOO_FAR:][:at.start()] if not behind else ""
        new = re.search(r"\b%s\s*$" % WORD, before) and not re.search(r"\b(?:return|else|case|do)\s*$", before)  # `T x = ...`
        pointer = re.search(r"\b%s\s*\*+\s*$" % WORD, before + at.group(1)) and re.search(r"[;{}(]\s*(?:const\s+)?%s\s*\*+\s*$" % WORD, before + at.group(1))
        constant = re.search(r"[;{}(]\s*const\s+%s\s*&\s*$" % WORD, before)  # `const T &x = ...` writes nothing, and nobody writes through x
        if len(words) == 1 and (new or pointer or constant and "[" not in path):
            continue  # the first value of a new variable
        if elsewhere(path, at.group(1).strip(), given.get(words[0], ""), group):
            continue
        if words[0] in mine and not at.group(1).strip() and "->" not in path and "(" not in path:
            continue
        if fresh and not at.group(1).strip() and re.fullmatch(r"this\s*->\s*%s(?:\s*\.\s*%s)*" % (WORD, WORD), path):
            continue
        if re.fullmatch(r"%s\s*\.\s*%s" % (WORD, WORD), path) and not at.group(1).strip() and number_of_a_struct(words, given.get(words[0], ""), texts):
            continue
        if readers and after_the_last_read(text, m.start(), readers):
            continue
        if at.group(1).strip() or "(" in path:
            return "it writes through a pointer: %s" % path
        if words[-1] in fields or words[-1] in names or words[0] in names and len(words) == 1:
            return "it sets %s" % path
        if "[" in path and "->" not in path and len(words) == 1 and (words[0] in given or words[0] in bytes_ or re.search(r"\*\s*%s\b(?=\s*[=;,(])" % words[0], text)):
            return "it writes through a pointer: %s" % path
        if words[0] in given and len(words) == 1 and "&" in given[words[0]] and re.search(r"\b(?:%s|float|RwReal|uint8|RwUInt8)\b" % "|".join(group), given[words[0]]):
            return "it sets %s, a reference" % path
    return None


def why_not(effects, short, owner, kind, rel="", texts=None, readers=None):
    """What may write to an object of this type while the function runs and still reads it, or None. `effects`: callorder.effects(),
    `readers`: the names under which the body reads it"""
    texts = texts if texts is not None else seen_texts(effects)
    group = next(g for g in SAME if kind in g)
    names, dead, bytes_ = declared(texts, group), with_destructor(texts), byte_pointers(texts)
    todo, seen = [(owner, short, rel, ())], set()
    while todo:
        o, n, f, way = todo.pop()
        if (o, n, f) in seen:
            continue
        seen.add((o, n, f))
        way = way + (n,)
        said = lambda why: "%s: %s" % (" > ".join(way), why)  # noqa: E731, B023
        found = effects.named(o, n, f) or effects.bodies.get(n, [])  # `static` in a file that is not known here: all of that name
        if o and any(b.owner == o for b in found):
            found = [b for b in found if b.owner == o]
        if not found:
            if n in group or OUTSIDE.match(n) or n in effects.classes and n not in dead:
                continue
            if len(way) > 1 and OUTSIDE.match(way[-2]):
                continue  # a macro or a function of src/ that stands for one of RenderWare
            return said("nothing in src/ says what it does")
        if n in group:
            continue  # makes a new object
        for b in found:
            text = cppscan.blank(b.text)
            why = writes(text, b.parameters, kind, names, readers if len(way) == 1 else None, bytes_, texts, n in effects.classes and len(way) > 1)
            if why:
                return said(why)
            gone = {x for x in dead & set(re.findall(WORD, text)) if re.search(r"\b%s\s+%s\s*[;(=,\[{]|\b%s\s*\(" % (x, WORD, x), text)}  # an object of its own
            if gone:
                return said("%s has a destructor" % sorted(gone)[0])
            parameters = {x for p in b.parameters.split(",") for x in re.findall(r"(\w+)\s*(?:=.*)?$", p.strip())}
            if re.search(r"\(\s*\*+\s*[\w.>\[\]-]+\s*\)\s*\(", text) or "[" in text and re.search(r"\]\s*\(", text):
                return said("it calls a function by its address")
            for m in callorder.CALL.finditer(text):
                if m.group(2) in callorder.NO_CALL or m.group(2) in callorder.QUIET:
                    continue
                if m.group(2) in parameters:
                    return said("it calls %s, which it is given" % m.group(2))
                before = text[:m.start()].rstrip()
                if m.group(2) in values_of_its_own(text) and re.search(r"\w$", before):
                    continue  # `CRect r(...)`, a variable
                todo.append((m.group(1) or "", m.group(2), b.file or f, way))
    return None


@functools.lru_cache(maxsize=4)
def texts_seen(key):
    return tuple(cppscan.blank(t) for _, t in key)


def seen_texts(effects):
    return texts_seen(tuple(sorted(effects.texts.items())))
