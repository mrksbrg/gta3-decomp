"""belowcall.py [TREE]: static functions that are used above the place where they begin to be known.

A compiler stops there, but only if it sees the code: in a file that no build here compiles nobody else notices (3158224b2 put a function
of mainPS2.cpp below its first call). step.py asks this of every step, in every half of an #if, and names what the step makes wrong, not
what was so before. Without a step it reads a whole tree."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402

STATIC = re.compile(r"\bstatic\b[^;{}()=]*?\b(\w+)\s*\(")
DIRECTIVE = re.compile(r"\s*#\s*(\w+)")


def places(lines):
    """For each line: {number of an #if: which of its branches the line is in}, or None for a directive and the lines of a macro"""
    out, stack, n, goes_on = [], [], 0, False
    for l in lines:
        m = None if goes_on else DIRECTIVE.match(l)
        if m or goes_on:
            goes_on = l.rstrip().endswith("\\")
            word = m and m.group(1)
            if word in ("if", "ifdef", "ifndef"):
                n += 1
                stack.append([n, 0])
            elif word in ("else", "elif") and stack:
                stack[-1][1] += 1
            elif word == "endif" and stack:
                stack.pop()
            out.append(None)
        else:
            out.append({a: b for a, b in stack})
    return out


def never_together(a, b):
    """Are these the places of two lines that no build sees both of, as they stand in different branches of one #if?"""
    return any(k in b and b[k] != v for k, v in a.items())


def found(text):
    """{(static function, the line that uses it)} where nothing above the line declares or defines it, in the branches that go with the line"""
    text = text.replace("\r\n", "\n")
    lines = cppscan.blank(text).split("\n")
    where = places(lines)
    code = "\n".join("" if where[i] is None else l for i, l in enumerate(lines))
    starts = [0]
    for l in code.split("\n"):
        starts.append(starts[-1] + len(l) + 1)

    def line_of(p):
        import bisect
        return bisect.bisect_right(starts, p) - 1

    depth, flat = 0, []  # only what stands in no block: a static variable of a function, `static CVector v(1.0f)`, is no function
    for c in code:
        depth -= c == "}"
        flat.append(c if depth <= 0 or c == "\n" else " ")
        depth += c == "{"
    known = {}
    for m in STATIC.finditer("".join(flat)):
        known.setdefault(m.group(1), []).append(line_of(m.start(1)))
    for m in re.finditer(r"(?m)^(?:extern\s+)?[A-Za-z_][\w \t*&<>:]*?\b(\w+)\s*\([^;{}]*\)\s*;", "".join(flat)):  # a declaration without `static`
        if m.group(1) in known:
            known[m.group(1)].append(line_of(m.start(1)))
    out = set()
    for m in re.finditer(r"(?<![\w.:>])(\w+)\s*\(", code):
        name = m.group(1)
        if name not in known:
            continue
        here = line_of(m.start(1))
        if not any(k <= here and not never_together(where[k], where[here]) for k in known[name]):
            out.add((name, here + 1))
    return out


def problems(rel, before, after):
    """[what the step makes wrong in this file]"""
    if not rel.endswith((".c", ".cpp")) or not after:
        return []
    was = {name for name, _ in found(before or "")}
    return ["%s: %s() is used in line %d, above the place where it stands, and nothing declares it before" % (rel, name, n)
            for name, n in sorted(found(after)) if name not in was]


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src")
    n = 0
    for d, _, fs in os.walk(root):
        for f in sorted(fs):
            if f.endswith((".c", ".cpp")):
                with open(os.path.join(d, f), encoding="latin-1", newline="") as h:
                    for name, line in sorted(found(h.read())):
                        print("%s:%d %s" % (os.path.join(d, f), line, name))
                        n += 1
    print("%d static functions used above the place where they begin to be known" % n)
    return 1 if n else 0


if __name__ == "__main__":
    sys.exit(main())
