#!/usr/bin/env python
"""Faulty calls: does the replay notice when an argument lands in the wrong place?

    python tools/mutation/calls.py            # shows the calls and their faults
    python tools/mutation/calls.py --write    # makes the list `calls` for night.py

Recipe A changes the calls of a function in files that were never mutation-tested. What can go
wrong there is a value in the wrong place, so exactly that is tried, at every call:

  - two neighbouring arguments of the same type are swapped
  - an argument without such a neighbour becomes 0, a condition its opposite

Faults that cannot show (two equal arguments) or cannot be made (a changed variable has to be
passed by reference) are listed with the reason. step.py allows Recipe A in a caller that is
not in ready-functions.csv only if every fault of each changed call was killed (callcheck.py).
"""

import argparse
import json
import os
import re
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "refactoring"))
import covmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import randoms  # noqa: E402
import reach  # noqa: E402
import splits  # noqa: E402
import tested  # noqa: E402

PLAN = os.path.join(HERE, "plans", "2026-12-23")
# function, its declaration, what a call looks like
TARGETS = [
    ("CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension", "src/renderer/Sprite.cpp", None),
    ("CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours", "src/renderer/Sprite.cpp", None),
    ("CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect", "src/renderer/Sprite.cpp", None),
    ("CSprite::RenderBufferedOneXLUSprite2D", "src/renderer/Sprite.cpp", None),
    ("CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension", "src/renderer/Sprite.cpp", None),
    ("CSprite::RenderOneXLUSprite_Rotate_Aspect", "src/renderer/Sprite.cpp", None),
    ("CTheCarGenerators::CreateCarGenerator", "src/vehicles/CarGen.cpp", None),
    ("CColTriangle::Set", "src/collision/ColTriangle.h", r"\btriangles\[\w+\]\.Set\s*\("),
    ("CColPoint::Set", "src/collision/ColPoint.h", r"\w*points?(?:\[\w+\])?\.Set\s*\("),
    ("cTransmission::CalculateDriveAcceleration", "src/vehicles/Transmission.cpp", None),
]


def kind(parameter):
    """The type of a parameter, as far as it decides whether two may be swapped."""
    p = re.sub(r"\s*=.*$", "", parameter).strip()
    p = re.sub(r"\w+\s*(\[\w*\])?$", "", p).strip()
    changed = "&" in p and "const" not in p
    p = re.sub(r"\bconst\b|&", "", p).strip()
    if changed:
        return "reference to " + p
    return "integer" if re.match(r"(u?int(8|16|32)?|int|short|char)$", p) else p


def spans(text, start):
    """[(from, to)] of the arguments of the call whose "(" ends at `start`."""
    end, depth, out, a = randoms.closing(text, start) - 1, 0, [], start
    for i in range(start, end + 1):
        c = text[i]
        if i == end or c == "," and depth == 0:
            b = i
            while a < b and text[a].isspace():
                a += 1
            while b > a and text[b - 1].isspace():
                b -= 1
            out.append((a, b))
            a = i + 1
        depth += (c in "([{") - (c in ")]}")
    return out


def faults(kinds, args):
    """([(what, first, last, new texts)], [(argument, why not)]): what to do to the arguments."""
    make, skip, paired = [], [], set()
    for i in range(len(args) - 1):
        if kinds[i] == kinds[i + 1] and not kinds[i].startswith("reference"):
            paired |= {i, i + 1}
            if args[i] == args[i + 1]:
                skip.append((i, "swapped with the next: both are " + args[i]))
            else:
                make.append(("swap", i, i + 1))
    for i, k in enumerate(kinds):
        if i in paired:
            continue
        if k.startswith("reference"):
            skip.append((i, "a variable that the function changes: no other value fits"))
        elif k in ("bool", "bool8"):
            make.append(("not", i, i))
        elif k in ("integer", "float"):
            if re.match(r"0(\.0*f?)?$", args[i]):
                skip.append((i, "it is 0 already"))
            else:
                make.append(("zero", i, i))
        else:
            skip.append((i, "no other value of the type " + k))
    return make, skip


def declared(name, rel):
    """The parameter kinds of the overload with the most parameters."""
    text = source(rel)
    code = cppscan.blank(text)
    best = []
    for m in re.finditer(r"\b%s\s*\(" % re.escape(name.split("::")[-1]), code):
        if re.match(r"\s*(const\s*)?[{;]", code[randoms.closing(code, m.end()):]):
            best = max(best, [text[a:b] for a, b in spans(code, m.end())], key=len)
    return [kind(p) for p in best]


def source(rel):
    return (guard.git("show", tested.SOURCE + ":" + rel) or "").replace("\r\n", "\n")


def runs_at(cov, regions, rel, line, column):
    found = None
    for key, entry in cov["files"].get(rel, {}).items():
        if key in regions.get(rel, {}):
            r = reach.runs_at(entry, regions[rel][key], line, column)
            if r is not None:
                found = (found or set()) | r
    return found


def calls():
    """Every call of the targets: dicts with function, file, line, last line, caller, runs, args."""
    cov, regions = covmap.load(), reach.load()
    files = [f for f in guard.git("ls-tree", "-r", "--name-only", tested.SOURCE, "src").split() if f.endswith((".cpp", ".h"))]
    out, targets = [], [(name, look, declared(name, where)) for name, where, look in TARGETS]
    for rel in files:
        text = source(rel)
        if not any(re.search(look or r"\b%s\b" % name.split("::")[-1], text) for name, _, look in TARGETS):
            continue
        code, fs = cppscan.blank(text), splits.functions(text)
        for name, look, kinds in targets:
            for m in re.finditer(look or r"\b%s\s*\(" % re.escape(name.split("::")[-1]), code):
                at = spans(code, m.end())
                line = text.count("\n", 0, m.start()) + 1
                f = next((f for f in fs if f.start <= line <= f.end), None)
                if not f or f.name == name and re.match(r"\s*(const\s*)?\{", code[randoms.closing(code, m.end()):]):
                    continue
                if len(at) != len(kinds):
                    continue  # an overload with fewer arguments
                out.append({"callee": name, "file": rel, "line": line, "last": text.count("\n", 0, at[-1][1]) + 1,
                            "function": f.name, "runs": runs_at(cov, regions, rel, line, m.start() - text.rfind("\n", 0, m.start())),
                            "spans": at, "args": [text[a:b] for a, b in at], "kinds": kinds})
    return out


def mutants(call):
    """The faults of one call in the form of mutants.py, with byte offsets for CRLF."""
    text, make = source(call["file"]), faults(call["kinds"], call["args"])[0]
    out = []
    for what, i, j in make:
        (a, b), (c, d) = call["spans"][i], call["spans"][j]
        old = text[a:d]
        new = text[c:d] + text[b:c] + text[a:b] if what == "swap" else "!(%s)" % old if what == "not" else "0"
        crlf = lambda s: s.replace("\n", "\r\n")  # noqa: E731
        offset, op = len(crlf(text[:a]).encode("utf-8")), "call_%s_%d" % (what, i + 1)
        out.append({"op": op, "function": call["function"], "line": call["line"], "offset": offset,
                    "length": len(crlf(old).encode("utf-8")), "original": crlf(old), "replacement": crlf(new),
                    "file": call["file"], "id": "%s:%d:%s" % (call["file"], offset, op),
                    "callee": call["callee"], "last": call["last"]})
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--write", action="store_true")
    a = p.parse_args()
    found, cov = calls(), covmap.load()
    closed = {c["callee"] for c in found if not c["runs"]}
    chosen, files, cover = [c for c in found if c["callee"] not in closed], {}, {}
    for c in found:
        make, skip = faults(c["kinds"], c["args"])
        print("%s %s:%d in %s, %s runs, %d faults" % (c["callee"], c["file"], c["line"], c["function"],
                                                      "no" if not c["runs"] else len(c["runs"]), len(make)))
        for i, why in skip:
            print("    argument %d (%s): %s" % (i + 1, c["args"][i], why))
    for name in sorted(closed):
        print("CLOSED %s: no run reaches one of its calls" % name)
    for c in chosen:
        files.setdefault(c["file"], []).extend(mutants(c))
        # only the first few are played: different scenarios before further seeds of one
        runs = sorted((int(r.split("_seed")[1]), int(r.split("_seed")[0][1:])) for r in c["runs"])
        cover.setdefault(c["file"], {})[str(c["line"])] = [[k, seed] for seed, k in runs]
    print("%d faults of %d calls in %d files" % (sum(map(len, files.values())), len(chosen), len(files)))
    if not a.write:
        return 0
    order = sorted(files, key=lambda f: (not any(m["callee"].startswith("CSprite") for m in files[f]), f))
    with open(os.path.join(PLAN, "calls.txt"), "w", newline="\n") as f:
        f.write("\n".join(order) + "\n")
    with zipfile.ZipFile(os.path.join(PLAN, "calls.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        scenarios = {r.split("_seed")[0][1:]: s for r, s in cov["runs"].items()}
        z.writestr("coverage_map.json", json.dumps({"runs": scenarios, "files": cover}))
        for f in order:
            z.writestr("mutants_%s.json" % os.path.basename(f), json.dumps(files[f]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
