#!/usr/bin/env python
"""Code Health of files in the working tree, compared with a git ref.

    python tools/refactoring/score.py src/renderer/Sprite.cpp            # now vs HEAD
    python tools/refactoring/score.py --review src/renderer/Sprite.cpp   # what is flagged, where
    python tools/refactoring/score.py --all --out docs/refactoring/codehealth-current.csv

Uses the pinned cs-mcp (machine.py), so both machines give the same numbers. The score also
depends on the line endings (Object.cpp: 7.52 with LF, 7.07 with CRLF), and git gives Windows
CRLF. So nothing is scored where it lies: every text is first copied with LF.
"""

import argparse
import csv
import json
import os
import re
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "codehealth"))
import guard  # noqa: E402
import machine  # noqa: E402
from score_all import Client  # noqa: E402


class Scorer:
    def __init__(self):
        self.client = Client(machine.cs_mcp())
        # inside the repository (git-ignored): cs-mcp refuses files outside one
        parent = os.path.join(machine.REPO, "build", "score_tmp")
        os.makedirs(parent, exist_ok=True)
        self.tmp = tempfile.mkdtemp(dir=parent)

    def close(self):
        self.client.close()
        shutil.rmtree(self.tmp, ignore_errors=True)

    def copy(self, rel, text):
        path = os.path.join(self.tmp, os.path.basename(rel))
        with open(path, "wb") as f:
            f.write(text.replace("\r\n", "\n").encode("utf-8"))
        return path

    def _score(self, path):
        """The unrounded score, or None for files without functions. Anything else is an error."""
        text = self.client.text("code_health_score", {"file_path": path})
        m = re.search(r"Code Health score:\s*([0-9]+(?:\.[0-9]+)?)\s*$", text)
        if m and 1 <= float(m.group(1)) <= 10:
            return float(m.group(1))
        if text.strip().endswith("Could not determine Code Health score."):  # no functions
            return None
        raise RuntimeError("cs-mcp gave no score for %s: %s" % (path, text.strip()[-300:]))

    def score_text(self, rel, text):
        return self._score(self.copy(rel, text))

    def score_file(self, rel):
        """The score of a file in the working tree."""
        return self.score_text(rel, guard.before_after(rel)[1])

    def before_after(self, rel, base="HEAD"):
        before, after = guard.before_after(rel, base)
        return (self.score_text(rel, before) if before else None), (self.score_text(rel, after) if after else None)

    def review(self, rel):
        """[(smell, function, details, start line)] of a file in the working tree."""
        text = self.client.text("code_health_review", {"file_path": self.copy(rel, guard.before_after(rel)[1])})
        # one JSON object, whose first key differs between cs-mcp versions
        try:
            data, _ = json.JSONDecoder().raw_decode(text[text.index("{"):])
            data["review"]
        except (ValueError, KeyError, TypeError):
            raise RuntimeError("cs-mcp gave no review for %s: %s" % (rel, text.strip()[-300:]))
        out = []
        for c in data["review"]:
            for f in c.get("functions") or [{}]:
                out.append((c["category"], f.get("title", "(file)"), f.get("details", ""), f.get("start-line", 0)))
        return out


def fmt(s):
    # near 1.0 a real improvement can be in the fourth decimal
    return "-" if s is None else ("%.4f" % s if s < 1.1 else "%.2f" % s)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("files", nargs="*")
    p.add_argument("--base", default="HEAD")
    p.add_argument("--review", action="store_true")
    p.add_argument("--all", action="store_true", help="every tracked file under src/")
    p.add_argument("--out", help="with --all: CSV to write")
    a = p.parse_args()
    s = Scorer()
    try:
        files = [f.replace("\\", "/") for f in a.files]
        if a.all:
            files = [f for f in guard.git("ls-files", "src").split("\n") if f.endswith((".cpp", ".c", ".h"))]
            rows = [(f, sum(1 for _ in open(os.path.join(machine.REPO, f), "rb")),
                     s.score_file(f)) for f in files]
            if a.out:
                with open(a.out, "w", newline="") as fh:
                    csv.writer(fh, lineterminator="\n").writerows([("file", "loc", "score")] + rows)
            scored = [r for r in rows if r[2] is not None]
            loc = sum(r[1] for r in scored)
            print("%d scored, %d at 10, weighted by lines %.2f" % (
                len(scored), sum(1 for r in scored if r[2] >= 10), sum(r[1] * r[2] for r in scored) / loc))
            return 0
        for f in files:
            if a.review:
                print("%s  %s" % (fmt(s.score_file(f)), f))
                for smell, fn, details, line in s.review(f):
                    print("  %-32s %-60s %s" % (smell, "%s:%s" % (fn.split(":")[0] if fn[:1] == "(" else fn, line), details))
            else:
                b, n = s.before_after(f, a.base)
                print("%s -> %s  %s" % (fmt(b), fmt(n), f))
        return 0
    finally:
        s.close()


if __name__ == "__main__":
    sys.exit(main())
