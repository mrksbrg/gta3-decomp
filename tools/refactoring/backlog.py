#!/usr/bin/env python
"""The campaign's task list: one task per file below Code Health 10.

    python tools/refactoring/backlog.py show G004      # smells and replay protection, as of now
    python tools/refactoring/backlog.py status         # progress per phase and machine
    python tools/refactoring/backlog.py create         # founding only: writes backlog.csv

backlog.csv holds only what does not change while working (task, owner, phase, baseline),
so two machines never edit the same line. The current score is always measured.
"""

import argparse
import collections
import csv
import os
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
# excluded by the preprocessor in every configuration either machine can build
NOBODY = {"src/core/Frontend_PS2.cpp", "src/core/FrontendTriggers.h", "src/save/MemoryCard.cpp", "src/core/skyfs.c",
          "src/rw/TexturePools.cpp", "src/rw/MemoryHeap.cpp", "src/rw/RwPS2AlphaTest.cpp", "src/rw/RwMatFX.cpp"}
WIN_ONLY = {"src/skel/win/win.cpp", "src/audio/sampman_miles.cpp", "src/core/CdStream_win.cpp"}
MAC_ONLY = {"src/skel/glfw/glfw.cpp", "src/extras/custompipes_gl.cpp", "src/core/CdStream_posix.cpp"}
WIN_DIRS = {"core", "control", "peds", "entities"}


def owner(f):
    if f in NOBODY:
        return "none"
    if f in WIN_ONLY or f in PILOT:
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


def show(key):
    import covmap
    from score import Scorer, fmt
    t = next((r for r in load() if key in (r["task"], r["file"])), None)
    if not t:
        raise SystemExit("no such task: " + key)
    s = Scorer()
    try:
        now, smells = s.score_path(os.path.join(machine.REPO, t["file"])), s.review(t["file"])
    finally:
        s.close()
    print("%(task)s %(file)s  owner %(owner)s, phase %(phase)s, baseline %(baseline)s" % t + ", now " + fmt(now))
    fns = collections.defaultdict(list)
    for smell, fn, details, line in smells:
        fns[fn.split(":%d" % line)[0]].append("%s (%s)" % (smell, details) if details else smell)
    have = os.path.exists(covmap.MAP)
    cov = covmap.load() if have else None
    for fn, what in sorted(fns.items(), key=lambda x: -len(x[1])):
        prot = ""
        if have and fn != "(file)":
            _, hit, total = covmap.pick_runs(covmap.entries(cov, t["file"], {fn}).values())
            prot = "  [replay %d/%d regions]" % (hit, total) if total else "  [not in the coverage map]"
        count = collections.Counter(what)
        print("  %s%s\n      %s" % (fn, prot, "; ".join(w + (" x%d" % n if n > 1 else "") for w, n in count.items())))


def status():
    from score import Scorer
    s, g = Scorer(), collections.defaultdict(lambda: [0, 0, 0, 0.0, 0.0])
    try:
        for t in load():
            path = os.path.join(machine.REPO, t["file"])
            now = s.score_path(path) if os.path.exists(path) else None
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
    p.add_argument("cmd", choices=["show", "status", "create"])
    p.add_argument("key", nargs="?")
    a = p.parse_args()
    create() if a.cmd == "create" else status() if a.cmd == "status" else show(a.key or "")


if __name__ == "__main__":
    main()
