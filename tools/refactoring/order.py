#!/usr/bin/env python
"""Does a split change the order in which one expression draws its random numbers?

    python tools/refactoring/order.py 361dafcc cacd884d    # commits of Recipe S

The check of a split compiles without optimisation (identical.py says why), so it cannot see
that the optimiser evaluates `CVector(random(), random(), random())` in another order once the
function stands in another file (randoms.py). So the optimised code of every function with such
an expression is compared too. Where it is not the same, only the instructions from the first
random call of a group to the next other call matter. They are the same, with the stack frame
moved as a whole at most, or each number is followed through the registers (uses()): it must
be stored in the same places, together with the same members of the same objects.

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
    depth, outer = 0, []  # commas outside all brackets: `int a = f(), b = g();` is done one by one
    for i, c in enumerate(statement):
        depth += (c in "([{") - (c in ")]}")
        if c == "," and not depth and not statement.rstrip().endswith("}"):
            outer.append(i)
    beside = lambda a, b: a[1] <= b[0] and not fixed(statement[a[1]:b[0]]) and not any(a[1] <= i < b[0] for i in outer)  # noqa: E731
    return sum(1 for a in spans if any(beside(a, b) or beside(b, a) for b in spans))


def in_change(before, after):
    """randoms.in_change(), but only the expressions whose order the compiler chooses."""
    out = []
    names, _ = cppscan.changed_functions(before, after)
    for text in (before, after):
        text = text.replace("\r\n", "\n")
        chosen = expressions(text)
        out += [x for x in randoms.find(text, set(names)) if x[1] in chosen.get(x[0], ())]
    return out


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
    """{linker name: [instruction]} of an object file. A jump names the number of its target."""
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
    out, places, now = {}, {}, None
    for line in p.stdout.decode("mbcs", "replace").replace("\r", "").split("\n"):
        m = re.match(r"([^\s:$].*):$", line)  # $LN5: is a place inside a function
        if m:
            now = out.setdefault(m.group(1).split(" ")[0], [])
            at = places.setdefault(m.group(1).split(" ")[0], {})
        m = re.match(r"\s+([0-9A-F]{8,16}): +(.*)$", line)
        if m and now is not None:
            at[int(m.group(1), 16)] = len(now)
            now.append(re.sub(r"\s+", " ", m.group(2)).strip())
    for name, code in out.items():
        for i, l in enumerate(code):
            m = re.match(r"(j\w+) ([0-9A-F]{8,16})$", l)
            if m:
                code[i] = "%s @%s" % (m.group(1), places[name].get(int(m.group(2), 16), "?"))
    return out


def groups(code):
    """[(number of random calls, instructions)]: from the first of several random calls without
    another call between them to the next other call. Places on the stack count from the lowest."""
    out, at = [], 0
    while at < len(code):
        if not RANDOM.match(code[at]):
            at += 1
            continue
        end, n, last, part = at, 0, at, []
        while end < len(code) and len(part) < 400 and (RANDOM.match(code[end]) or not code[end].startswith("call ")):
            m = re.match(r"jmp @(\d+)$", code[end])
            if m:
                end = int(m.group(1))
                part.append("nop")  # only so that a loop ends
                continue
            n += bool(RANDOM.match(code[end]))
            last = end if RANDOM.match(code[end]) and end > last else last
            part.append(code[end])
            end += 1
        part = [l for l in part if l != "nop"]
        if n > 1:
            low = {}
            place = lambda m: int((m.group(2) or "") + (m.group(3) or "0"), 16)  # noqa: E731
            for m in (m for l in part for m in STACK.finditer(l)):
                low[m.group(1)] = min(place(m), low.get(m.group(1), place(m)))
            out.append((n, [re.sub(r"^(j\w+) .*", r"\1 ", STACK.sub(lambda m: "[%s %d]" % (m.group(1), place(m) - low[m.group(1)]), l)) for l in part]))
        at = last + 1
    return out


PLACE = re.compile(r"\[r[sb]p (-?\d+)\]")  # as groups() writes it
PARTS = {"ax": "a", "bx": "b", "cx": "c", "dx": "d", "si": "si", "di": "di", "bp": "bp", "sp": "sp"}
ARGUMENTS = {"a", "c", "d", "r8", "r9", "xmm0", "xmm1", "xmm2", "xmm3"}
SAVED = {"b", "bp", "si", "di", "r12", "r13", "r14", "r15"} | {"xmm%d" % i for i in range(6, 16)}
COPY = re.compile(r"(movd|movq|movaps|movups|movss|movsd|mov|movzx|movsx|movsxd|cvt\w+|lea) ")
CHANGE = re.compile(r"(and|sub|add|shl|shr|sar|imul|or|xor|neg|not|inc|dec|mulss|addss|subss|divss|minss|maxss|xorps|andps|unpcklps) ")


def register(name):
    """One name for all sizes of a register; None if it is not one."""
    m = re.match(r"(xmm\d+|r(?:8|9|1[0-5]))[dwb]?$", name)
    if m:
        return m.group(1)
    m = re.match(r"[re]?(ax|bx|cx|dx|si|di|bp|sp)$|([abcd])[lh]$|(si|di|bp|sp)l$", name)
    return m and (PARTS[m.group(1)] if m.group(1) else m.group(2) or m.group(3))


def uses(part):
    """What becomes of the random numbers of a group: [(place, the numbers in it, the members
    read into it)], or None if this cannot be followed. A place is one on the stack, counted
    from the lowest that gets a number, a member of an object, or a register of a call."""
    held, stored, n = {}, [], 0  # held: {register: (numbers, members)}
    none = (frozenset(), frozenset())
    for line in part:
        if RANDOM.match(line):
            n += 1
            for k in ARGUMENTS | {"r10", "r11", "xmm4", "xmm5"}:
                held.pop(k, None)  # what is left there is not needed any more
            held["a"] = frozenset([n]), frozenset()
            continue
        op, _, rest = line.partition(" ")
        args = [a.strip() for a in re.split(r",(?![^\[]*\])", rest)] if rest else []
        regs = [register(a) for a in args]
        inside = [re.search(r"\[(.*)\]", a) for a in args]
        for m in filter(None, inside):  # an address made of a random number
            if any(held.get(register(w), none)[0] for w in re.findall(r"\w+", m.group(1))):
                return None

        def value(i):
            if regs[i]:
                return held.get(regs[i], none)
            m = inside[i] and re.match(r"r\w+(\+[0-9A-F]+h?)?$", inside[i].group(1))
            here = m and not PLACE.match(inside[i].group(0))
            return frozenset(), frozenset([m.group(1) or "+0"] if here else [])
        involved = [i for i in range(len(args)) if value(i)[0]]
        if op.startswith("j") or not involved and not (args and regs[0]):
            if op.startswith("j"):
                return None  # not a straight line
            continue
        known = COPY.match(line) and len(args) == 2, CHANGE.match(line) and len(args) in (1, 2) or op == "imul"
        if not any(known):
            if involved:
                return None
            if op not in ("cmp", "test", "comiss", "ucomiss", "push"):
                held.pop(regs[0], None)
            continue
        if known[0]:
            new = value(1)
            if new[0] and regs[0] and op in ("movss", "movsd") and not regs[1]:
                return None
        elif op in ("xor", "xorps") and args[0] == args[-1]:
            new = none
        else:
            new = tuple(frozenset().union(*(value(i)[k] for i in range(len(args)))) for k in (0, 1))
        if regs[0]:
            held[regs[0]] = new
        elif new[0]:
            stored.append((args[0], new))
    low = [int(m.group(1)) for m in (PLACE.search(a) for a, _ in stored) if m]
    out, alive = [], []
    for a, new in stored:
        m = PLACE.search(a)
        out.append(("stack %d" % (int(m.group(1)) - min(low)) if m else re.sub(r"\[r\w+", "[", a),) + new)
    for k, new in held.items():
        if not new[0] or k == "a" or new[0] in {x[0] for _, x in stored}:
            continue  # a leftover: it is stored already
        if k in SAVED:
            alive.append(new)
        else:
            out.append((k,) + new)
    if len(set(alive)) > 1:  # which is which shows only later
        return None
    out += [("kept",) + new for new in alive]
    return n, sorted((p, sorted(a), sorted(b)) for p, a, b in out)


def same_order(before, after, expected):
    """`expected`: how many expressions the source has. A group that is missing, because another
    function is called between its random calls, shows nothing."""
    a, b = groups(before), groups(after)
    if len(a) < expected or len(a) != len(b):
        return False
    return all(x == y or uses(x[1]) is not None and uses(x[1]) == uses(y[1]) for x, y in zip(a, b))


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
