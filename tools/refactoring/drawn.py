#!/usr/bin/env python
"""Does a step keep the order in which one expression draws its random numbers?

    python tools/refactoring/drawn.py                # the working tree against HEAD
    python tools/refactoring/drawn.py COMMIT...      # commits against their parents

C++ leaves open which of two calls in `f(random(1), random(2))` runs first (randoms.py), and the
compiler may decide otherwise once the code around the expression changes. "Replayed lines" alone does
not see that where the runs do not notice the numbers. Here the machine code itself says which call is
which: every call in such an expression gets a name of its own (`GetRandomNumber__t3`, with the same
body), the file is compiled as the played build does it, and that code has to be the same, instruction by
instruction, as without the names. Then the names stand in the order of the calls, at every place that
the compiler put the expression into. A step passes if

  - each expression of a changed function stands token by token as before, as many times as before, in
    the same function or moved into another one of the file, and no random call is new or gone,
  - its calls have the same order as before at every place. If equal expressions of one function have several orders and
    some of them move into new functions, the place where such a function is called says which one it is,
  - runs execute it, if the step moves it into another function.

An expression that an #if switches off in the played build has no order there: it has to stay as it is, in
its function. What cannot be matched is refused. The rest, that the changed lines are executed and say the same, is
the business of replayed.py and logic.py.
"""

import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import order  # noqa: E402
import randoms  # noqa: E402

TAG = re.compile(r"__t(\d+)\b")
NAMES = ("GetRandomNumber", "GetRandomTrueFalse", "GetRandomNumberInRange", "myrand")  # those that get further names
OTHER = "the code is another with a name for each call"
LONG = 2000  # instructions between the first and the last call of one expression


class Unmatched(Exception):
    pass


class Expression:
    """`calls`: the numbers of its calls, as in their names; `places`: {function in the machine code: [order]}"""
    def __init__(self, function, first, last, text, calls=(), why=""):
        self.function, self.first, self.last, self.text, self.calls, self.why = function, first, last, text, tuple(calls), why
        self.places = {}

    def orders(self):
        return {o for os in self.places.values() for o in os}


def own_lines(text, root, rel):
    """The lines of rel itself in a preprocessed text, the others empty, and the number of each in rel."""
    here, name, line, out, numbers = os.path.normcase(os.path.abspath(os.path.join(root, rel))), None, 0, [], []
    for l in text.split("\n"):
        m = re.match(r'#line (\d+)(?: "(.*)")?', l)
        if m:
            line = int(m.group(1)) - 1  # of the next line
            if m.group(2):
                name = os.path.normcase(os.path.abspath(m.group(2).replace("\\\\", "\\")))
        mine = not m and name == here
        out.append(l if mine else "")
        numbers.append(line)
        line += 1
    return out, numbers


def statements(text):
    """(start, end) of each statement, as randoms.statements() cuts them."""
    ends = {m.end() for m in re.finditer(r"[;{}]", text)} | {len(text)}
    for m in re.finditer(r"\b(?:if|while|for|switch)\s*\(", text):
        ends.add(randoms.closing(text, m.end()))
    at = 0
    for end in sorted(ends):
        yield at, end
        at = end


def tagged(text, root, rel, apart=False):
    """-> (the preprocessed text with a name for each call, [Expression]). `apart`: see more_names()."""
    lines, numbers = own_lines(text, root, rel)
    own = "\n".join(lines)
    fs = cppscan.functions(own)
    direct = re.compile(r"\b%s\s*\(" % randoms.CALL)
    local = {f.name.split("::")[-1] for f in fs if direct.search(cppscan.blank(randoms.body(f)))}
    call = re.compile(r"(?<![\w~])(%s)\s*\(" % "|".join([randoms.CALL] + sorted(map(re.escape, local))))
    found, put, count = [], collections.defaultdict(list), 0
    for f in fs:
        skip = f.text.find("{")
        body = re.sub(r"(?m)^[ \t]*#.*$", lambda m: " " * len(m.group(0)), cppscan.blank(f.text[skip:])) if skip >= 0 else ""
        if len(body) != len(f.text) - max(skip, 0):
            raise Unmatched("the text of %s cannot be followed" % f.name)
        for a, b in statements(body):
            s = body[a:b]
            if order.free(s, call) < 2:
                continue
            a += len(s) - len(s.lstrip())
            line = lambda at: f.start - 1 + f.text.count("\n", 0, skip + at)  # noqa: E731
            e = Expression(f.name, numbers[line(a)], numbers[line(b - 1)], re.sub(r"\s+", " ", f.text[skip + a:skip + b]).strip())
            calls = list(call.finditer(body, a, b))
            around = lambda m: all(m.start() <= n.start() < randoms.closing(body, m.end()) for n in calls)  # noqa: E731
            if order.free(s, direct) > 1:  # a function around all of them runs after them: `AddParticle(rand(), rand())`
                calls = [m for m in calls if m.group(1) not in local or not around(m)]
            for m in calls:
                if m.group(1) not in NAMES or m.group(1) in local:
                    e.why = "%s() draws random numbers in it" % m.group(1)
            for m in () if e.why else calls:
                count += 1
                e.calls += (count,)
                end = skip + m.end(1)
                n = line(m.end(1))
                put[n].append((end - (f.text.rfind("\n", 0, end) + 1), count))
            found.append(e)
    rows = text.split("\n")
    for n, places in put.items():
        for at, k in sorted(places, reverse=True):
            rows[n] = rows[n][:at] + "__t%d" % k + rows[n][at:]
    text = "\n".join(rows)
    if count:
        text = more_names(text, count, apart)
    return text, found


def more_names(text, count, apart=False):
    """Further names, with the same bodies, for the functions that draw random numbers. The compiler calls GetRandomNumberInRange()
    at some places and puts its body in at others, and a copy with one caller only is always put in. `apart`: the copies stay calls."""
    rename = lambda t, k: re.sub(r"\b(GetRandom\w*|myrand)\b", r"\1__t%d" % k, t)  # noqa: E731
    first = re.findall(r"(?m)^[ \t]*(?:extern[ \t]+)?int[ \t]+myrand[ \t]*\([^()]*\);[ \t]*$", text)
    block = re.search(r"(?m)^[ \t]*static uint16 GetRandomNumber\(void\)(?:[^{}]*\{[^{}]*\})+(?=\s*\};)", text)
    if not first or not block and re.search(r"\bGetRandom", text):  # a file without General.h knows myrand() only
        raise Unmatched("the functions that draw random numbers are not found")
    every = range(1, count + 1)
    if block:
        alone = re.sub(r"\bstatic(?=[^\n(]*\bGetRandomNumberInRange\b)", "__declspec(noinline) static", block.group(0)) if apart else block.group(0)
        text = text[:block.end()] + "\n" + "\n".join(rename(alone, k) for k in every) + text[block.end():]
    at = text.index(first[0]) + len(first[0])
    return text[:at] + "\n" + "\n".join(rename(first[0], k) for k in every) + text[at:]


def walk(code, at, calls):
    """The order of these calls from instruction `at` on, and where they stand."""
    out, places = [], []
    for _ in range(LONG):
        if at >= len(code):
            break
        l = code[at]
        m = re.match(r"jmp @(\d+)$", l)
        if m:
            at = int(m.group(1))
            continue
        k = re.match(r"call ", l) and TAG.search(l)
        if k and int(k.group(1)) in calls:
            if int(k.group(1)) in out:
                break
            out.append(int(k.group(1)))
            places.append(at)
            if len(out) == len(calls):
                return tuple(calls.index(k) for k in out), places
        elif re.match(r"j|ret\b|int 3", l):
            break
        at += 1
    raise Unmatched("its calls do not stand in one line")


def places(code, found):
    """Fills in where each expression stands in the machine code."""
    of = {k: e for e in found for k in e.calls}
    for name, lines in code.items():
        done = set()
        for at, l in enumerate(lines):
            m = TAG.search(l)
            if not m or not re.match(r"(call|jmp) ", l) or at in done or TAG.search(name):
                continue
            e = of[int(m.group(1))]
            try:
                o, used = walk(lines, at, e.calls)
                if done & set(used):
                    raise Unmatched("its calls do not stand in one line")
                done |= set(used)
                e.places.setdefault(name, []).append(o)
            except Unmatched as x:
                e.why = e.why or str(x)


def off(source, own, found):
    """[(function, text)] of the expressions in the file as written that the build does not compile. `own`: the
    lines that it does compile. Raises Unmatched if one is compiled and still not in `found`."""
    out = []
    for name, line, _, s in randoms.find(source):
        if line not in order.expressions(source).get(name, ()) or any(e.function == name and e.first <= line <= e.last for e in found):
            continue
        if line in own:
            raise Unmatched("the expression in line %d is not found in the compiled text" % line)
        out.append((name, s))
    return sorted(out)


def look(cc, root, rel, strict=True):
    """([Expression] of a file, with the order of its calls at each place in the optimised code, off()). If the names
    change the code, also those that stay calls (more_names): Unmatched, or without `strict` no order for the expressions
    that stand in such a function."""
    try:
        return with_names(cc, root, rel)
    except Unmatched as x:
        if str(x) != OTHER:
            raise
    try:
        return with_names(cc, root, rel, apart=True)
    except Unmatched:
        return with_names(cc, root, rel, strict)


def with_names(cc, root, rel, strict=True, apart=False):
    text = identical.preprocess(cc, root, rel, played=True).decode("latin-1").replace("\r", "")
    new, found = tagged(text, root, rel, apart)
    lines, numbers = own_lines(text, root, rel)
    with open(os.path.join(root, rel), encoding="latin-1") as f:
        silent = off(f.read(), {n for n, l in zip(numbers, lines) if l.strip()}, found)
    if not any(e.calls for e in found):
        return found, silent
    read = lambda b: order.instructions(cc, b)  # noqa: E731
    plain, named = [identical.compile_text(cc, rel, identical.neutral(t.encode("latin-1")), read, played=True) for t in (text, new)]
    without = lambda code: {(TAG.sub("", k), tuple(TAG.sub("", l) for l in v)) for k, v in code.items()}  # noqa: E731
    same = without(named) & {(k, tuple(v)) for k, v in plain.items()}
    if strict and not len(same) == len(plain) == len(without(named)):
        raise Unmatched(OTHER)
    places(named, found)
    for e in found:
        if not set(e.places) <= {k for k, _ in same}:
            e.places = {}
    return found, silent


def executed_by(rel, base):
    """line -> does a run execute it?"""
    import replayed
    known = {}

    def run(line):
        if not known:
            known.update(replayed.state(rel, guard.git("rev-parse", base).strip()))
        return bool(line in known and known[line].runs)
    return run


def called(text):
    """{function: [(the function that calls it, line)]} of a file; None for a place that is no plain call in a function."""
    code, out = cppscan.blank(text), {}
    fs = cppscan.functions(text)
    for f in fs:
        short = f.name.split("::")[-1]
        out[f.name] = found = []
        for m in re.finditer(r"\b%s\b" % re.escape(short), code):
            line = code.count("\n", 0, m.start()) + 1
            by = [g for g in fs if g.start <= line <= g.end]
            if len(by) == 1 and by[0] is f and line < f.start + f.text[:f.text.find("{")].count("\n") + 1:
                continue  # its own head
            found.append((by[0].name, line) if len(by) == 1 and re.match(r"\s*\(", code[m.end():]) else None)
    return out


def by_place(old, new, calls):
    """[(before, after)] of equal expressions of one function of which some moved into new functions: each of those stands
    where its function is called, so the places tell which one it is. None if that is not certain."""
    names = {e.function for e in old}
    if len(names) != 1 or len(old) != len(new):
        return None
    f, there = names.pop(), []
    for e in new:
        if e.function == f:
            there.append(((e.first,), e))
            continue
        at = calls.get(e.function, [])
        if len(at) != 1 or not at[0] or at[0][0] != f:
            return None
        there.append(((at[0][1], e.first), e))
    if len({k for k, _ in there}) != len(there) or len({k[0] for k, _ in there}) != len({(k[0], e.function) for k, e in there}):
        return None  # two on one line
    return list(zip(sorted(old, key=lambda e: e.first), [e for _, e in sorted(there, key=lambda x: x[0])]))


def compare(old, new, names, runs, calls=None):
    """[what is wrong] between the expressions of a file before and after. `names`: the functions that
    change; `runs`: line of the old text -> is it executed? `calls`: called() of the new text."""
    out = ["%s, line %d: %s" % (e.function, e.first, e.why) for e in old + new if e.why and e.function in names]
    old, new = [e for e in old if not e.why], [e for e in new if not e.why]
    by = collections.defaultdict(lambda: ([], []))
    for side, es in enumerate((old, new)):
        for e in es:
            by[e.text][side].append(e)
    for text, (a, b) in sorted(by.items()):
        if len(a) != len(b):
            if any(e.function in names for e in a + b):
                out.append("%s: `%s` does not stand as many times as before, token by token" % ((a + b)[0].function, text[:80]))
            continue
        lost = [e for e in a + b if not e.places]
        if lost:
            out.append("%s: `%s` is not found in the compiled code" % (lost[0].function, text[:80]))
            continue
        here, there = [collections.Counter(e.function for e in es) for es in (a, b)]
        for e in a:
            if there[e.function] < here[e.function]:
                silent = [n for n in range(e.first, e.last + 1) if not runs(n)]
                if silent:
                    out.append("%s, line %d: the expression moves into another function, and no run is known to execute it" % (e.function, silent[0]))
        if len({o for e in a + b for o in e.orders()}) == 1:
            continue
        rest = [[e for e in es if here[e.function] != there[e.function]] for es in (a, b)]
        pairs = [(x, y) for f in here if here[f] == there[f] for x, y in zip(*([e for e in es if e.function == f] for es in (a, b)))]
        if len(rest[0]) == len(rest[1]) == 1:
            pairs.append((rest[0][0], rest[1][0]))
        elif rest[0] and len({e.function for e in a}) == 1 and by_place(a, b, calls or {}):
            pairs = by_place(a, b, calls)
        elif rest[0]:
            out.append("%s: `%s` stands several times, with several orders" % (rest[0][0].function, text[:80]))
        for x, y in pairs:
            if not (len(x.orders() | y.orders()) == 1 or {k: sorted(v) for k, v in x.places.items()} == {k: sorted(v) for k, v in y.places.items()}):
                out.append("%s, line %d: the compiler calls the random numbers of `%s` in another order" % (x.function, x.first, text[:80]))
    return out


def drawing(text, names):
    """How many random calls the named functions have."""
    call = re.compile(r"\b%s\s*\(" % randoms.CALL)
    return sum(len(call.findall(cppscan.blank(randoms.body(f)))) for f in cppscan.functions(text) if f.name in names)


def problems(files, base="HEAD", tip=None):
    """[why the order of random numbers is not shown to stay the same], for the files that a step changes."""
    import fixedorder
    import replayed
    import splits
    out, roots = [], None
    for f in files:
        before, after = [(t or "").replace("\r\n", "\n") for t in (guard.git("show", "%s:%s" % (base, f)), splits.text_of(f, tip))]
        if not order.in_change(before, after):
            continue
        if not f.endswith(".cpp"):
            out.append("%s: an expression with several random calls in a header" % f)
            continue
        if fixedorder.is_one(before, after):  # Recipe K: each call gets a variable of its own, in the order of the played build
            out += fixedorder.problems([f], base, tip)
            continue
        roots = roots or replayed.folders(guard.git("rev-parse", base).strip(), tip)()
        if not roots:
            return ["%s: only a Windows computer sees the order of the random numbers" % f]
        names = set(cppscan.changed_functions(before, after)[0])
        if drawing(before, names) != drawing(after, names):
            out.append("%s: another number of random calls than before" % f)
            continue
        try:
            (old, silent), (new, still) = [look(roots[0], r, f) for r in roots[1:]]
        except Unmatched as e:
            out.append("%s: %s" % (f, e))
            continue
        if [x for x in silent if x[0] in names] != [x for x in still if x[0] in names]:
            out.append("%s: an expression that an #if switches off in the played build changes or moves" % f)
        out += ["%s %s" % (f, p) for p in compare(old, new, names, executed_by(f, base), called(after))]
    return out


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        base, tip = (c + "^", c) if c else ("HEAD", None)
        files = [f for f in guard.git(*["diff", "--name-only", base] + ([c] if c else []) + ["--", "src"]).split() if f.endswith((".cpp", ".h"))]
        found = problems(files, base, tip)
        bad |= bool(found)
        print("%s %s" % (c or "working tree", "NOT SHOWN" if found else "the same order of random numbers"))
        print("".join("  %s\n" % p for p in found), end="")
        sys.stdout.flush()
    return bad


if __name__ == "__main__":
    sys.exit(main())
