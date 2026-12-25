#!/usr/bin/env python
"""Checks runs that were added to scenarios.txt, and measures what they execute.

    python tools/replay_harness/new_runs.py --cov-dir F:/gta3/harness_out/cov-2026-12-23 [--jitter 3]

For every run (seeds 1 to 3 of each scenario, and the "# seed N: scenarios" lines,
but not the "# leave out:" ones) without a
profile in --cov-dir: records its trace with the campaign's baseline build, checks that every
scenario modifier worked, repeats it with jitter, and only if the trace is identical runs the
coverage build (coverage_build.sh, made from unrefactored code) for its profile. Existing
runs and baselines are not touched. Then build the map: tools/refactoring/covmap.py build.
"""

import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "refactoring"))
import gate  # noqa: E402
import hashlib  # noqa: E402
import machine  # noqa: E402

COV_EXE = os.path.join(machine.REPO, "bin", "coverage", "re3.exe")


def wanted():
    """{run: scenario}, and the scenarios in order."""
    lines = [l.strip() for l in open(os.path.join(HERE, "scenarios.txt"), encoding="utf-8")]
    scenarios = [l for l in lines if l and not l.startswith("#")]
    runs = {"s%d_seed%d" % (k + 1, s): sc for k, sc in enumerate(scenarios) for s in (1, 2, 3)}
    for l in lines:
        m = re.match(r"# seed (\d+): ([\d ]+)$", l)
        for k in m.group(2).split() if m else []:
            runs["s%s_seed%s" % (k, m.group(1))] = scenarios[int(k) - 1]
        m = re.match(r"# leave out: (.+)$", l)
        for run in m.group(1).split() if m else []:
            runs.pop(run)
    return runs, scenarios


def play(exe, run, scenario, trace, more=(), profile=None):
    _, seed = gate.parse(run)
    if os.path.exists(trace):
        os.remove(trace)
    env = dict(gate.GAME_ENV, LLVM_PROFILE_FILE=profile) if profile else gate.GAME_ENV
    for attempt in range(3):  # about 2 in 100 starts fail without a trace
        with gate.Slot() as k:
            name = "re3_new_slot%d.exe" % k
            shutil.copyfile(exe, os.path.join(machine.GAME_DIR, name))
            user = "harness_userfiles/gate_slot%d" % k
            shutil.rmtree(os.path.join(machine.GAME_DIR, user), ignore_errors=True)
            os.makedirs(os.path.join(machine.GAME_DIR, user), exist_ok=True)
            gate.gamefiles.check(machine.GAME_DIR)
            subprocess.run([os.path.join(machine.GAME_DIR, name), "-harness", "-harness-seed=%d" % seed,
                            "-harness-frames=%d" % gate.FRAMES, "-harness-trace=" + trace,
                            "-harness-userfiles=" + user, "-harness-scenario=" + scenario] + list(more),
                           cwd=machine.GAME_DIR, env=env, timeout=600, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            gate.gamefiles.check(machine.GAME_DIR)
        if os.path.exists(trace):
            return gate.outcome(trace)
    return "no trace"


def check(job):
    run, scenario, a = job
    key = "%s_%s_f%d.csv" % (run, hashlib.sha1(scenario.encode()).hexdigest()[:8], gate.FRAMES)
    base = os.path.join(gate.BASE_DIR, key)
    tmp = os.path.join(a.cov_dir, "new_" + run)
    r = play(gate.BASE_EXE, run, scenario, tmp + ".csv")
    if r != "same":
        return run, "the baseline does not finish it: " + r
    notes = [l.strip() for l in open(tmp + ".csv", errors="replace") if l.startswith("# scenario")]
    bad = [l for l in notes if l.endswith("FAILED")]
    if bad or not notes:
        return run, "not started correctly: %s" % (bad or "no scenario lines")
    r = play(gate.BASE_EXE, run, scenario, tmp + "_jitter.csv", ["-harness-jitter=%d" % a.jitter, "-harness-expect=" + tmp + ".csv"])
    if r != "same":
        return run, "not repeatable: " + r
    if not os.path.exists(base):
        shutil.copyfile(tmp + ".csv", base)
        shutil.copyfile(tmp + ".csv" + gate.DRAWS, base + gate.DRAWS)
    raw = os.path.join(a.cov_dir, "run_" + run)
    r = play(COV_EXE, run, scenario, raw + ".csv", profile=raw + ".tmp")
    if r != "same" or not os.path.exists(raw + ".tmp"):
        return run, "the coverage build does not finish it: " + r
    os.replace(raw + ".tmp", raw + ".profraw")
    return run, "ok; " + notes[-1][2:]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--cov-dir", required=True)
    p.add_argument("--jitter", type=int, default=3)
    a = p.parse_args()
    a.cov_dir = a.cov_dir.replace("\\", "/")
    runs, scenarios = wanted()
    new = [r for r in runs if not os.path.exists(os.path.join(a.cov_dir, "run_%s.profraw" % r))]
    print("%d runs wanted, %d new" % (len(runs), len(new)))
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(machine.GAMES) as pool:
        for run, result in pool.map(check, [(r, runs[r], a) for r in new]):
            print("%-12s %s" % (run, result))
            sys.stdout.flush()
            failed += not result.startswith("ok")
    with open(os.path.join(a.cov_dir, "scenarios.list"), "w", newline="\n") as f:
        f.write("\n".join(scenarios) + "\n")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
