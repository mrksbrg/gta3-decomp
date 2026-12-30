#!/usr/bin/env python
"""The campaign's task list: one task per file below Code Health 10.

    python tools/refactoring/backlog.py show G004      # smells and replay protection, as of now
    python tools/refactoring/backlog.py status         # progress per phase and lane
    python tools/refactoring/backlog.py deal win win2 lap1 mac   # share out the open files
    python tools/refactoring/backlog.py create         # founding only: writes backlog.csv

backlog.csv holds only what does not change while working (task, owner, phase, baseline),
so two lanes never edit the same line. The current score is always measured.
"""

import argparse
import collections
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import machine  # noqa: E402

CSV = os.path.join(machine.REPO, "docs", "refactoring", "backlog.csv")
BASELINE = os.path.join(machine.REPO, "tools", "codehealth", "results", "2026-12-11")
FIELDS = ["task", "file", "owner", "phase", "baseline", "loc", "line_coverage"]
PHASES = {"1": "pilot", "2": "60% or more replayed", "3": "30-60% replayed", "4": "under 30%: scenarios first",
          "5": "not in the replay build", "-": "no machine compiles it"}

PILOT = ["src/renderer/Sprite.cpp", "src/control/TrafficLights.cpp", "src/renderer/Coronas.cpp"]
# compile only for a console or with another RenderWare, so no compiler here notices a mistake in them
NOBODY = {"src/core/skyfs.c",
          "src/rw/TexturePools.cpp", "src/rw/MemoryHeap.cpp", "src/rw/RwPS2AlphaTest.cpp", "src/rw/RwMatFX.cpp"}
# not in the played build, but they compile with PS2_MENU turned on
PS2_MENU = {"src/core/Frontend_PS2.cpp", "src/core/FrontendTriggers.h", "src/save/MemoryCard.cpp"}
WIN_ONLY = {"src/skel/win/win.cpp", "src/audio/sampman_miles.cpp", "src/core/CdStream_win.cpp"}
MAC_ONLY = {"src/skel/glfw/glfw.cpp", "src/extras/custompipes_gl.cpp", "src/core/CdStream_posix.cpp"}
WIN_DIRS = {"core", "control", "peds", "entities"}


def owner(f):
    if f in NOBODY:
        return "none"
    if f in WIN_ONLY or f in PILOT or f in PS2_MENU:
        return "win"
    if f in MAC_ONLY:
        return "mac"
    return "win" if f.split("/")[1] in WIN_DIRS else "mac"


def create():
    if os.path.exists(CSV):
        raise SystemExit("backlog.csv exists; it is written once. Edit the owner column to move a file.")
    cov = {r["file"]: float(r["line_cov"]) for r in csv.DictReader(open(os.path.join(BASELINE, "ch_vs_cov.csv")))}
    rows = []
    for r in csv.DictReader(open(os.path.join(BASELINE, "scores.csv"))):
        if not r["score"] or float(r["score"]) >= 10:
            continue
        f, c = r["file"], cov.get(r["file"])
        phase = "-" if owner(f) == "none" else "1" if f in PILOT else "5" if c is None else \
            "2" if c >= .6 else "3" if c >= .3 else "4"
        rows.append([f, owner(f), phase, "%.2f" % float(r["score"]), r["loc"], "" if c is None else "%.2f" % c])
    rows.sort(key=lambda r: (r[2].replace("-", "9"), PILOT.index(r[0]) if r[0] in PILOT else 0, float(r[3]), r[0]))
    with open(CSV, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(FIELDS)
        w.writerows([["G%03d" % i] + r for i, r in enumerate(rows, 1)])
    print("%d tasks" % len(rows))


def load():
    with open(CSV, encoding="utf-8") as f:
        return list(csv.DictReader(f))


def with_splits(tasks):
    """The tasks and one more for every file that Recipe S split off (splits.csv): G005a, G005b,
    with the owner, phase and baseline of the original, which hands over its lines. They are
    worked out every time, so that no lane has to write into backlog.csv. A split-off file with a
    row of its own (G014c) has the owner in that row; the row counts where the file exists, and files
    split off from it later get its owner."""
    import splits
    own_row = [t for t in tasks if t["task"][-1].isalpha()]
    tasks = [t for t in tasks if t not in own_row]
    of, out, used = {t["file"]: t for t in tasks}, [], {t["task"] for t in own_row}
    extra = collections.defaultdict(list)
    for t in own_row:
        if os.path.exists(os.path.join(machine.REPO, t["file"])):
            extra[next(f for f in of if of[f]["task"] == re.sub("[a-z]+$", "", t["task"]))].append(t)
        of[t["file"]] = t
    rows = splits.load()
    for new in rows:
        t, path = of.get(splits.root(new, rows=rows)), os.path.join(machine.REPO, new)
        if not t or new in of or not os.path.exists(path):
            continue
        with open(path, "rb") as f:
            loc = sum(1 for _ in f)
        letters = [chr(97 + k) for k in range(26)]
        name = next(n for n in (t["task"] + k for k in letters + [a + b for a in letters for b in letters]) if n not in used)
        used.add(name)
        extra[t["file"]].append(dict(t, task=name, file=new, loc=str(loc), owner=of[splits.nearest(new, of)]["owner"]))
    for t in tasks:
        moved = sum(int(e["loc"]) for e in extra[t["file"]])
        out += [dict(t, loc=str(max(1, int(t["loc"]) - moved)))] + sorted(extra[t["file"]], key=lambda e: (len(e["task"]), e["task"]))
    return out


def deal(lanes, phases):
    """Gives every lane about the same number of lines, in each phase, so that all lanes can
    work on the same phase at once. A file with commits since the base keeps its owner.
    Lanes named mac* get what only the Mac compiles, the others what only Windows does."""
    import guard
    with open(os.path.join(os.path.dirname(CSV), "BASE")) as f:
        base = f.read().split()[0]
    begun = set((guard.git("diff", "--name-only", base, "HEAD", "--", "src") or "").split())
    rows, load_of = load(), collections.Counter()
    for ph in phases:
        for t in sorted((r for r in rows if r["phase"] == ph and r["owner"] != "none"), key=lambda r: -int(r["loc"])):
            able = [l for l in lanes if not (t["file"] in MAC_ONLY and not l.startswith("mac"))
                    and not (t["file"] in WIN_ONLY and l.startswith("mac"))]
            if t["file"] not in begun and able:
                t["owner"] = min(able, key=lambda l: (load_of[(ph, l)], load_of[l], lanes.index(l)))
            load_of[(ph, t["owner"])] += int(t["loc"])
            load_of[t["owner"]] += int(t["loc"])
    with open(CSV, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, FIELDS, lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
    for l in lanes:
        print("%-6s %6d lines  %s" % (l, load_of[l], "  ".join("phase %s: %d" % (p, load_of[(p, l)]) for p in phases)))


def show(key):
    import covmap
    from score import Scorer, fmt
    t = next((r for r in with_splits(load()) if key in (r["task"], r["file"])), None)
    if not t:
        raise SystemExit("no such task: " + key)
    s = Scorer()
    try:
        now, smells = s.score_file(t["file"]), s.review(t["file"])
    finally:
        s.close()
    print("%(task)s %(file)s  owner %(owner)s, phase %(phase)s, baseline %(baseline)s" % t + ", now " + fmt(now))
    fns = collections.defaultdict(list)
    for smell, fn, details, line in smells:
        fns[fn.split(":%d" % line)[0]].append("%s (%s)" % (smell, details) if details else smell)
    cov = covmap.load()
    for fn, what in sorted(fns.items(), key=lambda x: -len(x[1])):
        prot = ""
        if fn != "(file)":
            _, hit, total = covmap.pick_runs(covmap.entries(cov, t["file"], {fn}).values())
            prot = "  [replay %d/%d regions]" % (hit, total) if total else "  [not in the coverage map]"
        count = collections.Counter(what)
        print("  %s%s\n      %s" % (fn, prot, "; ".join(w + (" x%d" % n if n > 1 else "") for w, n in count.items())))


def status():
    from score import Scorer
    s, g = Scorer(), collections.defaultdict(lambda: [0, 0, 0, 0.0, 0.0])
    try:
        for t in with_splits(load()):
            now = s.score_file(t["file"]) if os.path.exists(os.path.join(machine.REPO, t["file"])) else None
            e = g[(t["phase"], t["owner"])]
            loc = int(t["loc"])
            e[0] += 1
            e[1] += (now or 0) >= 10
            e[2] += loc
            e[3] += loc * float(t["baseline"])
            e[4] += loc * (now or 0)
    finally:
        s.close()
    print("%-34s %-5s %6s %6s %8s %9s %6s" % ("phase", "owner", "files", "at 10", "lines", "baseline", "now"))
    for (ph, ow), (n, ten, loc, b, c) in sorted(g.items(), key=lambda x: x[0][0].replace("-", "9")):
        print("%-34s %-5s %6d %6d %8d %9.2f %6.2f" % ("%s %s" % (ph, PHASES[ph]), ow, n, ten, loc, b / loc, c / loc))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("cmd", choices=["show", "status", "create", "deal"])
    p.add_argument("key", nargs="*", help="show: a task or file; deal: the lanes")
    p.add_argument("--phases", default="2345", help="deal: phases to share out")
    a = p.parse_args()
    if a.cmd == "show":
        show(a.key[0] if a.key else "")
    elif a.cmd == "deal":
        deal(a.key, a.phases)
    else:
        {"create": create, "status": status}[a.cmd]()


if __name__ == "__main__":
    main()
