#!/usr/bin/env python
"""Publish which lanes are blocked, as status.json on the branch campaign/status.

    python tools/refactoring/publish_status.py '{"blocked":[{"lane":"mac","since":1798376000,"what":"Disk is full, free some space"}]}'
    python tools/refactoring/publish_status.py --check '{"blocked":[]}'     # only say what would be published

The branch holds that one file and nothing else, and is never merged. It is written with git's plumbing, so no working
tree is touched, and only pushed if something changed, as an ordinary commit on top of the last one. Everybody can read
it: `what` must not name a person or anything private.
"""

import argparse
import json
import re
import subprocess
import sys
import time

import guard

BRANCH = "campaign/status"
FILE = "status.json"
LANES = ("lap1", "lap2", "mac", "win")
MOST = 37  # characters that fit on the watch


class Refused(Exception):
    pass


def whole(x):
    return isinstance(x, int) and not isinstance(x, bool)


def checked(new, old, now):
    """The list to publish. A lane that is still blocked keeps the time that is published for it."""
    if not isinstance(new, dict) or set(new) != {"blocked"} or not isinstance(new["blocked"], list):
        raise Refused('the format is {"blocked": [...]}')
    since, out, seen = {b["lane"]: b["since"] for b in old["blocked"]}, [], set()
    for b in new["blocked"]:
        if not isinstance(b, dict) or set(b) != {"lane", "since", "what"}:
            raise Refused("each entry has lane, since and what: %r" % (b,))
        if b["lane"] not in LANES:
            raise Refused("no such lane: %r" % (b["lane"],))
        if b["lane"] in seen:
            raise Refused("lane %s is there twice" % b["lane"])
        if not whole(b["since"]) or not 0 < b["since"] <= now:
            raise Refused("since is a whole number of Unix seconds, not in the future: %r" % (b["since"],))
        if not isinstance(b["what"], str) or not re.fullmatch(r"[ -~]{1,%d}" % MOST, b["what"]) or not b["what"].strip():
            raise Refused("what has 1 to %d plain ASCII characters: %r" % (MOST, b["what"]))
        seen.add(b["lane"])
        out.append({"lane": b["lane"], "since": since.get(b["lane"], b["since"]), "what": b["what"]})
    return {"blocked": sorted(out, key=lambda b: b["lane"])}


def git(*args, **more):
    p = subprocess.run(("git",) + args, cwd=guard.REPO, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **more)
    if p.returncode:
        raise Refused("git %s: %s" % (args[0], p.stderr.decode("utf-8", "replace").strip()))
    return p.stdout.decode("utf-8").strip()


def published(remote="origin"):
    """(commit, content) of the branch on the server, or (None, nothing blocked)"""
    line = git("ls-remote", remote, "refs/heads/" + BRANCH)
    if not line:
        return None, {"blocked": []}
    git("fetch", "--quiet", "--no-tags", remote, "refs/heads/" + BRANCH)
    tip = git("rev-parse", "FETCH_HEAD")
    return tip, json.loads(git("show", "%s:%s" % (tip, FILE)))


def commit(content, parent):
    text = json.dumps(content, separators=(",", ":")) + "\n"
    blob = git("hash-object", "-w", "--stdin", input=text.encode("ascii"))
    tree = git("mktree", input=("100644 blob %s\t%s\n" % (blob, FILE)).encode("ascii"))
    lanes = ", ".join(b["lane"] for b in content["blocked"])
    return git("commit-tree", tree, *(["-p", parent] if parent else []), input=("Blocked: %s\n" % (lanes or "nothing")).encode("ascii"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("list", help="the whole list as JSON")
    ap.add_argument("--check", action="store_true", help="publish nothing")
    a = ap.parse_args()
    try:
        new = json.loads(a.list)
        tip, old = published()
        content = checked(new, old, int(time.time()))
        print(json.dumps(content))
        if tip and content == old:
            print("already published: %s" % tip[:10])
        elif a.check:
            print("not published: --check")
        else:
            c = commit(content, tip)
            git("push", "--quiet", "--no-follow-tags", "origin", "%s:refs/heads/%s" % (c, BRANCH))  # refused if somebody was faster
            print("published: %s" % c[:10])
    except (Refused, ValueError) as e:
        print("REFUSED: %s" % e)
        return 1


if __name__ == "__main__":
    sys.exit(main())
