"""macroname.py [TREE]: `x->NAME` where NAME is a macro that stands under an #if.

`#define CHANNEL_PLAYER_VEHICLE_ENGINE m_nActiveSamples` stood under `#ifndef GTA_PS2`; on the PS2 the name is a value of an enum. Alone in a
member function it is right in both, but a new helper wrote `self->CHANNEL_PLAYER_VEHICLE_ENGINE`, which no PS2 compiler takes, and no build here
sees that (51c404f64 and three more). step.py asks this of every step, and names what the step adds. Without a step it reads a whole tree."""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import belowcall  # noqa: E402
import cppscan  # noqa: E402

DEFINE = re.compile(r"\s*#\s*define\s+(\w+)(?!\w|\()\s*(.*)$")
GUARD = re.compile(r"\s*#\s*ifndef\s+(\w+)\s*\n(?:\s*\n)*\s*#\s*define\s+\1\b")


def under_an_if(text):
    """{the macros without arguments that are defined under an #if}; the #ifndef around a whole header is none"""
    text = cppscan.blank(text.replace("\r\n", "\n"))
    if "#" not in text or "define" not in text:
        return set()
    lines, out, depth = text.split("\n"), set(), 0
    guard = GUARD.search(text)
    own = text.count("\n", 0, guard.start(1)) if guard and not text[:guard.start()].strip() else -1
    skip = []
    for i, l in enumerate(lines):
        m = belowcall.DIRECTIVE.match(l)
        word = m and m.group(1)
        if word in ("if", "ifdef", "ifndef"):
            skip.append(i == own)
            depth += i != own
        elif word == "endif" and skip:
            depth -= not skip.pop()
        elif word == "define" and depth:
            d = DEFINE.match(l)
            if d and re.match(r"[A-Za-z_]\w*\s*$", d.group(2)):  # only a macro for a name can stand behind `->`
                out.add(d.group(1))
    return out


def found(text, macros):
    """{the name: how often it stands behind `->`, `.` or `::`} in the code, and in the text of macros"""
    code = cppscan.blank(text.replace("\r\n", "\n"))
    return collections.Counter(n for n in re.findall(r"(?:->|\.|::)\s*([A-Za-z_]\w*)", code) if n in macros)


def problems(rel, before, after, macros):
    """[what the step adds], for step.py"""
    was, now = found(before or "", macros), found(after or "", macros)
    return ["%s: `%s` stands behind `->`, but it is a macro under an #if, so another build may know it as something else. Hand its value in" % (rel, n) for n, k in sorted(now.items()) if k > was[n]]


def of_tree(root):
    """{name: the files that define it} of src"""
    out = {}
    for d, _, fs in os.walk(os.path.join(root, "src")):
        for f in fs:
            if f.endswith((".h", ".cpp", ".c", ".inl")):
                with open(os.path.join(d, f), encoding="latin-1", newline="") as s:
                    for n in under_an_if(s.read()):
                        out.setdefault(n, []).append(os.path.relpath(os.path.join(d, f), root).replace("\\", "/"))
    return out


def of_step(changed):
    """[what a step adds] for {file: (before, after)}. Only if a name comes behind `->` at all the macros of src are read"""
    import guard
    come = set()
    for a, b in changed.values():
        was, now = (collections.Counter(re.findall(r"(?:->|\.|::)\s*([A-Za-z_]\w*)", cppscan.blank((t or "").replace("\r\n", "\n")))) for t in (a, b))
        come |= {n for n, k in now.items() if k > was[n]}
    if not come:
        return []
    macros = set()
    for l in (guard.git("grep", "-hE", r"^[[:space:]]*#[[:space:]]*define[[:space:]]+[A-Za-z_0-9]+[[:space:]]+[A-Za-z_]", "--", "src") or "").splitlines():
        m = re.match(r"\s*#\s*define\s+(\w+)", l)
        macros |= {m.group(1)} & come if m else set()
    sure = set()
    for n in sorted(macros):
        for f in (guard.git("grep", "-lw", n, "--", "src") or "").split():
            with open(os.path.join(guard.REPO, f), encoding="latin-1", newline="") as t:
                sure |= under_an_if(t.read()) & {n}
    return [p for f, (a, b) in sorted(changed.items()) for p in problems(f, a, b, sure)]


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    macros, bad = of_tree(root), 0
    for d, _, fs in os.walk(os.path.join(root, "src")):
        for f in sorted(fs):
            if f.endswith((".h", ".cpp", ".c")):
                with open(os.path.join(d, f), encoding="latin-1", newline="") as s:
                    for n, k in sorted(found(s.read(), macros).items()):
                        bad += 1
                        print("%s: %s %d times, defined in %s" % (os.path.relpath(os.path.join(d, f), root), n, k, ", ".join(macros[n])))
    print("%d macros for a name under an #if, %d findings" % (len(macros), bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
