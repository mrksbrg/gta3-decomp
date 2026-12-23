#!/usr/bin/env python
"""One command for a long mutation run from a prepared plan, on any Windows machine.

    python tools/mutation/night.py lap1 --minutes 10     # trial: how fast is this machine?
    python tools/mutation/night.py lap1                  # until its list is done
    python tools/mutation/night.py all                   # one machine does every list

The plan (tools/mutation/plans/<date>/) has one file list per machine, in order of
priority, and prepared.zip: which harness runs execute which line, and every mutant. They
were made from the game code of commit SOURCE, so LLVM is not needed here.

Two lists are retests, with their own .zip and .ids. `cam`: the mutants of Cam.cpp that
survived or were not reached before and that the runs added on 2026-12-23 reach (only those
runs). `hangs`: the kills that rest on one single hang or early end, which the unmutated game
can also do. --collect adds the files' earlier results, so that they stay complete.

The run works in its own copy next to this one (<repo>-mutation, a git worktree at the
commit checked out here, or at campaign/win-01 if src/ is refactored here), so refactoring in this copy can go
on. Stopping it (Ctrl+C) loses at most the mutants being tested: the same command goes on
where it stopped. Each file is finished before the next is begun. The runner stops itself
when the unmutated source no longer builds or no game starts.

Results: <repo>-mutation/build/mutation/<date>-<list>/results_lane*.jsonl and report.md.
"""

import argparse
import collections
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "refactoring"))
import gate  # noqa: E402
import machine  # noqa: E402

DATE = "2026-12-23"
SOURCE = "c00f8a95"
PLAN = os.path.join(HERE, "plans", DATE)


def prepared_zip(name):
    own = os.path.join(PLAN, name + ".zip")
    return own if os.path.exists(own) else os.path.join(PLAN, "prepared.zip")


def only_ids(name):
    """The mutants of a retest list, or None for all."""
    path = os.path.join(PLAN, name + ".ids")
    return set(open(path).read().split()) if os.path.exists(path) else None


def git(*args, cwd=machine.REPO):
    return subprocess.run(["git"] + list(args), cwd=cwd, stdout=subprocess.PIPE, universal_newlines=True)


def rows(out):
    """The results so far, without mutants that no run reaches (they take no time)."""
    names = [n for n in sorted(os.listdir(out)) if re.match(r"results_lane\d+\.jsonl$", n)] if os.path.isdir(out) else []
    result = []
    for n in names:
        with open(os.path.join(out, n)) as f:
            result += [r for r in map(json.loads, f) if r["status"] != "no_coverage"]
    return result


def progress(out, name, lanes):
    done, total = rows(out), 0
    files, ids = open(os.path.join(PLAN, name + ".txt")).read().split(), only_ids(name)
    with zipfile.ZipFile(prepared_zip(name)) as z:
        cover = json.loads(z.read("coverage_map.json").decode())["files"]
        for f in files:
            mutants = json.loads(z.read("mutants_%s.json" % os.path.basename(f)).decode())
            total += sum(1 for m in mutants if cover[f].get(str(m["line"])) and (ids is None or m["id"] in ids))
    print("%d of %d mutants tested" % (len(done), total))
    if done:
        speed = lanes * 3600 / (sum(r["seconds"] for r in done) / len(done))
        print("speed with %d lanes: about %.0f mutants an hour (desktop: 657), %.1f h for the rest"
              % (lanes, speed, (total - len(done)) / speed))


def earlier_results():
    """The newest recorded results of every file, as lines."""
    found = {}
    for path in sorted(glob.glob(os.path.join(HERE, "results", "*", "results.jsonl")), key=os.path.dirname):
        here = collections.defaultdict(list)
        with open(path) as f:
            for l in f:
                here[json.loads(l)["file"]].append(l)
        found.update(here)
    return [l for ls in found.values() for l in ls]


def with_earlier(lines, earlier, files):
    """The results of a retest, and before them those of its files that it did not repeat."""
    again = {json.loads(l)["id"] for l in lines}
    old = [l.strip() for l in earlier if l.strip()]
    return [l for l in old if json.loads(l)["file"] in files and json.loads(l)["id"] not in again] + lines


def collect(out, name):
    """Copies the results to tools/mutation/results/ of this copy, ready to commit."""
    dest = os.path.join(HERE, "results", "%s-%s" % (DATE, name))
    os.makedirs(dest, exist_ok=True)
    lines = []
    for n in sorted(os.listdir(out)):
        if re.match(r"results_lane\d+\.jsonl$", n):
            lines += open(os.path.join(out, n)).read().splitlines()
    if only_ids(name) is not None:
        lines = with_earlier(lines, earlier_results(), open(os.path.join(PLAN, name + ".txt")).read().split())
    with open(os.path.join(dest, "results.jsonl"), "w", newline="\n") as f:
        f.write("".join(l + "\n" for l in lines))
    for n in ("report.md", "baseline_drift.json"):
        if os.path.exists(os.path.join(out, n)):
            shutil.copyfile(os.path.join(out, n), os.path.join(dest, n))
    print("copied to " + dest)


def check_positions(tree, prepared, files):
    """Mutants are byte offsets: with other line endings every one would hit the wrong text."""
    for f in files:
        with open(os.path.join(tree, f), "rb") as h:
            data = h.read()
        with open(os.path.join(prepared, "mutants_%s.json" % os.path.basename(f))) as h:
            for m in json.load(h):
                if data[m["offset"]:m["offset"] + m["length"]] != m["original"].encode("latin-1"):
                    raise SystemExit("%s: mutant %s is not at its place. The lists need CRLF line endings "
                                     "(git config core.autocrlf true, then check out again)" % (f, m["id"]))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("list", choices=sorted(n[:-4] for n in os.listdir(PLAN) if n.endswith(".txt")))
    p.add_argument("--minutes", type=float, default=0, help="stop after this time (0 = when the list is done)")
    p.add_argument("--lanes", type=int, default=machine.GAMES, help="builds and games at once (default: parallel_games)")
    p.add_argument("--prepare-only", action="store_true", help="make the copy and check it, start nothing")
    p.add_argument("--status", action="store_true", help="progress and speed, also while it runs")
    p.add_argument("--collect", action="store_true", help="copy the results to tools/mutation/results/")
    a = p.parse_args()

    tree = machine.REPO + "-mutation"
    out = os.path.join(tree, "build", "mutation", "%s-%s" % (DATE, a.list))
    if a.status or a.collect:
        if a.collect:
            collect(out, a.list)
        progress(out, a.list, a.lanes)
        return 0
    # a lane branch has refactored files already, and campaign/win-01 will: then a copy made
    # before stays as it is. Until then it gets the newest tools; its results and src/ stay.
    own = [git("rev-parse", "HEAD", cwd=tree).stdout.strip()] if os.path.exists(tree) else []
    for commit in ["HEAD", "origin/campaign/win-01"] + own:
        if git("diff", "--quiet", SOURCE, commit, "--", "src").returncode == 0:
            break
    else:
        raise SystemExit("neither HEAD nor origin/campaign/win-01 (git fetch origin) has the src/ of %s" % SOURCE)
    commit = git("rev-parse", commit).stdout.strip()
    gate.prepare_worktree(tree, commit)
    if git("status", "--porcelain", "--", "src", "tools", cwd=tree).stdout.strip():
        raise SystemExit("%s has changes in src/ or tools/" % tree)
    prepared = os.path.join(tree, "build", "mutation", DATE + ("-prepared" if only_ids(a.list) is None else "-" + a.list + "-prepared"))
    with zipfile.ZipFile(prepared_zip(a.list)) as z:
        z.extractall(prepared)
    files = open(os.path.join(PLAN, a.list + ".txt")).read().split()
    check_positions(tree, prepared, files)
    ok, errors, _ = machine.build(tree, regenerate=True)
    if not ok:
        raise SystemExit("the build failed: %s" % errors[:3])
    print("%s: %d files, %d lanes, results in %s" % (a.list, len(files), a.lanes, out))
    if a.prepare_only:
        return 0
    cmd = [sys.executable, "-u", os.path.join(tree, "tools", "mutation", "run.py"), "--game-dir", machine.GAME_DIR,
           "--prepared", prepared, "--sample", "0", "--file-by-file", "--lanes", str(max(a.lanes, 2)),
           "--hours", str(a.minutes / 60), "--out", out]
    if only_ids(a.list) is not None:
        cmd += ["--only-ids", os.path.join(PLAN, a.list + ".ids")]
    cmd += ["--files"] + files
    rc = subprocess.run(cmd, cwd=tree).returncode
    print("exit code %d" % rc)
    progress(out, a.list, a.lanes)
    return rc


if __name__ == "__main__":
    sys.exit(main())
