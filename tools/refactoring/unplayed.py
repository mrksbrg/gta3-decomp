#!/usr/bin/env python
"""Does a step change functions that the played build leaves out?

    python tools/refactoring/unplayed.py                # every function that the played build leaves out
    python tools/refactoring/unplayed.py <commit>       # those that a step changes

Some code stands behind an #if that is off in the played build: glfw.cpp, custompipes_gl.cpp, most of crossplatform.cpp.
There no game shows a mistake, and the Windows compiler makes nothing of the old text and nothing of the new one, so
"identical code" would say nothing either. The best proof is the compiler of a build that has the code. The Mac build is one; its
lane writes TRAILER into the commit, and a round lists the step as not played here. Otherwise the step may go in as not proven, if
everybranch.py finds the text or the logic the same in every branch (unproven.py).

Which functions they are is read from the coverage map, which is made with the switches of the played build and which
every machine has: a function that was compiled stands in it, whether a run entered it or not. The compiler's own symbols
agree. The map says at which line a function began, so of two versions of the same function, behind an #ifdef and its #else as
CRadar::ClipRadarPoly, only the compiled one is found there: the other one is known by the #ifs around it, which no step may
change. So is a new helper, if everything that was measured under its #ifs was left out. Operators never stand in the map, so nothing is said about them (a file with nothing else would go unnoticed).
"""

import functools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import guard  # noqa: E402
import splits  # noqa: E402

TRAILER = "Evidence: identical code (clang, Mac build)"
SAID = "is not in the played build: no game shows a mistake there, and the Windows compiler sees nothing of it"


def last(name):
    return name.split("::")[-1]


OPERATOR = re.compile(r"operator\b.*|new|delete|void")  # as splits.py names them


def compiled(rel, text, regions):
    """({names of all functions of the text}, {those of them that the build has}); without namespace and class, which the map
    and splits.py write differently"""
    return {n for n in (last(f.name) for f in splits.functions(text or "")) if not OPERATOR.fullmatch(n)}, {last(k.split("@")[0]) for k in regions.get(rel, {})}


@functools.lru_cache(None)
def measured(tip):
    """(commit, regions) of the map that fits this version"""
    import replayed
    import tested
    start = replayed.start_of(tip)
    return start, replayed.coverage()[1] if start == tested.SOURCE else replayed.map_of(start)[2]


def missing(rel, names, home, text, regions):
    """Those of these functions of `rel` that the build leaves out. `home`, `text`: the file as it was measured. A name that is
    not in it is newer; then the question is whether the build has anything of the file."""
    there, have = compiled(home, text, regions)
    return sorted({n for n in names if not OPERATOR.fullmatch(last(n)) and (last(n) in there or there and not have) and last(n) not in have})


def by_ifs(text, regions):
    """{(name, the #ifs around it): is one of these functions compiled?} of the file as it was measured."""
    import enums
    at, out = {}, {}
    for k in regions:
        name, _, line = k.partition("@")
        if line.isdigit():
            at.setdefault(last(name), set()).add(int(line))
    for f in splits.functions(text or ""):
        k = last(f.name), tuple(enums.around(text, f.start))
        out[k] = out.get(k, False) or any(f.start <= n <= f.end for n in at.get(last(f.name), ()))
    return out


def off(functions, text, there):
    """The names of those of these functions of `text` that the build leaves out because of the #ifs around them, although it has
    another one of that name, or none has it yet. `there`: by_ifs() of the measured file."""
    import enums
    out = set()
    for f in functions:
        ifs = tuple(enums.around(text, f.start))
        if not ifs or OPERATOR.fullmatch(last(f.name)):
            continue
        same = {k[1]: known for k, known in there.items() if k[0] == last(f.name)}
        around = [known for k, known in there.items() if k[1][:len(ifs)] == ifs]
        if ifs in same and not same[ifs] or ifs not in same and around and not any(around):
            out.add(f.name)
    return out


def of(files, base="HEAD", tip=None):
    """["file: function"] that this step changes or adds and that the played build leaves out. Files that identical.py
    compiles with settings of their own are not among them."""
    import identical
    import reach
    import replayed
    out = []
    for f in files:
        if not f.endswith((".cpp", ".c")) or identical.other_home(f, tip):
            continue
        before, after = replayed.show(base, f) or "", (replayed.show(tip, f) if tip else splits.text_of(f, tip)) or ""
        before, after = [t.replace("\r\n", "\n") for t in (before, after)]
        sides = [(a, {g for _, g, _ in reach.changed_in_functions(a, b)}) for a, b in ((before, after), (after, before))]
        names = {g.name for _, gs in sides for g in gs}
        if not names:
            continue
        start, regions = measured(guard.git("rev-parse", tip or "HEAD").strip())
        home = f if replayed.show(start, f) else splits.root(f, tip)
        measured_text = (replayed.show(start, home) or "").replace("\r\n", "\n")
        there = by_ifs(measured_text, regions.get(home, {}))
        out += ["%s: %s" % (f, n) for n in sorted(set(missing(f, names, home, measured_text, regions)).union(*[off(gs, t, there) for t, gs in sides]))]
    return out


def of_commit(commit):
    return of(guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src").split(), commit + "^", commit)


def rests_on_it(message):
    return re.search(r"(?m)^%s\s*$" % re.escape(TRAILER), message) is not None


def asks(message):
    """Splits and the deletion of code that is never compiled are compared as text, line by line."""
    import dead
    return "\nRecipe: S\n" not in message and not dead.is_one(message)


def refused(commit, message):
    """Why a round may not take this step, or an empty text"""
    left = of_commit(commit) if asks(message) else []
    if rests_on_it(message):
        return "" if left else "its evidence is the Mac's compiler, but the played build has this code: it needs evidence from here"
    import unproven
    if left and unproven.rests_on_it(message):  # "identical code" would say nothing here, so ask at once
        return unproven.refused(commit)
    return "%s %s. It needs \"%s\"" % (", ".join(left[:3]), SAID, TRAILER) if left else ""


def main(argv):
    if argv:
        left = of_commit(argv[0])
        print("\n".join(left) or "nothing that the played build leaves out")
        return 1 if left else 0
    import replayed
    start, regions = measured(guard.git("rev-parse", "HEAD").strip())
    for f in guard.git("ls-tree", "-r", "--name-only", start, "src").split():
        if f.endswith((".cpp", ".c")):
            text = replayed.show(start, f)
            names = {g.name for g in splits.functions(text)}
            left = missing(f, names, f, text, regions)
            if left:
                print("%s: %s" % (f, "all %d" % len(names) if len(left) == len(names) else ", ".join(left)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
