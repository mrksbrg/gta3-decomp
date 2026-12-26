"""May a step move an enum from inside a function to file level, so that a helper can use it?

An enum makes no code, but a name at file level can get in the way of another one, and an
enumerator can get another value. So this is allowed only in one .cpp file, when

  - the enum is the same, token by token, as one inside a function before the step, which is no
    longer there afterwards, and its values are plain numbers or its own earlier enumerators,
  - its name and its enumerators stand nowhere else in the preprocessed file, headers included.
    Another function may have exactly the same enum of its own (it goes on using that one),
  - it stands under the same #if conditions as before, with no directive inside.

Everything else about the step is judged as usual: the same compiled code, or replayed lines.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402

ENUM = re.compile(r"\benum\b(?:\s+(\w+))?\s*\{([^{}]*)\}\s*;")


class Refused(Exception):
    pass


def tokens(text):
    return re.findall(r"\w+|[^\w\s]", text)


def found(text):
    """[(match, line, function or None)] of the enums in a text without comments and strings"""
    functions, out = cppscan.functions(text), []
    plain = cppscan.blank(text)
    for m in ENUM.finditer(plain):
        n = plain.count("\n", 0, m.start()) + 1
        out.append((m, n, next((f for f in functions if f.start <= n <= f.end), None)))
    return out


def around(text, line):
    """The #if conditions in force at a line, with the branch taken."""
    stack = []
    for l in cppscan.blank(text, True).split("\n")[:line - 1]:
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", l)
        if not m:
            continue
        if m.group(1).startswith("if"):
            stack.append([])
        elif m.group(1) == "endif":
            stack.pop()
            continue
        stack[-1].append(" ".join((m.group(1) + m.group(2)).split()))
    return [cppscan.branch(s) for s in stack]


def names(m):
    """The names an enum declares. Refused if a value is more than a number or an earlier name of it."""
    out = [m.group(1)] if m.group(1) else []
    for part in m.group(2).split(","):
        words = tokens(part)
        if not words:
            continue
        for w in words[1:]:
            if re.match(r"[A-Za-z_]", w) and w not in out:
                raise Refused("the value of %s depends on %s, which may mean something else at file level" % (words[0], w))
        out.append(words[0])
    return out


def hoisted(before, after, preprocess):
    """The text `after` without the enums that moved to file level, or `after` as it is if there are
    none. `preprocess`: text -> the preprocessed file, headers included. Raises Refused."""
    old, new = found(before), found(after)
    there = [tokens(m.group(0)) for m, _, f in old if f is None]
    moved = [(m, n) for m, n, f in new if f is None and tokens(m.group(0)) not in there]
    moved = [(m, n) for m, n in moved if any(f and m.group(1) == o.group(1) and set(tokens(m.group(2))) & set(tokens(o.group(2))) for o, _, f in old)]
    for m, n in reversed(moved):
        same = [(o, k, f) for o, k, f in old if f and tokens(o.group(0)) == tokens(m.group(0))]
        if not same:
            raise Refused("line %d: this enum is not the same as in the function it comes from" % n)
        if not any(sum(tokens(x.group(0)) == tokens(m.group(0)) and g is not None and g.name == f.name for x, _, g in new)
                   < sum(tokens(x.group(0)) == tokens(m.group(0)) and g is not None and g.name == f.name for x, _, g in old) for _, _, f in same):
            raise Refused("line %d: this enum is still in the function it comes from" % n)
        if "#" in m.group(0) or any("#" in o.group(0) for o, _, _ in same):
            raise Refused("line %d: a directive inside an enum" % n)
        if any(around(before, k) != around(after, n) for _, k, _ in same):
            raise Refused("line %d: this enum stood under other #if conditions" % n)
        rows = before.split("\n")
        for _, _, f in same:
            rows[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
        rest = set(re.findall(r"\w+", re.sub(r'"(?:\\.|[^"\\\n])*"', '""', preprocess("\n".join(rows)))))
        taken = sorted(set(names(m)) & rest)
        if taken:
            raise Refused("line %d: %s exists elsewhere in this file or its headers" % (n, ", ".join(taken)))
        after = after[:m.start()] + re.sub(r"[^\n]", " ", after[m.start():m.end()]) + after[m.end():]
    return after


def reader(cc, root, rel):
    """preprocess() for hoisted(): text in the place of root/rel."""
    import identical

    def preprocess(text):
        path = os.path.join(identical.WORK, "tmp", "enum_%s_%s" % (identical.worker(), os.path.basename(rel)))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        identical.write(path, text)
        try:
            whole = identical.preprocess(cc, root, rel, path).decode("latin-1")
        finally:
            os.remove(path)
        return "\n".join(l for l in whole.split("\n") if not l.startswith("#line"))
    return preprocess
