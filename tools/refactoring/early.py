#!/usr/bin/env python
"""Does a helper get a value that its old text read later, or anew each time?

logic.py puts the argument of a call in the place of the parameter. But the call reads it once, before
the body runs. If something can write in between, the body used the new value before the step and uses
the old one after it. Seen on 2026-12-24: `CColLine(point1, point2)` was built for every sector, a helper
got it as `const CColLine &line`, once for a whole column, and `point1` was part of the result of
the first call. A `const &` does not mean that nobody changes the value.

So for each filled-in call: what of an argument is read at the call (reads())? Is there a way through
the graph from the call over something that can write (Writes) to a use of the parameter? A store
through a pointer, a reference, a member or a global counts as a write of all of them, and so does every
call of a function that is not known to write nothing.
"""

import collections
import re

PURE = set("""
Abs Min Max Sin Cos Tan Atan2 ATan2 Acos Asin Pow Sqrt SQR sq RecipSqrt floor ceil fabs sqrt sin cos abs min max clamp clamp2
DEGTORAD RADTODEG ARRAY_SIZE sizeof
CVector CVector2D CRGBA CRect CColLine CColSphere CColBox CQuaternion RwRGBA
static_cast reinterpret_cast const_cast if while switch return
""".split())  # their value depends on their arguments alone
# every function of these names in src/ only returns something; one that writes must not be added
LEAVES_ALONE = PURE | set("""
strlen strcmp strncmp strcasecmp memcmp assert ASSERT
GetPosition GetRight GetForward GetUp GetMatrix GetModelIndex GetStatus GetNormal GetTimeInMilliseconds GetTimeStep
Magnitude Magnitude2D MagnitudeSqr MagnitudeSqr2D IsPed IsVehicle IsObject IsBuilding IsBoat IsCar
""".split())
TYPES = {"int", "float", "double", "char", "bool", "bool8", "int8", "int16", "int32", "uint8", "uint16", "uint32", "uint", "unsigned", "signed", "long", "short", "const", "size_t", "uintptr", "void", "wchar", "uchar"}
CONSTANT = re.compile(r"[A-Z][A-Z0-9_]*$|this$|nil$|NULL$|nullptr$|true$|false$")
SETS = re.compile(r"[-+*/%&|^]?=|<<=|>>=|\+\+|--")
Taken = collections.namedtuple("Taken", "number helper parameter text memory locals calls")


def word(t):
    return bool(re.match(r"[A-Za-z_]", t))


def local(x):
    return "#" in x and x[0] not in "\"'"


def end_of(t, i):
    depth = 0
    for k in range(i, len(t)):
        depth += (t[k] in ("(", "[", "{")) - (t[k] in (")", "]", "}"))
        if not depth:
            return k
    return len(t) - 1


def without_casts(t):
    out, i = [], 0
    while i < len(t):
        if t[i] == "(" and not (out and (word(out[-1]) or out[-1] in (")", "]", ">"))):
            e = end_of(t, i)
            inside = t[i + 1:e]
            if inside and e + 1 < len(t) and all(word(x) and not local(x) or x in ("*", "::") for x in inside) and (inside[-1] == "*" or set(inside) & TYPES):
                i = e + 1
                continue
        out.append(t[i])
        i += 1
    return out


def reads(t, types, refs, free):
    """(does the value of these tokens depend on memory, its local variables, functions called that may write)"""
    t, memory, names, calls = without_casts(list(t)), False, set(), set()
    known = {k for i, x in enumerate(t) if x in ("ARRAY_SIZE", "sizeof") and t[i + 1:i + 2] == ["("] for k in range(i, end_of(t, i + 1) + 1)}
    for i, x in enumerate(t):
        if i in known:
            continue
        before, then = t[i - 1] if i else "", t[i + 1] if i + 1 < len(t) else ""
        if x == "->" or x == "*" and (not before or before in ("(", ",", "=", "!", "-", "+", "*", "/", "&&", "||", "?", ":", "==", "!=", "<", ">", "[", "return")):
            memory = True
        elif x == "[":
            memory |= not (local(before) and "[" in types.get(before, ""))
        elif not word(x) or then == "::" or x in TYPES:
            continue
        elif local(x):
            if "[" in types.get(x, "") and then != "[":
                continue  # an array is the address of its beginning
            memory |= x in refs
            names.add(x)
        elif then == "(":
            memory |= x not in PURE  # it may read anything
            if x not in LEAVES_ALONE:
                if x not in free:
                    calls.add(x)
        elif before in (".", "->"):
            pass  # of what stands before it
        elif not CONSTANT.match(x):
            memory = True
    return memory, names, calls


def place(t, types):
    """The tokens whose values are needed to find where these ones stand, or None if they are no place in memory."""
    t = list(t)
    while t[:1] == ["("] and end_of(t, 0) == len(t) - 1:
        t = t[1:-1]
    if t[:1] == ["*"]:
        return [t[1:]]
    depth, last, inner, i = 0, None, [], 0
    while i < len(t):
        x = t[i]
        if x == "[":
            e = end_of(t, i)
            inner.append(t[i + 1:e])
            if i and local(t[i - 1]) and "[" not in types.get(t[i - 1], "") or i and re.search(r"(^|_)p[A-Z]", t[i - 1]):
                inner.append(t[:i])
            i = e
        elif x == "->":
            last = i
        elif not (word(x) or x in (".", "::")):
            return None
        i += 1
    return ([t[:last]] if last is not None else []) + inner


def taken(number, helper, parameter, given, by_reference, types, refs, free):
    """What the call reads of this argument, or None if nothing of it can change before its use."""
    t, parts = list(given), None
    if t[:1] == ["&"]:
        parts = place(t[1:], types)
    elif by_reference:
        parts = place(t, types)
    memory, names, calls = False, set(), set()
    for p in [t] if parts is None else parts:
        m, n, c = reads(p, types, refs, free)
        memory, names, calls = memory or m, names | n, calls | c
    if not memory and not names:
        return None
    return Taken(number, helper, parameter.split("#")[0], " ".join(x.split("#")[0] if local(x) else x for x in t), memory, names, calls)


def stores(t, types, refs, free):
    """Do these tokens write to something that is no plain local variable? Returns what, or ""."""
    t = list(t)
    for i, x in enumerate(t):
        if word(x) and t[i + 1:i + 2] == ["("] and x not in LEAVES_ALONE and x not in free and x not in TYPES and x != "construct":
            return x + "()"
        if x in ("new", "delete"):
            return x
        if SETS.fullmatch(x):
            sides = []
            if x not in ("++", "--") or i and (word(t[i - 1]) or t[i - 1] in (")", "]")):
                a, depth = i, 0
                while a and (depth or t[a - 1] not in ("(", ",", "[", "{", "=", "?", ":", "&&", "||", "+", "-", "!")):
                    a -= 1
                    depth += (t[a] in (")", "]")) - (t[a] in ("(", "["))
                sides.append(t[a:i])
            else:
                sides.append(t[i + 1:i + 8])
            for s in sides:
                base = s[0] if s else ""
                if not (local(base) and base not in refs and "->" not in s and ("[" not in s or "[" in types.get(base, ""))):
                    return " ".join(y.split("#")[0] if local(y) else y for y in s)
    return ""


def beside(t, uses, types, refs, free):
    """A call in the same statement that may write and does not get the value itself: which comes first is open."""
    t = list(t)
    for i, x in enumerate(t):
        if word(x) and t[i + 1:i + 2] == ["("] and x not in LEAVES_ALONE and x not in free and x not in TYPES:
            e = end_of(t, i + 1)
            if i not in uses and any(not i < k < e for k in uses):
                return x + "()"
    return ""


def late(graph, free, may_set):
    """{(id of a node, helper, parameter): (argument, what can write before this use of it)} of a graph of logic.py;
    `graph.taken`: [(node, Taken, name)]."""
    from logic import after
    wrote, out = {}, {}

    def writes(n):
        if id(n) not in wrote:
            wrote[id(n)] = "" if n.kind in ("copy", "pass") else stores(n.t, graph.types, graph.refs, free)
        return wrote[id(n)]
    for mark, what, name in graph.taken:
        seen, todo = set(), [(n, "", frozenset([name] if name else [])) for n in after(mark)]
        while todo:
            n, dirty, names = todo.pop()  # names: the local variables that hold the value by now
            if n is mark or (id(n), bool(dirty), names) in seen:
                continue
            seen.add((id(n), bool(dirty), names))
            if n.kind == "copy":
                names = names | {n.t[0]} if n.t[1] in names or what.number in getattr(n.t[1], "of", ()) else names - {n.t[0]}
            else:
                put_in = len(n.t) > 1 and local(n.t[0]) and n.t[1] == "="
                uses = [k for k, x in enumerate(n.t) if what.number in getattr(x, "of", ()) or x in names and not (put_in and not k)]
                if uses:
                    by = dirty or what.memory and beside(n.t, uses, graph.types, graph.refs, free)
                    if by:
                        out.setdefault((id(n), what.helper, what.parameter), (what.text, by))
                if not dirty:
                    dirty = what.memory and writes(n) or next((x.split("#")[0] for k, x in enumerate(n.t) if x in what.locals and may_set(n.t, k)), "")
                names -= {x for k, x in enumerate(n.t) if x in names and may_set(n.t, k)}
            todo += [(m, dirty, names) for m in after(n)]
    return out


def differences(old, new, met_by, free, may_set):
    """[text] of the arguments that one version reads before something that can write and the other after
    it. `met_by`: the pairs of nodes that stand at the same place (logic.compare)."""
    found, met = (late(old, free, may_set), late(new, free, may_set)), (collections.defaultdict(set), collections.defaultdict(set))
    for m, n in met_by:
        met[0][id(m)].add(id(n))
        met[1][id(n)].add(id(m))
    out = []
    for side in (1, 0):
        for (n, helper, name), (text, by) in found[side].items():
            if any((m, helper, name) not in found[1 - side] for m in met[side][n]):
                out.append("%s %s `%s` at its call, before %s can change it" % (helper, "gets" if side else "got", text, by))
    return sorted(set(out))
