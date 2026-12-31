#!/usr/bin/env python
"""Finds changes of a value that get lost in a new function's own copy of it.

    python tools/refactoring/copies.py [COMMIT...]        # default: the working tree against HEAD

A block that counts `n` up becomes `Count(n)`. If `Count` takes `int n` and not `int &n`, it
counts its own copy, and the caller goes on with the old value. All lines are executed, and the
replays may happen not to notice. Found on 2026-12-23 in a draft of lane lap2.

Reported is a call of a new function where
  - the function changes a parameter that it takes by value: it assigns to it or to a member of it,
    or passes it on to a function that takes a reference or a pointer to it,
  - the same variable was changed in the old code, more often than the caller changes it now, and
  - the caller can read it afterwards, also in the next turn of a loop around the call. What is no
    local variable of the caller counts as read.

The same loss without a parameter: the moved lines set a variable that the function declares again,
and the caller, which still has its own, reads the old value afterwards. Found on 2026-12-24 in a
draft of lane lap1 (`colPoint` in Cam.cpp).

This reads text, not types: it can report a call that is fine, for example if the value is set
again on every path before it is read. Pass a reference then, or return the new value.
"""

import collections
import functools
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import reach  # noqa: E402

Lost = collections.namedtuple("Lost", "caller line helper parameter argument")
WORDS = {"if", "while", "for", "switch", "return", "sizeof", "else", "do", "case"}
SET = r"(?:[-+*/%&|^]|<<|>>)?=(?!=)"
# methods of the game's value types (CVector, CMatrix, ...) that leave the object as it is
READS = r"(?:Get|Is|Has|Magnitude|Heading|Contains|Compare)\w*"


HALF = r"((?:(?![ \t]*#)[^\n]*\n)+?)"
TWO_ENDS = re.compile(r"(?m)^[ \t]*#[ \t]*if[^\n]*\n%s[ \t]*#[ \t]*else[^\n]*\n%s[ \t]*#[ \t]*endif[^\n]*$" % (HALF, HALF))


def one_end(text, but=None):
    """A text without comments and strings, where every sign stays at its place. Where a call has its last arguments and its `);` in both halves of
    an #if, the first `);` becomes a comma: then the brackets count right, and the call reads what stands in either half. Only if a half
    does nothing but read, and never for a call of the functions `but`, whose arguments are looked at one by one. With `but`, the lines of that #if go, too:
    `#ifdef X` and a `j,` below it would look like a declaration of j."""
    for m in TWO_ENDS.finditer(text):
        one, other = m.group(1).rstrip(), m.group(2).rstrip()
        begin = max(text.rfind(c, 0, m.start()) for c in ";{}") + 1
        front = text[begin:m.start()]
        if front.count("(") - front.count(")") != 1 or "#" in front or any(re.search(r"\b%s\s*\(" % re.escape(n), front) for n in but or ()) or not front.rstrip().endswith((",", "(")):
            continue
        if not all(re.search(r"\)\s*;$", h) and not re.search(r"[;{}?\\]|\+\+|--|(?<![=!<>])=(?!=)|<<=|>>=", h[:-1]) and h.count(")") - h.count("(") == 1
                   and lowest(h[:h.rindex(")")]) >= 0 for h in (one, other)):
            continue
        at = m.start(1) + one.rindex(")")
        text = text[:at] + "," + re.sub(r"[^\n]", " ", text[at + 1:m.start(1) + len(one)]) + text[m.start(1) + len(one):]
        if but is not None:
            text = text[:m.start()] + re.sub(r"(?m)^[ \t]*#.*$", lambda d: " " * len(d.group(0)), text[m.start():m.end()]) + text[m.end():]
    return text


def lowest(text):
    """How far the round brackets go below zero"""
    depth = low = 0
    for c in text:
        depth += (c == "(") - (c == ")")
        low = min(low, depth)
    return low


def closing(text, i):
    """The position after the bracket that closes the one at i."""
    pairs, depth = {"(": ")", "{": "}", "[": "]"}, 0
    shut = pairs[text[i]]
    for k in range(i, len(text)):
        depth += (text[k] == text[i]) - (text[k] == shut)
        if not depth:
            return k + 1
    return len(text)


def skip(text, i):
    """The position after white space."""
    return i + len(text[i:]) - len(text[i:].lstrip())


def statement_end(text, i):
    """The position after the statement that starts at i, with its else branches."""
    i = skip(text, i)
    m = re.match(r"(if|for|while|switch)\s*\(", text[i:])
    if m:
        end = statement_end(text, closing(text, i + m.end() - 1))
        e = re.match(r"\s*else\b", text[end:])
        return statement_end(text, end + e.end()) if e and m.group(1) == "if" else end
    m = re.match(r"(do|else)\b", text[i:])
    if m:
        end = statement_end(text, i + m.end())
        w = re.match(r"\s*while\s*\(", text[end:])
        return statement_end(text, closing(text, end + w.end() - 1)) if w and m.group(1) == "do" else end
    if text[i:i + 1] == "{":
        return closing(text, i)
    depth = 0
    for k in range(i, len(text)):
        depth += (text[k] in "({[") - (text[k] in ")}]")
        if depth < 0:
            return k
        if text[k] == ";" and not depth:
            return k + 1
    return len(text)


def onwards(text, i, end):
    """The code from i on that can run after what stands before i: without the else branches of the
    blocks around it, and only as far as a `return` in one of these blocks."""
    out = []
    while i < end:
        k = skip(text, i)
        if k >= end:
            break
        if text[k] == "}":
            i = k + 1
            while True:
                e = re.match(r"\s*else\b", text[i:end])
                if not e:
                    break
                i = statement_end(text, i + e.end())
            continue
        e = re.match(r"else\b", text[k:])
        if e:  # of an if without brackets
            i = statement_end(text, k + e.end())
            continue
        stop = min(max(statement_end(text, k), k + 1), end)
        out.append(text[k:stop])
        if re.match(r"return\b", text[k:]):
            break
        i = stop
    return "\n".join(out)


def loops(text, at):
    """[(start of the head, start of the body, end)] of the loops around a position, inner ones first."""
    out = []
    for m in re.finditer(r"\b(?:(for|while)\s*\(|do\b)", text[:at]):
        body = closing(text, m.end() - 1) if m.group(1) else m.end()
        if text[skip(text, body):][:1] == ";":
            continue  # the end of do ... while
        end = statement_end(text, m.start() if not m.group(1) else body)
        if body <= at < end:
            out.append((m.start(), body, end))
    return out[::-1]


def use(name):
    """A pattern for a variable or an expression such as `car->m_x`."""
    return re.compile(r"(?<![\w.>])" + r"\s*".join(re.escape(t) for t in re.findall(r"\w+|->|::|\S", name)) + r"(?!\w)")


def reads(path, name):
    """Can the code of `path` read the variable before it sets it?"""
    path = re.sub(r"\bdo\b|\bwhile\b(?=[^;{}]*\)\s*;)", "", path)  # this part of a loop is always executed
    m = use(name).search(path)
    if not m:
        return False
    fresh = re.match(r"\s*=(?!=)([^;]*);", path[m.end():])
    if re.match(r"\s*(=(?!=)|[;,])", path[m.end():]) and re.search(r"\b(?!return\b|else\b|do\b)\w+[\s*]+$", path[:m.start()]):
        return False  # its declaration, in a loop
    return not (fresh and not use(name).search(fresh.group(1))
                and not re.search(r"\b(if|else|while|for|case|switch)\b|\?|&&|\|\|", re.sub(r"\bfor\s*\(\s*$", "", path[:m.start()])))


@functools.lru_cache(maxsize=None)
def by_reference():
    """{function: the positions at which some declaration in a header takes a reference that is not const}"""
    out = collections.defaultdict(set)
    for path in glob.glob(os.path.join(machine.REPO, "src", "**", "*.h"), recursive=True):
        with open(path, encoding="utf-8", errors="replace") as f:
            references(cppscan.blank(f.read()), out)
    return out


def references(text, out):
    for m in re.finditer(r"[\w*&>]\s+[*&]*(?:\w+::)*(\w+)\s*\((?=[^()]*&)", text):
        if m.group(1) not in WORDS:
            for i, p in enumerate(reach.pieces(text, m.end())):
                if re.match(r"\s*(?!const\b)[\w:<>]+\s*\*?\s*(?!const\b)&\s*\w*\s*(=.*)?$", p, re.S):
                    out[m.group(1)].add(i)


def changes(text, name, refs, pointer=False):
    """How often the text changes the variable."""
    text, n = cppscan.blank(text), 0
    for m in use(name).finditer(text):
        before, after = text[:m.start()].rstrip(), text[m.end():]
        if pointer and (re.match(r"\s*(->|\[|\.)", after) or before.endswith("*") and re.match(r"\s*%s" % SET, after)):
            continue  # what it points to is no copy
        if re.match(r"\s*(?:\+\+|--|%s)" % SET, after) or before.endswith(("++", "--")):
            n += not (re.search(r"[\w>]\s*[*&]*$", before) and re.match(r"\s*=", after)
                      and not re.search(r"\b(return|else|do)$", before))  # not its own declaration
        elif not pointer and re.match(r"(?:\s*(?:\.\s*\w+|\[[^\]]*\]))+\s*(?:\+\+|--|%s)" % SET, after):
            n += 1
        elif not pointer and re.match(r"\s*\.\s*(?!%s\s*\()\w+\s*\(" % READS, after):
            n += 1
        elif before.endswith("&") and re.search(r"[(,=]\s*&$", before):
            n += 1
        elif re.match(r"\s*[,)]", after) and before[-1:] in ("(", ","):
            n += passed(text, m.start(), refs)
    return n


def passed(text, at, refs):
    """Is the argument at this position taken by reference?"""
    depth, k, position = 0, at - 1, 0
    while k >= 0:
        if text[k] in ")]}":
            depth += 1
        elif text[k] in "([{":
            if not depth:
                break
            depth -= 1
        elif text[k] == "," and not depth:
            position += 1
        k -= 1
    m = re.search(r"(\w+)\s*$", text[:max(k, 0)])
    return bool(m) and position in refs.get(m.group(1), ())


def by_value(function):
    """[(position, name, is it a pointer)] of the parameters that are copies."""
    out = []
    try:
        parameters = reach.parameters(function)
    except (ValueError, IndexError):
        return out
    for i, p in enumerate(parameters):
        p = p.split("=")[0]
        m = re.search(r"(\w+)\s*$", p)
        if m and "&" not in p and "[" not in p:
            out.append((i, m.group(1), "*" in p))
    return out


def is_local(text, name):
    """Is it declared in the function, or a parameter that is a copy?"""
    if not re.match(r"\w+$", name):
        return False
    head = text.split("{")[0]  # an argument or `return m_x;` in the body is no declaration
    return bool(declarations(text[len(head):], name) or re.search(r"[(,]\s*(?:\w+\s+)*[\w:<>]+[\s*]+%s\s*(?:[=,)\[]|$)" % name, head)) \
        and not re.search(r"&\s*%s\s*[,)=]" % name, text.split("{")[0]) and not re.search(r"\bstatic\b[^;]*\b%s\b" % name, text[text.find("{"):])


def lost(before, after):
    """[Lost] of the calls of functions that `after` has and `before` has not."""
    before, after = before.replace("\r\n", "\n"), after.replace("\r\n", "\n")
    fs, gs = cppscan.functions(before), cppscan.functions(after)
    had = {f.name for f in fs}
    texts = {f.text for f in fs}
    changed = [g for g in gs if g.text not in texts]
    helpers = {g.name.split("::")[-1]: g for g in changed if g.name not in had}
    if not helpers:
        return []
    now = {g.text for g in gs}
    old = "\n".join(f.text for f in fs if f.text not in now)
    refs = collections.defaultdict(set, {k: set(v) for k, v in by_reference().items()})
    for g in gs:
        references(" " + cppscan.blank(g.text).split("{")[0], refs)
    out = []
    for g in changed:
        text = one_end(cppscan.blank(g.text), helpers)
        body = text.find("{")
        for m in re.finditer(r"\b(%s)\s*\(" % "|".join(map(re.escape, helpers)), text):
            h = helpers[m.group(1)]
            if m.start() < body:
                continue
            given = reach.pieces(text, m.end())
            end = statement_end(text, m.start())
            begin = max(text.rfind(c, 0, m.start()) for c in ";{}") + 1
            for i, name, pointer in by_value(h):
                v = given[i].strip() if i < len(given) else ""
                if not re.match(r"[A-Za-z_]\w*(?:(?:->|\.|::)\w+|\[\w+\])*$", v) or v in ("this", "nil", "true", "false", "NULL"):
                    continue
                inside = h.text[h.text.find("{"):]
                if not changes(inside, name, refs, pointer) or changes(old, v, refs, pointer) <= changes(text[body:], v, refs, pointer):
                    continue
                if re.search(use(v).pattern + r"\s*=(?!=)[^;]*$", text[begin:m.start()]):
                    continue  # v = Helper(v)
                if re.search(r"\breturn\b[^;]*$", text[begin:m.start()]) and is_local(text, v):
                    continue  # return Helper(v)
                if not is_local(text, v) or any(reads(p, v) for p in paths_after(text, m, end)):
                    out.append(Lost(g.name, g.start + text.count("\n", 0, m.start()), h.name, name, v))
            was = next((one_end(cppscan.blank(f.text), helpers) for f in fs if f.name == g.name), old)
            for name in sorted(own_names(h)):
                if re.search(use(name).pattern + r"\s*=(?!=)[^;]*$", text[begin:m.start()]):
                    continue  # v = Helper()
                if writes(was, name, refs) <= writes(text[body:], name, refs) or not writes(h.text[h.text.find("{"):], name, refs, True):
                    continue
                if declarations(was, name) > declarations(text, name):
                    continue  # the declaration has moved along
                if name in own_names(g) or is_local(text, name):
                    paths = paths_after(text, m, end)
                    gone = not re.search(r"\breturn\b[^;]*$", text[begin:m.start()]) and any(old_value_read(p, name) for p in paths) \
                        and (any(old_value_read(p, name, "object" if is_object(text, name) else "any") for p in paths) or not own_is_set_first(h, name))
                else:  # a global variable or a member
                    gone = not re.search(DECLARED % re.escape(name) + r"|[;{}]\s*\w+\s[^;()]*,\s*[*]*%s\s*[;,=]" % re.escape(name), was)
                if gone:
                    out.append(Lost(g.name, g.start + text.count("\n", 0, m.start()), h.name, name, name))
    return out


def paths_after(text, m, end):
    """The code that can run after the call `m`, whose statement ends at `end`."""
    paths = [onwards(text, end, len(text))]
    for head, start, stop in loops(text, m.start()):
        first = text[head:start]
        if first.startswith("for"):
            first = ";".join(first.split(";")[1:])
        paths.append(onwards(text, end, stop) + "\n" + first + "\n" + text[start:closing(text, m.end() - 1)])  # with the next call
    # the rest of the statement of the call itself, such as `if(Helper(n) && n > 2)`
    return paths + [text[closing(text, m.end() - 1):end]]


# These only store in what they get as `&x` or as a reference
OUT = r"\b(?:ProcessLineOfSight|ProcessVerticalLine|CalcScreenCoors|RwV3dAdd|RwV3dSub|RwV3dScale)\s*\([^;]*$"


@functools.lru_cache(maxsize=None)
def bodies():
    """{last name: [function]} of all functions in src/"""
    out = collections.defaultdict(list)
    for path in glob.glob(os.path.join(machine.REPO, "src", "**", "*.*"), recursive=True):
        if path.endswith((".cpp", ".h")):
            with open(path, encoding="utf-8", errors="replace") as f:
                for g in cppscan.functions(f.read().replace("\r\n", "\n")):
                    out[g.name.split("::")[-1]].append(g)
    return out


@functools.lru_cache(maxsize=None)
def sets_at_once(short, place, count, an_object=False):
    """Does every function of this name that can be called with `count` arguments take a reference at this place, and give it a value before all else, `trans = CVector(0.0f, 0.0f, 0.0f);`,
    whatever happens after that? `an_object`: the argument is an object of a class, which no pointer can take. A base class may have more of them than src/ shows, so a name that only a header declares does not count."""
    import replayed
    found = []
    for g in bodies().get(short, []):
        try:
            ps = reach.parameters(g)
            if len(ps) >= count and not (an_object and re.match(r"[^&]*\*\s*\w*$", ps[place])):
                found.append(g)
        except (ValueError, IndexError):
            return False
    for g in found:
        try:
            p = reach.parameters(g)[place]
            name = re.search(r"&\s*(\w+)$", p.strip())
            if not name or re.match(r"\s*const\b", p) or re.search(r"(?m)^[ \t]*#", g.text):
                return False
            for n in replayed.Parser(g.text, 1).body().parts:
                m = re.match(r"%s\s*=(?!=)([^;]*);?$" % name.group(1), " ".join(n.text.split())) if n.kind == "simple" else None
                if m and not use(name.group(1)).search(m.group(1)):
                    break
                if n.kind not in ("simple",) or n.leaves() or use(name.group(1)).search(n.text):
                    return False
            else:
                return False
        except (replayed.Unreadable, ValueError, StopIteration, IndexError):
            return False
    return bool(found)


def given_to_be_set(before, after, name, an_object=False):
    """Is the variable between these texts the argument of a call that sets it at once, and no other argument of it?"""
    depth, k, place = 0, len(before) - 1, 0
    while k >= 0 and (depth or before[k] not in "([{"):
        depth += (before[k] in ")]}") - (before[k] in "([{")
        place += before[k] == "," and not depth
        k -= 1
    m = re.search(r"(\w+)\s*$", before[:max(k, 0)])
    if not m or before[k] != "(" or not re.search(r"[(,]\s*$", before) or not re.match(r"\s*[,)]", after) or re.search(r"&&|\|\||\?", before):
        return False
    rest = after[:closing("(" + after, 0) - 2]
    more = [p for p in reach.pieces("(" + rest + ")", 1)[1:]]
    return not use(name).search(rest) and sets_at_once(m.group(1), place, place + 1 + len(more), an_object)


def is_object(text, name):
    """Is the variable declared as a CVector or another class, not as a pointer or an array?"""
    return declarations(text, name) == 1 and bool(re.search(r"[;{}]\s*C[A-Z]\w+\s+(?:\w+(?:\([^()]*\))?\s*,\s*)*%s\s*[;,(]" % re.escape(name), text))


def own_is_set_first(function, name):
    """Does the function set its own variable, which it declares without a value, before it reads it?"""
    body = cppscan.blank(function.text)
    body = body[body.find("{") + 1:body.rindex("}")]
    m = re.search(r"(?:^|[;{}])\s*[\w:<>]+(?:\s*\*+\s*|\s+)%s\s*(?=;)" % re.escape(name), body)
    return bool(m) and declarations("{" + body, name) == 1 and not old_value_read(body[m.end():], name, "object" if is_object("{" + body, name) else "any")


def old_value_read(path, name, setters=False):
    """Like reads(), but follows the statements: a `for` that sets it first, or both ways of an `if`,
    make the old value unreadable. `setters`, "any" or "object" (is_object()): a call that gives the variable a value before all else does, too."""
    import replayed
    if not reads(path, name):
        return False
    text, open_ = "", []
    for c in path:  # it may begin and end within brackets
        if c in "({":
            open_.append(c)
        elif c in ")}":
            if not open_ or open_[-1] != {")": "(", "}": "{"}[c]:
                text += ";" if c == ")" else ""
                continue
            open_.pop()
        text += c
    inner = open_.index("(") if "(" in open_ else len(open_)
    if "{" in open_[inner:]:
        return True
    # it may end behind a call in the head of an `if`: what follows in that head is a path of its own, see paths_after()
    text += ")" * (len(open_) - inner) + ";" + "}" * inner
    try:
        tree = replayed.Parser("void F()\n{\n" + text + "\n;}", 1).body()
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return True
    word = use(name)

    def look(text):
        """"read", "set" or "" for one statement or head."""
        for m in word.finditer(text):
            before, after = text[:m.start()], text[m.end():]
            if re.match(r"\s*=(?!=)", after):
                if word.search(after.split(";")[0]):
                    return "read"
                if not re.search(r"&&|\|\||\?", before):
                    return "set"
            elif re.match(r"\s*[;,\[(]", after) and re.match(r"(?!return\b|else\b)[\w:<>]+(\s+|\s*[*&]+\s*)([^()=]*,\s*[*]*)?$", before):
                return "set"  # another variable of this name
            elif re.search(OUT, before) and re.match(r"\s*[,)]", after) and re.search(r"[(,]\s*&?\s*$", before):
                return "set"
            elif setters and given_to_be_set(before, after, name, setters == "object"):
                return "set"
            elif not re.match(r"\s*\.\s*\w+\s*=(?!=)", after):
                return "read"
        return ""

    class Read(Exception):
        pass

    def go(n, fresh):
        """Is the old value gone after this statement?"""
        if n.kind == "off":
            if word.search(path) and not fresh:
                raise Read
            return fresh
        if n.kind != "block" and n.kind != "label" and not fresh:
            what = look(n.text)
            if what == "read":
                raise Read
            fresh = what == "set"
        if n.kind == "block":
            for p in n.parts:
                new = go(p, fresh and p.kind != "label")
                fresh = new if p.kind != "label" else fresh and new
                if p.ends_away():
                    return True
            return fresh
        after = [go(p, fresh) for p in n.parts]
        return fresh or n.kind == "if" and len(after) == 2 and all(after)
    try:
        go(tree, False)
    except Read:
        return True
    return False


DECLARED = r"(?<![\w.>])(?!(?:return|else|delete|new|goto|case|throw)\b)[A-Za-z_][\w:<>]*(?:\s*[*&]+\s*|\s+)(?:\w+\s*(?:\[[^\]]*\]\s*)*,\s*[*&]*\s*)*%s\s*(?=[=;,()\[])"


def own_names(function):
    """The variables that a function's body declares. References are no variables of their own."""
    body = cppscan.blank(function.text)
    body = body[body.find("{"):]
    names = {m.group(1) for m in re.finditer(r"[\w>*]\s*[\s*,]([A-Za-z_]\w*)\s*(?=[=;,(\[])", body)}
    return {n for n in names if declarations(body, n) and not re.search(r"&\s*%s\s*=" % n, body)}


def declarations(text, name):
    """How many declarations of the variable begin a statement or a `for`."""
    return len(re.findall(r"(?:[;{}():]|\belse\b)\s*(?:(?:const|static|unsigned|struct)\s+)*" + DECLARED % re.escape(name), text))


def writes(text, name, refs, first=False):
    """How often the text changes the variable; with `first` also a declaration that gives it a value."""
    text = cppscan.blank(text)
    pointer = bool(re.search(r"\w\s*\*+\s*%s\s*[=;,)]" % re.escape(name), text))
    return changes(text, name, refs, pointer) + (first and bool(re.search(DECLARED % re.escape(name) + r"[=(]", text)))


def in_files(files, *versions):
    """The same for the step: [(file, Lost)]"""
    return [(f, x) for f in files for x in lost(*guard.before_after(f, *versions))]


def say(f, x):
    if x.parameter == x.argument:
        return "%s:%d %s: %s changes its own `%s`, and the `%s` here can be read afterwards" % (f, x.line, x.caller, x.helper, x.parameter, x.argument)
    return "%s:%d %s: %s changes its copy `%s`, and `%s` can be read afterwards" % (f, x.line, x.caller, x.helper, x.parameter, x.argument)


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        if c:
            files = (guard.git("diff", "--name-only", "--diff-filter=M", c + "^", c, "--", "src") or "").split()
            found = [(f, x) for f in files for x in lost(guard.git("show", "%s^:%s" % (c, f)) or "", guard.git("show", "%s:%s" % (c, f)) or "")]
        else:
            found = in_files(guard.changed_files())
        bad += bool(found)
        for f, x in found:
            print("%s%s" % (c[:10] + " " if c else "", say(f, x)))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
