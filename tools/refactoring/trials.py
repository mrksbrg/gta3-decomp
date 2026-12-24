#!/usr/bin/env python
"""Drafts of a lane without the campaign's compiler: is each of them identical code there?

    python tools/refactoring/trials.py            # new commits of campaign/<lane>-try, -try-2, ...

Another compiler finds changes identical that this one does not. So such a lane pushes drafts that
can only pass as identical code to a trial branch, one step a commit, and commits those that are
identical here on its real branch. A trial branch is never merged, played or made a pull request.

Each commit is compared with its parent like a lane's step (identical.py with the other settings of
an #if, wrapped.py) and gets one line in <lane>-results.md. Only compiles, so rounds.py calls it
between the rounds and never while games run.
"""

import datetime
import os
import re
import sys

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


def main():
    """How many commits were compared."""
    todo = waiting()
    cc = identical.Compiler() if todo else None
    for lane, commits in todo.items():
        for c in commits:
            write(lane, c, compared(cc, c))
    return sum(len(c) for c in todo.values())


if __name__ == "__main__":
    print("%d compared" % main())
