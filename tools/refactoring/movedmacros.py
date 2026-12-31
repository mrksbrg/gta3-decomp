"""A `#define` that a step takes from the inside of a function to the place in front of it.

    #define TWICE(x) ((x) * 2)      <- stood inside of Draw(), below its first lines
    static void DrawPart() { TWICE(a); }   <- new, and needs it
    void Draw() { ... }

The compiler reads a macro where it is used, not where it is defined. So the place may change if nobody could tell: no line that was
there before stands between the old place and the new one and names the macro, and no line in front of the new place does. What the new
function does with it is for the other checks, which see the macro written out.

put_back() gives the new text with these lines at their old place, for the comparison of what stands outside of functions. Only for identical.py, which compares the compiled code after it."""
import re

import cppscan
import splits

DEFINE = re.compile(r"[ \t]*#[ \t]*define[ \t]+(\w+)")


def blocks(text):
    """[(first line, last line, name, words)] of each #define, its continued lines with it; lines count from 1"""
    lines, out, n = text.split("\n"), [], 0
    while n < len(lines):
        m, first = DEFINE.match(lines[n]), n
        while m and lines[n].endswith("\\") and n + 1 < len(lines):
            n += 1
        if m:
            out.append((first + 1, n + 1, m.group(1), "\n".join(l.strip() for l in lines[first:n + 1])))
        n += 1
    return out


def names_in(lines, names):
    return any(re.search(r"\b(?:%s)\b" % "|".join(map(re.escape, names)), l) for l in lines)


def conditions(text, line):
    """The #if lines that a line stands under, each with its number, so that two halves or two #ifs of the same words differ"""
    stack = []
    for n, l in enumerate(cppscan.blank(text, True).split("\n")[:line - 1], 1):
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b", l)
        if m and m.group(1) == "endif":
            stack = stack[:-1]
        elif m and m.group(1) in ("else", "elif"):
            stack = stack[:-1] + [stack[-1] + (n,)] if stack else stack
        elif m:
            stack.append((n,))
    return stack


def put_back(before, after):
    """`after`, with the moved #define lines inside their function again; unchanged if one of the conditions is not met"""
    old, new = splits.functions(before), splits.functions(after)
    was, now = blocks(before), blocks(after)
    gone = [b for b in was if b[3] not in [x[3] for x in now if any(f.start <= x[0] <= f.end for f in new)] and any(f.start < b[0] < f.end for f in old)]
    if not gone:
        return after
    home = [f for f in old if f.start < gone[0][0] < f.end]
    if len(home) != 1 or any(not home[0].start < b[0] < home[0].end for b in gone):
        return after  # from two functions
    home, words, names = home[0], [b[3] for b in gone], [b[2] for b in gone]
    there = [b for b in now if b[3] in words]
    twins = [f for f in new if f.name == home.name]
    if [b[3] for b in there] != words or len(set(names)) != len(names) or len(twins) != 1 or len([f for f in old if f.name == home.name]) != 1:
        return after  # not each of them once, in the old order
    target = twins[0]
    if any(any(f.start <= b[0] <= f.end for f in new) or b[0] > target.start for b in there):
        return after
    a, b = before.split("\n"), after.split("\n")
    first, last = there[0][0], there[-1][1]
    if any(l.strip() for n, l in enumerate(b, 1) if first <= n <= last and not any(x[0] <= n <= x[1] for x in there)):
        return after  # something stands between them
    if any(l.strip() for n, l in enumerate(a, 1) if gone[0][0] <= n <= gone[-1][1] and not any(x[0] <= n <= x[1] for x in gone)):
        return after
    if names_in(b[:first - 1], names) or names_in(a[:gone[0][0] - 1], names):
        return after  # somebody could have meant another macro, or this one before it was there
    known = {f.name for f in old}
    fresh = [f for f in new if last < f.start < target.start and f.name not in known]
    if any(names_in([l], names) for n, l in enumerate(b, 1) if last < n < target.start and not any(f.start <= n <= f.end for f in fresh)):
        return after  # between the places only new functions may name them
    if any(last < f.start < target.start and f.name in known for f in new):
        return after  # not right in front of it
    if conditions(before, gone[0][0]) != conditions(before, home.start) or [len(c) for c in conditions(after, first)] != [len(c) for c in conditions(after, target.start)] or conditions(after, first) != conditions(after, target.start):
        return after  # under another #if
    if any(re.match(r"[ \t]*#[ \t]*(?:undef|define)[ \t]+(?:%s)\b" % "|".join(map(re.escape, names)), l) for n, l in enumerate(b, 1) if last < n < target.start):
        return after
    ahead = [l for l in a[home.start - 1:gone[0][0] - 1] if l.strip()]
    spot = next((n for n in range(target.start, target.end + 1) if b[n - 1].strip() == ahead[-1].strip()), None)
    if spot is None:
        return after
    moved = b[first - 1:last]
    return "\n".join(b[:first - 1] + b[last:spot] + moved + b[spot:])
