#!/usr/bin/env python
"""A step that nothing proves: are its names, constants, numbers, texts and operators still the old ones, in the old order?

    python tools/refactoring/samewords.py COMMIT...

A swapped constant compiles, and where no run gets there no game shows it. logic.py finds it where it can follow a step; where it
cannot, only a reading by eye was left. So here every changed function is written out again: each new helper stands in place of its
calls, with the arguments for its parameters. Then the words have to be the old ones, one after the other:

  * names, numbers and texts: the same, in the same order. What is missing, new or changed is named
  * the operators between them, the loops and the jumps: the same. A condition may be turned round if all of it is, and what follows it changes places
    with a jump (a guard clause)
  * a declaration without a value may stand elsewhere, one with a constant value too, if name, type and value stay
  * a parameter has the type of the variable that it is given

unproven.py asks this where logic.py cannot follow a step, or where a part of it is under an #if. Recipe A has argmap.py and
Recipe T phrases.py for it. What can't be written out is refused: then make the step smaller.
"""

import collections
import difflib
import itertools
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import argmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import logic  # noqa: E402
import splits  # noqa: E402
import wrapped  # noqa: E402

JUMPS = {"return", "break", "continue", "goto"}
LOOPS = {"for", "while", "do", "switch", "case", "default"}
IDLE = {"const", "static", "inline", "if", "else"}  # say nothing here
OPEN, CLOSE = {"(", "[", "{"}, {")", "]", "}"}
LAYOUT = {"(", ")", "{", "}", ";", ","}
OTHER = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}
KEYWORDS = JUMPS | LOOPS | {"if", "else", "new", "delete", "throw", "sizeof", "this", "true", "false", "nil", "NULL"}  # no variable has such a name
SAME = {"unsigned int": "uint32", "int": "int32", "float32": "float", "uint": "uint32"}
Helper = collections.namedtuple("Helper", "name parameters body static")
Word = collections.namedtuple("Word", "text line")


def closing(t, i):
    depth = 0
    for k in range(i, len(t)):
        depth += (t[k].text in OPEN) - (t[k].text in CLOSE)
        if not depth:
            return k
    raise argmap.Refused("line %d: a bracket is not closed" % t[i].line)


def pieces(t):
    """An argument list at its commas"""
    out, depth = [[]], 0
    for w in t:
        depth += (w.text in OPEN) - (w.text in CLOSE)
        if w.text == "," and not depth:
            out.append([])
        else:
            out[-1].append(w)
    return [] if out == [[]] else out


def is_name(x):
    return bool(re.match(r"[A-Za-z_]\w*$", x))


def is_solid(x):
    return bool(re.match(r"[A-Za-z_\"'#]|\.?\d", x)) and x not in IDLE and x not in JUMPS and x not in LOOPS


def words(text):
    """[(word, line)]: an #if or #define with all its lines is one word, and `&&` is one, too"""
    out, rows, n = [], cppscan.blank(text.replace("\r\n", "\n"), True).split("\n"), 0
    while n < len(rows):
        if rows[n].lstrip().startswith("#"):
            first, whole = n, rows[n]
            while rows[n].endswith("\\") and n + 1 < len(rows):
                n += 1
                whole += " " + rows[n]
            out.append((" ".join(whole.split()), first + 1))
        else:
            out += [(m.group(0), n + 1) for m in logic.TOKEN.finditer(rows[n])]
        n += 1
    return out


def words_of(g):
    return [Word(w, l + g.start - 1) for w, l in words(g.text)]


def kind(t):
    k = " ".join(w for w in t if w not in ("const", "&", "struct", "class", "enum"))
    return SAME.get(k, k)


def parts(g):
    """(parameters as [(type, name)], body with its brackets) of a function"""
    t = words_of(g)
    at = next((i for i, w in enumerate(t) if w.text == "("), None)
    if at is None:
        raise argmap.Refused("%s has no parameters to read" % g.name)
    end, given = closing(t, at), []
    for p in pieces(t[at + 1:end]):
        p = [w.text for w in p]
        if "=" in p:
            p = p[:p.index("=")]
        if p[-1:] == ["]"] and "(" in p and p[p.index("("):][1:2] == ["&"] and p[p.index("("):][3:4] == [")"]:  # wchar (&name)[24]
            k = p.index("(")
            p = p[:k] + p[k + 4:] + [p[k + 2]]
        elif "[" in p:
            p = p[:p.index("[")][:-1] + ["*"] + p[p.index("[") - 1:p.index("[")]
        if p != ["void"]:
            given.append((kind(p[:-1]), p[-1]) if len(p) > 1 and is_name(p[-1]) else (kind(p), ""))
    first = next((i for i in range(end, len(t)) if t[i].text == "{"), None)
    if first is None:
        raise argmap.Refused("%s has no body to read" % g.name)
    # to the last bracket of the function: two branches of an #if may open one each
    return given, t[first:max(i for i, w in enumerate(t) if w.text == "}") + 1]


def chooses(t, k):
    """Is the `:` at t[k] the one of a `? :`, and not the end of a case label?"""
    depth, more = 0, 0
    for j in range(k - 1, -1, -1):
        x = t[j].text
        if x in (")", "]"):
            depth += 1
        elif x in ("(", "["):
            depth = max(0, depth - 1)
        elif not depth and x == ":":
            more += 1  # its own `?` stands before this one's
        elif not depth and x == "?":
            if not more:
                return True
            more -= 1
        elif not depth and (x in (";", "{", "}", "case", "default") or x.startswith("#")):
            return False
    return False


def begins(t, i):
    """Where the statement of t[i] begins"""
    depth = 0
    for k in range(i - 1, -1, -1):
        x = t[k].text
        if x in (")", "]"):
            depth += 1
        elif x in ("(", "["):
            depth -= 1
            if depth < 0:  # a call inside a condition or another call
                depth = 0
        elif not depth and (x in (";", "{", "}", "else", "do") or x == ":" and not chooses(t, k) or x.startswith("#")):
            return k + 1
    return 0


def after_heads(t):
    """The statement without the `if(...)`, `else`, `for(...)` before it: ([heads], rest)"""
    k = 0
    while k < len(t) and t[k].text in ("if", "else", "for", "while"):
        if t[k].text == "else":
            k += 1
            continue
        if t[k + 1:k + 2] and t[k + 1].text == "(":
            try:
                k = closing(t, k + 1) + 1
            except argmap.Refused:
                return t[:k], t[k:]  # the call stands inside this condition
    return t[:k], t[k:]


def written_out(t, helpers, deep=0):
    """The words with each call of a new helper replaced by what it does"""
    if deep > 8:
        raise argmap.Refused("a helper that calls itself")
    i = 0
    while i < len(t):
        h = helpers.get(t[i].text)
        if not h or t[i + 1:i + 2] == [] or t[i + 1].text != "(" or i and t[i - 1].text in (".", "->"):
            i += 1
            continue
        first, last = i, closing(t, i + 1)
        while first > 1 and t[first - 1].text == "::":
            first -= 2
        if first and t[first - 1].text == "->" and first > 1 and t[first - 2].text == "this":
            first -= 2
        given = pieces(t[i + 2:last])
        if len(given) != len(h.parameters):
            raise argmap.Refused("line %d: %s gets %d arguments, not %d" % (t[i].line, h.name, len(given), len(h.parameters)))
        by = {n: a for (_, n), a in zip(h.parameters, given) if n}
        shadowed = own_names(h.body) & {w.text for a in given for w in a}
        if shadowed - set(by):
            raise argmap.Refused("line %d: %s has a variable of its own that is called %s, too" % (t[i].line, h.name, ", ".join(sorted(shadowed))))
        body = []
        for k, w in enumerate(h.body[1:-1]):
            before = h.body[k].text
            if w.text in by and before not in (".", "->", "::"):
                a, after = by[w.text], h.body[k + 2].text
                if a[:1] and a[0].text == "&" and all(is_name(x.text) or x.text in (".", "->", "::") for x in a[1:]) and (after == "->" or before == "*"):
                    a = a[1:]  # `(&x)->f` is x.f, and `*&x` is x
                    if after != "->":
                        body.pop()
                body += a
            else:
                body.append(w)
        body = written_out(body, helpers, deep + 1)
        begin = begins(t, first)
        heads, mine = after_heads(t[begin:first])
        returns = [k for k, w in enumerate(body) if w.text == "return"]
        if len(returns) == 1 and returns[0] == 0 and [k for k, w in enumerate(body) if w.text == ";"] == [len(body) - 1]:
            put = [Word("(", t[i].line)] + body[1:-1] + [Word(")", t[i].line)]
            t = t[:first] + put + t[last + 1:]
            i = first + len(put)
        elif not mine and t[last + 1:last + 2] and t[last + 1].text == ";":
            t = t[:first] + [Word("{", t[i].line)] + body + [Word("}", t[i].line)] + t[last + 2:]
            i = first + len(body) + 2
        elif mine and mine[0].text == "return" and len(mine) == 1 and t[last + 1].text == ";":
            t = t[:begin + len(heads)] + body + t[last + 2:]
            i = begin + len(heads) + len(body)
        elif mine and mine[-1].text == "=" and returns and t[last + 1].text == ";" and not any(w.text in OPEN for w in mine):
            put, k = [], 0
            while k < len(body):
                if body[k].text == "return":
                    e = next(j for j in range(k, len(body)) if body[j].text == ";")
                    put += mine + body[k + 1:e + 1]
                    k = e + 1
                else:
                    put.append(body[k])
                    k += 1
            t = t[:begin + len(heads)] + put + t[last + 2:]
            i = begin + len(heads) + len(put)
        elif len(returns) == 1 and body[-1].text == ";" and not any(w.text == ";" for w in body[returns[0]:-1]):
            e = body[returns[0] + 1:-1]  # what it does before it returns stands before the statement
            t = t[:begin] + body[:returns[0]] + t[begin:first] + [Word("(", t[i].line)] + e + [Word(")", t[i].line)] + t[last + 1:]
            i = begin + returns[0] + first - begin + len(e) + 2
        else:
            raise argmap.Refused("line %d: %s returns at several places, so its words cannot stand here for the call" % (t[i].line, h.name))
    return t


def statements(t):
    """(begin, end) of each run of words up to a `;`, for looking for declarations"""
    begin = 0
    for i, w in enumerate(t):
        if w.text in ("{", "}", ";") or w.text.startswith("#"):
            if w.text == ";":
                yield begin, i
            begin = i + 1


def declaration(t):
    """[(type, name, value or None)] if these words declare variables without a value, or one with a constant, else None"""
    x = [w.text for w in t if w.text not in ("const", "static")]
    if len(x) < 2 or not is_name(x[0]) or x[0] in JUMPS | LOOPS | IDLE | {"delete", "new", "throw"}:
        return None
    if "=" in x:
        k = x.index("=")
        value = x[k + 1:]
        if not re.match(r"(?:- )?(?:[\d.]\S*|nil|NULL|true|false|TRUE|FALSE|[A-Z][A-Z0-9_]+)$", " ".join(value)) or not is_name(x[k - 1]) or k < 2 or x[k - 2] == "::" or any(not (is_name(y) or y in ("*", "::")) for y in x[:k]):
            return None
        return [(kind(x[:k - 1]), x[k - 1], " ".join(value))]
    n = 1
    while n < len(x) and (x[n] == "::" or x[n - 1] == "::" or is_name(x[n]) and n + 1 < len(x) and (is_name(x[n + 1]) or x[n + 1] in ("*", "&", "::"))):
        n += 1
    out, rest = [], x[n:]
    for p in " ".join(rest).split(" , "):
        m = re.match(r"((?:[*&] )*)([A-Za-z_]\w*)((?: \[ [\w ]+ \])*)$", p)
        if not m:
            return None
        out.append((kind(x[:n] + m.group(1).split()) + m.group(3), m.group(2), None))
    if KEYWORDS & (set(x[:n]) | {name for _, name, _ in out}):
        return None  # a macro without a `;` stands before the next statement
    return out


def locals_of(t):
    return [(k, n) for a, b in statements(t) for k, n, _ in declaration(t[a:b]) or []]


def own_names(t):
    """The names of all variables declared here, also of those that start with a worked out value or in the head of a loop"""
    out = {n for _, n in locals_of(t)}
    for i, w in enumerate(t):
        if i and t[i - 1].text in (";", "{", "}", ":") or i > 1 and t[i - 1].text == "(" and t[i - 2].text == "for":
            x = i
            while x < len(t) and (is_name(t[x].text) and t[x].text not in KEYWORDS or t[x].text in ("*", "&", "::")):
                x += 1
            if x > i + 1 and x < len(t) and t[x].text in ("=", "[", ";", "(", ",") and is_name(t[x - 1].text) and is_name(t[x - 2].text) | (t[x - 2].text in ("*", "&")) \
                    and w.text not in JUMPS | LOOPS | {"if", "else", "delete", "new", "throw"} and (t[x].text != "(" or is_name(t[x - 2].text)):
                out.add(t[x - 1].text)
    return out


def without_declarations(t):
    """(the rest, {(type, name)}, how often each (type, name, value) is there)"""
    out, last, plain, set_ = [], 0, set(), collections.Counter()
    heads, t = [i for i, w in enumerate(t) if w.text == "for" and t[i + 1:i + 2] and t[i + 1].text == "("], list(t)
    for i in reversed(heads):  # `for (int i = 0;` declares i there
        k = next((k for k in range(i + 2, len(t)) if t[k].text in ("=", ";", ",", ")")), i)
        if t[k].text == "=" and k > i + 3 and all(is_name(w.text) or w.text in ("*", "::") for w in t[i + 2:k]) and is_name(t[k - 1].text):
            plain.add((kind([w.text for w in t[i + 2:k - 1]]), t[k - 1].text))
            t = t[:i + 2] + t[k - 1:]
    for a, b in statements(t):
        d = declaration(t[a:b])
        if d is None or any(w.text == "static" for w in t[a:b]):
            continue
        out += t[last:a]
        last = b + 1
        for k, n, v in d:
            (set_.update([(k, n, v)]) if v is not None else plain.add((k, n)))
    return out + t[last:], plain, set_


def without_owner(t, owners):
    """The words without the function's own class before a name"""
    out = []
    for i, w in enumerate(t):
        if w.text in owners and t[i + 1:i + 2] and t[i + 1].text == "::" and (not i or t[i - 1].text != "::"):
            continue
        if w.text == "::" and i and t[i - 1].text in owners and (i < 2 or t[i - 2].text != "::"):
            continue
        out.append(w)
    return out


def simple(t):
    """The words with `.` for `->`, and without `this`"""
    out = []
    for i, w in enumerate(t):
        if w.text == "this" and t[i + 1:i + 2] and t[i + 1].text == "->" or w.text == "->" and i and t[i - 1].text == "this":
            continue
        out.append(Word("." if w.text == "->" else w.text, w.line))
    return out


def condition(t):
    """A condition as a function of its comparisons: (names of them, how to work it out)"""
    t = [w.text for w in t]
    atoms = []

    def read(x):
        while x and x[0] == "(" and argmap.closing(x, 0) == len(x) - 1:
            x = x[1:-1]
        for op in ("||", "&&"):
            depth, cut = 0, []
            for i, w in enumerate(x):
                depth += (w in OPEN) - (w in CLOSE)
                if w == op and not depth:
                    cut.append(i)
            if cut:
                each = [read(x[a + 1:b]) for a, b in zip([-1] + cut, cut + [len(x)])]
                return (lambda v: any(f(v) for f in each)) if op == "||" else (lambda v: all(f(v) for f in each))
        if x[:1] == ["!"]:
            inner = read(x[1:])
            return lambda v: not inner(v)
        depth, turned = 0, False
        for i, w in enumerate(x):
            depth += (w in OPEN) - (w in CLOSE)
            if not depth and w in ("!=", ">=", "<="):
                x, turned = x[:i] + [OTHER[w]] + x[i + 1:], True
                break
        name = " ".join(w for w in x if w not in ("(", ")"))
        if name not in atoms:
            atoms.append(name)
        return (lambda v: not v[name]) if turned else (lambda v: v[name])
    f = read(t)
    return atoms, f


def turned(a, b):
    """Is condition b the same as a (False), the opposite (True), or neither (None)?"""
    (p, f), (q, g) = condition(a), condition(b)
    names = sorted(set(p) | set(q))
    if len(names) > 12:
        return None
    seen = {f(v) != g(v) for v in (dict(zip(names, x)) for x in itertools.product((False, True), repeat=len(names)))}
    return seen.pop() if len(seen) == 1 else None


def ifs(t):
    """{(number of the first solid word, of the last): (words of the condition, does a jump follow)}"""
    out, count, at = {}, 0, []
    for w in t:
        at.append(count)
        count += is_solid(w.text)
    for i, w in enumerate(t):
        if w.text == "if" and t[i + 1:i + 2] and t[i + 1].text == "(":
            end = closing(t, i + 1)
            k = end + 1
            while k < len(t) and t[k].text == "{":
                k += 1
            out[at[i], at[end]] = (t[i + 2:end], k < len(t) and t[k].text in JUMPS, i)
    return out


def ends_at(t, i):
    """The last word of the statement that begins at t[i]"""
    if t[i].text == "{":
        return closing(t, i)
    if t[i].text in ("if", "for", "while", "switch") and t[i + 1].text == "(":
        end = ends_at(t, closing(t, i + 1) + 1)
        return ends_at(t, end + 2) if t[i].text == "if" and t[end + 1:end + 2] and t[end + 1].text == "else" else end
    if t[i].text == "do":
        i = ends_at(t, i + 1)
    return next(k for k in range(i, len(t)) if t[k].text == ";")


def leads_to_the_same(t, i, jump):
    """t[i] is an `if` without an `else`. Does what follows its block do no more than this jump would?"""
    end = ends_at(t, closing(t, i + 1) + 1)
    around = []
    for k in range(i):
        if t[k].text in ("for", "while", "switch", "do") and k + 1 < len(t):
            body = k + 1 if t[k].text == "do" else closing(t, k + 1) + 1
            if t[body].text != ";" and body <= i <= ends_at(t, body):
                around.append((t[k].text, ends_at(t, body)))
    rest = [w.text for w in t[end + 1:] if w.text != "}"]
    if jump == "return":
        return not any(k != "switch" for k, _ in around) and all(x in ("return", "break", ";") for x in rest)
    if jump == "continue":
        loops = [e for k, e in around if k != "switch"]
        return bool(loops) and around[-1][0] != "switch" and all(w.text == "}" for w in t[end + 1:loops[-1]])
    return jump == "break" and rest[:1] == ["break"]


def gaps(t):
    """The operators before each solid word"""
    out, now = [], []
    for w in t:
        if is_solid(w.text):
            out.append(now)
            now = []
        elif w.text not in LAYOUT and w.text not in IDLE and w.text not in JUMPS and w.text not in LOOPS:
            now.append(w.text)
    return out + [now]


def differences(name, a, b):
    """What is not the same in two texts of one function, whose helpers are filled in"""
    targets = {t[i + 1].text for t in (a, b) for i, w in enumerate(t[:-1]) if w.text == "goto"}
    (a, plain_a, set_a), (b, plain_b, set_b) = without_declarations(without_labels(a, targets)), without_declarations(without_labels(b, targets))
    owner = {name.split("::")[-2]} if "::" in name else set()
    a, b, out = simple(without_owner(a, owner)), simple(without_owner(b, owner)), []
    if set_a != set_b:
        out.append("%s: a variable starts with another value: %s, now %s" % (name, said(set_a - set_b), said(set_b - set_a)))
    types = collections.defaultdict(set)
    for k, n in plain_a:
        types[n].add(k)
    for k, n in sorted(plain_b):
        if n in types and k not in types[n]:
            out.append("%s: %s was %s, now %s" % (name, n, " or ".join(sorted(types[n])), k))
    x, y = [w for w in a if is_solid(w.text)], [w for w in b if is_solid(w.text)]
    if [w.text for w in x] != [w.text for w in y]:
        for tag, i, j, k, l in difflib.SequenceMatcher(None, [w.text for w in x], [w.text for w in y], autojunk=False).get_opcodes():
            if tag != "equal":
                line = (y[k:l] or y[k - 1:k] or y[-1:] or x[-1:])[0].line
                out.append("%s, line %d: `%s` became `%s`" % (name, line, " ".join(w.text for w in x[i:j])[:120], " ".join(w.text for w in y[k:l])[:120]))
        return out
    loops = [[w.text for w in t if w.text in LOOPS] for t in (a, b)]
    if loops[0] != loops[1]:
        out.append("%s: the loops and cases are others: `%s`, now `%s`" % (name, " ".join(loops[0]), " ".join(loops[1])))
    old, new, free = ifs(a), ifs(b), set()
    for span, (cond, jump, _) in new.items():
        if span not in old:
            continue
        was, jumped, _ = old[span]
        how = turned(was, cond)
        if how is None:
            out.append("%s, line %d: the condition is another one: `%s`" % (name, cond[0].line, " ".join(w.text for w in cond)[:120]))
        elif how == (jump == jumped):
            out.append("%s, line %d: `%s` %s" % (name, cond[0].line, " ".join(w.text for w in cond)[:120], "is turned round, and what follows it is not" if how else "is the same, but what follows it changed places"))
        elif how or [w.text for w in cond] != [w.text for w in was]:
            free |= set(range(span[0], span[1] + 1))
    j, k = jumps(a), jumps(b)
    k = [("goto" if (at, "goto") in j and (at, "goto") not in k else what, at)[::-1] for at, what in k]  # another way to jump there
    ends = {at[1]: at for at in new if at in old and set(range(at[0], at[1] + 1)) <= free}  # a condition was turned round before these
    j, k = collections.Counter(j), collections.Counter(k)
    for at, what in sorted((j - k) + (k - j)):
        without, there = (a, old) if k[at, what] > j[at, what] else (b, new)
        if at not in ends or not leads_to_the_same(without, there[ends[at]][2], what):
            w = (y or x or b or a)[min(at, len(y or x or b or a) - 1)]
            out.append("%s, line %d: before `%s` %s" % (name, w.line, w.text, "stands a new `%s`" % what if k[at, what] > j[at, what] else "there is no `%s` any more" % what))
    p, q = gaps(a), gaps(b)
    for i, (m, n) in enumerate(zip(p, q)):
        if m != n and i not in free:
            w = y[min(i, len(y) - 1)]
            out.append("%s, line %d: before `%s` stood `%s`, now `%s`" % (name, w.line, w.text, " ".join(m), " ".join(n)))
    return out


def jumps(t):
    """The number of the solid word before which each jump stands. What the end of a function does anyway is no jump."""
    count, out = 0, []
    for i, w in enumerate(t):
        if w.text in JUMPS and not (w.text == "return" and all(x.text in (";", "}") for x in t[i + 1:])):
            out.append((count, w.text))
        count += is_solid(w.text)
    return out


def without_labels(t, targets):
    """The words without the names of the places that a goto leads to: unproven.py lets a person read those"""
    out = []
    for i, w in enumerate(t):
        if w.text in targets and (i and t[i - 1].text == "goto" or t[i + 1:i + 2] and t[i + 1].text == ":" and (not i or t[i - 1].text in (";", "{", "}"))):
            continue
        if w.text == ":" and i and t[i - 1].text in targets and (i < 2 or t[i - 2].text in (";", "{", "}")):
            continue
        out.append(w)
    return out


def said(values):
    return ", ".join("%s %s = %s" % v for v in sorted(values)) or "none"


def wrong_types(name, body, parameters, helpers):
    """Variables that a helper takes as another type than they have"""
    mine, out = collections.defaultdict(set), []
    for k, n in parameters + locals_of(body):
        mine[n].add(k)
    for i, w in enumerate(body):
        h = helpers.get(w.text)
        if h and body[i + 1:i + 2] and body[i + 1].text == "(":
            for (k, n), a in zip(h.parameters, pieces(body[i + 2:closing(body, i + 1)])):
                x = [v.text for v in a]
                if len(x) == 1 and len(mine.get(x[0], ())) == 1 and k not in mine[x[0]] and not any(re.search(r"[*\[]", z) for z in mine[x[0]] | {k}):
                    out.append("%s, line %d: %s is %s, but %s takes it as %s" % (name, w.line, x[0], " ".join(mine[x[0]]), h.name, k))
    return out


def calls_in(t, name):
    return sum(w.text == name and t[i + 1:i + 2] != [] and t[i + 1].text == "(" and not (i and t[i - 1].text in (".", "->", "::")) for i, w in enumerate(t))


def used_more(was, now, deep):
    """{name: Helper} of the static functions that stayed as they were and are called at more places than before. With `deep` also
    what those call: the old text may have all of it written out."""
    count = collections.Counter(g.name for _, g in was), collections.Counter(g.name for _, g in now)
    before, stayed = {(f, g.name): g.text for f, g in was}, {}
    for f, g in now:
        if g.text.lstrip().startswith("static") and "::" not in g.name and count[0][g.name] == count[1][g.name] == 1 and before.get((f, g.name)) == g.text:
            try:
                stayed[g.name] = Helper(g.name, *parts(g), static=True)
            except (argmap.Refused, ValueError, IndexError):
                pass
    a, b = ([words_of(g) for _, g in x] for x in (was, now))
    out = {n for n in stayed if sum(calls_in(t, n) for t in b) > sum(calls_in(t, n) for t in a)}
    todo = list(out) if deep else []
    while todo:
        body = stayed[todo.pop()].body
        for n in set(stayed) - out:
            if calls_in(body, n):
                out.add(n)
                todo.append(n)
    return {n: stayed[n] for n in out}


def other_meaning(name, body, parameters, helpers):
    """Names that mean a variable of this function here, and something else inside a helper that is written out here"""
    mine, out, seen, todo = {n for _, n in parameters} | own_names(body), [], set(), [body]
    while todo:
        t = todo.pop()
        for h in (helpers[w.text] for i, w in enumerate(t[:-1]) if w.text in helpers and t[i + 1].text == "(" and w.text not in seen):
            seen.add(h.name.split("::")[-1])
            own = {n for _, n in h.parameters} | own_names(h.body)
            free = {w.text for i, w in enumerate(h.body) if i and is_name(w.text) and h.body[i - 1].text not in (".", "->", "::")} - own
            if free & mine:
                out.append("%s: %s is a variable here, and another thing in %s" % (name, ", ".join(sorted(free & mine)), h.name))
            todo.append(h.body)
    return out


def compare(texts):
    """`texts`: {file: (before, after)} -> [what is not the same]. A block may also become a call of a function that is there already:
    then that function is written out in the old and the new text."""
    was, now = [], []
    for f in texts:
        for side, out in enumerate((was, now)):
            out += [(f, g) for g in splits.functions((texts[f][side] or "").replace("\r\n", "\n"))]
    first = compared(texts, {})
    if first:
        tried = []
        for deep in (False, True):
            more = used_more(was, now, deep)
            if more and more not in tried:
                tried.append(more)
                if not compared(texts, more):
                    return []
        if tried:
            return compared(texts, tried[0])
    return first


def compared(texts, there):
    """`there`: functions of both texts that are written out in both"""
    was, now = [], []
    for f in texts:
        for side, out in enumerate((was, now)):
            out += [(f, g) for g in splits.functions((texts[f][side] or "").replace("\r\n", "\n"))]
    out = []
    old = collections.defaultdict(list)
    for _, g in was:
        old[g.name].append(g)
    try:
        helpers = dict(there)
        for f, g in now:
            if g.name not in old:
                short = g.name.split("::")[-1]
                h = Helper(g.name, *parts(g), static=g.text.lstrip().startswith("static"))
                if short in helpers and [w.text for w in helpers[short].body] != [w.text for w in h.body]:
                    raise argmap.Refused("two new functions are called %s" % short)
                helpers[short] = h
        new = collections.defaultdict(list)
        for _, g in now:
            new[g.name].append(g)
        for n, gs in old.items():
            if n not in new:
                out.append("%s is gone" % n)
            elif len(gs) != len(new[n]):
                out.append("%s is there %d times, not %d" % (n, len(new[n]), len(gs)))
            else:
                for g, h in zip(gs, new[n]):
                    if n in there or g.text == h.text and not any(re.search(r"\b%s\s*\(" % re.escape(x), h.text) for x in helpers):
                        continue
                    (p, a), (q, b) = parts(g), parts(h)
                    if p != q:
                        out.append("%s has other parameters" % n)
                    out += wrong_types(n, b, q, helpers) + other_meaning(n, b, q, helpers)
                    out += differences(n, written_out(a, there) if there else a, written_out(b, helpers))
        for h in helpers.values():
            out += wrong_types(h.name, h.body, h.parameters, helpers)
    except argmap.Refused as e:
        out.append(str(e))
    except (IndexError, ValueError, StopIteration, RecursionError) as e:
        out.append("cannot be read: %s" % e)
    return out


def outside(texts):
    """What changed outside functions, besides declarations of new functions"""
    out = []
    names = {g.name.split("::")[-1] for f in texts for g in splits.functions(texts[f][1] or "")} - {g.name.split("::")[-1] for f in texts for g in splits.functions(texts[f][0] or "")}
    for f, both in texts.items():
        rest = []
        if f.endswith((".cpp", ".c")) and all(both):  # an #if of its own with nothing but new functions in it
            both = tuple(t.replace("\r\n", "\n") for t in both)
            try:
                both = both[0], wrapped.without(*both)
            except wrapped.Refused:
                pass
        for t in both:
            t = (t or "").replace("\r\n", "\n")
            lines = t.split("\n")
            for g in splits.functions(t):
                lines[g.start - 1:g.end] = [""] * (g.end - g.start + 1)
            rest.append(words("\n".join(lines)))
        a, b = ([w for w, _ in r] for r in rest)
        for tag, i, j, k, l in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
            if tag == "equal":
                continue
            if tag == "insert" and all(x.startswith("#") for x in b[k:l]) and re.match(r"#\s*if", b[k]) and re.match(r"#\s*endif", b[l - 1]) and \
                    sum(bool(re.match(r"#\s*if", x)) for x in b[k:l]) == 1 and all(re.match(r"#\s*(if|elif|else|endif)", x) for x in b[k:l]):  # an #if with nothing but new functions in it
                held = [g for g in splits.functions(both[1]) if rest[1][k][1] < g.start < rest[1][l - 1][1]]
                if held and all(g.name.split("::")[-1] in names for g in held):
                    continue
            if tag != "insert" or not any(x in names for x in b[k:l]) or any(x in ("=", "{") for x in b[k:l]):
                out.append("%s, line %d: outside functions `%s` became `%s`" % (f, rest[1][min(k, len(rest[1]) - 1)][1] if rest[1] else 0, " ".join(a[i:j])[:100], " ".join(b[k:l])[:100]))
    return out


def texts_of(files, base="HEAD", tip=None):
    return {f: (guard.git("show", "%s:%s" % (base, f)) or "", splits.text_of(f, tip) or "") for f in files}


def has_settings(files, base="HEAD", tip=None):
    """Does a changed function hold an #if? Then a part of it may be compiled by another build only."""
    for a, b in texts_of(files, base, tip).values():
        old = {g.text for g in splits.functions(a)}
        if any(re.search(r"(?m)^[ \t]*#[ \t]*if", g.text) for g in splits.functions(b) if g.text not in old):
            return True
    return False


def check(files, base="HEAD", tip=None):
    both = texts_of(files, base, tip)
    return compare(both) + outside(both)


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        files = guard.git("diff", "--name-only", c + "^", c, "--", "src").split() if c else guard.changed_files()
        found = check([f for f in files if f.endswith((".cpp", ".h"))], *((c + "^", c) if c else ()))
        bad += bool(found)
        print("%s%s" % (c[:9] + " " if c else "", "every word is the old one" if not found else "not the same words"))
        print("".join("  %s\n" % x for x in found[:20]), end="")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
