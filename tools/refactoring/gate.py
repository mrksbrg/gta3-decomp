#!/usr/bin/env python
"""Fast replay check: only the harness runs that execute the changed functions.

    python tools/refactoring/gate.py init                    # once: store the baseline build
    python tools/refactoring/gate.py step                    # working tree vs the baseline
    python tools/refactoring/gate.py range BASE..TIP         # commits made without a replay (on a lane that cannot replay)
    python tools/refactoring/gate.py combine BRANCH...       # all lanes that wait, merged and replayed together
    python tools/refactoring/gate.py pending [TIP]           # commits that still wait for their replay
    python tools/refactoring/gate.py plan src/renderer/Sprite.cpp   # which runs, without playing

Every check compares with ONE fixed baseline, the build of the campaign's first commit, so
small differences cannot add up over thousands of steps. Baseline traces are recorded
when first needed and reused. A run stops at the first frame that differs
(-harness-expect).

A difference has to come back: confirm() repeats it 20 times on both builds. Do not compile or
test anything while games run. If a run differs, the baseline build itself is replayed first: when it no longer
reproduces its own trace, the environment drifted (seen on 2026-11-22), the trace is
recorded again and the candidate gets a second try. Only a difference from a
reproducible baseline is a failure.

Up to `parallel_games` (machine.py) instances run at once, counted over all sessions and
worktrees on the machine through lock files.

Results: PASS, FAIL, or UNPROTECTED when no harness run executes the changed code.
Exit code 0, 1, 3; 2 for a build or setup error.
"""

import argparse
import concurrent.futures
import csv
import datetime
import hashlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import callorder  # noqa: E402
import covmap  # noqa: E402
import cases  # noqa: E402
import cppscan  # noqa: E402
import dead  # noqa: E402
import drawn  # noqa: E402
import gamefiles  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import leftout  # noqa: E402
import machine  # noqa: E402
import members  # noqa: E402
import putback  # noqa: E402
import replayed  # noqa: E402
import series  # noqa: E402
import shared  # noqa: E402
import splits  # noqa: E402
import stacks  # noqa: E402
import trial  # noqa: E402
import tested  # noqa: E402
import unplayed  # noqa: E402
import unproven  # noqa: E402
import unset  # noqa: E402
import wrapped  # noqa: E402

FRAMES = 3000
REPEATS = 20  # of a difference, on both builds: see confirm()
ODD = os.path.join(machine.REPO, "docs", "refactoring", "odd-runs.csv")
BASE_DIR = os.path.join(machine.STATE, "baseline")
BASE_EXE = os.path.join(BASE_DIR, "re3_baseline.exe")
# what the original game wrote with -harness-state; on another drive, as the game's is nearly full
STATE_DIR = machine.setting("state_baseline_dir", "E:/gta3-state-baseline" if machine.REPLAYS_HERE and os.path.isdir("E:/") else BASE_DIR)
BASE_COMMIT = os.path.join(machine.REPO, "docs", "refactoring", "BASE")
# one file per lane, so that lanes never change the same lines
LOG = os.path.join(machine.REPO, "docs", "refactoring", "replay-log", machine.LANE + ".csv")
# must be set before the process starts: no sound device (see replay_harness/compare.py)
GAME_ENV = dict(os.environ, ALSOFT_DRIVERS="null")


# ---------------------------------------------------------------------------
# playing one run

class Slot:
    """One of the machine's game slots, held through a locked file. The lock goes away
    with the process, so a killed session never blocks the others."""

    def __enter__(self):
        import msvcrt
        folder = os.path.join(machine.STATE, "slots")
        os.makedirs(folder, exist_ok=True)
        while True:
            for k in range(machine.GAMES):
                fh = open(os.path.join(folder, "slot%d.lock" % k), "a+")
                try:
                    fh.seek(0)
                    msvcrt.locking(fh.fileno(), msvcrt.LK_NBLCK, 1)
                    self.fh, self.k = fh, k
                    return k
                except OSError:
                    fh.close()
            time.sleep(0.2)

    def __exit__(self, *exc):
        import msvcrt
        self.fh.seek(0)
        msvcrt.locking(self.fh.fileno(), msvcrt.LK_UNLCK, 1)
        self.fh.close()


def outcome(trace):
    """'same', 'diverged at frame N', 'crash' or 'incomplete'."""
    if not os.path.exists(trace):
        return "incomplete"
    with open(trace, errors="replace") as f:
        marks = [l.strip() for l in f if l.startswith("#")]
    for l in marks:
        if l.startswith("# diverged"):
            return l[2:]
    if any(l.startswith("# crash:") for l in marks):
        return "crash"
    return "same" if any(l.startswith("# end frames=") for l in marks) else "incomplete"


DRAWS = ".draws.csv"  # beside a trace: textures, render states and the vertices of 3D draws


def draws_differ(expect, trace):
    """Where the draws of two runs with equal traces part, or None. A build whose harness does not
    write them proves nothing about what is drawn, so it does not pass. A * in the expected file stands for anything: there the original
    game itself draws differently from run to run (see tools/replay_harness/draws_baseline.py)."""
    return beside_differ(expect + DRAWS, trace + DRAWS, "draws")


STATE_FILE = ".state.csv"  # beside a trace, with -harness-state: what no column of the trace holds


def state_differ(expect, trace):
    """The same for the third file (a hash for each kind of thing). Only rounds and steps compare it. The
    mutation tests do not, so that all their scores are measured alike."""
    return beside_differ(expect, trace + STATE_FILE, "state")


def beside_differ(expect, got, what):
    for path, who in ((expect, "the baseline has"), (got, "this build wrote")):
        if not os.path.exists(path):
            return "%s no %s file: the newest harness is needed (merge campaign/win-01)" % (who, what)
    with open(expect) as a, open(got) as b:
        old, new = a.read().split("\n"), b.read().split("\n")
    if old[0] != new[0]:
        return "%s otherwise: not the same columns, the newest harness is needed (merge campaign/win-01)" % what
    for x, y in zip(old, new):
        if x == y:
            continue
        names = [n for n, p, q in zip(old[0].split(","), x.split(","), y.split(",")) if p != q and p != "*"]
        if names:
            return "%s otherwise at frame %s (%s)" % (what, x.split(",")[0], ", ".join(names))
    return None if len(old) == len(new) else "%s otherwise: %d and %d frames" % (what, len(old) - 2, len(new) - 2)


def state_base(base):
    """The original's third file for the run with this trace, or None: a computer without them compares the rest."""
    path = os.path.join(STATE_DIR, os.path.basename(base) + STATE_FILE)
    return path if os.path.exists(path) else None


def without_state(runs):
    """The runs for which there is no third file of the original."""
    return [r for r, scenario in runs.items() if not state_base(base_of(r, scenario))]


def base_of(run, scenario):
    # the name holds the scenario text: editing scenarios.txt cannot reuse a wrong trace
    return os.path.join(BASE_DIR, "%s_%s_f%d.csv" % (run, hashlib.sha1(scenario.encode()).hexdigest()[:8], FRAMES))


def play(exe, scenario, seed, trace, expect=None, timeout=120, state=None):
    """One run. `state`: the original's third file to compare with, or "" to write one only. About 2 in 100 starts end before the game writes anything (cause unknown,
    seen 2026-12-23; the same run then works). That says nothing about the code, so it is
    tried again; a build that never starts still fails. The same goes for a run that hangs (it
    takes seconds otherwise): seen once, in one of 33 repeats of the same run."""
    for attempt in range(3):
        r = play_once(exe, scenario, seed, trace, expect, timeout, state is not None)
        if r != "timeout" and os.path.exists(trace):
            return expect and r == "same" and (draws_differ(expect, trace) or state and state_differ(state, trace)) or r
        with open(os.path.join(machine.STATE, "failed_starts.log"), "a") as f:
            f.write("%s seed %d of %s: %s\n" % (scenario, seed, exe, r))
        if r == "timeout":
            print("  not decided, repeated: %s seed %d hung (%s)" % (scenario, seed, os.path.basename(trace)))
    return "hangs" if r == "timeout" else "does not start (%s)" % r


def run_or_note_the_hang(cmd, timeout, trace):
    """The exit code, or None for a game that did not end: where it stood is then in the folder hangs, and it is ended"""
    game = subprocess.Popen(cmd, cwd=machine.GAME_DIR, env=GAME_ENV, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        return game.wait(timeout)
    except subprocess.TimeoutExpired:
        name = "%s-%s.txt" % (time.strftime("%Y%m%d-%H%M%S"), os.path.basename(trace))
        stacks.write(game.pid, os.path.join(machine.STATE, "hangs", name), "%s\n%s\n" % (" ".join(cmd), last_line(trace)))
        return None
    finally:
        if game.poll() is None:
            game.kill()
            game.wait()


def last_line(trace):
    try:
        with open(trace, "rb") as f:
            f.seek(max(0, os.path.getsize(trace) - 400))
            return "the trace ends with " + f.read().decode("ascii", "replace").strip().split("\n")[-1][:60]
    except OSError:
        return "no trace"


def play_once(exe, scenario, seed, trace, expect, timeout, state=False):
    for old in (trace, trace + DRAWS, trace + STATE_FILE):
        if os.path.exists(old):
            os.remove(old)
    with Slot() as k:
        # each slot has its own copy of the executable and its own, emptied, user files
        game_exe = os.path.join(machine.GAME_DIR, "re3_gate_slot%d.exe" % k)
        for attempt in range(20):
            try:
                shutil.copyfile(exe, game_exe)
                break
            except PermissionError:  # Windows lets go of an executable a moment after it ends
                time.sleep(0.25)
        user = "harness_userfiles/gate_slot%d" % k
        shutil.rmtree(os.path.join(machine.GAME_DIR, user), ignore_errors=True)
        os.makedirs(os.path.join(machine.GAME_DIR, user), exist_ok=True)
        cmd = [game_exe, "-harness", "-harness-seed=%d" % seed, "-harness-frames=%d" % FRAMES,
               "-harness-trace=" + trace, "-harness-userfiles=" + user]
        if scenario != "newgame":
            cmd.append("-harness-scenario=" + scenario)
        if expect:
            cmd.append("-harness-expect=" + expect)
        if state:
            cmd.append("-harness-state")
        gamefiles.check(machine.GAME_DIR)
        try:
            code = run_or_note_the_hang(cmd, timeout, trace)
            if code is None:
                return "timeout"
        finally:
            gamefiles.check(machine.GAME_DIR)
    return outcome(trace) if os.path.exists(trace) else "no trace, exit code %s" % code


def parse(run):
    k, seed = run.split("_seed")
    return int(k[1:]), int(seed)


DRIFTED = set()  # the runs of this process whose baseline the original build no longer plays
DRIFT_AT_MOST = 3  # on 2026-12-25 about 100 were recorded again with a wrong water file, and the round "passed"


def check_run(run, scenario, exe, out):
    """(run, 'ok' | 'FAIL ...' | 'ERROR ...', note)"""
    _, seed = parse(run)
    base = base_of(run, scenario)

    def record():
        tmp = "%s.%d.tmp" % (base, os.getpid())
        r = play(BASE_EXE, scenario, seed, tmp, state=state_base(base) and "")
        if r == "same":
            os.replace(tmp, base)
            if os.path.exists(tmp + DRAWS):
                os.replace(tmp + DRAWS, base + DRAWS)
            if state_base(base):
                shutil.move(tmp + STATE_FILE, state_base(base))
        return r
    if not os.path.exists(base):
        r = record()
        if r != "same":
            return run, "ERROR", "the baseline build does not finish this run: " + r
    trace = os.path.join(out, run + ".csv")
    r = play(exe, scenario, seed, trace, base, state=state_base(base))
    if r == "same":
        return run, "ok", ""
    again = play(BASE_EXE, scenario, seed, os.path.join(out, run + "_base.csv"), base, state=state_base(base))
    if again == "same":
        return run, "FAIL", r
    DRIFTED.add(run)
    if len(DRIFTED) > DRIFT_AT_MOST:
        return run, "ERROR", ("%d baselines had drifted (%s): something around the game has changed. Find out what before "
                              "any is recorded again" % (len(DRIFTED), again))
    shutil.copyfile(base, base + ".before")
    if record() != "same":
        return run, "ERROR", "the baseline build no longer finishes this run"
    second = play(exe, scenario, seed, trace, base, state=state_base(base))
    note = "baseline had drifted (%s), recorded again" % again
    return (run, "ok", note) if second == "same" else (run, "FAIL", second + "; " + note)


# ---------------------------------------------------------------------------
# choosing runs

def changed(base="HEAD", tip=None):
    """{file: (changed function names, changed outside functions)} for src/."""
    out = {}
    if tip:
        names = guard.git("diff", "--name-only", "--no-renames", base, tip, "--", "src").split("\n")
        files = sorted(n for n in names if n.endswith((".cpp", ".c", ".h")))
    else:
        files = guard.changed_files(base)
    for f in files:
        before, after = guard.before_after(f, base)
        if tip:
            after = guard.git("show", "%s:%s" % (tip, f)) or ""
        out[f] = cppscan.changed_functions(before, after)
    return out


def plan(changes, cov=None, at_most=8, tip=None):
    """Returns (runs, regions executed, regions, note). The files are read at `tip`."""
    cov = cov or covmap.load()
    known, notes, everywhere = {}, [], set()  # keyed, as a split finds a function in two files

    def add(rel, names=None):
        es = covmap.entries(cov, rel, names)
        known.update({(rel, k): e for k, e in es.items()})
        return es
    for f, (names, outside) in changes.items():
        rel = splits.root(f, tip)
        if rel != f:  # a file made by a split: its functions are in the map under the original
            splits.trace(f, tip)
            if not add(rel, set(names)):
                add(rel, splits.names(splits.text_of(f, tip)))
            notes.append("%s: split from %s" % (f, rel))
            continue
        if f not in cov["files"] and not f.endswith(".h"):
            splits.check_known(f, tested.SOURCE, tip)
            continue
        es = add(f, set(names))
        if (outside or not es) and f in cov["files"]:
            # declarations changed, or only functions the map does not know
            add(f)
            notes.append("%s: by file" % f)
        elif f.endswith(".h"):
            notes.append("%s: header, one seed of every scenario" % f)
            everywhere = {r for r in cov["runs"] if r.endswith("_seed1")}
    # in addition to a header's runs, not instead: the other files need their own seeds
    runs, hit, total = covmap.pick_runs(list(known.values()), at_most=at_most)
    return sorted(everywhere | set(runs), key=parse), hit, total, "; ".join(notes)


NIGHT = "GTA3_PAUSE_FOR_REPLAY"  # night.py of the mutation run that pauses while games are compared


def run_all(exe, runs, cov, tag="step", changes=("HEAD",)):
    """run_quietly(), with the mutation run paused if a round asks for it. After a run that differs
    the pause goes on, because a search follows; the round ends it."""
    night, start = os.environ.get(NIGHT), time.time()
    if night and subprocess.run([sys.executable, night, "--pause", "--for", str(os.getpid())], stdout=subprocess.DEVNULL).returncode:
        print("the mutation run is NOT quiet")
    res, played = None, time.time()
    try:
        res = run_quietly(exe, runs, cov, tag, changes)
    finally:
        if night:
            print("%d runs in %.0fs, after %.0fs until the mutation run was quiet" % (len(runs), time.time() - played, played - start), flush=True)
            if res is None or all(r[1] == "ok" for r in res):
                subprocess.run([sys.executable, night, "--resume"], stdout=subprocess.DEVNULL)
    return res


def run_quietly(exe, runs, cov, tag="step", changes=("HEAD",)):
    """Plays the runs. `changes`: the commits under test, for the record of odd runs."""
    machine.need_space()
    out = os.path.join(machine.REPO, "build", "gate_out", tag)
    os.makedirs(out, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(machine.GAMES) as pool:
        res = list(pool.map(lambda r: check_run(r, cov["runs"][r], exe, out), runs))
    differ = [r for r in res if r[1] == "FAIL"]
    if differ:  # one that comes back is enough to fail, so the first few decide
        checked = {}
        for r in differ[:3]:
            checked[r[0]] = confirm(exe, r, cov["runs"][r[0]], out, changes)
            if checked[r[0]][1] == "FAIL":
                break
        else:
            checked.update((r[0], confirm(exe, r, cov["runs"][r[0]], out, changes)) for r in differ[3:])
        res = [checked.get(r[0], r) for r in res]
    return res


def confirm(exe, result, scenario, out, changes):
    """Judges a run that differed once, when all others are done. A build that reads unset memory
    may differ in one run of many, so it is not enough that the next one is the same: both builds
    play it REPEATS times. Again on the changed build and never on the base: a failure. Never
    again: it passes, but is recorded in odd-runs.csv, and the next difference in the same
    scenario of the same changes is a failure. Three equal differences in a row need no more."""
    run, _, first = result
    scenario_no, seed = parse(run)
    base = base_of(run, scenario)

    def repeat(build, times, name):
        with concurrent.futures.ThreadPoolExecutor(machine.GAMES) as pool:
            return [r for r in pool.map(lambda i: play(build, scenario, seed, os.path.join(out, "%s_%s%d.csv" % (run, name, i)), base,
                                                       state=state_base(base)),
                                        range(times)) if r != "same"]
    again = repeat(exe, 3, "again")
    if again == [first] * 3:
        return run, "FAIL", first
    again += repeat(exe, REPEATS - 3, "again")
    on_base = repeat(BASE_EXE, REPEATS, "base")
    counts = "%s; again %d of %d, base %d of %d" % (first, len(again), REPEATS, len(on_base), REPEATS)
    if again and not on_base:
        return run, "FAIL", counts
    before = odd_before(scenario_no, changes)
    note_odd(scenario_no, seed, first, len(again), len(on_base), changes)
    if before and not on_base:
        return run, "FAIL", "%s; the second one in this scenario of these changes (%s)" % (counts, before)
    return run, "ok", "differed once: " + counts


def odd_before(scenario_no, changes):
    """The date and frame of an earlier odd run in this scenario that these changes contain."""
    if not os.path.exists(ODD):
        return None
    with open(ODD, newline="") as f:
        for r in csv.DictReader(f):
            if r["scenario"] == str(scenario_no) and any(
                    guard.git("merge-base", "--is-ancestor", old, new) is not None for old in r["changes"].split() for new in changes):
                return "%s, %s" % (r["date"], r["difference"])
    return None


def note_odd(scenario_no, seed, first, again, on_base, changes):
    new = not os.path.exists(ODD)
    os.makedirs(os.path.dirname(ODD), exist_ok=True)
    tips = [(guard.git("rev-parse", "--short=10", c) or c).strip() for c in changes]
    with open(ODD, "a", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        if new:
            w.writerow(["date", "scenario", "seed", "difference", "again", "again_base", "repeats", "changes"])
        w.writerow([datetime.date.today(), scenario_no, seed, first, again, on_base, REPEATS, " ".join(tips)])


def verdict(results):
    if not results:
        return "UNPROTECTED"
    kinds = {r[1] for r in results}
    return "ERROR" if "ERROR" in kinds else "FAIL" if "FAIL" in kinds else "PASS"


def need_replay():
    if not machine.CAN_REPLAY:
        raise RuntimeError("this machine cannot replay; commit with step.py, Windows replays later")
    if not os.path.exists(BASE_EXE):
        raise RuntimeError("no baseline build: run gate.py init on the campaign's base commit")


def step(exe, base="HEAD", at_most=8, must=()):
    """The per-step check of an already built executable. Returns (verdict, summary, results).
    `must`: lines (reach.py) of which every one has to be executed by a chosen run."""
    need_replay()
    cov = covmap.load()
    runs, hit, total, note = plan(changed(base), cov, at_most)
    if must:
        import reach
        runs = sorted(reach.enough(runs, must), key=parse)
    results = run_all(exe, runs, cov)
    v = verdict(results)
    summary = "%s, %d runs" % (v, len(runs)) + (", %d/%d regions" % (hit, total) if total else "")
    return v, summary + (" (%s)" % note if note else ""), results


# ---------------------------------------------------------------------------
# commits made on a machine that cannot replay

def range_check(spec, worktree):
    need_replay()
    # as commits: a name such as HEAD would mean another commit in the worktree
    ends = [guard.git("rev-parse", "--verify", "--quiet", r + "^{commit}") for r in spec.split("..")]
    if len(ends) != 2 or None in ends:
        raise RuntimeError("not a range of commits: " + spec)
    base, tip = [e.strip() for e in ends]
    commits = guard.git("rev-list", "--reverse", "--no-merges", base + ".." + tip, "--", "src").split()
    if not commits:
        print("no src/ commits in " + spec)
        return 0
    cov = covmap.load()
    proven = {c for c in commits if identical.rests_on_it(c)}
    pending = [c for c in commits if identical.PENDING in identical.message(c)]
    if pending:
        # their only evidence, so before any replay
        if identical.check_commits(identical.Compiler(), pending):
            print("NOT READY TO MERGE: revert the commits that are not the same code, then run this again")
            return 1
    runs, hit, total, note = plan(changed(base, tip), cov, at_most=57, tip=tip)
    if any(replayed.rests_on_it(identical.message(c)) for c in commits):
        runs, note = sorted(cov["runs"], key=parse), "all runs, as commits rest on every line being executed"
    print("%d commits, %d runs, %d/%d regions %s" % (len(commits), len(runs), hit, total, note))
    for c in commits:
        if c not in proven and not plan(changed(c + "^", c), cov, tip=c)[0]:
            print("  UNPROTECTED " + guard.git("log", "-1", "--format=%h %s", c).strip())
    prepare_worktree(worktree, tip)

    def test(commit, which):
        subprocess.run(["git", "checkout", "--detach", "--quiet", commit], cwd=worktree, check=True)
        ok, errors, _ = machine.build(worktree, regenerate=True)
        if not ok:
            return "BUILD", errors[:3]
        res = run_all(os.path.join(worktree, machine.EXE), which, cov, "range", [commit])
        print("".join("  %s: %s\n" % (r[0], r[2]) for r in res if r[1] == "ok" and r[2]), end="")
        return verdict(res), [r for r in res if r[1] != "ok"]

    v, bad = test(tip, runs)  # a run that differed only once is printed by test()
    if v == "UNPROTECTED" and proven == set(commits):
        v = "PASS"  # nothing to replay, and every commit is the same code
    print("%s at %s" % (v, tip[:10]), bad)
    if v in ("PASS", "UNPROTECTED"):
        log(base, tip, len(commits), len(runs), v)
        still_open = series.open_at(tip)
        if still_open:
            print("NOT READY TO MERGE: series still open: " + ", ".join(still_open))
        return 0 if v == "PASS" and not still_open else 3
    if v == "ERROR":
        return 2
    failing = [r[0] for r in bad] if v == "FAIL" else []
    c = bisect(commits, lambda c: test(c, failing)[0] in ("PASS", "UNPROTECTED"))
    print("first bad commit: " + one_line(c))
    log(base, tip, len(commits), len(runs), "%s, first bad %s" % (v, c[:10]))
    return 1


def bisect(commits, good):
    """The first bad commit, given that the last one is bad."""
    lo, hi = 0, len(commits) - 1  # it is in [lo, hi]
    while lo < hi:
        mid = (lo + hi) // 2
        lo, hi = (mid + 1, hi) if good(commits[mid]) else (lo, mid)
    return commits[lo]


def one_line(commit):
    return (guard.git("log", "-1", "--format=%h %s", commit) or "").strip()


# ---------------------------------------------------------------------------
# several lanes at once

SHARED = "origin/campaign/win-01"
MAIN = "origin/master"  # where the pull requests go
RESULTS = "docs/refactoring/%s-results.md"
TREES = "docs/refactoring/replay-log/trees.csv"  # the merged game code that passed all runs
HEAD = """# Results of the checks of lane %s

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
"""


def note(lane, what, kind, by, result):
    path = os.path.join(machine.REPO, RESULTS % lane)
    text = open(path, encoding="utf-8").read() if os.path.exists(path) else HEAD % lane
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text + "| `%s` | %s | %s | %s |\n" % (what, kind.replace("|", "/"), by, result.replace("|", "/")))


ROUNDS = "## Rounds, newest first\n\n"


def announce(lane, line):
    """One plain line for the lane at the top of its results file: "PASSED: branch at commit,
    merged with master commit, 78 of 78" or "FAILED: undo commit, reason"."""
    path = os.path.join(machine.REPO, RESULTS % lane)
    text = open(path, encoding="utf-8").read() if os.path.exists(path) else HEAD % lane
    if ROUNDS not in text:
        first, rest = text.split("\n", 1)
        text = first + "\n\n" + ROUNDS + "\n" + rest.lstrip("\n")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    text = text.replace(ROUNDS, ROUNDS + "- %s %s\n" % (datetime.datetime.now().strftime("%Y-%m-%d %H:%M"), line), 1)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def logged(refs):
    """(base, tip) of every range that passed, from the replay logs here and at `refs`."""
    folder = "docs/refactoring/replay-log"
    here = os.path.join(machine.REPO, folder)
    texts = [open(os.path.join(here, n)).read() for n in (os.listdir(here) if os.path.isdir(here) else [])]
    for ref in refs:
        for name in (guard.git("ls-tree", "-r", "--name-only", ref, "--", folder) or "").split():
            texts.append(guard.git("show", ref + ":" + name) or "")
    rows = [l.split(",") for t in texts for l in t.splitlines()]
    return sorted({(r[2], r[3]) for r in rows if len(r) == 7 and r[6] == "PASS"})


def pending(tip="HEAD", base=SHARED):
    """Commits of `tip` that wait for a replay: "Replay: pending", and in no range that passed.
    Reverted ones do not count."""
    def listed(*spec):
        return (guard.git("log", "--format=%H", "--fixed-strings", *spec) or "").split()
    waiting = listed("--grep=Replay: pending", base + ".." + tip, "--", "src")
    gone = guard.reverted(base + ".." + tip) if waiting else set()
    passed = set()
    if waiting:
        for b, t in logged([base, tip]):
            passed.update((guard.git("rev-list", b + ".." + t) or "").split())
    return [c for c in waiting if c not in passed and c not in gone]


def not_passed(commits, tip, base=SHARED):
    """Those of `commits` that are in no range that passed."""
    passed = set()
    for b, t in logged([base, tip]):
        passed.update((guard.git("rev-list", b + ".." + t) or "").split())
    return [c for c in commits if c not in passed]


OTHER_LANES = ("lap1", "lap2", "mac", "win")


def known(lane):
    """{commit: result} of the single commits that were checked before (<lane>-results.md). A branch may hold steps
    of other lanes, whose own results tell about them. What this lane's results say comes first, then a refusal."""
    def rows(name):
        path = os.path.join(machine.REPO, RESULTS % name)
        return dict(re.findall(r"^\| `([0-9a-f]{40})` \|.*\| (.*) \|$", open(path, encoding="utf-8").read(), re.M)) if os.path.exists(path) else {}
    out = {}
    for other in OTHER_LANES:
        if other != lane:
            for c, r in rows(other).items():
                if out.get(c, "passed").startswith("passed"):
                    out[c] = r
    out.update(rows(lane))
    return out


def check_texts(lane, commits):
    """What can be told without playing: [(commit, why)] that must be reverted. What passed is
    noted, so that the next round need not repeat it."""
    before = known(lane)
    bad = [(c, before[c]) for c in commits if c in before and not before[c].startswith("passed") and "reverted" not in before[c]]
    commits = [c for c in commits if c not in before]
    # code that the played build leaves out: this compiler makes nothing of it, before the step and after it
    slow = each_alone(left_out, [c for c in commits if unproven.rests_on_it(identical.message(c))])  # every #if branch, before and after
    for c in list(commits):
        why = slow[c] if c in slow else left_out(c)
        if why:
            bad.append((c, why))
            commits.remove(c)
    for c in [c for c in commits if leftout.is_repair(c)]:  # rule W: the other checks have nothing to say about it
        why = leftout.repair_problem(c)
        if why:
            bad.append((c, why))
            commits.remove(c)
        else:
            note(lane, c, one_line(c).split(" ", 1)[1], "a repair in code that is left out (repairs.csv), with identical code", "passed, if its replay does")
    asked = {c for c in slow if c in commits and unplayed.of_commit(c)}  # unproven.py has just taken these
    for c, why in each_alone(trial.of_commit, [c for c in commits if trial.kinds_in(identical.message(c))]).items():
        if why:
            bad.append((c, "trial: " + why))
            commits.remove(c)
    elsewhere = [c for c in commits if unplayed.rests_on_it(identical.message(c))]  # what else they change is compared here
    same = [c for c in commits if c in elsewhere or identical.PENDING in identical.message(c) or "\nRecipe: S\n" in identical.message(c)]  # every split, whatever its lane had to show
    if same:
        differ = dict(identical.check_commits(identical.Compiler(), same))
        proofs = other_proofs(list(differ))
        for c in list(differ):
            why = proofs[c]
            if not why and unproven.found(c):
                why = "nothing has to prove it (not-proven-found.csv)"
                announce(lane, "NOT PROVEN: %s promised identical code and does not have it. It passes every check of a step that nothing proves, so it stays, "
                         "and is on that list now: %s" % (one_line(c), unproven.of_rounds().get(c, "")))  # never without saying so
            if why:  # as step.py would have decided it with a compiler at hand
                print("  but %s: %s" % (c[:10], why))
                note(lane, c, one_line(c).split(" ", 1)[1], "not identical, but " + why, "passed, if its replay does")
                del differ[c]
        for c in same:
            if c not in differ and c not in known(lane):
                if c in elsewhere:
                    print("  %s: not played here, the compiler of its lane has compared it: %s" % (c[:10], ", ".join(unplayed.of_commit(c)[:3])))
                note(lane, c, one_line(c).split(" ", 1)[1], "not played here: identical code with the compiler of the Mac build" if c in elsewhere else "identical code", "passed")
        bad += list(differ.items())
    # the lane may have used an older version of the tools: again with this one
    by_runs = [c for c in commits if c not in same and replayed.rests_on_it(identical.message(c))]
    doubtful = [c for c in by_runs if not by_lines(c)]
    if by_runs:
        print("  %d other steps rest on replayed lines: fine again for %d of them" % (len(by_runs), len(by_runs) - len(doubtful)))
    if doubtful:
        differ = dict(identical.check_commits(identical.Compiler(), doubtful))
        for c in doubtful:
            if c not in differ:
                note(lane, c, one_line(c).split(" ", 1)[1], "identical code", "passed")
        for c, why in other_proofs(list(differ)).items():  # as good as the evidence that its lane had for it
            if why:
                print("  but %s: %s" % (c[:10], why))
                note(lane, c, one_line(c).split(" ", 1)[1], "not identical, but " + why, "passed, if its replay does")
                del differ[c]
        bad += [(c, "it is not certain that runs execute all its lines (replayed.py %s), and %s" % (c[:10], why)) for c, why in differ.items()]
    # a helper inside an #if of its own, whatever the proof of the step: the other settings
    bad += [(c, "a helper inside an #if: " + why) for c, why in each_alone(inside_if, [c for c in commits if c not in dict(bad)]).items() if why]
    # an unset variable that a step begins to pass on: another compiler may drop the case, and the code of this one does not show it
    bad += [(c, "it passes on a variable that may be unset, which identical code does not excuse: " + why)
            for c, why in each_alone(unset.of_commit, [c for c in commits if c not in dict(bad)]).items() if why]
    now_bad = dict(bad)
    unshown = each_alone(not_put_back, [c for c in commits if c not in same and c not in now_bad and "\n" + putback.EVIDENCE in identical.message(c)])
    unfit = each_alone(unproven.refused, [c for c in commits if c not in same and c not in now_bad and c not in asked and unproven.rests_on_it(identical.message(c))])
    for c in commits:
        if "\nRecipe: S\n" not in identical.message(c):
            try:
                members.of(guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split(), c + "^", c)
            except members.Refused as e:
                bad.append((c, "a new member function: %s" % e))
        if "\nRecipe: S\n" in identical.message(c):
            why = splits.recheck(c)
            if why:
                bad.append((c, "not a pure move: " + why))
        if cases.is_one(identical.message(c)):
            files = guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split()
            try:
                cases.check(files, c + "^", c)
            except cases.Refused as e:
                bad.append((c, "not a whole case, word by word: %s" % e))
        if c not in dict(bad) and unshown.get(c):
            bad.append((c, "not the same code with the function put back (putback.py %s)" % c[:10]))
        if c not in dict(bad) and unfit.get(c):
            bad.append((c, "not proven: " + unfit[c]))
        if shared.is_one(identical.message(c)):
            why, _ = shared.check(guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split(), c + "^", c)
            if why:
                bad.append((c, "not a copied helper that may be shared: " + "; ".join(why[:4])))
        if dead.is_one(identical.message(c)) and c not in same:  # those are looked at with their compiled code
            try:
                dead.check(guard.git("diff", "--name-only", c + "^", c, "--", "src").split(), c + "^", c)
            except (dead.Refused, splits.Unmatched) as e:
                bad.append((c, "it deletes more than approved never-compiled code: %s" % e))
    now = known(lane)
    drew = each_alone(other_draws, [c for c in commits if c not in same and c not in dict(bad) and now.get(c) != "passed" and not re.search(r"\nRecipe: S\n|\nEvidence: identical", identical.message(c))])
    bad += [(c, "several random numbers in one expression, and their order is not shown to stay (drawn.py %s): %s" % (c[:10], why)) for c, why in drew.items() if why]
    # a split has the same code without optimisation only, so the played build may still order its calls otherwise
    for c, (swapped, read) in callorder.of_commits([c for c in commits if c not in dict(bad) and (now.get(c) != "passed" or "\nRecipe: S\n" in identical.message(c))]):
        if swapped:
            bad.append((c, "the played build makes two calls in another order (callorder.py %s): %s" % (c[:10], "; ".join(swapped[:3]))))
        elif read:
            print("  %s: %d expressions to read, the order of their calls is not to be seen (callorder.py)" % (c[:10], len(read)))
    return [(c, why + built_on(c, commits)) for c, why in bad]


def other_draws(c):
    """Why the compiled code does not show that each expression draws its random numbers in the old order, or "". The games are no judge:
    on 30 December one such step failed a round, and in a line that no run executes it would have stayed."""
    files = [f for f in (guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src") or "").split() if f.endswith((".cpp", ".h"))]
    return "" if dead.is_one(identical.message(c)) else "; ".join(drawn.problems(files, c + "^", c)[:3])


def built_on(split, commits):
    """What a lane has to undo with a refused split: the later ones of these commits that change one of its files. Lane mac goes on in a file
    before a Windows computer has compared the split."""
    if "\nRecipe: S\n" not in identical.message(split):
        return ""
    changed = lambda c: set((guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src") or "").split())  # noqa: E731
    files = changed(split)
    later = [c for c in commits if c != split and guard.git("merge-base", "--is-ancestor", split, c) is not None and changed(c) & files]
    return "; undo these later steps in its files, too, the newest first: " + " ".join(c[:10] for c in later) if later else ""


def other_proof(commit):
    """Why a step may stay whose compiled code is another one, or None"""
    return by_lines(commit) or put_back(commit) or (
        "nothing has to prove it (unproven.py)" if unproven.rests_on_it(identical.message(commit)) and not unproven.refused(commit) else None) or both_ways(commit) or without_names(commit) or on_both_sides(commit)


def other_proofs(commits):
    """{commit: why}"""
    return each_alone(other_proof, commits)


def each_alone(question, commits):
    """{commit: the answer}. Each takes up to half a minute and none needs another one, so a long list is asked in several processes."""
    if len(commits) < 4:
        return {c: question(c) for c in commits}
    with concurrent.futures.ProcessPoolExecutor(min(6, len(commits))) as pool:
        return dict(zip(commits, pool.map(question, commits)))


def left_out(commit):
    return unplayed.refused(commit, identical.message(commit))


def inside_if(commit):
    return wrapped.in_commit(identical.Compiler(), commit)


def not_put_back(commit):
    return not (put_back(commit) or without_names(commit) or on_both_sides(commit))


def both_ways(commit):
    """A variable that only a warning of this compiler calls unset stops each of the two proofs by itself: the lane that made
    the step may have a compiler that does not warn. Together they are enough: runs execute every line of the step, and with
    the helper put back the compiler makes the same code of it. Or None."""
    message = identical.message(commit)
    if not replayed.SWITCH or not putback.is_enough(message) or cases.is_one(message) or not by_lines(commit, warned=False):
        return None
    try:
        return by_lines(commit, warned=False) + ", and " + putback.check(identical.Compiler(), commit + "^", commit)
    except identical.Refused:
        return None


def by_lines(commit, warned=True):
    """The evidence "replayed lines" for a commit whose compiled code changed, or None. `warned`: a variable that only
    a warning calls unset counts, too."""
    files = guard.git("diff", "--name-only", commit + "^", commit, "--", "src").split()
    if not replayed.SWITCH or "\nRecipe: S\n" in identical.message(commit) or dead.is_one(identical.message(commit)):
        return None
    # a step made before the lane had this rule is not measured by it
    rule = guard.git("cat-file", "-t", commit + ":tools/refactoring/unset.py") is not None and warned
    problems, gone, new = replayed.check(files, commit + "^", commit, every_unset=rule)
    if not problems and drawn.problems(files, commit + "^", commit):  # several random calls in one expression
        return None
    return None if problems or not gone + new else "runs execute all its %d changed or added lines" % len(gone + new)


def put_back(commit):
    """For Recipes C, E and P: the compiled code is the same if the compiler puts the new function back into its caller. Or None."""
    message = identical.message(commit)
    if not putback.is_enough(message):
        return None
    files = guard.git("diff", "--name-only", commit + "^", commit, "--", "src").split()
    if not cases.is_one(message) and putback.problems(files, commit + "^", commit, putback.recipe_of(message)):
        return None
    try:
        return None if drawn.problems(files, commit + "^", commit) else putback.check(identical.Compiler(), commit + "^", commit)
    except identical.Refused:
        return None


def without_names(commit):
    """The compiled code is the same but for the name of a function in the text of an assert. Or None."""
    files = guard.git("diff", "--name-only", commit + "^", commit, "--", "src").split()
    try:
        return None if drawn.problems(files, commit + "^", commit) else putback.without_names(identical.Compiler(), commit + "^", commit, putback.recipe_of(identical.message(commit)))
    except identical.Refused:
        return None


def on_both_sides(commit):
    """The compiled code is the same with all static helpers of the file put back, before the step and after it. Or None."""
    files = guard.git("diff", "--name-only", commit + "^", commit, "--", "src").split()
    try:
        return None if drawn.problems(files, commit + "^", commit) else putback.on_both_sides(identical.Compiler(), commit + "^", commit, putback.recipe_of(identical.message(commit)))
    except identical.Refused:
        return None


def tree_passed(src, note=None):
    """Did all runs pass with this src/ (a git tree)? With `note`: they just did."""
    path = os.path.join(machine.REPO, TREES)
    known = open(path, encoding="utf-8").read().splitlines() if os.path.exists(path) else ["src,when,what"]
    if note is None:
        return any(l.startswith(src + ",") for l in known)
    if not tree_passed(src):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(known + ["%s,%s,%s" % (src, datetime.datetime.now().strftime("%Y-%m-%d %H:%M"), note.replace(",", ";"))]) + "\n")
    return True


def passed_tips():
    """The commits that passed a round, as this copy's log and the fetched shared branch know them, and the main
    branch. Commits that are not on this computer are left out."""
    name = "docs/refactoring/replay-log/win.csv"
    path, texts = os.path.join(machine.REPO, name), [guard.git("show", SHARED + ":" + name) or ""]
    if os.path.exists(path):
        texts.append(open(path, encoding="utf-8").read())
    tips = {r["tip"] for t in texts for r in csv.DictReader(io.StringIO(t.replace("\r\n", "\n"))) if r["result"] == "PASS"}
    return here([MAIN] + sorted(tips))


def here(names):
    """Those of the names that are commits on this computer, asked with one git: one for each takes minutes on a slow disk."""
    said = subprocess.run(["git", "-C", guard.REPO, "cat-file", "--batch-check"], input="".join(n + "^{commit}\n" for n in names).encode(),
                          stdout=subprocess.PIPE, check=True).stdout.decode().splitlines()
    if len(said) != len(names):
        raise RuntimeError("git answers %d of %d names" % (len(said), len(names)))
    return [n for n, l in zip(names, said) if re.match(r"[0-9a-f]{40} commit \d+$", l)]


def unplayed_splits(files):
    """Those of `files` that were split off, directly or in steps, in a commit that no passed round contains: runs were
    measured before the split, so until it is played nobody knows that they still execute the same lines."""
    rows, out, tips = splits.load(), [], None
    for f in files:
        part, seen = f, set()
        while part in rows and part not in seen:
            seen.add(part)
            made = (guard.git("log", "--diff-filter=A", "--format=%H", "HEAD", "--", part) or "").split()
            tips = passed_tips() if tips is None else tips
            if not made or not any(guard.git("merge-base", "--is-ancestor", made[-1], t) is not None for t in tips):
                out.append("%s: split off in %s, which has not passed a replay round yet" % (part, made[-1][:9] if made else "a commit to come"))
                break
            part = rows[part]["original"]
    return out


def alone(branch):
    """Has this branch passed by itself, merged with the newest master?"""
    tree = (guard.git("merge-tree", "--write-tree", MAIN, branch) or "").split("\n")[0]
    return bool(tree) and tree_passed((guard.git("rev-parse", tree + ":src") or "?").strip())


def check_master(worktree):
    """Plays the main branch, unless its game code is the merge of a round that passed."""
    need_replay()
    tip, src = guard.git("rev-parse", MAIN).strip(), guard.git("rev-parse", MAIN + ":src").strip()
    if tree_passed(src):
        print("master %s: this game code has passed" % tip[:10])
        return 0
    if os.path.exists(os.path.join(worktree, ".git")):
        subprocess.run(["git", "reset", "--hard", "--quiet"], cwd=worktree, check=True)
    prepare_worktree(worktree, tip)
    newest_harness(worktree)
    cov = covmap.load()
    runs = sorted(cov["runs"], key=parse)
    ok, errors, _ = machine.build(worktree, regenerate=True)
    if not ok:
        announce("win", "FAILED: master at %s does not build: %s" % (tip, "; ".join(map(str, errors[:2]))))
        return 1
    res = run_all(os.path.join(worktree, machine.EXE), runs, cov, "combine", [tip])
    v, failing = verdict(res), [r for r in res if r[1] != "ok"]
    if v == "PASS":
        tree_passed(src, "master at " + tip[:10])
        announce("win", "PASSED: master at %s, %d of %d" % (tip, len(runs), len(runs)))
        return 0
    if v == "ERROR":
        return 2
    announce("win", "FAILED: master at %s, %d runs differ, %s first: %s" % (tip, len(failing), failing[0][0], failing[0][2]))
    return 1


def is_harness(path):
    """The test driver: harness.cpp, harness.h and the files that are split off from them"""
    return machine.HARNESS.match(path) is not None


def harness_files(commit):
    return [f for f in (guard.git("ls-tree", "--name-only", commit, "--", "src/extras/") or "").split("\n") if is_harness(f)]


def newest_harness(worktree, shared=SHARED):
    """Puts the whole driver of the shared branch into the worktree, and takes away files of the driver that the shared
    branch does not have: old and new ones never stand side by side."""
    words = harness_files(shared)
    if not words:
        return
    folder = os.path.join(worktree, "src", "extras")
    odd = [f for f in ("src/extras/" + n for n in (os.listdir(folder) if os.path.isdir(folder) else [])) if is_harness(f) and f not in words]
    if odd:
        subprocess.run(["git", "rm", "--quiet", "--cached", "--ignore-unmatch", "--"] + odd, cwd=worktree, check=True)
        for f in odd:
            os.remove(os.path.join(worktree, f))
    subprocess.run(["git", "checkout", "--quiet", shared, "--"] + words, cwd=worktree, check=True)


def merge_in(worktree, commit):
    """Merges into the worktree. Conflicts outside src/ do not matter to a test and keep our side.
    Returns the conflicting game files, after undoing the merge."""
    def git(*a):
        return subprocess.run(["git"] + list(a), cwd=worktree, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              universal_newlines=True)
    if git("merge", "--no-edit", "--quiet", commit).returncode == 0:
        return []
    files = git("diff", "--name-only", "--diff-filter=U").stdout.split()
    game = [f for f in files if f.startswith("src/") and not is_harness(f)]  # play() takes the newest harness
    if game or not files:
        git("merge", "--abort")
        return game or ["(git refused the merge)"]
    for f in files:
        if f.endswith("/splits.csv"):  # the build needs none of it, but the evidence does
            sides = [git("show", ":%d:%s" % (k, f)).stdout.splitlines() for k in (2, 3)]
            with open(os.path.join(worktree, f), "w", newline="\n") as fh:
                fh.write("".join(l + "\n" for l in sides[0] + [l for l in sides[1] if l not in sides[0]]))
            git("add", "--", f)
        elif git("checkout", "--ours", "--", f).returncode:
            git("rm", "--quiet", "--force", "--", f)
        else:
            git("add", "--", f)
    if git("commit", "--no-edit", "--quiet").returncode:
        raise RuntimeError("could not finish the merge of " + commit)
    return []


def combine(branches, worktree, shared=SHARED, texts_only=False):
    """Replays the waiting work of several lanes at once: merged with master, with the harness of the shared branch, one
    build, all runs. Only when that fails, each lane is replayed alone and searched. The merge
    is never pushed. Writes the replay log and <lane>-results.md."""
    need_replay()
    cov, lanes, bad, odd = covmap.load(), {}, [], []  # odd: runs that differed once
    for b in branches:
        tip = guard.git("rev-parse", "--verify", "--quiet", b + "^{commit}")
        name = re.search(r"([a-z]+\d*)(-split|-pr)?-\d+$", b)
        if not tip or not name:
            raise RuntimeError("not a lane's branch: " + b)
        tip = tip.strip()
        base = guard.git("merge-base", shared, tip).strip()
        spec = [base + ".." + tip] + (["^" + MAIN] if guard.git("rev-parse", "--verify", "--quiet", MAIN) else [])
        commits = guard.git("rev-list", "--reverse", "--no-merges", *(spec + ["--", "src"])).split()  # master's are merged already
        if not commits and len(spec) > 1 and guard.git("diff", "--name-only", MAIN + "..." + tip, "--", "src"):
            # the shared branch once had them and took them back: they are still new to master
            base = guard.git("merge-base", MAIN, tip).strip()
            commits = guard.git("rev-list", "--reverse", "--no-merges", tip, "^" + MAIN, "--", "src").split()
        print("%s: %d commits, %d waiting" % (b, len(commits), len(pending(tip, shared))) if commits else
              "%s is LEFT OUT: it has no game code that master does not have" % b)
        if commits:
            lanes[b] = dict(lane=name.group(1), tip=tip, base=base, commits=commits, refused=set())
    for b in [b for b in lanes if any(o != b and lanes[o]["tip"] != lanes[b]["tip"] and guard.git(
            "merge-base", "--is-ancestor", lanes[b]["tip"], lanes[o]["tip"]) is not None for o in lanes)]:
        print("%s is part of another branch" % b)
        del lanes[b]
    for b, l in lanes.items():
        gone = guard.reverted(l["base"] + ".." + l["tip"])
        waiting = l["waiting"] = set(pending(l["tip"], shared))
        waiting = waiting | {c for c, r in known(l["lane"]).items() if not r.startswith("passed")}  # refused after its range had passed
        for c, why in check_texts(l["lane"], [c for c in l["commits"] if c not in gone and
                                              (c in waiting or identical.PENDING in identical.message(c))]):
            print("  REFUSED %s: %s\n    git revert --no-edit %s" % (one_line(c), why, c))
            if c not in known(l["lane"]):
                note(l["lane"], c, one_line(c).split(" ", 1)[1], "text and compiled code", "refused: " + why)
            if not texts_only:
                announce(l["lane"], "FAILED: undo %s, %s" % (c, why))
            l["refused"].add(c)
            bad.append(c)
    if texts_only:
        return 1 if bad else 0
    everything = sorted(cov["runs"], key=parse)
    missing = without_state(cov["runs"])
    if missing:  # a round that leaves out the third file would pass what it was made to find
        raise RuntimeError("no state file of the original for %d runs (%s ...): tools/replay_harness/draws_baseline.py" % (len(missing), missing[0]))

    def start():
        main = guard.git("rev-parse", "--verify", "--quiet", MAIN)
        if os.path.exists(os.path.join(worktree, ".git")):  # a search leaves the newest harness there; the folder is the tool's own
            subprocess.run(["git", "reset", "--hard", "--quiet"], cwd=worktree, check=True)
        # the shared branch may hold refactored files of another lane, which are no part of this check
        prepare_worktree(worktree, (main or guard.git("rev-parse", shared)).strip())

    def play(runs, changes):
        newest_harness(worktree, shared)  # the runs may need words that the lane has not merged yet
        ok, errors, _ = machine.build(worktree, regenerate=True)
        if not ok:
            return "BUILD", errors[:3]
        swapped = other_orders() if runs == everything else []
        if swapped:
            print("".join("  ANOTHER ORDER than in the original game: %s\n" % x for x in swapped), end="")
            return "ORDER", [("callorder.py", "ORDER", x) for x in swapped]
        res = run_all(os.path.join(worktree, machine.EXE), runs, cov, "combine", changes)
        odd.extend("%s %s" % (r[0], r[2]) for r in res if r[1] == "ok" and r[2])
        print("".join("  %s: %s\n" % (r[0], r[2]) for r in res if r[1] == "ok" and r[2]), end="")
        if verdict(res) == "PASS" and runs == everything:
            tree_passed(subprocess.run(["git", "rev-parse", "HEAD:src"], cwd=worktree, stdout=subprocess.PIPE, check=True,
                                       universal_newlines=True).stdout.strip(), " and ".join(c[:10] for c in changes))
        return verdict(res), [r for r in res if r[1] != "ok"]

    def other_orders():
        """Two calls that the merged game makes in another order than the game before the campaign, but master does not."""
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=worktree, stdout=subprocess.PIPE, check=True, universal_newlines=True).stdout.strip()
        swapped = callorder.against_original(head)[0]
        return [x for x in swapped if x not in callorder.against_original(MAIN)[0]] if swapped else []

    def merged_src():
        return subprocess.run(["git", "rev-parse", "HEAD:src"], cwd=worktree, stdout=subprocess.PIPE, universal_newlines=True).stdout.strip()

    def passed(b, how, by_itself=True):
        how += "; " + "; ".join(odd) if odd else ""
        l = lanes[b]
        log(l["base"], l["tip"], len(l["commits"]), len(everything), "PASS")
        note(l["lane"], "%s..%s" % (l["base"], l["tip"]), "%d commits" % len(l["commits"]), how, "passed")
        print("PASS %s at %s" % (b, l["tip"][:10]))
        name, still_open = re.sub("^origin/", "", b), series.open_at(l["tip"])
        master = (guard.git("rev-parse", "--verify", "--quiet", MAIN) or "?").strip()
        if l.get("refused"):
            announce(l["lane"], "NOT READY: %s at %s passed %d of %d, but holds the commits to undo above or below this line" % (
                name, l["tip"], len(everything), len(everything)))
        elif still_open:
            announce(l["lane"], "NOT READY: %s at %s passed %d of %d, but these series are open: %s" % (
                name, l["tip"], len(everything), len(everything), ", ".join(still_open)))
        elif by_itself:  # otherwise the line that names them all says it
            announce(l["lane"], "PASSED: %s at %s, merged with master %s, %d of %d, the merged src/ is tree %s" % (
                name, l["tip"], master, len(everything), len(everything), merged_src()))

    start()
    together, alone, single = [], [], None
    for b, l in lanes.items():
        clash = merge_in(worktree, l["tip"])
        if clash:
            print("CONFLICT %s: %s" % (b, ", ".join(clash)))
        (alone if clash else together).append(b)
    if together:
        v, failing = play(everything, [lanes[b]["tip"] for b in together])
        print("%s together: %s" % (v, ", ".join(together)), failing)
        if v == "ERROR":
            return 2
        if v == "PASS":
            if len(together) > 1:
                master = (guard.git("rev-parse", "--verify", "--quiet", MAIN) or "?").strip()
                all_of_them = " and ".join("%s at %s" % (re.sub("^origin/", "", b), lanes[b]["tip"][:10]) for b in together)
                for b in together:  # a lane may open its pull request from a line that says PASSED
                    announce(lanes[b]["lane"], "%s: %s, merged together with master %s, %d of %d, the merged src/ is tree %s" % (
                        "PLAYED, BUT NOT READY" if lanes[b]["refused"] else "PASSED", all_of_them, master[:10], len(everything), len(everything), merged_src()))
            for b in together:
                passed(b, "all %d runs, merged with %s" % (len(everything), ", ".join(
                    lanes[o]["tip"][:10] for o in together if o != b) or "master only"), len(together) == 1)
        else:
            alone = together + alone
            single = (v, failing) if len(together) == 1 else None  # it was alone already
    found = False
    for b in alone:
        l = lanes[b]
        start()
        if merge_in(worktree, l["tip"]):
            print("CONFLICT %s with master: its lane must merge that first" % b)
            announce(l["lane"], "NOT TESTED: %s at %s conflicts with master, merge it first" % (re.sub("^origin/", "", b), l["tip"]))
            bad.append(b)
            continue
        v, failing = single if single and b == together[0] else play(everything, [l["tip"]])
        if v == "ERROR":
            return 2
        if v == "PASS":
            passed(b, "all %d runs, merged with master only" % len(everything))
            continue
        if v == "ORDER":  # not a matter of runs, so no search with them
            announce(l["lane"], "NOT READY: %s at %s calls in another order than the original game: %s" % (re.sub("^origin/", "", b), l["tip"], failing[0][2]))
            bad.append(b)
            continue
        runs = [r[0] for r in failing] if v == "FAIL" else []

        def good(c):
            subprocess.run(["git", "checkout", "--detach", "--force", "--quiet", c], cwd=worktree, check=True)
            return play(runs, [c])[0] in ("PASS", "UNPROTECTED")
        fresh = not_passed(l["commits"], l["tip"], shared)
        suspects = [x for x in l["commits"] if x in l["refused"]]  # their compiled code differs: look there first
        c = bisect(suspects, good) if suspects and not good(suspects[-1]) else None
        if not c or not good(guard.git("rev-parse", c + "^").strip()):
            c = bisect(fresh or l["commits"], good)
        print("%s %s, first bad commit: %s\n    git revert --no-edit %s" % (v, b, one_line(c), c))
        log(l["base"], l["tip"], len(l["commits"]), len(everything), "%s, first bad %s" % (v, c[:10]))
        note(l["lane"], c, one_line(c).split(" ", 1)[1], "replay", "failed")
        announce(l["lane"], "FAILED: undo %s, %s" % (c, "it does not build" if v == "BUILD" else "%d runs differ, %s first: %s" % (len(failing), failing[0][0], failing[0][2])))
        found = True
        bad.append(c)
        earlier = l["commits"][:l["commits"].index(c)]
        if earlier and any(x in l["waiting"] for x in earlier):  # what came before the bad one need not wait for it
            lanes[b] = dict(l, tip=earlier[-1], commits=earlier)
            start()
            if not merge_in(worktree, earlier[-1]) and play(everything, [earlier[-1]])[0] == "PASS":
                passed(b, "all %d runs, merged with master only, without what follows" % len(everything))
    if alone and not found and set(together) & set(alone):
        print("FAIL only together: each lane passes alone, so two of them do not fit together")
        bad.append("together")
        for b in together:
            announce(lanes[b]["lane"], "NOT READY: %s at %s passed alone but not merged with %s" % (
                re.sub("^origin/", "", b), lanes[b]["tip"], ", ".join(re.sub("^origin/", "", o) for o in together if o != b)))
    if any(unproven.rests_on_it(identical.message(c)) for l in lanes.values() for c in l["commits"]):
        print("%d steps that nothing proves: not-proven.csv, not-proven-play.md" % len(unproven.write([MAIN] + [l["tip"] for l in lanes.values()])))
    return 1 if bad else 0


def log(base, tip, commits, runs, result):
    os.makedirs(os.path.dirname(LOG), exist_ok=True)
    new = not os.path.exists(LOG)
    with open(LOG, "a", newline="\n") as f:
        if new:
            f.write("date,lane,base,tip,commits,runs,result\n")
        full = [(guard.git("rev-parse", "--short=10", r) or r).strip() for r in (base, tip)]
        f.write("%s,%s,%s,%s,%d,%d,%s\n" % (datetime.date.today(), machine.LANE, full[0], full[1], commits, runs,
                                            result.replace(",", ";")))


def copy_vendor(worktree):
    """The submodules, copied instead of cloned again."""
    if not os.path.isdir(os.path.join(worktree, "vendor", "librw", "src")):
        shutil.rmtree(os.path.join(worktree, "vendor"), ignore_errors=True)
        shutil.copytree(os.path.join(machine.REPO, "vendor"), os.path.join(worktree, "vendor"),
                        ignore=shutil.ignore_patterns(".git"))


def prepare_worktree(worktree, commit):
    if not os.path.exists(worktree):
        subprocess.run(["git", "worktree", "add", "--detach", worktree, commit], cwd=machine.REPO, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    copy_vendor(worktree)
    subprocess.run(["git", "checkout", "--detach", "--quiet", commit], cwd=worktree, check=True)


def init(worktree):
    """Builds the campaign's base commit, whatever is checked out here, so that a machine
    joining later gets the same baseline as the others."""
    if os.path.exists(BASE_EXE):
        raise RuntimeError("a baseline exists already: %s. It stays fixed for the whole campaign." % BASE_EXE)
    with open(BASE_COMMIT) as f:
        commit = f.read().split()[0]
    prepare_worktree(worktree, commit)
    ok, errors, _ = machine.build(worktree, regenerate=True)
    if not ok:
        raise RuntimeError("build failed: %s" % errors[:3])
    os.makedirs(BASE_DIR, exist_ok=True)
    shutil.copyfile(os.path.join(worktree, machine.EXE), BASE_EXE)
    info = {"commit": guard.git("rev-parse", commit).strip(), "date": str(datetime.date.today()),
            "src_tree": guard.git("rev-parse", commit + ":src").strip()}
    with open(os.path.join(BASE_DIR, "baseline.json"), "w") as f:
        json.dump(info, f, indent=1)
    print("baseline: %(commit)s, src tree %(src_tree)s" % info)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd")
    n = sub.add_parser("init")
    n.add_argument("--worktree", default=machine.REPO + "-verify-range")
    s = sub.add_parser("step")
    s.add_argument("--base", default="HEAD")
    s.add_argument("--max-runs", type=int, default=8)
    r = sub.add_parser("range")
    r.add_argument("spec")
    r.add_argument("--worktree", default=machine.REPO + "-verify-range")
    c = sub.add_parser("combine")
    c.add_argument("branches", nargs="+", help="such as origin/campaign/lap1-01")
    c.add_argument("--texts-only", action="store_true", help="only what needs no replay; combine does not repeat it")
    c.add_argument("--worktree", default=machine.REPO + "-verify-combine")
    m = sub.add_parser("master")
    m.add_argument("--worktree", default=machine.REPO + "-verify-combine")
    w = sub.add_parser("pending")
    w.add_argument("tip", nargs="?", default="HEAD")
    q = sub.add_parser("plan")
    q.add_argument("files", nargs="*")
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(line_buffering=True)  # progress shows in a file too
    a = p.parse_args()
    try:
        if a.cmd in ("init", "step", "range", "combine", "master"):
            machine.need_space()
        if a.cmd == "init":
            init(a.worktree)
        elif a.cmd == "step":
            ok, errors, _ = machine.build()
            if not ok:
                print("build failed:\n" + "\n".join(errors[:10]))
                return 2
            v, summary, results = step(os.path.join(machine.REPO, machine.EXE), a.base, a.max_runs)
            for run, status, note in results:
                print("  %-10s %-5s %s" % (run, status, note))
            print(summary)
            return {"PASS": 0, "FAIL": 1, "UNPROTECTED": 3}.get(v, 2)
        elif a.cmd == "range":
            return range_check(a.spec, a.worktree)
        elif a.cmd == "combine":
            rc = combine(a.branches, a.worktree, texts_only=a.texts_only)
            return 3 if rc == 1 else rc  # 1 is what a crash gives
        elif a.cmd == "master":
            rc = check_master(a.worktree)
        elif a.cmd == "pending":
            left = pending(a.tip)
            for c in left:
                m = re.search(r"^Replay: pending(.*)$", identical.message(c), re.M)
                print("  " + one_line(c) + (m.group(1) if m else ""))
            print("%d commits wait for their replay" % len(left))
        elif a.cmd == "plan":
            ch = {f.replace("\\", "/"): ([], True) for f in a.files} or changed()
            for f, (names, outside) in ch.items():
                print(f, ", ".join(names), "(+ outside functions)" if outside else "")
            runs, hit, total, note = plan(ch)
            print("%s: %d/%d regions %s" % (" ".join(runs) or "UNPROTECTED", hit, total, note))
        else:
            p.print_help()
    except RuntimeError as e:
        print("ERROR: %s" % e)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
