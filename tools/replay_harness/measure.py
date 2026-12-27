#!/usr/bin/env python
"""Measures what the harness runs execute in a newer version of the game (Windows).

    python tools/replay_harness/measure.py COMMIT --worktree FOLDER --out FOLDER [--built]

Builds COMMIT with coverage in the worktree, with the harness of campaign/win-01, plays every run
of the coverage map and writes covmap-newer, covregions-newer and covbranches-newer.json.gz in docs/refactoring.
replayed.py starts from them for every version that contains COMMIT, instead of following each line
from the first map (tested.SOURCE) through all commits since. The first map stays: the choice of
runs, the mutation tests and older versions go by it.

Runs already in --out are not played again. `--built`: the worktree holds the coverage build.
"""

import argparse
import concurrent.futures
import gzip
import hashlib
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "..", "refactoring")]
import covmap  # noqa: E402
import gate  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import new_runs  # noqa: E402
import replayed  # noqa: E402
import ways  # noqa: E402


def build(worktree, commit):
    gate.prepare_worktree(worktree, commit)
    gate.newest_harness(worktree)
    subprocess.run(["git", "checkout", "--quiet", gate.SHARED, "--", "tools"], cwd=worktree, check=True)
    subprocess.run([os.path.join(worktree, "premake5.exe"), "vs2019", "--with-librw"], cwd=worktree, check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["sh", "tools/replay_harness/coverage_build.sh"], cwd=worktree, check=True, stdout=subprocess.DEVNULL)


def play(job):
    exe, run, scenario, out = job
    raw = os.path.join(out, "run_%s" % run)
    if not os.path.exists(raw + ".profraw"):
        r = new_runs.play(exe, run, scenario, raw + ".csv", profile=raw + ".tmp")
        if r != "same" or not os.path.exists(raw + ".tmp"):
            return run, r
        os.replace(raw + ".tmp", raw + ".profraw")
    return run, "ok"


def rows(path):
    with open(path, errors="replace") as f:
        return [l.strip().split(",") for l in f if not l.startswith("#")]


def same_game(a, b):
    """The same game in every frame, though another number of 2D things may be drawn: replayed.DRAWN."""
    if a[0] != b[0] or len(a) != len(b):
        return False
    keep = [i for i, c in enumerate(a[0]) if c not in ("draw2d", "n_draw2d")]
    return all([x[i] for i in keep] == [y[i] for i in keep] for x, y in zip(a, b))


def same_play(a, b):
    """Two traces with the same game, frame by frame. The hash of the 2D draws may differ, but not
    their number: clang rounds some coordinates otherwise, in the original just the same."""
    if a[0] != b[0] or len(a) != len(b):
        return False
    k = a[0].index("draw2d")
    return all(x[:k] + x[k + 1:] == y[:k] + y[k + 1:] for x, y in zip(a, b))


def otherwise(runs, out):
    """The runs that this build, made with clang, does not play as the baseline does, and those where only the 2D
    drawing differs."""
    base = {r: os.path.join(gate.BASE_DIR, "%s_%s_f%d.csv" % (r, hashlib.sha1(s.encode()).hexdigest()[:8], gate.FRAMES)) for r, s in runs.items()}
    odd = [(r, rows(os.path.join(out, "run_%s.csv" % r)), rows(base[r])) for r in sorted(runs)]
    odd = [(r, same_game(a, b)) for r, a, b in odd if not same_play(a, b)]
    return [r for r, same in odd if not same], [r for r, same in odd if same]


def export(job):
    run, exe, out, worktree = job
    covmap.REPO = worktree  # the paths in the profile
    covmap.export_run((os.path.join(out, "run_%s.profraw" % run), exe, os.path.join(out, run + ".json")))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("commit")
    p.add_argument("--worktree", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--built", action="store_true")
    p.add_argument("--patched", action="append", default=[], metavar="FILE", help="changed in the worktree on purpose, line for line, "
                   "for example to set a variable that clang takes the liberty with")
    a = p.parse_args()
    commit, out, worktree = guard.git("rev-parse", a.commit).strip(), os.path.abspath(a.out).replace("\\", "/"), os.path.abspath(a.worktree)
    os.makedirs(out, exist_ok=True)
    if not a.built:
        build(worktree, commit)
    names = subprocess.check_output(["git", "diff", "--name-only", commit, "--", "src"], cwd=worktree, universal_newlines=True).split()
    if [f for f in names if not gate.is_harness(f) and f not in a.patched]:
        raise SystemExit("the worktree is not at %s: %s" % (commit[:10], names))
    for f in a.patched:
        if len(replayed.show(commit, f).split("\n")) != len(open(os.path.join(worktree, f), encoding="utf-8", errors="replace").read().split("\n")):
            raise SystemExit("the patch of %s moves lines" % f)
    exe, runs = os.path.join(worktree, "bin", "coverage", "re3.exe"), covmap.load()["runs"]
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(machine.GAMES) as pool:
        for run, r in pool.map(play, [(exe, r, runs[r], out) for r in sorted(runs, key=gate.parse)]):
            if r != "ok":
                print("%s: %s" % (run, r), flush=True)
                bad += 1
    if bad:
        return 1
    print("all %d runs played" % len(runs), flush=True)
    with concurrent.futures.ProcessPoolExecutor(6) as pool:
        list(pool.map(export, [(r, exe, out, worktree) for r in runs]))
    odd, drawn = otherwise(runs, out)
    print("%d runs play otherwise than the baseline, so they prove nothing: %s" % (len(odd), " ".join(odd)))
    print("%d runs only draw otherwise, so they count for the logic only: %s" % (len(drawn), " ".join(drawn)))
    files = {}
    for run in runs:
        for path, functions in json.load(open(os.path.join(out, run + ".json"))).items():
            for name, (n, mask) in functions.items():
                e = files.setdefault(path, {}).setdefault(name, {"regions": n, "runs": {}})
                if mask != "0":
                    e["runs"][run] = mask
    regions = json.load(open(os.path.join(out, "regions.json")))
    went = {}
    for run in runs:
        for path, functions in json.load(open(covmap.ways_of(os.path.join(out, run + ".json")))).items():
            if gate.is_harness(path):
                continue
            for name, (places, mask) in functions.items():
                e = went.setdefault(path, {}).setdefault(name, [places, {}])
                if e[0] != places:
                    raise SystemExit("%s: other conditions in %s of %s" % (run, name, path))
                if mask != "0":
                    e[1][run] = mask
    if json.load(gzip.open(replayed.NEWER[0], "rt", encoding="utf-8"))["commit"] != commit:  # branches without this commit go on with the map there was
        for old, kept in zip((ways.FILE,) + replayed.NEWER, (ways.BEFORE,) + replayed.BEFORE):
            os.replace(old, kept)
    for path, data in ((ways.FILE, {"commit": commit, "files": went}),
                       (replayed.NEWER[0], {"commit": commit, "patched": a.patched, "otherwise": odd, "drawn": drawn, "runs": runs, "files": files}), (replayed.NEWER[1], {"commit": commit, "files": regions})):
        with open(path, "wb") as fh:
            fh.write(gzip.compress(json.dumps(data, sort_keys=True, separators=(",", ":")).encode(), 9))
    print("%d files, %d functions, %d executed" % (len(files), sum(map(len, files.values())), sum(bool(e["runs"]) for f in files.values() for e in f.values())))
    return 0


if __name__ == "__main__":
    sys.exit(main())
