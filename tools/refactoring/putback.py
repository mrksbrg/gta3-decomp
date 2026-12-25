#!/usr/bin/env python
"""DRAFT. Is a new helper the code it replaced? The compiler puts it back into its caller.

    python tools/refactoring/putback.py COMMIT [...]     # commits that added a helper (Recipes E, P, D)

An accepted step often compiles to other code only because the compiler does not put the new helper
back where its lines were. Here every new static function of the step gets __forceinline, in a copy
that no branch knows, and identical.py compares that copy with the code before the step: the same
rules for code behind an #if, for other settings and for functions that leave no trace.

This is NOT the played build: its options are changed as printed ("with /Ob1": only functions marked
inline are put into others), and so is the helper. So identical code here says that the lines mean the
same, not that the game's own machine code is the same. Different code says nothing at all.

Exit code 0 = every commit identical with some options, 1 = not, 2 = setup error.
"""

import os
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402

OPTIONS = ("", " /Ob1", " /O1 /Ob1")


def git(*args, **more):
    return subprocess.run(("git",) + args, cwd=machine.REPO, check=True, stdout=subprocess.PIPE, **more).stdout.decode().strip()


def commit_with(base, texts):
    """A commit like `base` with these {file: text}, that no branch or tag names: git removes it some day."""
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_INDEX_FILE=os.path.join(d, "index"))
        git("read-tree", base, env=env)
        for f, text in texts.items():
            blob = git("hash-object", "-w", "--stdin", input=text.encode("utf-8", "surrogateescape"))
            git("update-index", "--add", "--cacheinfo", "100644,%s,%s" % (blob, f), env=env)
        who = {"GIT_%s_%s" % (a, b): "putback" for a in ("AUTHOR", "COMMITTER") for b in ("NAME", "EMAIL")}
        return git("commit-tree", git("write-tree", env=env), "-m", "putback", env=dict(env, **who))


def marked(before, after):
    """(after with __forceinline at its new static functions, their names)"""
    old = {f.name for f in cppscan.functions(before)}
    names = [f.name for f in cppscan.functions(after) if f.name not in old]
    for name in names:
        after, n = re.subn(r"(?m)^static (?=[\w:<> *&]+\s%s\()" % re.escape(name), "static __forceinline ", after)
        if n != 1:
            raise identical.Refused("%s: only one new static function of each name can be put back" % name)
    if not names:
        raise identical.Refused("no new function")
    return after, names


class Changed:
    """The compiler with further options."""

    def __init__(self, cc, more):
        self.cc, self.more = cc, more

    def __getattr__(self, name):
        return getattr(self.cc, name)

    def options(self, rel, played=False):
        return self.cc.options(rel, played) + self.more


def check(cc, base, tip):
    """A sentence about the options that show identical code. Raises identical.Refused."""
    files = [f for f in guard.git("diff", "--name-only", base, tip, "--", "src").split()]
    if len(files) != 1 or not files[0].endswith(".cpp"):
        raise identical.Refused("not a step in one .cpp file")
    before, after = (guard.git("show", "%s:%s" % (c, files[0])).replace("\r\n", "\n") for c in (base, tip))
    text, names = marked(before, after)
    copy, why = commit_with(tip, {files[0]: text}), []
    for more in OPTIONS:
        said = "with%s" % (more or " no other options")
        try:
            return "%s put back, %s, not the played build: %s" % (", ".join(names), said, identical.check(Changed(cc, more), files, base, copy))
        except identical.Refused as e:
            why.append("%s: %s" % (said, e))
    raise identical.Refused(" | ".join(why))


def main():
    if len(sys.argv) < 2 or sys.argv[1].startswith("-"):
        print(__doc__)
        return 2
    try:
        cc = identical.Compiler()
    except RuntimeError as e:
        print("setup error: %s" % e)
        return 2
    bad = 0
    for c in sys.argv[1:]:
        try:
            print("identical  %s  %s" % (c, check(cc, c + "^", c)), flush=True)
        except identical.Refused as e:
            bad += 1
            print("says nothing  %s  %s" % (c, e), flush=True)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
