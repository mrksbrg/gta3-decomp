#!/usr/bin/env python
"""Another lane on this computer: a git worktree in which one more session can work.

    python tools/refactoring/lane.py win2            # makes ../gta3-win2 on branch campaign/win2-01
    python tools/refactoring/lane.py win2 --round 3  # branch campaign/win2-03

Copies vendor/ (submodules) and this copy's machine settings, and names the lane. Share out
files with backlog.py deal before starting a session in it.
"""

import argparse
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gate  # noqa: E402
import machine  # noqa: E402


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("lane")
    p.add_argument("--round", type=int, default=1)
    a = p.parse_args()
    if not re.match(r"[a-z]+\d*$", a.lane) or a.lane == machine.LANE:
        raise SystemExit("a lane name is letters and a number, and not this copy's own (%s)" % machine.LANE)
    tree = "%s-%s" % (re.sub(r"-%s$" % machine.LANE, "", machine.REPO), a.lane)
    if os.path.exists(tree):
        raise SystemExit(tree + " exists already")
    branch = "campaign/%s-%02d" % (a.lane, a.round)
    subprocess.run(["git", "worktree", "add", "-b", branch, tree, "origin/campaign/win-01"], cwd=machine.REPO, check=True)
    gate.copy_vendor(tree)
    os.makedirs(os.path.join(tree, "build"), exist_ok=True)
    with open(os.path.join(tree, "build", "refactoring-machine.json"), "w") as f:
        json.dump(dict(machine._cfg, lane=a.lane), f, indent=1)
    print("lane %s: %s on %s" % (a.lane, tree, branch))


if __name__ == "__main__":
    main()
