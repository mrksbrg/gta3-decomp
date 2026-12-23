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
    return bool(re.search(r"(?:[\w>]\s*[*]*\s+[*]*|[*]\s*|,\s*)%s\s*(?:[=;,)\[]|\()" % name, text)) \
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
        text = cppscan.blank(g.text)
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
                paths = [onwards(text, end, len(text))]
                for head, start, stop in loops(text, m.start()):
                    first = text[head:start]
                    if first.startswith("for"):
                        first = ";".join(first.split(";")[1:])
                    paths.append(onwards(text, end, stop) + "\n" + first + "\n" + text[start:closing(text, m.end() - 1)])  # with the next call
                # the rest of the statement of the call itself, such as `if(Helper(n) && n > 2)`
                paths.append(text[closing(text, m.end() - 1):end])
                if not is_local(text, v) or any(reads(p, v) for p in paths):
                    out.append(Lost(g.name, g.start + text.count("\n", 0, m.start()), h.name, name, v))
    return out


def in_files(files, *versions):
    """The same for the step: [(file, Lost)]"""
    return [(f, x) for f in files for x in lost(*guard.before_after(f, *versions))]


def say(f, x):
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
