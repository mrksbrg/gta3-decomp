#!/usr/bin/env python
"""Recipe A: a copy of a `const T &` is as good as the reference, if every caller gives a variable of its own that nobody else can write to.

heldcopy.py asks by type what may write to such an object. That refuses each function from which CWorld::ProcessLineOfSight can be reached, as
that fills in a CVector. This file asks where the object comes from: a plain local variable of the caller, or the caller's own `const T &`, for
whose callers the same holds. All these functions are static functions of this file. The variable may be handed on as a value, as a
`const T &`, or as a `T &` to a function that does nothing with it but use its value and set it. Whatever cannot be read is
refused: its address, a reference to it, an array, a `static` one, a cast of it to a pointer.
"""
import re

import callorder
import cppscan
import heldcopy
import splits

W = heldcopy.WORD


def inner(function):
    """(the parameters as text, the body) of a splits.functions() entry, without comments and texts"""
    text = cppscan.blank(function.text)
    i = text.index("(")
    j = closing(text, i)
    return text[i + 1:j], text[j + 1:]


def closing(text, i):
    depth = 0
    for k in range(i, len(text)):
        depth += (text[k] in "([{") - (text[k] in ")]}")
        if not depth:
            return k
    raise ValueError("a bracket without its partner")


def named(parameters):
    """[(type, name)] of a list of parameters"""
    out = []
    for p in callorder.parts(parameters):
        m = re.fullmatch(r"\s*(.*?)(%s)\s*(\[[^\]]*\])?\s*(?:=.*)?" % W, p, re.S)
        kind = re.sub(r"\s+", " ", re.sub(r"([*&])", r" \1 ", m.group(1))).strip() if m else ""
        kind = re.sub(r"^Const\b", "const", re.sub(r"^(%s) const &$" % W, r"const \1 &", kind))  # Const is common.h's word for const
        out.append((kind + (m.group(3) or ""), m.group(2)) if m else ("", ""))
    return out


def static(text):
    """{name: function} of the static functions of this file that are there once and outside a class"""
    fs, out = splits.functions(text), {}
    for f in fs:
        if "::" not in f.name and re.match(r"\s*(?:inline\s+)?static\b", cppscan.blank(f.text)) and sum(g.name.split("::")[-1] == f.name for g in fs) == 1:
            out[f.name] = f
    return out


def calls(body):
    """[(place, class or "", name, [arguments], sign in front of the name)]"""
    out = []
    for m in callorder.CALL.finditer(body):
        end = closing(body, m.end() - 1)
        given = body[m.end():end]
        out.append((m.start(), m.group(1) or "", m.group(2), callorder.parts(given) if given.strip() else [], body[:m.start()].rstrip()[-2:]))
    return out


def handed_out(body, name, own, effects, kind, depth=0):
    """Why somebody else may write to the object behind `name` after this body has used it, or None. Only a use as a value, a
    field, or an argument for a parameter that cannot keep it is allowed."""
    n = re.escape(name)
    if depth > 8:
        return "too many functions in a row"
    if re.search(r"(?<!&)&\s*\(*\s*%s\b" % n, body):
        return "its address is taken, or a reference to it"
    if re.search(r"&\s*%s\s*[=({]\s*\(*\s*%s\b" % (W, n), body) or re.search(r"\[\s*(?:&|=)?[^\[\]]*\]\s*(?:\([^()]*\)\s*)?\{", body):
        return "a reference to it, or a lambda"
    if re.search(r"(?:->|\.)\s*%s\b" % n, body):
        return "a field has the same name"
    if re.search(r"\?[^;?]*(?<![\w.>])%s\s*(?:\)|,|:)" % n, body):
        return "it is chosen by a `?`"
    if heldcopy.MEMORY.search(body):
        return "there is `%s`" % heldcopy.MEMORY.search(body).group()
    for _, owner, called, given, sign in calls(body):
        at = [k for k, a in enumerate(given) if a.strip() == name]
        if not at or called in callorder.NO_CALL and called not in ("return",) or called in callorder.QUIET:
            continue
        if called in heldcopy.FIELDS:
            continue  # a new object with its values
        if called in own and not owner and sign[-1:] != "." and sign != "->":
            given_to = [own[called]]
        else:
            given_to = None
        for k in at:
            if given_to:
                ps = named(inner(given_to[0])[0])
                if k >= len(ps):
                    return "%s takes fewer arguments" % called
                t, p = ps[k]
                if is_plain(t):
                    continue
                if t not in ("const %s &" % kind, "%s &" % kind):
                    return "%s gets it as `%s`" % (called, t)
                why = handed_out(inner(given_to[0])[1], p, own, effects, kind, depth + 1)
                if why:
                    return "%s: %s" % (called, why)
                continue
            bodies = effects.bodies.get(called, [])
            if not bodies or any(b.macro for b in bodies):
                return "nothing in src/ says what %s does" % called
            for b in bodies:
                ps = named(b.parameters)
                if k < len(ps) and ps[k][0] == "%s &" % kind:
                    why = handed_out(cppscan.blank(b.text), ps[k][1], {}, effects, kind, depth + 1)
                    if why:
                        return "%s: %s" % (called, why)
                    continue
                if k < len(ps) and not is_plain(ps[k][0]) and not (re.fullmatch(r"const %s &" % W, ps[k][0]) and not casts(cppscan.blank(b.text), ps[k][1])):
                    return "%s gets it as `%s`" % (called, ps[k][0])
    return None


def is_plain(kind):
    return bool(re.fullmatch(r"(?:const )?%s" % W, kind))


def casts(body, name):
    """Does this body turn its `const T &` into a pointer or a reference through which it could be written?"""
    n = re.escape(name)
    return bool(re.search(r"const_cast|\(\s*(?!const\b)%s\s*[*&]+\s*\)\s*&?\s*\(*\s*%s\b" % (W, n), body)) or bool(re.search(r"=\s*&\s*%s\s*;" % n, body))


def why_not(function, parameter, kind, text, effects, seen=()):
    """Why `parameter`, a `const kind &` of this static function, may be an object that somebody else writes to, or None"""
    own = static(text)
    if function not in own or function in seen:
        return "%s is not one static function of this file, or calls itself" % function
    ps, body = inner(own[function])
    k = next((k for k, (t, n) in enumerate(named(ps)) if n == parameter and t == "const %s &" % kind), None)
    if k is None:
        return "%s is no `const %s &` of %s" % (parameter, kind, function)
    if casts(body, parameter):
        return "%s casts it" % function
    why = handed_out(body, parameter, own, effects, kind)
    if why:
        return "in %s, %s" % (function, why)
    blank, found = cppscan.blank(text), 0
    for g in splits.functions(text):
        gps, gbody = inner(g)
        for _, owner, called, given, sign in calls(gbody):
            if called != function or owner or sign[-1:] == "." or sign == "->":
                continue
            found += 1
            a = given[k].strip() if k < len(given) else ""
            if not re.fullmatch(W, a):
                return "%s gives `%s`" % (g.name, a)
            if any(re.search(r"\b%s\b" % a, x) and "(" in x for j, x in enumerate(given) if j != k):
                return "%s gives %s to another function in the same call" % (g.name, a)
            types = dict((n, t) for t, n in named(gps))
            if a in types:
                if types[a] == "const %s &" % kind:
                    why = why_not(g.name, a, kind, text, effects, seen + (function,))
                    if why:
                        return why
                    continue
                if not is_plain(types[a]):
                    return "%s gives %s, a `%s`" % (g.name, a, types[a])
            elif len(re.findall(r"(?<![\w.>*&])%s\s+%s\s*[;=(,]" % (kind, a), gbody)) != 1 or re.search(r"\bstatic\b[^;]*\b%s\b" % a, gbody) or a not in heldcopy.values_of_its_own(gbody):
                return "%s gives %s, which is not one local %s" % (g.name, a, kind)
            why = handed_out(gbody, a, own, effects, kind)
            if why:
                return "in %s, for %s: %s" % (g.name, a, why)
    if not found or found != len(re.findall(r"\b%s\b" % function, blank)) - 1 - len(re.findall(r"(?m)^static [^;{}=]*\b%s\s*\([^;{}]*\)\s*;" % function, blank)):
        return "%s is used in another way than by a call" % function
    return None
