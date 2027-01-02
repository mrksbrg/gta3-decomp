"""nomember.py: a step writes `p->NAME` or `p.NAME`, and no class has a member NAME.

logic.py reads `this->x` as `x`. So a new helper that wrote `card->icon_one` for the global `icon_one` was the same to it, and as the lines
stand under an #if that no build here turns on, no compiler said otherwise. step.py asks this of every step: a name that comes behind `->` or `.` has to stand
there somewhere in src before the step, or in the body of a class, outside the brackets of its functions."""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402

BEHIND = re.compile(r"(?:->|(?<![\w.])\.|(?<=[A-Za-z_)\]])\.|(?<=[A-Za-z_]\d)\.)\s*([A-Za-z_]\w*)")
POINTER = re.compile(r"\(\s*(?:\w+\s*::\s*)?\*\s*(\w+)\s*(?:\[[^\]]*\]\s*)?\)\s*\(")
CLASS = re.compile(r"\b(?:class|struct|union)\b[^;{}()=]*\{")


def code(text):
    text = re.sub(r"(?m)^[ \t]*#[ \t]*(?:include|pragma|error)\b.*$", "", (text or "").replace("\r\n", "\n"))
    return cppscan.blank(text)


def behind(text):
    """{name: how often it stands behind `->` or `.`}"""
    return collections.Counter(BEHIND.findall(code(text)))


def members(text, names):
    """Which of the names stand in the body of a class, outside round brackets?"""
    text, out = POINTER.sub(r" \1 (", code(text)), set()  # `void (*cheat)();` has a member cheat
    for m in CLASS.finditer(text):
        depth, brackets, i = 1, 0, m.end()
        while i < len(text) and depth:
            c = text[i]
            depth += (c == "{") - (c == "}")
            brackets += (c == "(") - (c == ")")
            if not brackets and (c.isalpha() or c == "_") and not (text[i - 1].isalnum() or text[i - 1] == "_"):
                word = re.match(r"\w+", text[i:i + 200]).group(0)
                if word in names:
                    out.add(word)
                i += len(word)
                continue
            i += 1
    return out


def come(before, after):
    was, now = behind(before), behind(after)
    return {n for n in now if n not in was}


def said(rel, name):
    return "%s: `%s` stands behind `->` or `.` now, but no class has such a member. Is it a global variable or a function outside a class?" % (rel, name)


def of_step(changed, base="HEAD"):
    """[what is wrong] for {file: (before, after)}"""
    import guard
    new = {f: come(a, b) for f, (a, b) in changed.items()}
    names = set().union(*new.values()) if new else set()
    for a, _ in changed.values():
        names -= set(behind(a))
    for _, b in changed.values():
        names -= members(b, names) if names else set()
    if names:
        out = guard.git("grep", "-ohE", r"(->|\.)[[:space:]]*(%s)($|[^A-Za-z0-9_])" % "|".join(sorted(names)), base, "--", "src") or ""
        names -= set(re.findall(r"(?:->|\.)\s*(\w+)", out))
    if names:
        for f in (guard.git("grep", "-lwE", "|".join(sorted(names)), base, "--", "src") or "").split():
            names -= members(guard.git("show", f), names)
    return [said(f, n) for f in sorted(new) for n in sorted(new[f] & names)]


def main():
    """nomember.py BASE..TIP: every step of it"""
    import guard
    n = bad = 0
    for c in (guard.git("rev-list", "--reverse", "--no-merges", sys.argv[1], "--", "src") or "").split():
        files = [f for f in (guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src") or "").split() if f.endswith((".h", ".cpp", ".c", ".inl"))]
        n += 1
        for p in of_step({f: (guard.git("show", "%s^:%s" % (c, f)) or "", guard.git("show", "%s:%s" % (c, f)) or "") for f in files}, c + "^"):
            bad += 1
            print(c[:9], p)
    print("%d steps, %d findings" % (n, bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
