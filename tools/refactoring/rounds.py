#!/usr/bin/env python
"""Replay rounds that need nobody: every two hours, all lanes' new commits together.

    python tools/refactoring/rounds.py --until "2026-12-25 08:00"      # every 120 minutes
    python tools/refactoring/rounds.py --once                          # one round now

On the computer that replays for all lanes, also while a mutation run is going. A round
  1. fetches, and takes every campaign/<lane>-NN branch with commits that wait for a replay
  2. checks the text and compiled code of what rests on them, and pauses the mutation run, if there
     is one (night.py --pause)
  3. runs gate.py combine: one build with all branches merged, and all runs. If that fails, each lane alone, down to the first bad commit
     Then each branch that waits for its merge by itself with the newest master, if it wasn't yet
  4. lets the mutation run go on
  5. commits <lane>-results.md and the replay log and pushes them to campaign/win-01
Between the rounds, every 15 minutes, the mutation results so far are published the same way, with
ready-functions.csv and function-scores.csv. All the time, new commits of a trial branch (campaign/<lane>-try)
are compared with their parents (trials.py --watch, a process of its own); those branches are never played.
A lane reads its results file and reverts what is `failed` or `refused` there. Such a commit is
not searched for again; until its revert is pushed, the lane's branch is left out of the rounds.

It works in its own copy (<repo>-rounds), which follows campaign/win-01, so new tools are used
from the next round on. It never pushes game code, and never to another branch.
"""

import argparse
import datetime
import glob
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gate  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

SHARED = "campaign/win-01"
KEPT = ("docs/refactoring/replay-log", "docs/refactoring/identical-log")


def say(text):
    print("%s %s" % (datetime.datetime.now().strftime("%d %b %H:%M:%S"), text), flush=True)


def git(tree, *args, check=True):
    for wait in (1, 3, 9, 0):
        p = subprocess.run(["git"] + list(args), cwd=tree, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)
        # the watcher and a round share their refs: when both fetch at once, one of them is refused
        if not (args[0] == "fetch" and p.returncode and "cannot lock ref" in p.stdout):
            break
        time.sleep(wait)
    if check and p.returncode:
        raise RuntimeError("git %s: %s" % (args[0], p.stdout.strip()[-300:]))
    return p.stdout.strip() if check else p


def passed_as_it_is(branch):
    """Has a round passed this very code? After reverts nothing waits any more, but the lane needs
    the result for its new tip."""
    if not (guard.git("rev-list", "--no-merges", branch, "^origin/" + SHARED, "^" + gate.MAIN, "--", "src") or "").strip():
        return True
    code = lambda c: (guard.git("rev-parse", "--verify", "--quiet", c + ":src") or "").strip()  # noqa: E731
    return code(branch) in {code(tip) for _, tip in gate.logged(["origin/" + SHARED])}


def branches():
    """(to replay, {branch: why it is left out}). A branch made for a pull request (mac-pr-04) and one
    that a newer branch of its lane holds are only played by themselves, see frozen()."""
    refs = guard.git("for-each-ref", "--format=%(refname:short)", "refs/remotes/origin/campaign").split()
    out, left = [], {}
    for b in refs:
        name = re.search(r"/([a-z]+\d*)(-split)?-\d+$", b)
        if not name or b == "origin/" + SHARED or guard.git("merge-base", "--is-ancestor", b, gate.MAIN) is not None:
            continue
        newer = [o for o in refs if o != b and o.startswith("origin/campaign/%s-" % name.group(1)) and not re.search(r"-(pr|try)-", o) and re.search(r"-\d+$", o) and int(o.split("-")[-1]) > int(b.split("-")[-1])]
        if any(guard.git("merge-base", "--is-ancestor", b, o) is not None for o in newer):
            continue
        waiting = gate.pending(b)
        if not waiting and passed_as_it_is(b):
            continue
        results = gate.known(name.group(1))
        bad = [c for c in waiting if not results.get(c, "passed").startswith("passed")]
        if bad:
            left[b] = "waits for the revert of " + ", ".join(c[:10] for c in bad)
        else:
            out.append(b)
    return out, left


FROZEN = os.path.join(machine.REPO, "docs", "refactoring", "frozen.txt")  # one tip a line, then what it is


def frozen():
    """Branches that wait for a merge, which happens one by one: those whose tip is the head of a pull
    request, those made for one (mac-pr-04), those whose lane works on a newer branch, and those listed
    in FROZEN with that tip.
    They are played by themselves too."""
    refs, newest, out = guard.git("for-each-ref", "--format=%(refname:short)", "refs/remotes/origin/campaign").split(), {}, []
    listed = re.findall(r"(?m)^([0-9a-f]{7,40})\b", open(FROZEN, encoding="utf-8").read()) if os.path.exists(FROZEN) else []
    heads = {l.split()[0] for l in (guard.git("ls-remote", "origin", "refs/pull/*/head") or "").splitlines() if l.strip()}
    number = lambda b: re.search(r"/([a-z]+\d*)(?:-pr)?-(\d+)$", b)  # noqa: E731
    named = [(b, number(b).group(1), int(number(b).group(2))) for b in refs if number(b) and b != "origin/" + SHARED]
    for _, lane, n in named:
        newest[lane] = max(n, newest.get(lane, 0))
    for b, lane, n in named:
        tip = guard.git("rev-parse", b).strip()
        said = "-pr-" in b or any(tip.startswith(t) for t in listed)
        if lane != "win" and guard.git("merge-base", "--is-ancestor", b, gate.MAIN) is None and (n < newest[lane] or tip in heads or said):
            out.append(b)
    return out


def holds_refused(branch):
    """Is a step in it that has to be undone first? Then nobody merges it as it is."""
    results = gate.known(re.search(r"/([a-z]+\d*)", branch.split("campaign")[-1]).group(1))
    gone = guard.reverted(gate.MAIN + ".." + branch)
    commits = (guard.git("rev-list", "--no-merges", gate.MAIN + ".." + branch, "--", "src") or "").split()
    return any(not results.get(c, "passed").startswith("passed") and "reverted" not in results[c] and c not in gone for c in commits)


def follow(tree):
    """Brings the copy to the newest tools."""
    git(tree, "fetch", "--quiet", "origin")
    git(tree, "checkout", "--detach", "--force", "--quiet", "origin/" + SHARED)


def publish(tree, message):
    """Commits the results and pushes them, on top of what others pushed meanwhile."""
    git(tree, "add", "--", "docs/refactoring", "tools/mutation/results")
    git(tree, "reset", "--quiet", "--", KEPT[1])  # each lane keeps its own
    if not git(tree, "diff", "--cached", "--name-only"):
        return False
    git(tree, "commit", "--quiet", "-m", message + "\n\n" + os.environ.get("GTA3_COAUTHOR", "Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>"))
    for wait in (2, 4, 8, 16):
        if git(tree, "push", "--quiet", "--no-follow-tags", "origin", "HEAD:refs/heads/" + SHARED, check=False).returncode == 0:
            return True
        time.sleep(wait)
        git(tree, "fetch", "--quiet", "origin")
        if git(tree, "rebase", "--quiet", "origin/" + SHARED, check=False).returncode:
            git(tree, "rebase", "--abort", check=False)
            break
    say("NOT PUSHED: the results are in commit %s of %s" % (git(tree, "rev-parse", "--short", "HEAD"), tree))
    return False


def prepare(tree):
    """identical.py takes compiler and flags from a build of its own copy: made once."""
    if os.path.exists(os.path.join(tree, machine.EXE)):
        return
    ok, errors, _ = machine.build(tree, regenerate=True)
    if not ok:
        raise RuntimeError("the build of the copy failed: %s" % errors[:3])


LISTS = ("calls", "queue", "cam", "hangs")


def results_so_far(tree, mutation_repo):
    """Publishes what the mutation run has found until now."""
    running = mutation_repo + "-mutation"
    lists = [n for n in LISTS if glob.glob(os.path.join(running, "build", "mutation", "*-" + n, "results_lane*.jsonl"))]
    if not lists:
        return
    follow(tree)
    stopped = []
    for cmd in (["mutation", "night.py", "--collect", "--of", running] + lists, ["refactoring", "ready.py"]):
        p = subprocess.run([sys.executable, os.path.join(tree, "tools", *cmd[:2])] + cmd[2:], cwd=tree,
                           stdout=subprocess.PIPE, universal_newlines=True)
        if p.returncode:
            say("the results could not be collected (%s)" % cmd[1])
            return
        stopped += [l for l in p.stdout.split("\n") if "STOPPED LANE" in l]
    for l in stopped:
        say("mutation run, " + l)
    if publish(tree, "Mutation results so far" + (" (%d stopped lanes)" % len(stopped) if stopped else "")):
        say("mutation results published")


def between(tree, mutation_repo):
    """What is done while no round is going."""
    try:
        results_so_far(tree, mutation_repo)
    except Exception as e:
        say("ERROR %s" % e)


def one_round(tree, mutation_repo):
    start = time.time()
    todo, left = branches()
    main = (guard.git("rev-parse", "--verify", "--quiet", gate.MAIN + ":src") or "").strip()
    new_main = bool(main) and not gate.tree_passed(main)  # merged in another way than it was tested
    for b, why in left.items():
        say("left out: %s %s" % (b, why))
    owed = [b for b in frozen() if b not in left and not gate.alone(b) and not holds_refused(b)]
    if len(todo) == 1:
        owed = [b for b in owed if b not in todo]  # it is played by itself anyway
    if not todo and not new_main and not owed:
        say("nothing to replay")
        return 0
    say("round: " + ", ".join((["master"] if new_main else []) + todo + [b + " by itself" for b in owed]))
    prepare(tree)
    combine = [sys.executable, "-u", os.path.join(HERE, "gate.py"), "combine"]
    if todo:
        subprocess.run(combine + ["--texts-only"] + todo)  # compiles only, so nothing has to pause for it
    say("texts and compiled code checked after %.0fs" % (time.time() - start))
    night = [sys.executable, os.path.join(mutation_repo, "tools", "mutation", "night.py")]
    os.environ[gate.NIGHT] = night[1]  # merging and building go on beside it
    try:
        rc = subprocess.run(combine[:-1] + ["master"]).returncode if new_main else 0
        if rc:
            say("master itself does not pass, so the lanes wait: see win-results.md")
            rc = 3 if rc == 1 else rc
        elif todo:
            rc = subprocess.run(combine + todo).returncode
        if owed and rc in (0, 3):
            for b in owed:
                one = subprocess.run(combine + [b]).returncode
                rc = one if one not in (0, 3) else max(rc, one)
    finally:
        subprocess.run(night + ["--resume"], stdout=subprocess.DEVNULL)
    say("%s after %.0fs" % ({0: "all passed", 3: "FAILED or refused, see the results files"}.get(rc, "ERROR, nothing is proven"), time.time() - start))
    publish(tree, "Replay round: %d branches, %s" % (len(todo), {0: "passed", 3: "not all passed"}.get(rc, "no result")))
    say("done after %.0fs" % (time.time() - start))
    return rc


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--until", help="YYYY-MM-DD HH:MM")
    p.add_argument("--every", type=float, default=120, help="minutes from start to start")
    p.add_argument("--once", action="store_true")
    p.add_argument("--in-copy", help=argparse.SUPPRESS)  # the repo whose mutation run pauses
    a = p.parse_args()
    if a.in_copy:
        return one_round(machine.REPO, a.in_copy)
    if not machine.REPLAYS_HERE:
        p.error("this computer does not replay for the lanes")
    if not a.once and not a.until:
        p.error("--until or --once")
    end = datetime.datetime.strptime(a.until, "%Y-%m-%d %H:%M") if a.until else None
    tree = machine.REPO + "-rounds"
    if not os.path.exists(tree):
        git(machine.REPO, "worktree", "add", "--detach", tree, "origin/" + SHARED)
    gate.copy_vendor(tree)
    watcher = None if a.once else subprocess.Popen([sys.executable, "-u", os.path.join(HERE, "trials.py"), "--watch", "5"])
    try:
        return go_on(a, end, tree)
    finally:
        if watcher:
            watcher.terminate()


def go_on(a, end, tree):
    """Round after round, until the end."""
    while True:
        start = time.time()
        try:
            machine.need_space(machine.LEAST_SPACE + 3)  # a round writes, too: better not start than stop in the middle
            follow(tree)
            subprocess.run([sys.executable, "-u", os.path.join(tree, "tools", "refactoring", "rounds.py"), "--in-copy", machine.REPO], cwd=tree)
        except Exception as e:  # no network, for example: the next round does it
            say("ERROR %s" % e)
        if a.once:
            return 0
        following = start + a.every * 60
        if datetime.datetime.fromtimestamp(following) >= end:
            say("the next round would start after the end")
            return 0
        while time.time() < following:
            time.sleep(max(0, min(900, following - time.time())))
            if time.time() < following - 60:
                between(tree, machine.REPO)


if __name__ == "__main__":
    sys.exit(main())
