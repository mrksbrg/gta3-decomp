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
call of a function that is not known to write nothing. Source looks up in src/ what is no write after all: a
function of which every definition only reads, and a store to a variable of a plain type by its name, which
cannot change another one. Macros of the file are filled in first.

The second question (skipped()): does the call read an argument where the old text read nothing, because the
use stands behind a condition? `a->b` with an `a` that is nil then crashes the game, in a situation that
perhaps no run has. What can go wrong (dangers()): `->` and `*`, an index, a division, a call. It is
fine if the same was read, or found not to be nil, on every way to the call, or is read on every way on.
"""

import collections
import re

import cppscan
import guard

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
Taken = collections.namedtuple("Taken", "number helper parameter text memory locals calls dangers words holds")
# holds: the arguments of outer calls whose values this call copies; what changes later is its own affair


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


def marked(x, of):
    from logic import At
    return At(x, None, True, of)


def fill(t, macros, deep=0):
    """The tokens with the file's own macros filled in: `MEM(x, y, z) |= 1` is `pMem[...] |= 1`."""
    if not macros or deep > 5 or not any(x in macros for x in t):
        return t
    out, i, t = [], 0, list(t)
    while i < len(t):
        name = t[i]
        parameters, body = macros.get(name, (None, None))
        if body is None or parameters is not None and t[i + 1:i + 2] != ["("]:
            out.append(t[i])
            i += 1
            continue
        given = {}
        if parameters is not None:
            e, parts, depth = end_of(t, i + 1), [[]], 0
            for x in t[i + 2:e]:
                depth += (x in ("(", "[", "{")) - (x in (")", "]", "}"))
                if x == "," and not depth:
                    parts.append([])
                else:
                    parts[-1].append(x)
            if len(parts) != len(parameters):
                out.append(t[i])
                i += 1
                continue
            given, i = dict(zip(parameters, parts)), e
        of = getattr(name, "of", ())
        for x in body:  # what stands for an argument of a call still does
            out += given.get(x) or [marked(x, of) if of else x]
        i += 1
    return fill(out, macros, deep + 1)


def macros_of(text):
    """{name: (parameters or None, tokens)} of the macros that a file defines once and under no #if."""
    from logic import TOKEN
    out, often, depth = {}, collections.Counter(), 0
    for m in re.finditer(r"(?m)^[ \t]*#[ \t]*(\w+)[ \t]*((?:.*\\\n)*.*)$", cppscan.blank(text or "", True)):
        if m.group(1).startswith("if") or m.group(1) == "endif":
            depth += -1 if m.group(1) == "endif" else 1
        d = re.match(r"(\w+)(\([^()]*\))?(.*)", m.group(2).replace("\\\n", " "), re.S)
        if m.group(1) in ("define", "undef") and d:
            often[d.group(1)] += 1
            body = TOKEN.findall(d.group(3))
            if not depth and body and not {"#", "##"} & set(body) and (d.group(2) or re.search(r"[a-z]", d.group(3))):
                out[d.group(1)] = [p.strip() for p in d.group(2)[1:-1].split(",")] if d.group(2) else None, body
    return {k: v for k, v in out.items() if often[k] == 1 and "..." not in (v[0] or ())}


PLAIN = "(?:(?:unsigned|signed|long|short)\\s+)*(?:int|float|double|char|bool|bool8|int8|int16|int32|uint8|uint16|uint32|uint|long|short|unsigned|wchar)"


KEPT = {}  # {(repository, "commit:path"): its text without comments}


def kept(places):
    """The texts of these files, read with one process."""
    new = [p for p in places if (guard.REPO, p) not in KEPT]
    if new:
        found = guard.show_many(new)
        KEPT.update(((guard.REPO, p), cppscan.blank(found.get(p, "").replace("\r", ""))) for p in new)
    return [KEPT[guard.REPO, p] for p in places]


DECLARES = re.compile(r"\s*(?:(?:static|extern|const|volatile|struct|class)\s+)*(?!return\b|delete\b|case\b|goto\b|else\b|new\b|throw\b)"
                      r"[A-Za-z_][\w:<>]*(?:\s*[*&]+\s*|\s+)(?:const\s+)?(?:\w+\s*::\s*)*(?:[^;(){}=]*,[\s*&]*)?$")


class Source:
    """What src/ says about functions and variables. `tip`: a commit, or None for the files as they are;
    `texts`: further texts, of the step itself."""

    def __init__(self, tip, texts):
        self.tip, self.texts, self.found, self.free, self.plain = tip, tuple(t or "" for t in texts), {}, {}, {}
        self.arrays, self.own = {}, {}

    def files(self, name):
        """The texts that hold a name, without comments."""
        if name not in self.found:
            out = guard.git("grep", "-l", "-w", name, *([self.tip] if self.tip else []), "--", "src") or ""
            self.found[name] = [t for t in self.read(out.split("\n")) if t] + [cppscan.blank(t.replace("\r", "")) for t in self.texts if re.search(r"\b%s\b" % name, t)]
        return self.found[name]

    def read(self, paths):
        return kept([p if self.tip else ":" + p for p in paths if p.endswith((".cpp", ".h", ".inc", ".def"))])

    def only_reads(self, name):
        """Do all definitions of this name in src/ have a body that sets nothing and calls nothing? Then it does not
        matter which of them is called. Virtual ones, macros and names without a definition may write."""
        if name not in self.free:
            self.free[name] = self.judge(name)
        return self.free[name]

    def judge(self, name):
        from logic import TOKEN
        bodies = 0
        for text in self.files(name):
            if re.search(r"#[ \t]*define[ \t]+%s\b" % name, text):
                return False
            for m in re.finditer(r"\b%s\s*\(" % name, text):
                e, depth = m.end() - 1, 0
                while e < len(text):
                    depth += (text[e] == "(") - (text[e] == ")")
                    e += 1
                    if not depth:
                        break
                line = text[max(text.rfind(c, 0, m.start()) for c in ";{}") + 1:m.start()]
                if re.search(r"\bvirtual\b", line) or re.match(r"\s*(?:const\s*)?(?:override|=\s*0)\b", text[e:]):
                    return False
                b = re.match(r"\s*(?:const\s*)?(?:noexcept\s*)?([{:])", text[e:])
                if not b or b.group(1) == ":" and not re.match(r"\s*(?:const\s*)?:\s*\w+\s*\(", text[e:]):
                    continue  # a call or a declaration; `a ? f() : b`
                if not re.search(r"[\w>*&]\s*(?:\w+\s*::\s*)*$", line) or re.search(r"\b(?:if|while|for|switch|return|else)\b", line) or b.group(1) == ":":
                    return False  # not understood
                k, depth = e + b.end() - 1, 0
                start = k
                while k < len(text):
                    depth += (text[k] == "{") - (text[k] == "}")
                    k += 1
                    if not depth:
                        break
                t = TOKEN.findall(text[start:k])
                if any(SETS.fullmatch(x) or x in ("new", "delete", "asm", "__asm", "goto", "throw", "#") for x in t) or \
                        any(word(x) and t[i + 1:i + 2] == ["("] and x not in LEAVES_ALONE and x not in TYPES for i, x in enumerate(t)):
                    return False
                bodies += 1
        return bodies > 0

    def is_array(self, name):
        """Is everything in src/ that is declared with this name an array? Then the name alone is an address, which
        nothing can change; only the elements can."""
        if name not in self.arrays:
            seen, fine = 0, True
            for text in self.files(name):
                fine &= not re.search(r"#[ \t]*define[ \t]+%s\b" % name, text)
                text = re.sub(r"(?m)^[ \t]*#.*$", ";", text)
                for m in re.finditer(r"\b%s\b" % name, text):
                    before = text[max(text.rfind(c, 0, m.start()) for c in ";{}(") + 1:m.start()]
                    before = re.sub(r"^\s*(?:public|private|protected|else)\s*:?", "", before)
                    if DECLARES.match(before):
                        parameter = text[max(text.rfind(c, 0, m.start()) for c in ";{}(")] == "("  # `T a[]` is a pointer there
                        fine &= bool(re.match(r"\s*\[", text[m.end():m.end() + 80])) and not parameter
                        seen += 1
            self.arrays[name] = fine and seen > 0
        return self.arrays[name]

    def arrays_in(self, text):
        """The names of arrays that the file uses without an index: its own, and members of classes (`m_...`) in any header."""
        if text not in self.own:
            plain = cppscan.blank(text or "", True)
            names = {m.group(1) for m in re.finditer(r"(?m)^(?:(?:static|const)\s+)*[A-Za-z_][\w:]*\s*(?:\*\s*)?\b(\w+)\s*\[", plain)}
            names |= set(re.findall(r"[(,]\s*(m_\w+)(?=\s*[,)])", plain))
            self.own[text] = frozenset(n for n in names if re.search(r"[(,]\s*%s\s*[,)]" % n, plain) and self.is_array(n))
        return self.own[text]

    def is_plain(self, name, array, pointer=False):
        """Is everything in src/ that is declared with this name a number (or an array of numbers)? Then a store to it
        changes nothing with another name. Not what stands in a union. `pointer`: or a pointer, whose own value is meant."""
        if (name, array, pointer) not in self.plain:
            self.plain[name, array, pointer] = self.look(name, array, pointer)
        return self.plain[name, array, pointer]

    def look(self, name, array, pointer):
        seen = 0
        for text in self.files(name):
            for m in re.finditer(r"\bunion\b[^{;()]*\{", text):
                depth, k = 0, m.end() - 1
                while k < len(text):
                    depth += (text[k] == "{") - (text[k] == "}")
                    k += 1
                    if not depth:
                        break
                if re.search(r"\b%s\b" % name, text[m.end():k]):
                    return False
            if re.search(r"#[ \t]*define[ \t]+%s\b" % name, text):
                return False
            text = re.sub(r"(?m)^[ \t]*#.*$", ";", text)
            for m in re.finditer(r"\b%s\b" % name, text):
                before, then = text[max(text.rfind(c, 0, m.start()) for c in ";{}(") + 1:m.start()], text[m.end():m.end() + 80]
                before = re.sub(r"^\s*(?:public|private|protected|else)\s*:?", "", before)
                if re.match(r"\s*(?:(?:static|extern|const|volatile)\s+)*%s\s+(?:(?:\w+\s*::\s*)*|[^;(){}]*,\s*)$" % PLAIN, before):
                    if bool(re.match(r"\s*\[", then)) != array:
                        return False
                    seen += 1
                elif pointer and not array and re.match(r"\s*(?:(?:static|extern|const)\s+)*\w+\s*\*+\s*(?:\w+\s*::\s*)*$", before) and not re.match(r"\s*[\[(]", then) \
                        and not re.match(r"\s*(?:return|delete|case|else|new|throw)\b", before):
                    seen += 1
                elif DECLARES.match(before):
                    return False  # something else has this name, or a pointer
        return seen > 0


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
            if before == "&" and (t[i - 2] if i > 1 else "") in ("", "(", "{", ",") and then in ("", ")", "}", ","):
                continue  # where a variable stands never changes
            memory |= x in refs
            names.add(x)
        elif then == "(":
            memory |= x not in PURE  # it may read anything
            if x not in LEAVES_ALONE:
                if x not in free:
                    calls.add(x)
        elif before in (".", "->"):
            pass  # of what stands before it
        elif not CONSTANT.match(x) and (x not in free or then == "["):  # in `free`: an array, so an address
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


def chains(t, types, refs):
    """[(names of `a.b`, `a->b` or `a[i]`, does [] follow the last)] of the memory that these tokens read by its
    name, or None if they read some of it through something else: `*p`, `(*p).x`, a reference, a function."""
    t, out, i = without_casts(list(t)), [], 0
    while i < len(t):
        x = t[i]
        if x in ("->", ".") or x == "*" and (not i or t[i - 1] in ("(", ",", "=", "!", "-", "+", "*", "/", "&&", "||", "?", ":", "==", "!=", "<", ">", "[", "return")):
            return None
        if not word(x) and not local(x):
            i += 1
            continue
        if t[i + 1:i + 2] == ["::"]:
            i += 2
            continue
        if t[i + 1:i + 2] == ["("]:
            if x not in PURE and x not in TYPES:
                return None
            i += 1
            continue
        names, own, index = [x], local(x), False
        if own and x in refs:
            return None
        i += 1
        while i < len(t) and t[i] in (".", "->", "["):
            if t[i] == "[":
                e = end_of(t, i)
                if index or own and "[" not in types.get(x, ""):
                    return None
                inner = chains(t[i + 1:e], types, refs)
                if inner is None:
                    return None
                out, i, index = out + inner, e + 1, True
                if t[i:i + 1] in (["."], ["->"]):
                    return None  # a member of an element
            else:
                own = own and t[i] == "."
                names.append(t[i + 1])
                i += 2
                if t[i:i + 1] == ["("]:
                    return None
        if not own and not (x in TYPES or len(names) == 1 and CONSTANT.match(x)):
            out.append((tuple(n for n in names if not local(n)), index))
    return out


def taken(number, helper, parameter, given, by_reference, types, refs, free, macros=None):
    """What the call reads of this argument, or None if nothing of it can change before its use."""
    given = fill(given, macros)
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
    return Taken(number, helper, parameter.split("#")[0], " ".join(x.split("#")[0] if local(x) else x for x in t), memory, names, calls,
                 frozenset().union(*[dangers(p, free) for p in ([t] if parts is None else parts)]),
                 [chains(p, types, refs) for p in ([t] if parts is None else parts)],
                 frozenset(n for x in given for n in getattr(x, "of", ())) if parts is None else frozenset())


def bare(t):
    t = without_casts(list(t))
    while t[:1] == ["("] and end_of(t, 0) == len(t) - 1:
        t = without_casts(t[1:-1])
    return tuple(str(x) for x in t)


def start_of(t, i):
    """Where the operand that ends before t[i] starts: `f(x)->b[2]` in front of another `->`."""
    k = i
    while k:
        if t[k - 1] in (")", "]"):
            depth, k = 1, k - 1
            while k and depth:
                k -= 1
                depth += (t[k] in (")", "]")) - (t[k] in ("(", "["))
            if k and (word(t[k - 1]) and t[k - 1] != "return" or t[k - 1] == "]"):
                continue
        elif word(t[k - 1]):
            k -= 1
        else:
            break
        if k and t[k - 1] in (".", "->", "::"):
            k -= 1
        else:
            break
    return k


def operand(t, i):
    """The operand that starts at t[i], behind a `*` or a `/`."""
    e = i
    while e < len(t):
        if t[e] in ("(", "["):
            e = end_of(t, e) + 1
        elif word(t[e]) or t[e] in (".", "->", "::") or re.match(r"[\d.]", t[e]):
            e += 1
        else:
            break
        if e < len(t) and t[e] not in ("(", "[", ".", "->", "::") and t[e - 1] not in (".", "->", "::"):
            break
    return t[i:e]


def dangers(t, free=frozenset()):
    """What can go wrong when these tokens are evaluated: {("nil", a pointer), ("index", array, index), ("zero",
    divisor), ("call", function, arguments)}, each as tokens."""
    t, out = without_casts(list(t)), set()
    for i, x in enumerate(t):
        before, then = t[i - 1] if i else "", t[i + 1] if i + 1 < len(t) else ""
        if x == "->":
            out.add(("nil", bare(t[start_of(t, i):i])))
        elif x == "*" and (not before or before in ("(", ",", "=", "!", "-", "+", "*", "/", "&&", "||", "?", ":", "==", "!=", "<", ">", "[", "return")):
            out.add(("nil", bare(operand(t, i + 1))))
        elif x == "[":
            inner = bare(t[i + 1:end_of(t, i)])
            if not all(re.match(r"\d", y) or CONSTANT.match(y) or not word(y) for y in inner):
                out.add(("index", bare(t[start_of(t, i):i]), inner))
        elif x in ("/", "%", "/=", "%="):
            by = bare(operand(t, i + 1))
            if not (len(by) == 1 and (re.match(r"[\d.]*[1-9]", by[0]) or CONSTANT.match(by[0]))):
                out.add(("zero", by))
        elif word(x) and then == "(" and x not in LEAVES_ALONE and x not in free and x not in TYPES and x != "construct":
            out.add(("call", str(x), bare(t[i + 1:end_of(t, i + 1) + 1])))
    return frozenset(d for d in out if d[1] != ("this",))


def certain(t):
    """The part of a statement that is evaluated in any case."""
    return t[:next((k for k, x in enumerate(t) if x in ("&&", "||", "?")), len(t))]


def not_nil(t):
    """(0: where this test holds, or 1: where it does not, the pointer that is not nil there)"""
    t = bare(t)
    for end in (("==", "nil"), ("==", "NULL"), ("==", "0"), ("==", "nullptr")):
        if t[-2:] == end:
            return 1, ("nil", bare(t[:-2]))
    return 0, ("nil", t)


def skipped(graph, free, may_set):
    """[(the first statements after the call, helper, parameter, argument, what can go wrong)] of the arguments
    that are read at a call although nothing else on some way through it reads the same."""
    from logic import after
    nodes, before, todo, copies = {}, collections.defaultdict(list), [graph.first] + [m for m, _, _ in graph.taken], {}
    while todo:
        n = todo.pop()
        if id(n) in nodes:
            continue
        nodes[id(n)] = n
        if n.kind == "copy":
            copies.setdefault(n.t[0], set()).add(n.t[1])
        for k, m in enumerate(after(n)):
            before[id(m)].append((n, k))
            todo.append(m)

    def root(x):  # a parameter that is a copy of a variable of the caller
        seen = set()
        while x in copies and len(copies[x]) == 1 and "." in x.split("#")[-1] and x not in seen:
            seen.add(x)
            x = next(iter(copies[x]))
        return x
    rooted = lambda d: tuple(tuple(root(x) for x in p) if isinstance(p, tuple) else p for p in d)  # noqa: E731
    flat = lambda d: [x for p in d[1:] for x in (p if isinstance(p, tuple) else (p,))]  # noqa: E731
    of_memory = lambda d: d[0] == "call" or reads(flat(d), graph.types, graph.shared, free)[0]  # noqa: E731
    found = {}

    def facts(n):  # (what it evaluates, the variables it sets, does it write to memory)
        if id(n) not in found:
            if n.kind in ("copy", "pass"):
                found[id(n)] = frozenset(), {root(n.t[0])} if n.kind == "copy" and root(n.t[0]) == n.t[0] else set(), False
            else:
                t = fill(n.t, graph.macros)
                put_in = len(t) > 1 and local(t[0]) and t[1] == "="
                sets = {root(x) for k, x in enumerate(t) if local(x) and (put_in and not k or may_set(t, k))}
                found[id(n)] = frozenset(rooted(d) for d in dangers(certain(list(t)), free)), sets, bool(stores(t, graph.types, graph.shared, free))
        return found[id(n)]

    def kept(ds, n):
        _, sets, wrote = facts(n)
        return frozenset(d for d in ds if not (sets & set(flat(d)) or wrote and of_memory(d))) if sets or wrote else ds

    def behind(n, k, ds):
        ds = kept(ds | facts(n)[0], n)
        if n.kind == "test":
            side, d = not_nil(n.t)
            if side == k:
                ds |= {rooted(d)}
        return ds
    known = {id(graph.first): frozenset()}  # what is certain to have been evaluated on every way
    todo = [graph.first]
    while todo:
        n = todo.pop()
        for k, m in enumerate(after(n)):
            now = behind(n, k, known[id(n)])
            if id(m) in known:
                now &= known[id(m)]
                if now == known[id(m)]:
                    continue
            known[id(m)] = now
            todo.append(m)
    out = []
    for mark, what, name in graph.taken:
        if id(mark) not in known:
            continue
        for d in sorted(what.dangers, key=str):
            want = rooted(d)
            if d[0] == "call" and d[1] in free:
                continue
            if want in known[id(mark)]:
                continue
            seen, todo, lost = set(), [(m, True) for m in after(mark)], False
            while todo and not lost:
                n, same = todo.pop()  # same: the text still means what it meant at the call
                if (id(n), same) in seen:
                    continue
                seen.add((id(n), same))
                if any(what.number in getattr(x, "of", ()) for x in certain(list(n.t))) or same and want in facts(n)[0]:
                    continue
                same = same and bool(kept(frozenset([want]), n))
                ways = after(n)
                lost = not ways
                for k, m in enumerate(ways):
                    if not (same and n.kind == "test" and not_nil(n.t)[0] == k and rooted(not_nil(n.t)[1]) == want):
                        todo.append((m, same))
            if lost:
                first, todo, seen = set(), after(mark), set()
                while todo:
                    n = todo.pop()
                    if id(n) in seen:
                        continue
                    seen.add(id(n))
                    if n.kind in ("copy", "pass"):
                        todo += after(n)
                    else:
                        first.add(id(n))
                out.append((first, what.helper, what.parameter, what.text, d))
    return out


def stores(t, types, refs, free):
    """Do these tokens write to something that is no plain local variable? Returns what, or ""."""
    return next((text for text, _ in stored(t, types, refs, free)), "")


def stored(t, types, refs, free):
    """[(text, tokens or None if it is a call)] of what these tokens write to besides plain local variables."""
    t, out = list(t), []
    if len(t) == 6 and local(t[0]) and [t[1], t[3], t[5]] == ["=", "[", "]"] and re.match(r"turn__\d", t[4]):
        return out  # the next row in `for(const Row &row : aRows)`, as logic.over_table() writes it: the reference goes to it
    for i, x in enumerate(t):
        if word(x) and t[i + 1:i + 2] == ["("] and x not in LEAVES_ALONE and x not in free and x not in TYPES and x != "construct":
            out.append((x + "()", None))
        if x in ("new", "delete"):
            out.append((x, None))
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
                    out.append((" ".join(y.split("#")[0] if local(y) else y for y in s), s))
    return out


def apart(place, what, types, refs, source):
    """Can a store to this place certainly not change what the argument reads? Both are read and written by
    their names, all of them plain numbers, and no name is in both."""
    if place is None or source is None or any(c is None for c in what.words):
        return False
    place = list(place)
    e = place.index("[") if "[" in place else len(place)
    if any(x in ("*", "(", "&") for x in place[:e]) or e < len(place) and end_of(place, e) != len(place) - 1:
        return False
    name = place[e - 1] if e else ""
    if not word(name) or local(name):
        return False
    every = [c for part in what.words for c in part]
    return bool(every) and not any(name in names for names, _ in every) and source.is_plain(name, e < len(place)) and \
        all(names and source.is_plain(names[-1], index, True) for names, index in every)


def beside(t, uses, types, refs, free):
    """A call in the same statement that may write and does not get the value itself: which comes first is open."""
    t = list(t)
    for i, x in enumerate(t):
        if word(x) and t[i + 1:i + 2] == ["("] and x not in LEAVES_ALONE and x not in free and x not in TYPES:
            e = end_of(t, i + 1)
            if i not in uses and any(not i < k < e for k in uses):
                return x + "()"
    return ""


def late(graph, free, may_set, source=None):
    """{(id of a node, helper, parameter): (argument, what can write before this use of it)} of a graph of logic.py;
    `graph.taken`: [(node, Taken, name)]."""
    from logic import after
    wrote, out = {}, {}

    def writes(n):
        if id(n) not in wrote:
            wrote[id(n)] = [] if n.kind in ("copy", "pass") else stored(text(n), graph.types, graph.shared, free)
        return wrote[id(n)]

    def text(n):
        return fill(n.t, graph.macros)
    inner = collections.defaultdict(list)
    for mark, what, _ in graph.taken:
        inner[id(mark)].append(what)
    parameters = {name for _, _, name in graph.taken}
    for mark, what, name in graph.taken:
        seen, todo = set(), [(n, "", frozenset([name] if name else []), frozenset()) for n in after(mark)]
        while todo:
            # names: the local variables that hold the value by now, copied: the calls further in that copied it in time
            n, dirty, names, copied = todo.pop()
            if n is mark or (id(n), bool(dirty), names, copied) in seen:
                continue
            seen.add((id(n), bool(dirty), names, copied))
            if not dirty:
                copied |= {w.number for w in inner.get(id(n), ()) if what.number in w.holds}
            has = lambda x: what.number in getattr(x, "of", ()) and not copied & set(x.of)  # noqa: E731
            if n.kind == "copy":
                # put into an ordinary variable it is safe there, and logic.compare() itself follows which variable holds what
                stays = not dirty and not what.memory and len(what.locals) == 1 and re.fullmatch(r"\w+", what.text) and n.t[0] not in parameters and n.t[0] not in graph.kept_places
                names = names | {n.t[0]} if (n.t[1] in names or has(n.t[1])) and not stays else names - {n.t[0]}
            else:
                t = text(n)
                put_in = len(t) > 1 and local(t[0]) and t[1] == "="
                uses = [k for k, x in enumerate(t) if has(x) or x in names and not (put_in and not k)]
                if uses:
                    by = dirty or what.memory and beside(t, uses, graph.types, graph.shared, free)
                    if by:
                        out.setdefault((id(n), what.helper, what.parameter), (what.text, by))
                if not dirty:
                    dirty = what.memory and next((by for by, place in writes(n) if not apart(place, what, graph.types, graph.shared, source)), "") or \
                        next((x.split("#")[0] for k, x in enumerate(t) if x in what.locals and may_set(t, k)), "")
                names -= {x for k, x in enumerate(t) if x in names and may_set(t, k)}
            todo += [(m, dirty, names, copied) for m in after(n)]
    return out


def differences(old, new, met_by, free, may_set, source=None):
    """look(), and if it finds something, again with what src/ says about the functions and variables."""
    out = look(old, new, met_by, free, may_set)
    if out and source:
        out = look(old, new, met_by, free, may_set, source)
    while out and source:
        found = {x for t in out for x in re.findall(r"before (\w+)\(\) can change it$|`(\w+)[^`]*` is called$|^$", t) for x in x if x}
        more = {x for x in found - free if source.only_reads(x)}
        if not more:
            break
        free = free | more
        out = look(old, new, met_by, free, may_set, source)
    return out


def look(old, new, met_by, free, may_set, source=None):
    """[text] of the arguments that one version reads before something that can write and the other after
    it. `met_by`: the pairs of nodes that stand at the same place (logic.compare)."""
    found, met = (late(old, free, may_set, source), late(new, free, may_set, source)), (collections.defaultdict(set), collections.defaultdict(set))
    for m, n in met_by:
        met[0][id(m)].add(id(n))
        met[1][id(n)].add(id(m))
    out = []
    for side in (1, 0):
        for (n, helper, name), (text, by) in found[side].items():
            if any((m, helper, name) not in found[1 - side] for m in met[side][n]):
                out.append("%s %s `%s` at its call, before %s can change it" % (helper, "gets" if side else "got", text, by))
    out, more = sorted(set(out)), []
    was = skipped(old, free, may_set)
    for first, helper, name, text, d in skipped(new, free, may_set):
        if any(o[1:4] == (helper, name, text) and any(met[1][n] & o[0] for n in first) for o in was):
            continue  # the old call did the same
        what = " ".join(x.split("#")[0] if local(x) else x for p in d[1:] for x in (p if isinstance(p, tuple) else (p,)))
        more.append("%s gets `%s` at its call, also where the old text did not read it: %s" % (helper, text, {
            "nil": "`%s` may be nil", "index": "`%s` may be no index", "zero": "`%s` may be 0", "call": "`%s` is called"}[d[0]] % what))
    return out + sorted(set(more))
