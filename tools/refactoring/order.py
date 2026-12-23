#!/usr/bin/env python
"""Does a split change the order in which one expression draws its random numbers?

    python tools/refactoring/order.py 361dafcc cacd884d    # commits of Recipe S

The check of a split compiles without optimisation (identical.py says why), so it cannot see
that the optimiser evaluates `CVector(random(), random(), random())` in another order once the
function stands in another file (randoms.py). So the optimised code of every function with such
an expression is compared too. Where it is not the same, only the instructions from the first
random call of a group to the next other call matter: the same instructions, with the stack
frame moved as a whole at most, put each number in the same place.

Where that does not show the same order, the replays decide, if they execute the expression.
If they do not, the split is refused. Not seen: copies of the function that were put into its
callers, random calls behind functions of other files, and the code of other compilers.
"""

import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import covmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import randoms  # noqa: E402

STACK = re.compile(r"\[(r[sb]p)(?:([+-])([0-9A-F]+)h?)?\]")
RANDOM = re.compile(r"^call .*%s\b" % randoms.CALL)


def fixed(between):
    """Does C++ itself evaluate what is before this text first? It does for && || and ?: where
    these join the two calls, that is at the lowest bracket level between them."""
    depth, levels = 0, {}
    for c in between:
        depth -= c in ")]}"
        levels.setdefault(depth, []).append(c)
        depth += c in "([{"
    joined = "".join(levels[min(levels)]) if levels else ""
    return bool(re.search(r"&&|\|\||\?|(?<!:):(?!:)", joined)) and "," not in joined


def free(statement, call):
    """How many calls have another beside them whose order the compiler may choose."""
    spans = [(m.start(), randoms.closing(statement, m.end())) for m in call.finditer(statement)]
    beside = lambda a, b: a[1] <= b[0] and not fixed(statement[a[1]:b[0]])  # noqa: E731
    return sum(1 for a in spans if any(beside(a, b) or beside(b, a) for b in spans))


def expressions(text):
    """{function: [line of each expression whose order the compiler chooses]}"""
    out = {}
    for name, line, _, s in randoms.find(text):
        local = {f.name.split("::")[-1] for f in cppscan.functions(text) if re.search(r"\b%s\s*\(" % randoms.CALL, cppscan.blank(randoms.body(f)))}
        call = re.compile(r"(?<![\w~])(?:%s)\s*\(" % "|".join([randoms.CALL] + sorted(map(re.escape, local))))
        if free(s, call) > 1:
            out.setdefault(name, []).append(line)
    return out


def instructions(cc, b):
    """{linker name: [instruction]} of an object file."""
    path = os.path.join(identical.WORK, "tmp", "order_%s.obj" % identical.worker())
    with open(path, "wb") as f:
        f.write(b)
    try:
        p = subprocess.run([os.path.join(os.path.dirname(cc.exe), "dumpbin.exe"), "/nologo", "/disasm:nobytes", path], env=cc.env,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    finally:
        os.remove(path)
    if p.returncode:
        raise RuntimeError("dumpbin failed: " + p.stdout.decode("mbcs", "replace")[-300:])
    out, now = {}, None
    for line in p.stdout.decode("mbcs", "replace").replace("\r", "").split("\n"):
        m = re.match(r"([^\s:$].*):$", line)  # $LN5: is a place inside a function
        if m:
            now = out.setdefault(m.group(1).split(" ")[0], [])
        m = re.match(r"\s+[0-9A-F]{8,16}: +(.*)$", line)
        if m and now is not None:
            now.append(re.sub(r"\s+", " ", m.group(1)).strip())
    return out


def groups(code):
    """[(number of random calls, instructions)]: from the first of several random calls without
    another call between them to the next other call. Places on the stack count from the lowest."""
    out, at = [], 0
    while at < len(code):
        if not RANDOM.match(code[at]):
            at += 1
            continue
        end, n = at, 0
        while end < len(code) and (RANDOM.match(code[end]) or not code[end].startswith("call ")):
            n += bool(RANDOM.match(code[end]))
            end += 1
        if n > 1:
            part, low = code[at:end], {}
            place = lambda m: int((m.group(2) or "") + (m.group(3) or "0"), 16)  # noqa: E731
            for m in (m for l in part for m in STACK.finditer(l)):
                low[m.group(1)] = min(place(m), low.get(m.group(1), place(m)))
            out.append((n, [re.sub(r"^(j\w+) .*", r"\1", STACK.sub(lambda m: "[%s %d]" % (m.group(1), place(m) - low[m.group(1)]), l)) for l in part]))
        at = end
    return out


def same_order(before, after, expected):
    """`expected`: how many expressions the source has. A group that is missing, because another
    function is called between its random calls, shows nothing."""
    a, b = groups(before), groups(after)
    return len(a) >= expected and a == b


def runs_at(rel, base, line):
    """The number of runs that execute this line, 0 also where nobody knows."""
    import replayed
    import splits
    try:
        known = replayed.state(rel, guard.git("rev-parse", base).strip()).get(line)
    except splits.Unmatched:
        return 0
    return len(known.runs) if known else 0


def check(cc, old, new, original, text, together, base):
    """-> a note for the log. Raises Refused. `old`, `new`: folders; `text`: the original file."""
    todo = expressions(text.replace("\r\n", "\n"))
    if not todo:
        return ""
    see = lambda root, f, read: identical.compile_text(cc, f, identical.neutral(identical.preprocess(cc, root, f)), read)  # noqa: E731
    read = lambda b: (identical.pieces(b), instructions(cc, b))  # noqa: E731
    (pieces, code), parts = see(old, original, read), [see(new, f, read) for f in together]
    same, played = [], []
    for name, lines in sorted(todo.items()):
        keys = [k for k in pieces if pieces[k].what == "code" and covmap.short_name(k) == name]
        fine = bool(keys)
        for k in keys:
            there = [p for p in parts if k in p[0]]
            fine = fine and bool(there) and all(
                p[0][k].value == pieces[k].value or same_order(code.get(k, []), p[1].get(k, []), len(lines)) for p in there)
        if fine:
            same.append(name)
            continue
        silent = [n for n in lines if not runs_at(original, base, n)]
        if silent:
            raise identical.Refused(
                "%s:%d: %s draws several random numbers in one expression, the optimised code does not show that their order "
                "stays the same after the split, and no replay executes it: leave the function where it is" % (original, silent[0], name))
        played.append(name)
    return "".join("; %s: %s" % (what, ", ".join(names)) for what, names in (
        ("same order of random numbers", same), ("order of random numbers left to the replays", played)) if names)


def main():
    cc, bad = identical.Compiler(), 0
    for commit in sys.argv[1:]:
        base = commit + "^"
        files = [f for f in guard.git("diff", "--name-only", "--no-renames", base, commit, "--", "src").split() if f.endswith(".cpp")]
        was = {f: guard.git("show", base + ":" + f) for f in files}
        original = [f for f in files if was[f]]
        try:
            if len(original) != 1:
                raise identical.Refused("not a split of one file")
            note = check(cc, identical.snapshot(base), identical.snapshot(commit), original[0], was[original[0]], files, base)
            print("%s fine%s" % (commit, note or ": no such expression"))
        except identical.Refused as e:
            bad = 1
            print("%s REFUSED %s" % (commit, e))
        sys.stdout.flush()
    return bad


if __name__ == "__main__":
    sys.exit(main())
