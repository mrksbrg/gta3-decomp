#!/usr/bin/env python
"""Drafts of a lane without the campaign's compiler: is each of them identical code there?

    python tools/refactoring/trials.py            # new commits of campaign/<lane>-try, -try-2, ...
    python tools/refactoring/trials.py --watch 5  # every 5 minutes, and publishes every result at once

Another compiler finds changes identical that this one does not. So such a lane pushes drafts that
can only pass as identical code to a trial branch, one step a commit, and commits those that are
identical here on its real branch. A trial branch is never merged, played or made a pull request.

Each commit is compared with its parent like a lane's step (identical.py with the other settings of
an #if, wrapped.py) and gets one line in <lane>-results.md. That only compiles one file, so rounds.py lets
it watch beside the rounds, also while games run. It works in a copy of its own (<repo>-trials), which
follows campaign/win-01 and takes the compiler and flags from the build of <repo>.
"""

import argparse

import datetime
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import wrapped  # noqa: E402

BRANCH = re.compile(r"^origin/campaign/([a-z]+\d*)-try(-\d+)?$")
HEADING = "## Trials, newest first\n\n"


def section(text):
    """(before, trial lines, after); an empty section after the lines of the rounds if there is none."""
    if HEADING in text:
        start = text.index(HEADING) + len(HEADING)
        end = start + re.match(r"(?:- .*\n)*", text[start:]).end()
        return text[:start], text[start:end], text[end:]
    at = text.index(gate.ROUNDS) + len(gate.ROUNDS) if gate.ROUNDS in text else len(text)
    at += re.match(r"(?:- .*\n)*", text[at:]).end()
    before = text[:at].rstrip("\n") + "\n\n" + HEADING
    return before, "", "\n" + text[at:].lstrip("\n")


def path(lane):
    return os.path.join(machine.REPO, gate.RESULTS % lane)


def waiting():
    """{lane: [commit]} that have no line yet, oldest first."""
    refs = guard.git("for-each-ref", "--format=%(refname:short)", "refs/remotes/origin/campaign").split()
    real = ["^" + b for b in refs if not BRANCH.match(b)] + ["^" + gate.MAIN]
    out = {}
    for lane in sorted({BRANCH.match(b).group(1) for b in refs if BRANCH.match(b)}):
        tips = [b for b in refs if BRANCH.match(b) and BRANCH.match(b).group(1) == lane]
        known = section(open(path(lane), encoding="utf-8").read())[1] if os.path.exists(path(lane)) else ""
        commits = guard.git("rev-list", "--reverse", "--no-merges", *(tips + real + ["--", "src"])).split()
        new = [c for c in commits if c not in known]
        if new:
            out[lane] = new
    return out


def compared(cc, commit):
    """Why this commit is not identical, or ""."""
    try:
        bad = identical.check_commits(cc, [commit])
        return bad[0][1] if bad else wrapped.in_commit(cc, commit)
    except Exception as e:  # it does not compile, for example: that is an answer, too
        return "not compared: %s" % e


def write(lane, commit, why):
    text = open(path(lane), encoding="utf-8").read() if os.path.exists(path(lane)) else gate.HEAD % lane
    before, lines, after = section(text)
    line = "- %s %s `%s` %s%s\n" % (datetime.datetime.now().strftime("%Y-%m-%d %H:%M"), "NOT IDENTICAL" if why else "IDENTICAL", commit,
                                   gate.one_line(commit).split(" ", 1)[1], ": " + " ".join(why.split()) if why else "")
    with open(path(lane), "w", encoding="utf-8", newline="\n") as f:
        f.write(before + line + lines + after)


def compare_all(build=machine.REPO, publish=lambda: None):
    """How many commits were compared. `build`: the folder whose build tells the compiler and flags."""
    todo = waiting()
    cc = identical.Compiler(build) if todo else None
    for lane, commits in todo.items():
        for c in commits:
            write(lane, c, compared(cc, c))
            publish()
    return sum(len(c) for c in todo.values())


def watch(minutes, turns=None):
    """Looks for new drafts again and again; `turns`: how often, for the tests."""
    import rounds
    tree = machine.REPO + "-trials"
    if not os.path.exists(tree):
        rounds.git(machine.REPO, "worktree", "add", "--detach", tree, "origin/" + rounds.SHARED)
    gate.copy_vendor(tree)
    while turns is None or turns > 0:
        start = time.time()
        try:
            rounds.follow(tree)
            subprocess.run([sys.executable, "-u", os.path.join(tree, "tools", "refactoring", "trials.py"), "--build-of", machine.REPO], cwd=tree)
        except Exception as e:  # no network, for example
            rounds.say("trials: ERROR %s" % e)
        turns = turns and turns - 1
        if turns is None or turns:
            time.sleep(max(0, start + minutes * 60 - time.time()))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--watch", type=float, metavar="MINUTES")
    p.add_argument("--build-of", help=argparse.SUPPRESS)  # called by --watch, in the copy: publishes every result
    a = p.parse_args()
    if a.watch:
        return watch(a.watch)
    import rounds
    n = compare_all(a.build_of, lambda: rounds.publish(machine.REPO, "Trial branch compared")) if a.build_of else compare_all()
    if n or not a.build_of:
        rounds.say("%d drafts compared" % n)


if __name__ == "__main__":
    sys.exit(main())
