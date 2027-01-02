#!/usr/bin/env python
"""Does a function still do the same at the same place, with its helpers filled in?

    python tools/refactoring/logic.py [COMMIT...]      # default: the working tree against HEAD

"Replayed lines" only says that runs execute what changed. A condition that lost an operand is
noticed only if the data of some run make that operand decide. So the old and the new text are
compared here as well. Each version of a changed function becomes a graph: one node for every
statement and for every operand of a condition, with arrows to what comes next. Calls of functions
that are new, changed, gone, or called more or less often than before are replaced by their bodies.
Then both graphs are walked side by side. They have to say the same at every step. So negation, De
Morgan, early returns, `else`, merged and nested conditions make no difference, but another operand
or order does.

`if(c) A` and then `if(!c) B` is `if(c) A else B`, if nothing in A can change c: see Graph.paired().

Local variables may have other names, if they have the same type and always hold the same value: a
parameter is a copy of what the call gives it. What is not a local variable stands in the place of
the parameter. early.py looks whether an argument such as `a->b` may change between the call, where it
is read now, and its use, where it was read. Types of other expressions are not checked. A function that is given a variable may set it, unless no function of that
name takes a reference. A constant start value may be set later, in a helper: see starts.py. Whatever cannot be read or matched is a difference: then the step needs
identical code.
"""

import bisect
import collections
import contextlib
import csv
import functools
import itertools
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import early  # noqa: E402
import fields  # noqa: E402
import packed  # noqa: E402
import guard  # noqa: E402
import hiddenreturn  # noqa: E402
import names  # noqa: E402
import numbertypes  # noqa: E402
import ownrefs  # noqa: E402
import owned  # noqa: E402
import reach  # noqa: E402
import splits  # noqa: E402
import starts  # noqa: E402
import taken  # noqa: E402

TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\.?\d(?:[eE][+-]|[\w.])*|[A-Za-z_]\w*|->\*?|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||::|[-+*/%&|^]=|\S')
KEYWORDS = {"return", "delete", "new", "goto", "else", "case", "default", "break", "continue", "if", "for", "while", "do", "switch", "sizeof", "throw", "typedef", "using", "extern"}
MODIFIERS = {"const", "static", "unsigned", "signed", "struct", "class", "enum", "register", "volatile", "long", "short"}
OPEN, CLOSE = {"(": ")", "[": "]", "{": "}"}, {")", "]", "}"}
TRUE, FALSE = {"true", "TRUE", "1"}, {"false", "FALSE", "0"}
SAME = {"int32": "int", "uint": "uint32"}  # types with two names
READ = "docs/refactoring/read-steps.csv"  # steps older than this check that it cannot settle, each read by hand
MOST = 60000  # steps of one walk


class Unreadable(Exception):
    pass


class At(str):
    """A token that knows its place: (line, number). `given`: it came as the argument of a call."""
    __slots__ = ("at", "given", "of", "born")

    def __new__(cls, text, at, given=False, of=(), born=False):
        x = str.__new__(cls, text)
        x.at, x.given, x.of, x.born = at, given, of, born  # of: the arguments that it is part of (early.py)
        return x


class Born(str):
    """The name of a variable where it is declared, in a text without places. In one with places, At.born says it."""
    __slots__ = ()
    born = True


def born(x):
    """`x`, the name of a variable where it is declared with a value: see on() in compare()"""
    return At(x, x.at, x.given, x.of, True) if isinstance(x, At) else Born(x)


def plainly(statements):
    """The same statements without that mark: the start values count where they stand"""
    out = []
    for s in statements:
        if s[0] == "do" and s[1] and getattr(s[1][0], "born", False):
            x = s[1][0]
            s = "do", [At(x, x.at, x.given, x.of) if isinstance(x, At) else str(x)] + list(s[1][1:])
        out.append(s)
    return out


def like(text, x, given=False):
    """The text as a token at the place of x, if that has one."""
    if not isinstance(x, At):
        return Born(text) if isinstance(x, Born) else text
    return At(text, x.at, given or x.given, x.of, x.born)


def word(t):
    return bool(re.match(r"[A-Za-z_]", t))


def end_of(t, i):
    """The place of the bracket that closes t[i]."""
    depth = 0
    for k in range(i, len(t)):
        depth += (t[k] in OPEN) - (t[k] in CLOSE)
        if not depth:
            return k
    raise Unreadable("unbalanced")


def split(t, sep):
    out, depth, last = [], 0, 0
    for i, x in enumerate(t):
        depth += (x in OPEN) - (x in CLOSE)
        if x == sep and not depth:
            out.append(t[last:i])
            last = i + 1
    return out + [t[last:]]


# ---------------------------------------------------------------------------
# reading a function. Statements are tuples:
#   ("do", tokens) ("if", tokens, then, else) ("loop", init, condition, step, body) ("until", body, condition)
#   ("switch", tokens, body) ("case", tokens) ("label", name) ("goto", name) ("break",) ("continue",)
#   ("return", tokens) ("block", [statements])

def over_table(head, depth):
    """The three parts of a counted for, and what stands first in its body, for the head of `for(const Row &row : aRows)`. C++ defines it so for an
    array: every turn has a `row` of its own, which is aRows[turn]. The array has to be a plain name. The number of its rows is a name, too: it is
    the same before and after a step only if the array's name is."""
    if ":" not in head or "?" in head:
        raise Unreadable("a for")
    at = head.index(":")
    kind, table = head[:at], head[at + 1:]
    if len(table) != 1 or not word(table[0]) or len(kind) < 2 or not word(kind[-1]) or not all(word(x) or x in ("&", "*", "::") for x in kind):
        raise Unreadable("a for over something else than a plain name")
    turn = "turn__%d" % depth
    return [["int", turn, "=", "0"], [turn, "<", "rows__of__" + table[0]], ["++", turn]], kind + ["=", table[0], "[", turn, "]", ";"][:-1]


class Reader:
    """Reads a body, and gives every local variable a name of its own: `x#3`."""

    def __init__(self, text, parameters, line=None):
        """`line`: that of the text's beginning, if the tokens should know their places"""
        found = TOKEN.findall(text)
        if line is not None:
            ends = [m.start() for m in re.finditer("\n", text)]
            found = [At(m.group(), (line + bisect.bisect_left(ends, m.start()), k)) for k, m in enumerate(TOKEN.finditer(text))]
        self.t, self.i, self.types, self.scopes, self.number = found, 0, {}, [{}], itertools.count(1)
        self.parameters, self.refs = [], set()
        for p in parameters:
            t = TOKEN.findall(p)
            if not t or t == ["void"]:
                continue
            t = split(t, "=")[0]
            k = next((k for k in range(len(t) - 1, 0, -1) if word(t[k])), None) if len([x for x in t if word(x) and x not in MODIFIERS]) > 1 or t[-1] not in ("*", "&") and len(t) > 1 else None
            if k is None:
                self.parameters.append((None, " ".join(t)))
            else:
                self.parameters.append((self.declare(t[k], t[:k] + t[k + 1:]), " ".join(t[:k] + t[k + 1:])))
        self.scopes.append({})

    def declare(self, name, kind):
        new = "%s#%d" % (name, next(self.number))
        self.scopes[-1][name] = new
        if "&" in kind:
            self.refs.add(new)
        self.types[new] = " ".join(SAME.get(x, x) for x in kind if x not in ("const", "&", "static", "register", "struct", "class", "enum"))
        return like(new, name)

    def named(self, t):
        """The tokens, with local variables under their own names."""
        out = []
        for i, x in enumerate(t):
            if word(x) and (not i or t[i - 1] not in ("->", ".", "::")) and t[i + 1:i + 2] != ["::"]:
                x = like(next((s[x] for s in reversed(self.scopes) if x in s), x), x)
            out.append(x)
        return out

    def next(self):
        if self.i >= len(self.t):
            raise Unreadable("ends early")
        return self.t[self.i]

    def take(self, x):
        if self.next() != x:
            raise Unreadable("%s instead of %s" % (self.t[self.i], x))
        self.i += 1

    def bracket(self):
        if self.next() != "(":
            raise Unreadable("no bracket")
        e = end_of(self.t, self.i)
        t = self.t[self.i + 1:e]
        self.i = e + 1
        return t

    def simple(self):
        """The tokens up to the next semicolon."""
        a, depth = self.i, 0
        while True:
            x = self.next()
            if x in CLOSE and not depth:
                raise Unreadable("a statement without an end")
            depth += (x in OPEN) - (x in CLOSE)
            self.i += 1
            if x == ";" and not depth:
                return self.t[a:self.i - 1]

    def block(self):
        self.take("{")
        self.scopes.append({})
        out = []
        while self.next() != "}":
            bare = self.next() == "{"  # brackets of their own: their statements go into the list around them, which does not say where they end
            out += plainly(self.statement()) if bare else self.statement()
        self.i += 1
        self.scopes.pop()
        return out

    def scoped(self):
        self.scopes.append({})
        out = self.statement()
        self.scopes.pop()
        return out

    def statement(self):
        x = self.next()
        if x == "{":
            return self.block()
        if x == ";":
            self.i += 1
            return []
        if x in ("if", "switch", "while"):
            self.i += 1
            head = self.named(self.bracket())
            body = self.scoped()
            while x == "switch" and body and body[-1][0] == "case":
                body = body + self.scoped()  # a switch without braces: its cases, then one statement
            if x == "while":
                return [("loop", [], head, [], body)]
            if x == "switch":
                return [("switch", head, body)]
            other = []
            if self.i < len(self.t) and self.t[self.i] == "else":
                self.i += 1
                other = self.scoped()
            return [("if", head, body, other)]
        if x == "for":
            self.i += 1
            parts, each = split(self.bracket(), ";"), []
            if len(parts) == 1:
                parts, each = over_table(parts[0], len(self.scopes))
            if len(parts) != 3:
                raise Unreadable("a for")
            self.scopes.append({})
            first = plainly(self.plain(parts[0]))  # they live on in the body, and stay where they are
            test, step = self.named(parts[1]), [("do", self.named(s)) for s in split(parts[2], ",") if s]
            if each:
                self.scopes.append({})
                body = self.plain(each) + self.scoped()
                self.scopes.pop()
            else:
                body = self.scoped()
            self.scopes.pop()
            return [("loop", first, test, step, body)]
        if x == "do":
            self.i += 1
            body = self.scoped()
            self.take("while")
            head = self.named(self.bracket())
            self.take(";")
            return [("until", body, head)]
        if x in ("case", "default"):
            a = self.i
            while self.next() != ":":
                self.i += 1
            self.i += 1
            return [("case", self.t[a + 1:self.i - 1] if x == "case" else None)]
        if word(x) and x not in KEYWORDS and self.t[self.i + 1:self.i + 2] == [":"]:
            self.i += 2
            return [("label", x)]
        if x in ("break", "continue"):
            self.i += 1
            self.take(";")
            return [(x,)]
        if x == "goto":
            t = self.simple()
            return [("goto", t[1])]
        if x == "return":
            return [("return", self.named(self.simple()[1:]))]
        if x in ("else", "try", "catch", "asm", "__asm"):
            raise Unreadable(x)
        if x in ("struct", "class", "union", "enum", "typedef"):
            t = self.simple()
            if "{" in t or x == "typedef":
                return [("do", t)]  # a type of its own: word for word
            return self.plain(t)
        return self.plain(self.simple())

    def plain(self, t):
        """A statement without braces: a declaration sets each of its variables that has a value."""
        if not t:
            return []
        i = 0
        while i < len(t) and t[i] in MODIFIERS:
            i += 1
        if t[0] not in KEYWORDS and i < len(t) and (word(t[i]) or i):
            if word(t[i]) and not (i and any(m in ("unsigned", "signed", "long", "short") for m in t[:i]) and (i + 1 == len(t) or t[i + 1] in ("=", ",", "[", "("))):
                i += 1
            while t[i:i + 1] == ["::"]:
                i += 2
            if t[i:i + 1] == ["<"] and ">" in t[i:]:
                i = t.index(">", i) + 1
            kind, k = t[:i], i
            while k < len(t) and t[k] in ("*", "&", "const"):
                k += 1
            if k < len(t) and word(t[k]) and t[k] not in KEYWORDS and t[k + 1:k + 2] in ([], ["="], [","], ["("], ["["]) and kind:
                return self.declaration(kind, split(t[i:], ","))
        out = split(t, ",")
        return [("do", self.named(x)) for x in out] if len(out) > 1 and t[0] not in KEYWORDS else [("do", self.named(t))]

    def declaration(self, kind, parts):
        out = []
        for p in parts:
            k = 0
            while p[k] in ("*", "&", "const"):
                k += 1
            name, rest = p[k], p[k + 1:]
            size = []
            while rest[:1] == ["["]:
                e = end_of(rest, 0)
                size += rest[:e + 1]
                rest = rest[e + 1:]
            value = self.named(rest)
            new = self.declare(name, kind + p[:k] + size)
            if "static" in kind:
                out.append(("do", ["static"] + kind + p[:k] + [new] + size + value))
            elif rest[:1] == ["="]:
                out.append(("do", [born(new)] + value))
            elif rest:
                out.append(("do", [new, "="] + ["construct"] + value))
            elif "&" in p[:k]:
                raise Unreadable("a reference to nothing")
        return out


def expanded(text):
    """The text of a function with its own macros without arguments filled in, where they hold. The
    lines keep their numbers."""
    for m in list(re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)(?!\()((?:.*\\\n)*.*)$", text))[::-1]:
        value = " ".join(m.group(2).replace("\\\n", " ").split())
        end = re.compile(r"(?m)^[ \t]*#[ \t]*(?:undef|define)[ \t]+%s\b" % m.group(1)).search(text, m.end())
        end = end.start() if end else len(text)
        text = text[:m.end()] + re.sub(r"\b%s\b" % m.group(1), lambda _: value, text[m.end():end]) + text[end:]
    return text


Known = collections.namedtuple("Known", "name body parameters types kind owner static refs")


def read(function, text, places=False):
    """A function as Known. `text`: as the build compiles it. `places`: the tokens know their lines."""
    if places and re.search(r"(?m)^[ \t]*#[ \t]*(?:if|el|endif)", cppscan.blank(text, True)):
        raise Unreadable("an #if of which it is not known what the build compiles")
    plain = expanded(cppscan.blank(text, True))
    plain = re.sub(r"(?m)^[ \t]*#(?:.*\\\n)*.*$", lambda m: "\n" * m.group().count("\n"), plain)
    # a macro that is a whole statement: `INITSAVEBUF` has no semicolon
    plain = re.sub(r"(?<=[;{}])(\s*\b[A-Z][A-Z0-9_]{3,}(?:\([^;{}\n]*\))?)(?=[ \t]*\n\s*[\w}*])", r"\1;", plain)
    at = cppscan.blank(plain).index("{")
    r = Reader(plain[at:], reach.parameters(function._replace(text=text)), function.start + plain.count("\n", 0, at) if places else None)
    body = r.block()
    if r.i != len(r.t) and r.t[r.i:] != [";"]:
        raise Unreadable("more than one body")
    short = function.name.split("::")[-1]
    head = TOKEN.findall(cppscan.blank(plain[:at]))
    kind = head[:head.index(short)] if short in head else []
    while kind[-1:] == ["::"]:
        kind = kind[:-2]
    owner = function.name.rsplit("::", 1)[0] if "::" in function.name else ""
    return Known(function.name, body, r.parameters, r.types, " ".join(x for x in kind if x not in ("static", "const", "inline", "&")), owner, "static" in kind, frozenset(r.refs))


# ---------------------------------------------------------------------------
# the graph

class Node:
    __slots__ = ("kind", "t", "next", "deep", "mark")

    def __init__(self, kind, t=(), after=()):
        self.kind, self.t, self.next = kind, tuple(t), after  # "do", "test" (yes, no), "switch", "return", "pass"
        self.mark = None  # of a "pass": the place of a call that is filled in, or of a `return`; only for executed()


LEVELS = {op: n for n, ops in enumerate(("||", "&&", "|", "^", "&", "== !=", "< > <= >=", "<< >>", "+ -", "* / %"), 3) for op in ops.split()}
ASSIGN = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
NUMBERS = {"int", "float", "double", "char", "bool", "bool8", "int8", "int16", "int32", "uint8", "uint16", "uint32", "uint", "uchar", "unsigned", "signed", "long", "short", "size_t", "RwReal", "RwInt32", "RwUInt8", "eLevelName"}


class Expression:
    """Reads an expression and writes it with only the brackets it needs."""

    def __init__(self, t):
        self.t, self.i = t, 0

    def next(self, k=0):
        return self.t[self.i + k] if self.i + k < len(self.t) else ""

    def all(self):
        out = self.comma()
        if self.i != len(self.t):
            raise Unreadable("not one expression")
        return out

    def comma(self):
        out = self.assign()[0]
        while self.next() == ",":
            self.i += 1
            out = out + [","] + self.assign()[0]
        return out

    def assign(self):
        left, level = self.choice()
        if self.next() in ASSIGN and self.next():
            op = self.next()
            self.i += 1
            return left + [op] + self.assign()[0], 1
        return left, level

    def choice(self):
        test, level = self.binary(3)
        if self.next() != "?":
            return test, level
        self.i += 1
        yes = self.assign()[0]
        if self.next() != ":":
            raise Unreadable("half a choice")
        self.i += 1
        return self.needs((test, level), 3) + ["?"] + yes + [":"] + self.assign()[0], 2

    @staticmethod
    def needs(part, level):
        return part[0] if part[1] >= level else ["("] + part[0] + [")"]

    def binary(self, level):
        left = self.unary()
        while LEVELS.get(self.next(), 0) >= level:
            op = self.next()
            self.i += 1
            right = self.binary(LEVELS[op] + 1)
            left = self.needs(left, LEVELS[op]) + [op] + self.needs(right, LEVELS[op] + (op not in ("&&", "||"))), LEVELS[op]
        return left

    def unary(self):
        x = self.next()
        if x in ("!", "-", "+", "~", "*", "&", "++", "--"):
            self.i += 1
            part = self.unary()
            if x in ("-", "+", "&") and part[0][0][0] == x:
                raise Unreadable("two signs")
            return [x] + self.needs(part, 13), 13
        if x == "(":
            e = end_of(self.t, self.i)
            inside, then = self.t[self.i + 1:e], self.t[e + 1] if e + 1 < len(self.t) else ""
            kind = inside and all(word(y) and "#" not in y or y in ("*", "&", "::") for y in inside) and (inside[-1] in ("*", "&") or not {"*", "&"} & set(inside))
            if kind and (then[:1] in "\"'" or then == "(" or word(then) or re.match(r"\.?\d", then) or then == "!"
                         or then in ("-", "*", "&", "~") and (inside[-1] == "*" or NUMBERS & set(inside))) and then:
                self.i = e + 1
                return ["("] + inside + [")"] + self.needs(self.unary(), 13), 13
        return self.postfix()

    def postfix(self):
        x = self.next()
        if x == "(":
            e = end_of(self.t, self.i)
            inner = Expression(self.t[self.i + 1:e])
            left = inner.comma(), 0 if len(split(self.t[self.i + 1:e], ",")) > 1 else None
            if inner.i != len(inner.t):
                raise Unreadable("a bracket")
            if left[1] is None:
                again = Expression(self.t[self.i + 1:e])
                left = again.assign()
            self.i = e + 1
        elif x in KEYWORDS and x != "sizeof" or not x:
            raise Unreadable(x)
        elif x == "::" or word(x):
            out = []
            while True:
                if self.next() == "::":
                    out.append("::")
                    self.i += 1
                if not word(self.next()):
                    raise Unreadable("a name")
                out.append(self.next())
                self.i += 1
                if out[-1].endswith("_cast") and self.next() == "<":
                    e = self.t.index(">", self.i)
                    out += self.t[self.i:e + 1]
                    self.i = e + 1
                    break
                if self.next() != "::":
                    break
            left = out, 15
        elif re.match(r"\.?\d|[\"']", x):
            left = [x], 15
            self.i += 1
            while x[0] == '"' and self.next()[:1] == '"':
                left[0].append(self.next())
                self.i += 1
        else:
            raise Unreadable(x)
        while True:
            x = self.next()
            if x in ("->", "."):
                left = self.needs(left, 14) + [x, self.next(1)], 14
                if not word(self.next(1)):
                    raise Unreadable("a member")
                self.i += 2
            elif x in ("(", "["):
                e = end_of(self.t, self.i)
                inner = Expression(self.t[self.i + 1:e])
                left = self.needs(left, 14) + [x] + (inner.all() if inner.t else []) + [OPEN[x]], 14
                self.i = e + 1
            elif x in ("++", "--"):
                left = self.needs(left, 14) + [x], 14
                self.i += 1
            else:
                return left


@functools.lru_cache(100000)
def bare(t):
    """The tokens with only the brackets they need, if they are an expression."""
    try:
        return tuple(Expression(list(t)).all())
    except (Unreadable, IndexError, ValueError):
        return t


def tidy(t, owners):
    """The tokens without what makes no difference: `this->`, the own class, needless brackets."""
    while True:
        some = tuple(simpler(t, owners))  # the cache would give back equal tokens of another place
        new = list((bare.__wrapped__ if any(isinstance(x, (At, Born)) for x in some) else bare)(some))
        if new == list(t):
            return new
        t = new


def its_place(t, i):
    """Is t[i:] `(&place)`, a plain place in brackets with nothing behind that binds closer than the `*` before it?"""
    e = end_of(t, i)
    inside = outside(t[i + 2:e])
    return bool(inside) and word(inside[0]) and inside[0] not in KEYWORDS and t[e + 1:e + 2] not in (["["], ["."], ["->"], ["("], ["++"], ["--"]) \
        and all(word(x) or x in ("->", ".", "::", "[", "]", "(", ")") for x in inside) \
        and not any(word(x) and word(y) for x, y in zip(inside, inside[1:]))


def simpler(t, owners):
    t = list(t)
    while True:
        n, out, i = len(t), [], 0
        while i < len(t):
            x, last = t[i], out[-1] if out else ""
            if x == "this" and t[i + 1:i + 2] == ["->"]:
                i += 2
            elif t[i + 1:i + 2] == ["::"] and last != "::" and word(x) and (owners.leaves_out(x, t[i + 2:i + 4]) if isinstance(owners, names.Owners) else x in owners):
                i += 2
            elif x == "::" and not word(last or "("):
                i += 1
            elif x == "(" and t[i + 1:i + 2] == ["&"] and t[i + 3:i + 5] == [")", "->"]:
                out += [t[i + 2], "."]
                i += 5
            elif x == "(" and t[i + 1:i + 2] == ["*"] and t[i + 3:i + 5] == [")", "."]:
                out += [t[i + 2], "->"]
                i += 5
            elif x == "&" and t[i + 1:i + 2] == ["*"] and (not last or not (word(last) or last in (")", "]"))):
                i += 2
            elif x == "*" and t[i + 1:i + 2] == ["&"]:
                i += 2
            elif x == "*" and t[i + 1:i + 3] == ["(", "&"] and (not last or last in KEYWORDS or not (word(last) or last[0].isdigit() or last in (")", "]"))) and its_place(t, i + 1):
                e = end_of(t, i + 1)
                out += t[i + 3:e]
                i = e + 1
            elif x == "(" and t[i + 2:i + 3] == [")"] and not (word(last) and last not in KEYWORDS or last in (")", "]", ">")) \
                    and not (t[i + 3:i + 4] and (word(t[i + 3]) or t[i + 3][0].isdigit() or t[i + 3] in ("(", "-", "*", "&", "!"))) :
                out.append(t[i + 1])
                i += 3
            elif x == "(" and (not last or last in ("=", "(", ",", "return", "[")) and end_of(t, i) + 1 in range(len(t) + 1) \
                    and (end_of(t, i) + 1 == len(t) or t[end_of(t, i) + 1] in (")", ",", "]")) and len(split(t[i + 1:end_of(t, i)], ",")) == 1:
                e = end_of(t, i)
                out += t[i + 1:e]
                i = e + 1
            else:
                out.append(x)
                i += 1
        t = out
        if len(t) == n:
            return t


def fresh(tree, mark):
    """The tokens or statements with other names for their local variables."""
    if isinstance(tree, str):
        return like(tree + mark, tree) if "#" in tree and tree[0] not in "\"'" else tree
    if isinstance(tree, (list, tuple)):
        return type(tree)(fresh(x, mark) for x in tree)
    return tree


def put(tree, places):
    """The tokens or statements with some of them replaced by several: {token: tokens}."""
    if isinstance(tree, list) and (not tree or isinstance(tree[0], str)):
        out = []
        for i, x in enumerate(tree):
            g = places.get(x)
            if g is None:
                out.append(x)
            elif len(g) == 1 or all(re.match(r"\w|->|\.|::", y) for y in g) or tree[i - 1:i] in (["("], [","], ["{"]) and tree[i + 1:i + 2] in ([")"], [","], ["}"]):
                out += g
            else:
                out += ["("] + g + [")"]
        return out
    if isinstance(tree, (list, tuple)):
        return type(tree)(put(x, places) for x in tree)
    return tree


def single_fields(tree, p, names):
    """The tokens or statements with `p.field` as a variable of its own, `names[field]`, and p, handed on as a whole, as `{ all of them }`."""
    if isinstance(tree, list) and (not tree or isinstance(tree[0], str)):
        out, i = [], 0
        while i < len(tree):
            x = tree[i]
            if x != p:
                out.append(x)
                i += 1
            elif tree[i + 1:i + 2] == ["."] and tree[i + 2] in names and tree[i + 3:i + 4] != ["("] and not (tree[i - 1:i] == ["&"] and (i == 1 or tree[i - 2] in UNARY_BEFORE)):
                out.append(like(names[tree[i + 2]], x))
                i += 3
            elif i and tree[i - 1] in ("(", ",") and tree[i + 1:i + 2] in ([")"], [","]):
                out += ["{"] + [y for n in names.values() for y in (like(n, x), ",")][:-1] + ["}"]
                i += 1
            else:
                raise Unreadable("%s is used in another way than by its fields" % p.split("#")[0])
        return out
    if isinstance(tree, (list, tuple)):
        return type(tree)(single_fields(x, p, names) for x in tree)
    return tree


UNARY_BEFORE = ("(", ",", "=", "[", "{", "!", "~", "-", "+", "*", "/", "&&", "||", "?", ":", "==", "!=", "<", ">", "<=", ">=", "&", "return", "++", "--",
                "+=", "-=", "*=", "/=", "|=", "&=", "^=")


def behind(t, i):
    """Does the statement change, at most, what the pointer t[i] points to?"""
    return i > 0 and t[i - 1] == "*" and (i == 1 or t[i - 2] in UNARY_BEFORE) and list(t[i + 1:i + 2]) not in (["++"], ["--"], ["."], ["["], ["("])


def sets(tree, name):
    """Do the statements set this variable, or hand it out so that it may be set?"""
    if isinstance(tree, list) and tree and isinstance(tree[0], str):
        for i, x in enumerate(tree):
            if x == name and tree[i + 1:i + 2] in (["->"], ["["]):
                continue  # what it points to
            if x == name and behind(tree, i):
                continue  # `*x = 1`, `++*x`, `(*x)++`, but `*x++` moves x
            if x == name and (tree[i + 1:i + 2] and (re.fullmatch(r"[-+*/%&|^]?=|<<=|>>=", tree[i + 1]) or tree[i + 1] in ("++", "--"))
                              or i and (tree[i - 1] in ("++", "--") or tree[i - 1] == "&" and (i == 1 or tree[i - 2] in ("(", ",", "=")))):
                return True
        return False
    return isinstance(tree, (list, tuple)) and any(sets(x, name) for x in tree)


WHOLE_NUMBERS = {"bool", "bool8", "int", "int8", "int16", "uint8", "uint16", "uint32", "char", "uchar", "short", "unsigned", "unsigned int", "float"}


def token_lists(statements):
    """All expressions and plain statements in these statements."""
    for s in statements:
        for part in s[1:] if s[0] not in ("label", "goto", "was") else ():
            if isinstance(part, (list, tuple)) and part:
                if isinstance(part[0], str):
                    yield list(part)
                else:
                    yield from token_lists(part)


def entered(statements, switch=False):
    """Can a jump from outside lead into these statements?"""
    return any(s[0] == "label" or s[0] == "case" and not switch or
               any(isinstance(p, (list, tuple)) and p and not isinstance(p[0], str) and entered(p, switch or s[0] == "switch") for p in s[1:]) for s in statements)


def handled(function, name, safe):
    """How a function lets others at its variable: a Counter of the places that take the address of it or a reference to
    it, call a member function of it, or give it to a function that may set it. Nothing else can set it unseen."""
    out = collections.Counter()
    for t in token_lists(function.body):
        for i, x in enumerate(t):
            if not local(x) or x.split("#")[0] != name:
                continue
            behind_it = t[i + 1] if i + 1 < len(t) else ""
            if t[0] in function.refs or t[0] == "static":
                out["a reference"] += 1
            elif t[:2] == [x, "="] and not i or behind_it in ASSIGN | {"++", "--"} or i and t[i - 1] in ("++", "--"):
                continue  # set in plain sight
            elif may_set(t, i, safe, function.types):
                k, depth = i - 1, 0
                while k >= 0 and not (t[k] in OPEN and not depth):
                    depth += (t[k] in CLOSE) - (t[k] in OPEN)
                    k -= 1
                out["&" if t[i - 1:i] == ["&"] else t[k - 1] if k > 0 else "?"] += 1
    return out


def newly_handled(before, after, name, rel, tip, whole):
    """Does the function after a step let others at this variable in a way, or more often, than before? True if it cannot be read. `whole`: both texts of the file, where functions may be declared."""
    import replayed
    texts = [cppscan.blank(g.text) for g in (before, after)]
    called = {w for t in texts for w in re.findall(r"\b(\w+)\s*\(", t) if w not in KEYWORDS}
    safe = in_its_file(called, harmless(called, tip, [cppscan.blank(t) for t in whole]), tip, [(rel, t) for t in whole])
    try:
        old, new = [read(g, replayed.compiled_text(g.text, rel)) for g in (before, after)]
    except (Unreadable, ValueError, StopIteration, IndexError, KeyError):
        return True
    there = [any(x.split("#")[0] == name for x in f.types) for f in (old, new)]
    return not all(there) or bool(handled(new, name, safe) - handled(old, name, safe))


def lasting(function):
    """The variables of a function whose value counts when it is over: `static` ones for its next call, references for whoever gave
    them. A plain `last = now;` to one of them is no mere copy, which the comparison only follows: it has to stand in both texts, at
    the same place and for the same variable."""
    out = set(function.refs)
    for s in statements_in(function.body):
        if s[0] == "do" and s[1][:1] == ["static"]:
            out |= set([x for x in s[1] if local(x)][:1])
    return frozenset(out)


def sets_it(t, x):
    return any(y == x and t[i + 1:i + 2] == ["="] for i, y in enumerate(t))


class Graph:
    """The graph of a function. `helpers`: {short name: Known} of the functions to fill in."""

    def __init__(self, function, helpers, owners, macros=None, arrays=frozenset(), safe=frozenset(), structs=None, private=frozenset(), kept=False, by_value=False):
        self.kept = kept  # is `a = b` of two truth values a copy, as it is for numbers? If not, it is the test of b: see differs()
        self.structs = structs or {}
        self.shared = set(function.refs) - private  # the references that may refer to a field or a global variable (ownrefs.py)
        self.safe, self.steady = safe, set()  # steady: see paired()
        self.macros = macros or {}  # of the file (early.py)
        self.helpers, self.owners, self.types, self.number, self.notes = helpers, owners, dict(function.types), itertools.count(1), []
        self.size, self.deep = 0, 0  # deep: inside so many calls that are filled in
        self.nodes, self.refs, self.taken, self.free, self.marked = [], set(function.refs), [], arrays, []  # free: see early.reads()
        self.by_value = by_value  # see kept_index()
        self.macro_words = {w for _, b in self.macros.values() for w in re.findall(r"\w+", " ".join(b))}  # a macro may name a local variable
        self.jumps = any(s[0] == "label" for q in [function] + list(helpers.values()) for s in statements_in(q.body))
        self.returns = set()
        self.alive = {}  # {variable: ids of the nodes that run while it lives}, for those that are declared with a value
        self.lasting = set()  # see lasting()
        self.given = [p[0] for p in function.parameters if p[0]]
        self.first = self.body(function, lambda t: self.value(t, function.kind == "bool", lambda v: self.node("return", v)), (function.name,))
        self.kept_places = self.addresses()
        for n in self.nodes:  # `v = now;` after `Keep(&v)`: whoever holds the address reads it
            if n.kind == "copy" and n.t[0] in self.kept_places:
                n.kind, n.t = "do", (n.t[0], "=", n.t[1])

    def addresses(self):
        """The local variables, and parameters by value, that something else can reach: `&v`, and `int &r = v;`"""
        out, own = set(), self.refs - set(self.given)
        for n in self.nodes:
            t = n.t
            if len(t) > 2 and t[0] in own and t[1] == "=":
                out |= {x for x in self.held_by(t[2:]) if local(x)}
            for i, x in enumerate(t[:-1]):
                if x == "&" and local(t[i + 1]) and not masks(t, i) and list(t[i + 2:i + 3]) not in (["->"], ["["]):
                    out.add(t[i + 1])
        return out - self.lasting

    def handed(self):
        """The local variables whose address something else may have, and keep: those of addresses(), and all that go to a function which may take
        them by a reference. With a lambda that takes its surroundings by reference, all."""
        out = set(self.kept_places)
        for t in [n.t for n in self.nodes]:
            if any(x == "[" and y == "&" for x, y in zip(t, t[1:])):
                return set(self.types)
            out |= {str(x) for i, x in enumerate(t) if local(x) and not (i == 0 and t[1:2] == ("=",)) and may_set(t, i, self.safe, self.types)}
        return out

    def after_naming(self, x):
        """The ids of the nodes that can run after one that names the variable, up to its next declaration"""
        todo, out = [m for n in self.nodes if x in n.t and not getattr(n.t[0], "born", False) for m in after(n)], set()
        while todo:
            n = todo.pop()
            if id(n) not in out and not (n.t and n.t[0] == x and getattr(n.t[0], "born", False)):
                out.add(id(n))
                todo += after(n)
        return out

    def held_by(self, t):
        """What a reference to these tokens may hold. In `aScreens[n].m_aEntries[i]` that is the entry, not `i`: a number in the brackets is
        read here and now, unless an operator[] of src/ takes it by a reference. Only a plain index: no call and no address in it."""
        out, i = [], 0
        while i < len(t):
            if t[i] == "[" and self.by_value:
                e = end_of(t, i)
                inside = t[i + 1:e]
                if not any(x in ("(", "&", "=", "++", "--") for x in inside) and all(self.types.get(x) in WHOLE_NUMBERS and x not in self.refs for x in inside if local(x)):
                    i = e + 1
                    continue
            out.append(t[i])
            i += 1
        return out

    def starting_value(self, n):
        """The constant that a variable of a plain type is declared with at this node, or None. Up to the first place on the way that names it, nothing
        can read it or hold its address: it is a new variable each time. Not where a label may lead into its scope."""
        t = n.t
        if self.jumps or n.kind != "do" or len(t) not in (3, 4) or t[1] != "=" or not local(t[0]) or not getattr(t[0], "born", False) or t[0] in self.refs | self.lasting or t[0].split("#")[0] in self.macro_words:
            return None
        if (self.types.get(t[0]) or "").rstrip(" *") not in STARTS - {"CVector", "CVector2D", "CQuaternion"} or len(t) == 4 and t[2] != "-":
            return None
        return tuple(str(x) for x in t[2:]) if NUMBER.fullmatch(t[-1]) or t[-1] in TRUE | FALSE | {"nil"} else None

    def node(self, *a):
        self.size += 1
        if self.size > MOST:
            raise Unreadable("too long")
        n = Node(*a)
        n.deep = self.deep
        self.nodes.append(n)
        return n

    def marking(self, token, node):
        """A "pass" before a node that remembers a place which leaves nothing else in the graph."""
        if not isinstance(token, At) or token.given:
            return node
        n = Node("pass", (), (node,))
        n.mark, n.deep = frozenset([token.at]), self.deep
        self.marked.append(n)
        return n

    def body(self, function, give, stack):
        labels = collections.defaultdict(lambda: Node("pass"))
        self.steady |= self.only_set(function)
        self.lasting |= lasting(function)
        return self.sequence(function.body, give([]), None, None, give, labels, stack)

    def sequence(self, statements, after, leave, again, give, labels, stack, cases=None):
        begin = len(self.nodes)
        go = lambda s, a, l=leave, c=again: self.sequence(s, a, l, c, give, labels, stack, cases)  # noqa: E731
        for s in reversed(self.paired(statements)):
            what = s[0]
            if what == "was":
                after = self.marking(s[1], after)
            elif what == "do":
                if s[1] and getattr(s[1][0], "born", False):
                    self.alive[str(s[1][0])] = {id(n) for n in self.nodes[begin:]}
                after = self.do(s[1], after, stack)
            elif what == "return":
                after = self.giving(s[1], give, stack)
                if s[1]:
                    after = self.marking(s[1][0], after)
                    self.returns |= {after.mark} - {None}
            elif what == "if":
                after = self.test(s[1], go(s[2], after), go(s[3], after), stack)
            elif what == "loop":
                head = Node("pass")
                step = go(s[3], head)
                inside = self.sequence(s[4], step, after, step, give, labels, stack, cases)
                head.next = (self.test(s[2], inside, after, stack) if s[2] else inside,)
                after = go(s[1], head)
            elif what == "until":
                head, tail = Node("pass"), Node("pass")
                inside = self.sequence(s[1], tail, after, tail, give, labels, stack, cases)
                tail.next = (self.test(s[2], head, after, stack),)
                head.next = (inside,)
                after = head
            elif what == "switch":
                inner = {}
                self.sequence(s[2], after, after, again, give, labels, stack, inner)
                inner.setdefault(None, after)
                # `case 3: break;` without a default: that value goes where every other one goes, as if the case were not there
                inner = {k: x for k, x in inner.items() if k is None or x is not inner[None]}
                values = [k for k in inner if k is not None]
                if len(values) == 1 and plain_constant(values[0]):  # one value: `if(x == 3) ... else ...`, x is read once in both
                    after = self.test(["("] + list(s[1]) + [")", "=="] + list(values[0]), inner[values[0]], inner[None], stack)
                    continue
                after = self.before(s[1], stack, lambda t, inner=inner: self.node("switch", t, inner))
            elif what == "case":
                if cases is None:
                    raise Unreadable("a case without a switch")
                cases[None if s[1] is None else tuple(tidy(s[1], self.owners))] = after
            elif what == "label":
                labels[s[1]].next = (after,)
                after = labels[s[1]]
            elif what == "goto":
                after = labels[s[1]]
            elif what in ("break", "continue"):
                after = leave if what == "break" else again
                if after is None:
                    raise Unreadable(what)
        return after

    def only_set(self, function):
        """The local variables of a function that nothing but a plain `x = ...;` can change, of a type whose test calls nothing."""
        out = {x for x, kind in function.types.items() if "volatile" not in kind.split() and "[" not in kind and (kind.split()[-1:] == ["*"] or
               kind in WHOLE_NUMBERS)} - set(function.refs)
        for x in {t for t in out if any(re.search(r"\b%s\b" % re.escape(t.split("#")[0]), " ".join(b)) for _, b in self.macros.values())}:
            out.discard(x)
        for t in token_lists(function.body):
            t = tidy(t, self.owners)
            for i, x in enumerate(t):
                if x in out and (t[0] in ("static", "asm") or t[0] in function.refs or not (i == 0 and t[1:2] == ["="]) and may_set(t, i, self.safe, self.types)):
                    out.discard(x)
        return out

    def paired(self, statements):
        """`if(c) A` followed by `if(!c) B` as `if(c) A else B`, and with the `!` in the first one too. c is a local variable or a
        parameter passed by value, nothing in A sets it, and no jump leads into A or B: a `goto` or `case` there could come
        in with the other value of c. The second condition leaves a mark at the end of A and before B, where it was tested."""
        out = []
        for s in statements:
            last = out[-1] if out else None
            if last and s[0] == last[0] == "if" and not s[3] and not last[3] and s[2]:
                c, d = tidy(last[1], self.owners), tidy(s[1], self.owners)
                x = [y for y in c + d if y != "!"][:1]
                if sorted(map(len, (c, d))) == [1, 2] and [y for y in c + d if y != "!"] == x * 2 and (c + d).count("!") == 1 and (c if len(c) == 2 else d)[0] == "!" \
                        and x[0] in self.steady and not entered(last[2]) and not entered(s[2]) and not any(sets_it(t, x[0]) for t in token_lists(last[2])):
                    was = [("was", s[1][0])]
                    out[-1] = ("if", last[1], list(last[2]) + was, was + list(s[2]))
                    continue
            out.append(s)
        return out

    def called(self, t, stack):
        """(start, end, helper, arguments, its name there) of the first call to fill in"""
        for i, x in enumerate(t):
            h = self.helpers.get(x)
            if h is None or t[i + 1:i + 2] != ["("] or h.name in stack or t[i + 1:i + 2] == ["#"]:
                continue
            a = i
            if t[i - 1:i] == ["::"] and i > 1:
                if h.owner and t[i - 2] != h.owner.split("::")[-1]:
                    continue
                a = i - 2
            elif t[i - 1:i] in (["->"], ["."]):
                if t[i - 2:i] != ["this", "->"]:
                    continue
                a = i - 2
            e = end_of(t, i + 1)
            given = [g for g in split(t[i + 2:e], ",") if g]
            if len(given) == len(h.parameters):
                return a, e, h, given, x
        return None

    def without_structs(self, h, given):
        """The helper and its arguments, with a parameter for each field of a struct that the call writes there and then: `{ a, b }`
        or `Hit(a, b)`. The struct only stores, so each field is a copy, as a parameter by value is. None of the values may do anything."""
        for k, ((p, kind), g) in enumerate(zip(h.parameters, given)):
            t = [x for x in kind.split() if x not in ("const", "struct")]
            if p is None or t[:1] == [] or t[0] not in self.structs or not (t[1:] == [] or t[1:] == ["&"] and "const" in kind.split()):
                continue
            own, order = self.structs[t[0]]
            values = list(g[1:]) if g[0] == t[0] and len(g) > 1 else list(g)
            if values[0] != ("{" if order is None else "(") or end_of(values, 0) != len(values) - 1 or order is not None and g[0] != t[0]:
                continue
            values = split(values[1:-1], ",")
            if len(values) == len(own) and order is not None:
                values = [values[order.index(i)] for i in range(len(own))]
            said = [" ".join(x.split("#")[0] if local(x) else x for x in v) for v in values]
            quoted = [packed.plain_text(v, c) for v, (c, _) in zip(said, own)]
            if len(values) != len(own) or not all(q or v and packed.only_value(v) for v, q in zip(said, quoted)):
                raise Unreadable("%s is not given plain values for each field of %s" % (h.name, t[0]))
            inside = " ".join(x.split("#")[0] if local(x) else x for x in flat(h.body) if x[:1] != '"')
            if any(q and packed.handled_oddly(inside, n) for q, (_, n) in zip(quoted, own)):
                raise Unreadable("%s compares or casts a text of %s" % (h.name, t[0]))
            names_ = collections.OrderedDict((n, "%s_%s#%d" % (p.split("#")[0], n, next(self.number))) for _, n in own)
            kinds = [" ".join(SAME.get(x, x) for x in TOKEN.findall(c) if x not in ("const", "struct", "class", "enum")) for c, _ in own]
            types = {x: v for x, v in h.types.items() if x != p}
            types.update(zip(names_.values(), kinds))
            h = h._replace(parameters=h.parameters[:k] + list(zip(names_.values(), kinds)) + h.parameters[k + 1:], types=types,
                           refs=frozenset(h.refs) - {p}, body=single_fields(h.body, p, names_))
            return self.without_structs(h, given[:k] + values + given[k + 1:])
        return h, given

    def bound(self, h, given):
        """(body, [statements that set the parameters]) of a helper for one call"""
        h, given = self.without_structs(h, given)
        mark = ".%d" % next(self.number)
        body, places, first = fresh(h.body, mark), {}, []
        self.types.update((k + mark, v) for k, v in h.types.items())
        self.refs |= {r + mark for r in h.refs}
        self.shared |= {r + mark for r in h.refs}
        self.arguments = []
        for (p, kind), g in zip(h.parameters, given):
            if p is None:
                continue
            p, g = p + mark, [like(x, x, given=True) for x in tidy(g, self.owners)]
            other = numbertypes.changed(kind, g, self.types, self.owners, lambda: numbertypes.only_truth(body, p))
            if other:
                self.notes.append("%s is given to %s as another number type, %s" % (" ".join(x.split("#")[0] for x in g), h.name, other))
            what = early.taken(next(self.number), h.name, p, g, "&" in kind.split(), self.types, self.shared, self.free, self.macros)
            if what:
                g = [At(x, getattr(x, "at", None), True, getattr(x, "of", ()) + (what.number,)) for x in g]
                self.arguments.append((what, p))
            if "&" in kind.split():
                places[p] = g
            elif len(g) == 1 and "[" in self.types.get(g[0], "") and not sets(body, p):
                places[p] = g  # an array, as a pointer to its beginning
            elif len(g) == 1 and "#" in g[0] and g[0][0] not in "\"'":
                if self.types.get(g[0]) != self.types[p] and not {"*"} & set(self.types.get(g[0], "").split()) & set(self.types[p].split()):
                    raise Unreadable("%s gives %s as %s" % (g[0].split("#")[0], self.types.get(g[0]), self.types[p]))
                first.append(("copy", p, g[0]))
            elif sets(body, p) or any(x in ("++", "--", "=") for x in g):
                first.append(("do", [p, "="] + g))
            else:
                members = [x for x in g if word(x) and "#" not in x]
                if any(sets(body, x) for x in members):
                    raise Unreadable("%s sets %s, which it is also given" % (h.name, " ".join(g)))
                if "(" in g and sum(1 for x in flat(body) if x == p) > 1:
                    self.notes.append("%s was read several times and is given to %s once" % (" ".join(g), h.name))
                places[p] = g
        return h._replace(body=put(body, places), types={k + mark: v for k, v in h.types.items()}, refs=frozenset(r + mark for r in h.refs)), first

    def enter(self, call, stack, give):
        """The body of a helper in the place of its call."""
        _, _, h, given, name = call
        h, first = self.bound(h, given)
        taken = self.arguments
        self.deep += 1
        node = self.body(h, give, stack + (h.name,))
        for s in reversed(first):
            node = self.node("copy", s[1:], (node,)) if s[0] == "copy" else self.do(s[1], node, stack)
        self.deep -= 1
        return self.marking(name, self.reading(node, taken))

    def reading(self, node, taken):
        """The place of a call, where its arguments are read."""
        if not taken:
            return node
        mark = Node("pass", (), (node,))
        self.taken += [(mark, what, p) for what, p in taken]
        return mark

    def only(self, h):
        """The tokens of a helper that only returns something, or None."""
        return h.body[0][1] if len(h.body) == 1 and h.body[0][0] == "return" and h.body[0][1] else None

    def before(self, t, stack, then):
        """`then(tokens)`, after what the helpers called in the tokens do."""
        call = self.called(t, stack)
        if not call:
            return then(tidy(t, self.owners))
        a, e, h, given, name = call
        if self.only(h):
            b, first = self.bound(h, given)
            taken = self.arguments
            if not first or all(s[0] == "copy" for s in first):
                inner = put(b.body, {s[1]: [s[2]] for s in first})[0][1]
                if len(inner) > 1 and (a or e + 1 < len(t)):
                    inner = ["("] + inner + [")"]
                self.deep += 1
                node = self.before(t[:a] + inner + t[e + 1:], stack + (h.name,), then)
                self.deep -= 1
                return self.marking(name, self.reading(node, taken))
        if any(x in ("&&", "||", "?") for x in t):
            raise Unreadable("%s is called in a part of an expression" % h.name)
        result = "result#%d" % next(self.number)
        self.types[result] = h.kind
        rest = self.before(t[:a] + [result] + t[e + 1:], stack, then)
        return self.enter(call, stack, lambda v: self.giving(v, None, stack, result, rest) if v else rest)

    def whole(self, t, stack):
        """The call, if the tokens are nothing but one."""
        call = self.called(t, stack)
        return call if call and call[0] == 0 and call[1] == len(t) - 1 else None

    def giving(self, t, give, stack, name=None, rest=None):
        """`return t`, or `name = t` and then `rest`."""
        t = tidy(t, self.owners)
        kind = self.types.get(name, "")
        end = give or (lambda v: self.value(v, kind == "bool" and not self.copies(v), lambda v: self.set(name, v, rest)))
        if not t:
            return end(t)
        call = self.whole(t, stack)
        if call:
            return self.enter(call, stack, lambda v: self.giving(v, give, stack, name, rest))
        q = split(t, "?")
        if len(q) == 2 and len(split(q[1], ":")) == 2:
            yes, no = split(q[1], ":")
            return self.test(q[0], self.giving(yes, give, stack, name, rest), self.giving(no, give, stack, name, rest), stack)
        self.stack = stack
        return self.before(t, stack, end) if not any(len(split(t, op)) > 1 for op in ("&&", "||")) else end(t)

    def value(self, t, yes_or_no, end):
        """A truth value is the test of it: `return a && b` is `if(a && b) return true; return false`."""
        t = tidy(t, self.owners)
        if t and (yes_or_no or any(len(split(t, op)) > 1 for op in ("&&", "||"))) and len(split(t, "?")) == 1:
            return self.test(t, end(["true"]), end(["false"]), getattr(self, "stack", ()))
        return end(t)

    def copies(self, t):
        """Is this nothing but a truth value that another local variable holds?"""
        return self.kept and len(t) == 1 and local(t[0]) and self.types.get(t[0]) == "bool"

    def set(self, name, t, rest):
        if name not in self.lasting and len(t) == 1 and "#" in t[0] and t[0][0] not in "\"'" and self.types.get(t[0]) == self.types.get(name):
            what = None
            if t[0] in self.shared:
                # `then = now;` with a reference `now`: it is read here, and what changes it afterwards leaves `then` alone, as with an argument
                what = early.taken(next(self.number), "the copy", name, t, False, self.types, self.shared, self.free, self.macros)
            if not what:
                return self.node("copy", (name, t[0]), (rest,))
            t = At(t[0], getattr(t[0], "at", None), getattr(t[0], "given", False), getattr(t[0], "of", ()) + (what.number,))
            return self.reading(self.node("copy", (name, t), (rest,)), [(what, name)])
        return self.node("do", [name, "="] + t, (rest,))

    def do(self, t, after, stack):
        t = tidy(t, self.owners)
        call = self.whole(t, stack)
        if call:
            return self.enter(call, stack, lambda v: self.do(v, after, stack) if any(x in ("(", "=", "++", "--") for x in v) else after)
        if len(t) == 3 and t[0] in self.refs and getattr(t[0], "born", False) and local(t[2]):
            return self.node("do", t, (after,))  # `bool &same = go;` is no test of `go`: from here on it is another name for it
        if len(t) > 2 and "#" in t[0] and t[1] == "=" and t[2] not in ("{", "construct"):
            return self.giving(t[2:], None, stack, t[0], after)
        if t[0] in ("++", "--") and len(t) > 1:
            t = (["("] + t[1:] + [")"] if t[1] in ("*", "&", "-", "+", "!", "~", "++", "--") else t[1:]) + t[:1]  # `++*n` is `(*n)++`, not `*n++`
        parts = split(t, "=")
        call = self.whole(parts[1], stack) if len(parts) == 2 and len(parts[0]) == 1 else None
        if call:  # `m_x = Find(y);`: each `return` of the helper sets it. One plain name, so nothing is read earlier
            return self.enter(call, stack, lambda v: self.do(parts[0] + ["="] + v, after, stack))
        if len(parts) == 2 and any(len(split(parts[1], op)) > 1 for op in ("&&", "||")) and len(split(t, "?")) == 1:
            return self.before(parts[0], stack, lambda left: self.test(parts[1], self.node("do", left + ["=", "true"], (after,)), self.node("do", left + ["=", "false"], (after,)), stack))
        if len(parts) == 2 and len(split(parts[1], "?")) == 2 and len(split(split(parts[1], "?")[1], ":")) == 2:
            q = split(parts[1], "?")
            yes, no = split(q[1], ":")
            return self.test(q[0], self.do(parts[0] + ["="] + yes, after, stack), self.do(parts[0] + ["="] + no, after, stack), stack)
        return self.before(t, stack, lambda t: self.node("do", t, (after,)))

    def test(self, t, yes, no, stack):
        t = tidy(t, self.owners)
        while t[:1] == ["("] and end_of(t, 0) == len(t) - 1:
            t = t[1:-1]
        for op in ("||", "&&"):
            parts = split(t, op)
            if len(parts) > 1 and len(split(t, "?")) == 1:
                node = self.test(parts[-1], yes, no, stack)
                for p in reversed(parts[:-1]):
                    node = self.test(p, yes, node, stack) if op == "||" else self.test(p, node, no, stack)
                return node
        if t[:1] == ["!"] and (len(t) == 2 or t[1] == "(" and end_of(t, 1) == len(t) - 1 or not any(x in ("==", "!=", "<", ">", "<=", ">=", "&", "|", "+", "-", "*", "?", "=") for x in outside(t))):
            return self.test(t[1:], no, yes, stack)
        if len(t) == 1 and t[0] in TRUE | FALSE:
            return yes if t[0] in TRUE else no
        parts = split(t, "!=")
        if len(parts) == 2 and not any(x in ("&", "|", "^", "?", "=") for x in outside(t)):
            t = parts[0] + ["=="] + parts[1]
            yes, no = no, yes
        call = self.whole(t, stack)
        if call:
            return self.enter(call, stack, lambda v: self.test(v, yes, no, stack))
        q = split(t, "?")
        if len(q) == 2 and len(split(q[1], ":")) == 2:
            a, b = split(q[1], ":")
            return self.test(q[0], self.test(a, yes, no, stack), self.test(b, yes, no, stack), stack)
        again = lambda v: self.node("test", v, (yes, no)) if v == t else self.test(v, yes, no, stack + tuple(self.names(t)))  # noqa: E731
        return self.before(t, stack, again)

    def names(self, t):
        return [self.helpers[x].name for x in t if x in self.helpers]


def plain_constant(t):
    """Is this value of a case one name, or a whole number that every type of a switch holds as it is? Then `x == value` asks the same as the case."""
    if len(t) != 1:
        return False
    return bool(re.match(r"[A-Za-z_]\w*$", t[0])) or t[0].isdigit() and (t[0] == "0" or t[0][0] != "0") and int(t[0]) < 128


def outside(t):
    depth, out = 0, []
    for x in t:
        depth -= x in CLOSE
        if not depth:
            out.append(x)
        depth += x in OPEN
    return out


def flat(tree):
    if isinstance(tree, str):
        yield tree
    elif isinstance(tree, (list, tuple)):
        for x in tree:
            yield from flat(x)


# ---------------------------------------------------------------------------
# side by side

def local(x):
    return "#" in x and x[0] not in "\"'"


def show(t):
    return " ".join(x.split("#")[0] if local(x) else x for x in t)[:90]


def after(n):
    return list(n.next.values()) if n.kind == "switch" else list(n.next)


def living(first):
    """{id(node): local variables whose values are still read from there on}"""
    nodes, todo, before = {}, [first], collections.defaultdict(set)
    while todo:
        n = todo.pop()
        if id(n) not in nodes:
            nodes[id(n)] = n
            for m in after(n):
                before[id(m)].add(id(n))
                todo.append(m)
    live = {i: frozenset() for i in nodes}
    todo = list(nodes)
    while todo:
        i = todo.pop()
        n = nodes[i]
        out = frozenset().union(*[live[id(m)] for m in after(n)])
        if n.kind == "copy":
            out = out - {n.t[0]} | {n.t[1]} if n.t[0] in out else out
        elif n.t:
            put_in = n.kind == "do" and len(n.t) > 1 and local(n.t[0]) and n.t[1] == "="
            out = (out - {n.t[0]} if put_in else out) | {x for x in n.t[1 if put_in else 0:] if local(x)}
        if out != live[i]:
            live[i] = out
            todo += before[i]
    return live


def masks(t, i):
    """Is the `&` at t[i] the operator of `flags & mask`, not the one that takes an address? Only where a value stands directly
    before it: a local variable, a member, a number, a constant in capitals or a `]`. Behind a `)`, as in `(int*)&x`, nobody knows."""
    if i < 1:
        return False
    x, before = t[i - 1], t[i - 2] if i > 1 else ""
    if x == "]":
        return before != "["  # delete[] &x
    return local(x) or x[0].isdigit() or before in (".", "->") and word(x) or bool(re.fullmatch(r"[A-Z][A-Z0-9]*_[A-Z0-9_]+", x))


def may_set(t, i, harmless=frozenset(), types=None):
    """May a statement set the variable at t[i]? `x = 1`, `x++`, `&x`, `x.f()`, `x[i] = 1`, and `f(x)`, unless f is one
    of the `harmless` functions, which take no reference. `*x = 1`, `x[i] = 1` and `&x->y` set no pointer x; `types` tells it from an array."""
    if types is not None and "*" in types.get(t[i], "").split() and "[" not in types[t[i]] and (behind(t, i) or list(t[i + 1:i + 2]) in (["["], ["->"])):
        return False
    e = i + 1  # behind x.y[i].z
    while e < len(t) and t[e] in (".", "["):
        if t[e] == "[":
            e = end_of(t, e) + 1
        elif t[e + 2:e + 3] == ["("]:
            return True  # a member function
        else:
            e += 2
    left, right = t[i - 1] if i else "", t[e] if e < len(t) else ""
    if right in ("=", "++", "--") or re.fullmatch(r"[-+*/%&|^]=|<<=|>>=", right) or left in ("++", "--") or left == "&" and not masks(t, i - 1):
        return True
    if left not in ("(", ",", "{") or right not in (")", ",", "}"):
        return False
    depth, k = 0, i - 1
    while k >= 0:  # the bracket that it stands in
        depth += (t[k] in CLOSE) - (t[k] in OPEN)
        if depth < 0:
            break
        k -= 1
    if k > 0 and t[k] == "(":
        if t[k - 1] in harmless:
            return False
        places = getattr(harmless, "places", {}).get(t[k - 1])
        return places is None or len(split(list(t[k + 1:i]), ",")) - 1 in places
    return k >= 0 and t[k] != "{"


class Harmless(frozenset):
    """Functions that can set none of the variables they are given. `places`: {another function: the numbers of the
    parameters, from 0, that it may set}. A function in neither may set all of them."""
    places = {}


def only_reads(head, body):
    """Does a macro use its parameters as values only? Each stands in brackets of its own, `(x)`, that are no
    arguments of a call. The macro calls and sets nothing, takes no address of them and does not go into them."""
    if head is None or re.search(r"[#{};]|[\w)\]]\s*\(|\w\s*<[^<>()]*>\s*\(|\\\s*$|\.\.\.", head + "," + body) or re.search(r"\+\+|--|(?<![=!<>])=(?!=)|<<=|>>=", body):
        return False
    for p in filter(None, (x.strip() for x in head.split(","))):
        for m in re.finditer(r"\b%s\b" % re.escape(p), body):
            if not re.search(r"(?:^|[^\w\s)\]&+-]|[^&]&&|[^+]\+|[^-]-)\s*\($", body[:m.start()]) or \
                    not re.match(r"\)(?!\s*(?:\.|->|\[|\())", body[m.end():]):
                return False
    return True


@functools.lru_cache(None)
def places_of(names, tip):
    """All lines in src/ that call, declare or define one of these names, each with the eight that follow"""
    return guard.git("grep", "-h", "-E", "-A8", "(^|[^[:alnum:]_])(%s)[[:space:]]*\\(|#[[:space:]]*define[[:space:]]+(%s)([^[:alnum:]_]|$)" % (("|".join(sorted(names)),) * 2), *([tip] if tip else []), "--", "src") or ""  # not -w: it wants no letter behind the bracket


def harmless(names, tip, texts, seen=frozenset()):
    """Those of the called functions `names` that nowhere in src/ are a macro or take something by a reference that is
    not const. So they cannot set a variable that they are given. With `places` for those that take only some so."""
    if not names:
        return Harmless()
    found = places_of(frozenset(names), tip)
    risky, places, other = judged_by(found.replace("\r", "").split("\n--\n") + texts, names)
    seen = seen | set(names)
    if other:
        fine = harmless({x for xs in other.values() for x in xs} - seen, tip, texts, seen)
        risky |= {n for n, xs in other.items() if not xs <= fine}
    out = Harmless(frozenset(names) - risky - set(places))
    out.places = {n: frozenset(k) for n, k in places.items() if n not in risky}
    return out


@functools.lru_cache(None)
def bodies(name, tip, least=0):
    return starts.bodies(name, tip, least) if least else starts.bodies(name, tip)


@functools.lru_cache(None)
def only_reads_it(name, k, tip, seen=()):
    """Does every function of that name in src/ only read its parameter number k, although it takes it by a reference that is not const?
    Then a copy does as well as the variable. Its address may not be kept, and it may be handed on only to such functions, or by value."""
    codes = bodies(name, tip) if (name, k) not in seen and len(seen) < 4 else []
    found = 0
    for code in codes:
        takes = starts.parameters(code)
        if len(takes) <= k:
            continue  # another function of that name
        found += 1
        if not re.search(r"[&*\[]", takes[k]):
            continue  # it gets a copy
        own = re.findall(r"\w+", takes[k].split("=")[0])
        if len(own) < 2 or "*" in takes[k] or "[" in takes[k]:
            return False
        t = TOKEN.findall(starts.body(code))
        if any(w in ("asm", "__asm", "goto") for w in t) or starts.keeps_address(starts.body(code), own[-1], {}, lambda f, i: takes_a_value(f, i, tip), find=lambda f: bodies(f, tip)):
            return False
        for i, w in enumerate(t):
            if w != own[-1] or t[i - 1] in (".", "->", "::"):
                continue
            whole = t[i + 1:i + 2] != ["."]
            if whole and (t[i - 1] in ("return", "?", ":", ">>", "<<") or t[i + 1:i + 2] in (["?"], [":"], [">>"], ["<<"])):
                return False  # somebody may write to what comes out of it
            if may_set(t, i, Harmless()):
                call = given_to(t, i)
                if not call or not (takes_a_value(*call[:2], tip) or only_reads_it(*call[:2], tip, seen + ((name, k),))):
                    return False
    return found > 0


@functools.lru_cache(None)
def fills(name, k, count, tip, kind=""):
    """Does every function of that name in src/ that can take `count` arguments give its parameter number k, a reference, a new value as
    a whole, before anything else is done with it and before it can return? Then nobody sees what the variable held before the call.
    `kind`: the type of the variable. One that is no pointer cannot go to a function that takes a pointer there."""
    found = 0
    for code in bodies(name, tip, count):
        takes = starts.parameters(code)
        if any("=" not in p for p in takes[count:]):
            continue  # it cannot be the one that is called
        if "*" in takes[k] and kind and "*" not in kind and "[" not in kind:
            continue
        m = re.fullmatch(r"\s*\w+\s*&\s*(\w+)\s*", takes[k])
        if not m:
            return False
        for s in starts.body(code).strip()[1:].split(";"):
            if re.match(r"\s*%s\s*=(?!=)" % m.group(1), s) and len(re.findall(r"\b%s\b" % m.group(1), s)) == 1:
                break
            if re.search(r"[{}:?]|&&|\|\||\b(?:%s|return|goto|if|for|while|do|switch|asm|__asm)\b" % m.group(1), s.replace("::", " ")):
                return False
        else:
            return False
        found += 1
    return found > 0


def filled(t, i, tip, kind=""):
    """Is the variable at t[i] one whole argument of a call that only fills it, and in no other place of the statement?"""
    call = t[i + 1:i + 2] != ["."] and list(t).count(t[i]) == 1 and given_to(list(t), i)
    return bool(call) and fills(*call, tip, kind)


def given_to(t, i):
    """(function, number of the argument, how many it gets) if t[i], or a field of it, is one whole argument of a call, or None"""
    e = i + 1
    while t[e:e + 1] == ["."] and t[e + 2:e + 3] != ["("]:
        e += 2
    if t[i - 1] not in ("(", ",") or t[e] not in (")", ","):
        return None
    depth, k = 0, i - 1
    while k >= 0:
        depth += (t[k] in CLOSE) - (t[k] in OPEN)
        if depth < 0:
            break
        k -= 1
    if k < 1 or t[k] != "(" or not word(t[k - 1]) or t[k - 1] in KEYWORDS:
        return None
    return t[k - 1], len(split(t[k + 1:i], ",")) - 1, len(split(t[k + 1:end_of(t, k)], ","))


def looked_into(safe, tip, called=()):
    """`safe`, without the places of those functions whose bodies show that they only read what they get there. For a function in
    neither list its bodies say what its places are, if all of them can be read."""
    out = Harmless(safe)
    out.places = Looked(getattr(safe, "places", {}), tip, called)
    return out


class Looked(dict):
    """The places of Harmless, looked into when somebody asks for a function: most are never asked for"""

    def __init__(self, places, tip, called):
        super().__init__(places)
        self.tip, self.called, self.known = tip, set(called), {}

    def get(self, name, other=None):
        if name not in self.known:
            ks = super().get(name)
            if ks is None and name in self.called:
                ks = range(max([len(starts.parameters(c)) for c in bodies(name, self.tip)] or [0])) or None
            self.known[name] = ks and frozenset(k for k in ks if not only_reads_it(name, k, self.tip))
        return other if self.known[name] is None else self.known[name]


def judged_by(texts, names):
    """(names that may set all they are given, {name: numbers of the parameters it may set}, {name: the names it is a macro for})"""
    risky, places, other = set(), collections.defaultdict(set), collections.defaultdict(set)
    for text in texts:
        for m in re.finditer(r"#[ \t]*define[ \t]+(\w+)(?:\(([^()\n]*)\))?((?:[^\n]*\\\n)*[^\n]*)", text):
            called = re.fullmatch(r"\s+(\w+)\s*", re.sub(r"//.*|/\*.*?\*/", "", m.group(3)))
            if m.group(2) is None and called and m.group(1) in names:
                other[m.group(1)].add(called.group(1))  # another name of that function
            elif not only_reads(m.group(2), m.group(3).replace("\\\n", " ")):
                risky.add(m.group(1))
        for m in re.finditer(r"\b(\w+)\s*\(", text):
            if m.group(1) in names and m.group(1) not in risky:
                depth, e, cuts = 0, m.end() - 1, [m.end()]
                while e < len(text):
                    depth += (text[e] in "([{") - (text[e] in ")]}")
                    if not depth:
                        break
                    if text[e] == "," and depth == 1:
                        cuts.append(e + 1)
                    e += 1
                whole = e < len(text) and "\n#" not in text[m.end():e] and "<" not in text[m.end():e]
                for k, start in enumerate(cuts):
                    p = text[start:(cuts[k + 1] - 1 if k + 1 < len(cuts) else e)]
                    if "&" in p.replace("&&", "") and not (re.search(r"\bconst\b", p) and "*" not in p):
                        if whole:
                            places[m.group(1)].add(k)
                        else:
                            risky.add(m.group(1))
    return risky, places, other


def begins_with(known):
    """(the function without the start values of its variables, {variable: that value}): those that are set to a constant at the top of the
    function, before anything names them. compare() then asks for the same start value where two variables are first used. So
    the order of `CVector pos(0.0f, 0.0f, 0.0f); bool looped = false;` makes no difference. With a label nobody knows what runs once. A
    `case` is no such label: it is only reached from its own switch, which is one statement of the body, so what stands outside of it runs once."""
    if any(s[0] == "label" for s in statements_in(known.body)) or any(s[0] == "case" for s in known.body):
        return known, {}
    out, values, named = [], {}, collections.Counter()
    for s in known.body:
        t = s[1] if s[0] == "do" else ()
        if len(t) > 2 and local(t[0]) and t[1] == "=" and not named[t[0]] and "*" not in t and (known.types.get(t[0]) or "").rstrip(" *") in STARTS and \
                all(NUMBER.fullmatch(x) or x in TRUE | FALSE | {"nil", "construct", "(", ")", ",", "-", "CVector", "CVector2D", "CQuaternion"} for x in t[2:]):
            values[t[0]] = tuple(str(x) for x in t[2:])
        else:
            out.append(s)
        named.update(x for x in flat(s) if local(x))
    return known._replace(body=out), values


STARTS = {"bool", "bool8", "char", "int8", "uint8", "int16", "uint16", "short", "int", "uint32", "unsigned", "float", "CVector", "CVector2D", "CQuaternion"}
NUMBER = re.compile(r"\.?\d[\w.]*(?:[eE][+-]\d+\w*)?")


def statements_in(tree):
    if isinstance(tree, tuple) and tree and isinstance(tree[0], str):
        yield tree
    if isinstance(tree, (list, tuple)):
        for x in tree:
            if isinstance(x, (list, tuple)):
                yield from statements_in(x)


def compare(a, b, pairs, safe=frozenset(), met_by=None, ways=None, begin=({}, {}), renews=lambda t, i, kind: False, late=False):
    """None if both graphs do the same, or (what the old one does, what the new one does) at the
    first place where they do not. `pairs`: the parameters that hold the same at the beginning.
    `held` are the variables, with their side, that may hold a value by now. Only two that hold none
    can become a pair at their first use, such as `CVector v; Get(v);`. `ways` gets (old node, new node,
    the marks on the way to each) for every way, also to a pair that was seen before. `begin`: see begins_with().
    `renews`: see filled(); such a variable is a new one from there on. `late`: the start value of a declaration counts where the variable is first
    named, not where it stands: see Graph.starting_value(). If something may keep the address of such a variable, it has to live as long as before: see
    lives_as_long()."""
    passed_over, came, visited = (set(), set()), set(), []  # with `late`: the variables of each side whose declaration was passed, their pairs, and all pairs of nodes
    known, wrote = set(), set()  # (old, new): variables with their address taken at the same place, and set at the same place
    todo, seen = [(a.first, b.first, frozenset(pairs), frozenset([(0, x) for x in a.given] + [(1, x) for x in b.given]))], set()
    reads = living(a.first), living(b.first)

    def starting(side, x, held):
        """The start value that this variable still holds, or None. A copy of a variable that holds its own is one, too:
        `held` has it with the value, (side, x, value), and with (side, x) as soon as anything else may be in it."""
        if (side, x) in held:
            return None
        return next((h[2] for h in held if len(h) == 3 and h[:2] == (side, x)), begin[side].get(x))

    def on(n, same, held, side, marks):
        """Past what does nothing: jumps, and copies of one local variable to another."""
        for _ in range(MOST):
            if n.kind == "pass":
                if n.mark:
                    marks.append(n)
                if not n.next:
                    raise Unreadable("a jump to nowhere")
                n = n.next[0]
            elif n.kind == "copy":
                x, y = n.t
                old = [p for p in same if p[side] == y]
                same = frozenset([p for p in same if p[side] != x] + [(x, p[1]) if side == 0 else (p[0], x) for p in old])
                first = None if old else starting(side, y, held)
                held = frozenset(h for h in held if h[:2] != (side, x) or len(h) == 2) | ({(side, x), (side, y)} if first is None else {(side, x, first)})
                n = n.next[0]
            elif late and (a, b)[side].starting_value(n):  # the first place that names it has to find the same value on the other side
                x = str(n.t[0])
                passed_over[side].add(x)
                same = frozenset(p for p in same if p[side] != x)
                held = frozenset(h for h in held if h[:2] != (side, x)) | {(side, x, (a, b)[side].starting_value(n))}
                n = n.next[0]
            else:
                return n, same, held
        raise Unreadable("a loop that does nothing")

    def alike(s, t, same, held):
        """The pairs after two equal statements, or None."""
        if len(s) != len(t):
            return None
        put_in = len(s) > 1 and local(s[0]) and local(t[0]) and s[1] == t[1] == "="
        both = set(same)
        met, renewed = set(), set()
        for i, (x, y) in enumerate(zip(s, t)):
            if local(x) != local(y) or not local(x) and x != y and not (x in TRUE and y in TRUE or x in FALSE and y in FALSE):
                return None
            if local(x) and not (put_in and i == 0):
                if x in a.kept_places and y in b.kept_places and (s[i - 1:i] == ("&",) or put_in and s[0] in a.refs):
                    known.add((x, y))
                if a.types.get(x) == b.types.get(y) and renews(s, i, a.types.get(x) or "") and renews(t, i, b.types.get(y) or ""):
                    renewed.add((x, y))
                    continue
                if (x, y) not in both:
                    if any(p[0] == x or p[1] == y for p in both) or (0, x) in held or (1, y) in held or a.types.get(x) != b.types.get(y) or starting(0, x, held) != starting(1, y, held):
                        return None
                    both.add((x, y))
                    if x in passed_over[0] or y in passed_over[1]:
                        came.add((str(x), str(y)))
                if may_set(s, i, safe, a.types) or may_set(t, i, safe, b.types):
                    met.add((x, y))
        for x, y in met | renewed:
            both = {p for p in both if p == (x, y) or p[0] != x and p[1] != y}
        both |= renewed
        if put_in:
            if a.types.get(s[0]) != b.types.get(t[0]):
                return None
            if (s[0] in a.lasting or t[0] in b.lasting) and not (s[0] in a.lasting and t[0] in b.lasting and ((s[0], t[0]) in pairs or s[0].split("#")[0] == t[0].split("#")[0])):
                return None  # the value goes to another variable, and somebody reads it after this function
            if s[0] in a.kept_places or t[0] in b.kept_places:
                wrote.add((s[0], t[0]))
            if s[0] in passed_over[0] or t[0] in passed_over[1]:  # set before anything reads the start value
                came.add((str(s[0]), str(t[0])))
            both = {p for p in both if p[0] != s[0] and p[1] != t[0]} | {(s[0], t[0])}
        return frozenset(both)
    while todo:
        m, n, same, held = todo.pop()
        passed = [], []
        m, same, held = on(m, same, held, 0, passed[0])
        n, same, held = on(n, same, held, 1, passed[1])
        if ways is not None:
            ways.append((m, n) + passed)
        same = frozenset(p for p in same if p[0] in reads[0][id(m)] and p[1] in reads[1][id(n)])
        held = frozenset(h for h in held if h[1] in reads[h[0]][id((m, n)[h[0]])])
        key = id(m), id(n), same, held
        if key in seen:
            continue
        seen.add(key)
        if len(seen) > MOST:
            raise Unreadable("too many ways through it")
        then = alike(m.t, n.t, same, held) if m.kind == n.kind else None
        if then is None:
            return "%s %s" % (m.kind, show(m.t)), "%s %s" % (n.kind, show(n.t))
        if met_by is not None:
            met_by.append((m, n))
        visited.append((m, n))
        held |= {(side, x) for side, t in ((0, m.t), (1, n.t)) for x in t if local(x)}
        if m.kind == "switch":
            if set(m.next) != set(n.next):
                return "switch %s" % show(m.t), "other cases: %s" % sorted(" ".join(x or ("default",)) for x in set(m.next) ^ set(n.next))[:5]
            todo += [(m.next[k], n.next[k], then, held) for k in m.next]
        elif m.kind != "return":
            todo += [(x, y, then, held) for x, y in zip(m.next, n.next)]
    for x, y in sorted(wrote - known):  # somebody holds the address of one of the two, but of another variable on the other side
        if any(p[0] == x or p[1] == y for p in known):
            return "do %s =" % x.split("#")[0], "do %s =, and the address of another one is taken" % y.split("#")[0]
    return lives_as_long(a, b, came, visited)


def lives_as_long(a, b, came, visited):
    """None, or what is wrong: a variable whose declaration has moved, and whose address something may keep, lives while the same things run. In
    `ped->m_kept = &go; End(ped);` End() may read it, so `go` may not go into a helper that is over before End()."""
    if not came:
        return None
    handed = a.handed(), b.handed()
    for x, y in sorted(came):
        if x not in handed[0] and y not in handed[1]:
            continue
        said = "do %s =" % x.split("#")[0], "do %s =, which something may still point to when it is gone" % y.split("#")[0]
        if x not in a.alive or y not in b.alive:
            return said
        later = a.after_naming(x), b.after_naming(y)
        for m, n in visited:
            if m.kind == "return" and not m.t:
                continue
            lives = id(m) in a.alive[x], id(n) in b.alive[y]
            if lives[0] != lives[1] and (lives[0] and id(m) in later[0] or lives[1] and id(n) in later[1]):
                return said
    return None


# ---------------------------------------------------------------------------
# which old statements stand at the place of a new line

def own(n):
    """The places of a node's tokens that stand in the text there, not in the argument of a call."""
    return frozenset(x.at for x in n.t if isinstance(x, At) and not x.given)


def reached(first, without=None):
    """The ids of the nodes that can be reached, also when one of them is missing."""
    todo, out = [first], set()
    while todo:
        n = todo.pop()
        if n is not without and id(n) not in out:
            out.add(id(n))
            todo += after(n)
    return out


def executed(graph, met_by, runs_of, ways=()):
    """{line of the new text: runs that certainly execute all of it}. `met_by`: the pairs of compare(),
    after it found no difference; `runs_of`: line of the old text -> the runs that execute all of it.

    A run that executed an old statement executes one of the new ones that stand at its place. What
    is common to all of those is therefore executed: the same line of a helper, at whatever call, and
    the plain copies of variables that every way to it passes. But each old statement that it replaces
    has to be executed by some run, as for any changed line. Not used: old statements inside a
    filled-in helper, which other callers may have executed, and the true or false that stands for
    `x = a && b;`, of which only one is set.

    A call that is filled in, and a `return` of a helper, stand nowhere in the graph but as marks. `ways`, of
    compare(), tells which of them lie on the way to a node, on both sides. They count for the lines about which
    the nodes say nothing: if a run executed an old statement, or passed an old mark, then in the new text it
    passed the marks that all ways to there have in common.

    The key ("returns", line) is for a line with `return x;` in it and maybe more, such as `if(!f()) return false;`:
    (how many of them are marked, the runs that execute all of the line with them)."""
    out, marked = by_nodes(graph, met_by, runs_of), by_marks(graph, ways, runs_of)
    returns = collections.Counter(q[0] for p in {c.mark for c in graph.marked if c.mark in graph.returns} for q in p)
    for l, r in marked.items():
        out.setdefault(l, r)
        if returns[l]:
            out["returns", l] = [(returns[l], r)]
    return out


def by_marks(graph, ways, runs_of):
    def key(m):
        if m.deep or not own(m) or any(x in TRUE | FALSE and not isinstance(x, At) for x in m.t):
            return []
        return [own(m)]
    everything, before_it = reached(graph.first), collections.defaultdict(set)
    for c in graph.nodes + graph.marked:
        place = c.mark or c.kind == "copy" and own(c)
        if place and id(c) in everything:
            for k in everything - reached(graph.first, c):
                before_it[k].add(place)
    then, stand = {}, collections.defaultdict(set)
    for m, n, was, now in ways:
        here = {own(n)} | before_it[id(n)] | {c.mark for c in now}
        old = key(m) + [c.mark for c in was if not c.deep]
        for k in old:
            then[k] = then[k] & here if k in then else here
        for p in {own(n)} | {c.mark for c in now}:
            stand[p] |= set(old) or {None}  # None: nobody knows what it replaces
    run = lambda k: set.intersection(*[set(runs_of(l)) for l in {p[0] for p in k}]) if k else set()  # noqa: E731
    runs, lines = collections.defaultdict(set), collections.defaultdict(set)
    for k, places in then.items():
        for p in places:
            runs[p] |= run(k)
    for p, ks in stand.items():
        if not all(run(k) for k in ks):
            runs[p] = set()
    for p in {own(n) for n in graph.nodes} | {c.mark for c in graph.marked}:
        for l in {q[0] for q in p}:
            lines[l].add(p)
    out = {l: set.intersection(*[runs[p] for p in ps]) for l, ps in lines.items()}
    return {l: r for l, r in out.items() if r}


def by_nodes(graph, met_by, runs_of):
    """See executed(): what the nodes say."""
    everything, before_it = reached(graph.first), collections.defaultdict(set)
    for c in graph.nodes:
        if c.kind == "copy" and own(c) and id(c) in everything:
            for k in everything - reached(graph.first, c):
                before_it[k].add(own(c))
    then, old, stand = {}, {}, collections.defaultdict(set)
    for m, n in met_by:
        if m.deep or not own(m) or any(x in TRUE | FALSE and not isinstance(x, At) for x in m.t):
            continue
        here = {own(n)} | before_it[id(n)]
        k = m.kind, own(m)
        then[k] = then[k] & here if k in then else here
        old[k] = {p[0] for p in own(m)}
        stand[own(n)].add(k)
    runs, lines = collections.defaultdict(set), collections.defaultdict(list)
    for k, places in then.items():
        r = set.intersection(*[set(runs_of(l)) for l in old[k]])
        for p in places:
            runs[p] |= r
    for p, ks in stand.items():
        if not all(set.intersection(*[set(runs_of(l)) for l in old[k]]) for k in ks):
            runs[p] = set()  # it replaces a statement that no run executed, or not to its end
    for p in {own(n) for n in graph.nodes}:
        for l in {q[0] for q in p}:
            lines[l].append(p)
    out = {l: set.intersection(*[runs[p] for p in ps]) for l, ps in lines.items()}
    return {l: r for l, r in out.items() if r}


# ---------------------------------------------------------------------------
# a step

def was_read(tip, path=None):
    """Is this commit one of those that were accepted before this check, and compared by reading?"""
    path = path or os.path.join(guard.REPO, *READ.split("/"))
    tip = tip and (guard.git("rev-parse", tip) or "").strip()
    if not tip or not os.path.exists(path):
        return False
    with open(path, encoding="utf-8", newline="") as f:
        return any(r["commit"] == tip for r in csv.DictReader(f))


def without_enums(statements, there):
    """The statements without those enums that stand word for word in both versions of the file: such a type
    makes no code, wherever it stands. `enums.py` judges the move itself."""
    if isinstance(statements, list) and all(isinstance(s, tuple) for s in statements):
        return [without_enums(s, there) for s in statements
                if not (s[0] == "do" and s[1][:1] == ["enum"] and all(" ".join(s[1]) in t for t in there))]
    if isinstance(statements, tuple):
        return tuple(without_enums(x, there) for x in statements)
    return statements


FREE = frozenset()  # further functions that write nothing, besides those of early.py


def in_its_file(names, safe, tip, texts):
    """`safe`, with the called `names` that mean one static function in every file of the step judged by those functions
    alone, and not by others of that name elsewhere (owned.py). `texts`: [(file, text)], both versions of each file."""
    import callorder
    mine, headers = {}, None
    for name in names - safe:
        here = [(f, t) for f, t in texts if t and re.search(r"\b%s\b" % re.escape(name), t)]
        if not any(re.search(r"(?m)^\s*static\b[^;={}]*\b%s\s*\(" % re.escape(name), t) for _, t in here) or not all(f.endswith(".cpp") for f, _ in here):
            continue
        if headers is None:
            try:
                headers = owned.header_words(callorder.src_texts(tip))
            except (AttributeError, OSError, subprocess.CalledProcessError):  # no commit to ask
                return safe
        bodies = [owned.body(name, t, headers) for _, t in here]
        if all(bodies):
            mine[name] = [cppscan.blank(g.text).split("{")[0] for g in bodies]
    if not mine:
        return safe
    risky, places, _ = judged_by([h for hs in mine.values() for h in hs], set(mine))
    out = Harmless(safe | (set(mine) - risky - set(places)))
    out.places = {n: k for n, k in getattr(safe, "places", {}).items() if n not in mine}
    out.places.update((n, frozenset(k)) for n, k in places.items() if n not in risky)
    return out


def takes_a_value(name, k, tip):
    """Can no function of that name set its argument number k, from 0?"""
    fine = harmless({name}, tip, [])
    return name in fine or name in fine.places and k not in fine.places[name]


STEADY = []  # not empty: somebody asks many times about one working tree (steady())


def forget():
    for x in (places_of, bodies, from_header, only_reads_it, fills, keeps_no_index, ownrefs.private, ownrefs.only_values, ownrefs.bodies):
        x.cache_clear()


def index_by_reference(text):
    """Does a class here have an operator[] that takes its index by a reference, or one that cannot be read?"""
    return any(not m.group(1) or "&" in m.group(1) for m in re.finditer(r"\boperator\s*\[\s*\]\s*(?:\(([^()]*)\))?", cppscan.blank(text or "")))


@functools.lru_cache(None)
def keeps_no_index(tip):
    """No class of src/ can keep a reference to the index that its operator[] gets."""
    listed = guard.git("grep", "-h", "-E", r"operator[[:space:]]*\[[[:space:]]*\]", *([tip] if tip else []), "--", "src")
    return listed is not None and not index_by_reference(listed)


@contextlib.contextmanager
def steady():
    """What was read in the working tree is remembered from one check() to the next, until the end of the block. Nobody may change a file meanwhile."""
    if not STEADY:
        forget()
    STEADY.append(1)
    try:
        yield
    finally:
        STEADY.pop()


def check(files, base="HEAD", tip=None, texts_of=None, runs_of=None, lines=None, beside=None, structs=False):
    """[what is not certainly the same] in the functions that a step changes; the parameters are those of compared().
    `structs`: only with the fields of the structs as variables of their own, for a step of Recipe V or R (needs `texts_of`).
    If something is, the start values that starts.py allows to move are taken out of both versions, and it looks again."""
    import replayed
    if tip is None and not STEADY:  # the working tree may have changed since the last time
        forget()
    first = {} if lines is not None else None
    if structs:
        both = taken.both_apart(texts_of)[0]  # start values may stand in another order (Recipe R), or go on into the struct (V)
        out = compared(files, base, tip, both, beside=beside, deep=True, begin=True) and compared(files, base, tip, both, beside=beside, deep=True)
        if out:  # a local with a constant start value may go into the helper with its block, as in Recipe E
            values = functools.lru_cache(None)(lambda name, k: takes_a_value(name, k, tip))
            less = {f: starts.without(*ab, values, f, lambda name: bodies(name, tip)) for f, ab in both.items()}
            if less != both and not compared(files, base, tip, less, beside=beside, deep=True):
                return []
        return out
    out = compared(files, base, tip, texts_of, runs_of, first, beside=beside)
    if out:  # look into the functions that take a variable by a reference: do they only read it?
        again = {} if lines is not None else None
        out = compared(files, base, tip, texts_of, runs_of, again, beside=beside, deep=True)
        first = first if out else again
    if out:
        given = texts_of or {f: (replayed.show(base, f), replayed.show(tip, f) if tip else replayed.clean(splits.text_of(f, None))) for f in files}
        given = {f: tuple(cppscan.const_first(t.replace("\r\n", "\n")) if t else t for t in ab) for f, ab in given.items()}
        fields_apart, left = taken.both_apart(given)
        if fields_apart != {f: tuple(t or "" for t in ab) for f, ab in given.items()}:
            again = {} if lines is not None else None
            said = compared(files, base, tip, fields_apart, runs_of, again, bool(texts_of), beside, deep=True, begin=True)
            out, first = said, first if said else again
    if out:
        values = functools.lru_cache(None)(lambda name, k: takes_a_value(name, k, tip))
        less = {f: starts.without(*ab, values, f, lambda name: bodies(name, tip)) for f, ab in given.items()}
        if less != given:
            again = {} if lines is not None else None
            if not compared(files, base, tip, less, runs_of, again, bool(texts_of), beside, deep=True):
                out, first = [], again
    if out:  # once more with the structs of headers that the step does not touch
        again = {} if lines is not None else None
        if not compared(files, base, tip, texts_of, runs_of, again, beside=beside, deep=True, outer=True):
            out, first = [], again
    if lines is not None:
        lines.update(first)
    return out


def other_macros(texts):
    """[macros with parameters that are not the same before and after]. `texts`: [(before, after)] of all files of the step. The comparison
    of the functions shows a call of such a macro only as a call, so its own text must be the old one. If a name is defined several
    times in a file with different texts, they must stand in the old order as well."""
    found = [[], []]
    for pair in texts:
        for out, text in zip(found, pair):
            out.append([(m.group(1), " ".join(re.sub(r"\\\n", " ", m.group(0)).split()))
                        for m in re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)\((?:.*\\\n)*.*$", cppscan.blank((text or "").replace("\r\n", "\n")))])
    counts = [collections.Counter(x for f in out for x in f) for out in found]
    names = {n for a, b in (counts, counts[::-1]) for n, _ in a - b}
    for was, now in zip(*found):
        for name in {n for n, _ in was + now} - names:
            a, b = [[t for n, t in x if n == name] for x in (was, now)]
            if len(set(a + b)) > 1 and a != b:
                names.add(name)
    return ["the macro `%s` is not the old one" % n for n in sorted(names)]


def packed_calls(text, plain, pairs, runs_of):
    """{line of `text`: runs that execute all of it} for the lines that are an old line again once the packed arguments are
    written out, in a function that is then the old one word for word: `Keep(nodes, { n, j });` was `Keep(nodes, n, j);`. `plain`:
    the text with them written out, `pairs`: [(old function or None, function of `plain`)]."""
    rows, out = [t.replace("\r\n", "\n").split("\n") for t in (text or "", plain or "")], {}
    if len(rows[0]) != len(rows[1]):
        return out
    for f, g in pairs:
        if f and f.text == g.text and rows[1][g.start - 1:g.end] == g.text.rstrip("\n").split("\n")[:g.end - g.start + 1]:
            out.update((n, runs_of(f.start + n - g.start)) for n in range(g.start, g.end + 1) if rows[0][n - 1] != rows[1][n - 1] and runs_of(f.start + n - g.start))
    return out


def lines_with(names_, tip):
    """[(file, line)] of the lines of src/ with one of these words"""
    tip = tip or splits.READ_AT
    found = guard.git("grep", "-w", "-F", *[a for n in sorted(names_) for a in ("-e", n)], *([tip] if tip else ["--untracked"]), "--", "src/*.h", "src/*.c", "src/*.cpp") or ""
    return [tuple(l[len(tip) + 1 if tip else 0:].split(":", 1)) for l in found.replace("\r\n", "\n").split("\n") if ":" in l]


@functools.lru_cache(None)
def from_header(names_, tip):
    """{name: (file, packed.struct())} of the plain structs with these names that src/ defines exactly once, in a header."""
    places = collections.defaultdict(list)
    for f, line in lines_with(names_, tip) if names_ else ():
        line = re.sub(r"//.*|/\*.*?\*/", " ", line)
        for n in names_:
            if re.search(r"\b(?:struct|class|union|enum)\s+(?:\w+\s+)*%s\b\s*(?:final\b\s*)?(?:[{:]|$)|\btypedef\b.*\b%s\b|\busing\s+%s\s*=|#\s*define\s+%s\b|(?:^|\})\s*%s\s*;" % ((n,) * 5), line):
                places[n].append(f)
    out = {}
    for n, fs in places.items():
        own = packed.structs([splits.text_of(fs[0], tip).replace("\r\n", "\n")]).get(n) if len(fs) == 1 and fs[0].endswith(".h") else None
        if own:
            out[n] = fs[0], own
    return out


def from_headers(texts, tip, files):
    """{name: struct} of the structs that these texts only use, as the type of a `const X &` argument, and that a header defines which the
    step leaves alone. A call that writes such a struct there and then, `F({ a, b })`, can be read field by field like one of a new struct."""
    if not any(re.search(r"[(,]\s*\{", cppscan.blank(t or "")) for t in texts):
        return {}
    names_ = {m.group(1) for t in texts for m in re.finditer(r"[(,]\s*const\s+(%s)\s*&\s*\w+\s*(?=[,)])" % packed.NAME, cppscan.blank(t or ""))} - {"CVector", "CVector2D"}
    found = from_header(frozenset(n for n in names_ if not any(re.search(r"\b(?:struct|class|union|typedef|using|define)\b[^;\n]*\b%s\b" % n, cppscan.blank(t or "")) for t in texts)), tip)
    return {n: x[1] for n, x in found.items() if x[0] not in files}


def compared(files, base="HEAD", tip=None, texts_of=None, runs_of=None, lines=None, alone=None, beside=None, deep=False, begin=False, outer=False):
    """[what is not certainly the same] in the functions that a step changes. `texts_of`: {file: (before,
    after)} instead of the commits, and no commits are there to ask if `alone`; `runs_of` and `lines`: see executed(), whose result goes into `lines`.
    `deep`: see looked_into(). `begin`: see begins_with(). `outer`: see from_headers().
    `beside`: {file: (before, after)} of other files of the step. Only their new structs count, the functions in them are not compared."""
    import replayed
    old, new = {}, {}  # {(file, name, signature): Function}, all files of the step
    whole, macros, read_ = collections.defaultdict(list), collections.defaultdict(list), []
    given = texts_of or {f: (replayed.show(base, f), replayed.show(tip, f) if tip else replayed.clean(splits.text_of(f, None))) for f in files}
    given, beside = [{f: tuple(t and cppscan.const_first(t) for t in ab) for f, ab in x.items()} for x in (given, beside or {})]
    beside = {f: t for f, t in beside.items() if f not in given}
    changed = other_macros([*given.values(), *beside.values()])
    if changed:
        return changed
    if hiddenreturn.ON:  # rule H
        try:
            given = {f: tuple(hiddenreturn.written_out(t) for t in ab) for f, ab in given.items()}
        except hiddenreturn.Refused as e:
            return [str(e)]
    raw = given
    given = packed.unpacked({**given, **beside}, (lambda n: {}) if alone or texts_of else lambda n: splits.grep(n, tip))
    for f in files:
        for out in (old, new):
            text = given[f][out is new]
            if out is new:
                text = fields.apart(earlier, text)
            earlier = text
            macros[f].append(early.macros_of(text))
            read_.append(text)
            whole[f].append(" ".join(TOKEN.findall(cppscan.blank(text or ""))))
            for g in splits.functions(text or ""):
                out[f, g.name, replayed.signature(g)] = g
    if lines is not None:
        for f in files:
            for l, r in packed_calls(raw[f][1], read_[2 * files.index(f) + 1], [(old.get(k), g) for k, g in new.items() if k[0] == f], runs_of).items():
                lines.setdefault(l, []).append(r)
    source = early.Source(tip, read_)
    arrays = {f: [source.arrays_in(t) for t in read_[2 * i:2 * i + 2]] for i, f in enumerate(files)}
    plain = [packed.structs(read_[i::2] + [t[i] for t in beside.values()]) for i in (0, 1)]
    if outer:
        known_ = from_headers(read_ + [t for ab in beside.values() for t in ab], tip, set(given) | set(beside))
        if not known_:
            return ["no struct of a header"]
        plain = [{**known_, **x} for x in plain]
    texts = lambda fs: collections.Counter((k[1], k[2], g.text) for k, g in fs.items())  # noqa: E731
    was, now = texts(old), texts(new)
    a = {k: g for k, g in old.items() if not now[k[1], k[2], g.text]}
    b = {k: g for k, g in new.items() if not was[k[1], k[2], g.text]}

    def calls(gs):
        return collections.Counter(w for g in gs.values() for w in re.findall(r"\b(\w+)\s*\(", cppscan.blank(g.text)))
    more, less = calls(b), calls(a)
    called = {w for w in set(more) | set(less) if w not in KEYWORDS}
    safe = harmless(called, tip, [cppscan.blank(g.text) for g in list(old.values()) + list(new.values())])
    safe = in_its_file(called, safe, tip, [(f, given[f][i]) for f in files for i in (0, 1)])
    safe = looked_into(safe, tip, called) if deep else safe
    pairs, out, cache = [], [], {}
    for k in set(a) & set(b):
        pairs.append((k, k))
    gone, come = [k for k in a if k not in b], [k for k in b if k not in a]
    for k in list(gone):  # moved to another file of the step, or with other parameters
        other = [j for j in come if j[1:] == k[1:]] or [j for j in come if j[1] == k[1] and sum(i[1] == k[1] for i in gone) == 1]
        if len(other) == 1:
            pairs.append((k, other[0]))
            come.remove(other[0])
            gone.remove(k)

    def known(k, functions):
        g = functions[k]
        if (id(functions), k) not in cache:
            try:
                it = read(g, replayed.compiled_text(g.text, k[0]), lines is not None)
                cache[id(functions), k] = it._replace(body=without_enums(it.body, whole[k[0]]))
            except (Unreadable, ValueError, StopIteration, IndexError, KeyError) as e:
                cache[id(functions), k] = e
        return cache[id(functions), k]

    def helpers(functions, changed, leave):
        """{short name: Known} of what to fill in: what changed, or is called more or less often"""
        found = collections.defaultdict(list)
        for k in functions:
            short = k[1].split("::")[-1]
            if k != leave and (k in changed or more[short] != less[short]):
                found[short].append(k)
        return {s: known(ks[0], functions) for s, ks in found.items() if len(ks) == 1 and isinstance(known(ks[0], functions), Known)}

    whose = functools.lru_cache(None)(lambda o: names.owners(o, base, tip)) if not (texts_of if alone is None else alone) else lambda o: o

    by_value = keeps_no_index(tip) and not any(index_by_reference(t) for t in read_)

    def differs(j, k):
        f, g = known(j, old), known(k, new)
        for x in (f, g):
            if not isinstance(x, Known):
                return "cannot be read: %s" % x
        if f.kind != g.kind:
            return "returns %s, not %s" % (g.kind, f.kind)
        owners = whose(frozenset(x for x in (f.owner.split("::")[-1], g.owner.split("::")[-1]) if x))
        if f.name == g.name and [p[1] for p in f.parameters] == [p[1] for p in g.parameters]:
            same = [(p[0], q[0]) for p, q in zip(f.parameters, g.parameters) if p[0] and q[0]]
        else:
            name = lambda x: x.split("#")[0]  # noqa: E731
            same = [(p[0], q[0]) for p in f.parameters for q in g.parameters if p[0] and q[0] and name(p[0]) == name(q[0]) and p[1] == q[1]]
        values = {}, {}
        if begin:
            (f, v), (g, w) = begins_with(f), begins_with(g)
            values = v, w
        mine = [frozenset(r for r in q.refs if r.split("#")[0] in ownrefs.private(q.name, base) & ownrefs.private(q.name, tip)) if deep and q.refs else frozenset() for q in (f, g)]
        try:
            for kept, late in ((False, False), (True, False), (False, True), (True, True)):  # each reading, of `a = b` for truth values too, is right: one of them has to match
                x, y = [Graph(q, helpers(fs, c, l), owners, macros[l[0]][i], arrays[l[0]][i], safe, plain[i], mine[i], kept, by_value) for i, (q, fs, c, l) in enumerate(((f, old, a, j), (g, new, b, k)))]
                met_by, ways = [], []
                again = compare(x, y, same, safe, met_by, ways if lines is not None else None, values, functools.lru_cache(None)(lambda t, i, kind: filled(t, i, tip, kind)) if deep else lambda t, i, kind: False, late)
                d = again if not (kept or late) or not again else d  # what the first reading found is easier to understand
                if not again:
                    break
        except (Unreadable, RecursionError, IndexError, ValueError) as e:
            return "cannot be compared: %s" % e
        if d:
            return "did `%s`, now `%s`" % d
        extra = [n for n in y.notes if n not in x.notes]
        extra += early.differences(x, y, met_by, FREE, lambda t, i: may_set(t, i, safe), source)
        if lines is not None and met_by and not extra:
            for l, r in executed(y, met_by, runs_of, ways).items():
                lines.setdefault(l, []).extend(r if isinstance(l, tuple) else [r])
        return extra[0] if extra else ""
    failed = {k: differs(j, k) for j, k in pairs}

    def excused(k):
        """Another static function that is only called by functions that are the same with it filled in"""
        short = k[1].split("::")[-1]
        users = [j for j, g in new.items() if j != k and re.search(r"\b%s\b" % re.escape(short), cppscan.blank(g.text))]
        return bool(users) and re.match(r"\s*static\b", new[k].text) and all(j in failed and not failed[j] and j[0] == k[0] for j in users)
    for k, why in sorted(failed.items()):
        if why and not excused(k):
            out.append("%s %s: %s" % (k[0], k[1], why))
    for k in come:  # a new function has to be filled in somewhere: otherwise it changes nothing that is there
        pass
    return out


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        files = guard.git("diff", "--name-only", c + "^", c, "--", "src").split() if c else guard.changed_files()
        found = check([f for f in files if f.endswith((".cpp", ".h"))], *((c + "^", c) if c else ()))
        bad += bool(found)
        print("%s%s" % (c[:9] + " " if c else "", "the same at every place" if not found else "not certainly the same"))
        for p in found[:20]:
            print("  " + p)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
