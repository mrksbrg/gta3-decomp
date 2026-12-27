#!/usr/bin/env python
"""Is a new helper the code it replaced? The compiler puts it back into its caller.

    python tools/refactoring/putback.py COMMIT [...]     # commits that added a helper (Recipes E, P, D)

An accepted step often compiles to other code only because the compiler does not put the new helper
back where its lines were. Here every new static or member function of the step gets __forceinline, in
a copy that no branch knows. A step that also puts them into new files is taken in two: first in the old
file, then a plain split. Then identical.py compares that copy with the code before the step: the same
rules for code behind an #if, for other settings and for functions that leave no trace.

This is NOT the played build: its options are changed as printed ("with /Ob1": only functions marked
inline are put into others), and so is the helper. So identical code here says that the lines mean the
same, not that the game's own machine code is the same. Different code says nothing at all. A helper
that the compiler did not put back leaves its call in the code, so it cannot pass.

Exit code 0 = every commit identical with some options, 1 = not, 2 = setup error.
"""

import os
import re
import subprocess
import sys
import tempfile
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import machine  # noqa: E402

EVIDENCE = "Put-back: "  # the line of a commit of Recipe C, D, E or P that rests on this
OPTIONS = ("", " /Ob1", " /O1 /Ob1", " /Od /Ob1")


def git(*args, **more):
    return subprocess.run(("git",) + args, cwd=machine.REPO, check=True, stdout=subprocess.PIPE, **more).stdout.decode().strip()


WRITES = threading.Lock()  # two threads that write the same object at once: "Permission denied" on Windows


def commit_with(base, texts):
    """A commit like `base` with these {file: text}, that no branch or tag names: git removes it some day."""
    with WRITES, tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_INDEX_FILE=os.path.join(d, "index"))
        git("read-tree", base, env=env)
        for f, text in texts.items():
            blob = git("hash-object", "-w", "--stdin", input=text.encode("utf-8", "surrogateescape"))
            git("update-index", "--add", "--cacheinfo", "100644,%s,%s" % (blob, f), env=env)
        who = {"GIT_%s_%s" % (a, b): "putback" for a in ("AUTHOR", "COMMITTER") for b in ("NAME", "EMAIL")}
        return git("commit-tree", git("write-tree", env=env), "-m", "putback", env=dict(env, **who))


def marked(before, after):
    """(after with __forceinline at its new static and member functions, their names)"""
    old = {f.name for f in cppscan.functions(before)}
    names = [f.name for f in cppscan.functions(after) if f.name not in old]
    for name in names:
        what = r"(?m)^(static )?(?=(?!static\b|return\b|else\b|\w*inline\b)[A-Za-z_][\w:<> *&]*\s%s\()" % re.escape(name)
        found = list(re.finditer(what, after))
        if len(found) != 1 or not found[0].group(1) and "::" not in name:
            raise identical.Refused("%s: only one new static or member function of each name can be put back" % name)
        at = found[0].end()
        after = after[:at] + "__forceinline " + after[at:]
    if not names:
        raise identical.Refused("no new function")
    return after, names


class Changed:
    """The compiler with further options. `strict`: see settings.check()."""

    def __init__(self, cc, more, strict=False):
        self.cc, self.more, self.strict = cc, more, strict

    def __getattr__(self, name):
        return getattr(self.cc, name)

    def options(self, rel, played=False):
        return self.cc.options(rel, played) + self.more

    def run(self, args, cwd):
        self.cc.run(args, cwd, 0x4000 if machine.WINDOWS else 0)  # below normal: up to 128 settings, and somebody may be playing


def text_of(commit, f):
    return guard.git("show", "%s:%s" % (commit, f)).replace("\r\n", "\n")


def in_two(base, tip, files):
    """A commit between the two, for a step that also puts its new functions into new files: there they stand in the
    old file, before the first function that changed. From `base` to it is a step in one file, and from it to `tip`
    a plain split."""
    added = guard.git("diff", "--name-only", "--no-renames", "--diff-filter=A", base, tip, "--", "src").split()
    units = [f for f in files if f.endswith(".cpp") and f not in added]
    if len(units) != 1 or not added or any(not f.endswith(".cpp") for f in added):
        raise identical.Refused("not a step in one .cpp file, nor one that puts its new functions into new files")
    before, after = text_of(base, units[0]), text_of(tip, units[0])
    old = {f.name: f for f in cppscan.functions(before)}
    new = [g for f in [after] + [text_of(tip, a) for a in added] for g in cppscan.functions(f) if g.name not in old]
    now = {f.name: f for f in cppscan.functions(after)}
    changed = [f for f in old.values() if f.name in now and now[f.name].text != f.text]
    if not new or not changed or len(old) != len(cppscan.functions(before)):
        raise identical.Refused("no new function, no changed one, or two of one name")
    text = before
    for f in changed:
        if text.count(f.text) != 1:
            raise identical.Refused("%s: not once in the file" % f.name)
        text = text.replace(f.text, now[f.name].text)
    first = min(changed, key=lambda f: f.start)
    text = text.replace(now[first.name].text, "".join(g.text.strip("\n") + "\n\n" for g in new) + now[first.name].text.lstrip("\n"))
    more = {f: text_of(tip, f) for f in files if f.endswith(".h")}
    return commit_with(base, dict(more, **{units[0]: text}))


def check(cc, base, tip, strict=True):
    """A sentence about the options that show identical code. Raises identical.Refused. Only what passes with `strict`
    is evidence for a step."""
    files = [f for f in guard.git("diff", "--name-only", "--no-renames", base, tip, "--", "src").split()]
    units = [f for f in files if f.endswith(".cpp")]
    if len(units) > 1:
        between = in_two(base, tip, files)
        first = check(cc, base, between, strict)
        return "%s. Then a split: %s" % (first, identical.check(cc, files, between, tip))
    if len(units) != 1 or any(not f.endswith((".cpp", ".h")) for f in files):
        raise identical.Refused("not a step in one .cpp file")
    text, names = marked(*(text_of(c, units[0]) for c in (base, tip)))
    copy, why = commit_with(tip, {units[0]: text}), []
    for more in OPTIONS:
        said = "with%s" % (more or " no other options")
        try:
            return "%s put back, %s, not the played build: %s" % (", ".join(names), said, identical.check(Changed(cc, more, strict), files, base, copy))
        except identical.Refused as e:
            if "not the same code" not in str(e):
                raise  # other options change nothing about that
            why.append("%s: %s" % (said, e))
    raise identical.Refused(" | ".join(why))


NAMED = "src/core/common.h"  # its assert() and TRACE() print the name of the function they stand in


def without_names(cc, base, tip, recipe=""):
    """A sentence, or identical.Refused: the same code if assert() does not print the name of its function, before the step and
    after it. A helper that takes an assert along changes that text and nothing else. With the helper put back for the
    recipes that may rest on it."""
    files = guard.git("diff", "--name-only", "--no-renames", base, tip, "--", "src").split()
    if NAMED in files:
        raise identical.Refused("the step changes %s itself" % NAMED)
    pair = [commit_with(c, {NAMED: text_of(c, NAMED).replace("__FUNCTION__", '"name"')}) for c in (base, tip)]
    said = "without the function's name in the text of an assert, not the played build: "
    try:
        return said + identical.check(cc, files, *pair)
    except identical.Refused as e:
        if recipe not in tuple("CEP") or "not the same code" not in str(e) or recipe != "C" and problems(files, base, tip, recipe):
            raise  # with the helper put back the same questions are asked as in check()
    return said + check(cc, *pair)


def every_static(text):
    """The text with __forceinline at each of its static functions, as far as their heads are understood"""
    for name in {f.name for f in cppscan.functions(text) if "::" not in f.name and f.text.startswith("static")}:
        text = re.sub(r"(?m)^(static )(?=(?!\w*inline\b)[A-Za-z_][\w:<> *&]*\s%s\()" % re.escape(name), r"\1__forceinline ", text)
    return text


def on_both_sides(cc, base, tip, recipe):
    """A sentence, or identical.Refused: the same code with all static helpers of the file put back into their callers,
    before the step and after it. For a step that gives work to a helper which was there already, or takes some from it:
    check() puts back only new functions. It asks the same questions as that."""
    files = guard.git("diff", "--name-only", "--no-renames", base, tip, "--", "src").split()
    if recipe not in tuple("CDE") or len(files) != 1 or not files[0].endswith(".cpp"):
        raise identical.Refused("not a step of Recipe C, D or E in one .cpp file")
    against = problems(files, base, tip, recipe, away=True) if recipe != "C" else []  # identical.check() compiles such a file with its switch
    if against:
        raise identical.Refused(against[0])
    pair, why = [commit_with(c, {files[0]: every_static(text_of(c, files[0]))}) for c in (base, tip)], []
    for more in OPTIONS:
        said = "with%s" % (more or " no other options")
        try:
            return "all static helpers put back on both sides, %s, not the played build: %s" % (said, identical.check(Changed(cc, more, True), files, *pair))
        except identical.Refused as e:
            if "not the same code" not in str(e):
                raise
            why.append("%s: %s" % (said, e))
    raise identical.Refused(" | ".join(why))


def of_working_tree(files):
    """A commit like HEAD with these files as they are now."""
    import splits
    return commit_with("HEAD", {f: splits.text_of(f).replace("\r\n", "\n") for f in files})


def is_enough(message):
    """May a commit rest on this? Recipes C, E and P."""
    return re.search(r"(?m)^Recipe: [CEP]$", message) is not None


def problems(files, base="HEAD", tip=None, recipe="E", away=False):
    """What the evidence "replayed lines" asks of a step of Recipe E or P besides runs that execute its lines. For Recipe P
    also that the condition moved word for word from its only place (predicate.py)."""
    import predicate
    import replayed
    return (predicate.problems(files, base, tip) if recipe == "P" else []) + replayed.check(files, base, tip, executed=False, away=away)[0]


def recipe_of(message):
    found = re.search(r"(?m)^Recipe: (\w+)$", message)
    return found.group(1) if found else ""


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
            try:
                print("identical  %s  %s" % (c, check(cc, c + "^", c)), flush=True)
            except identical.Refused as e:
                print("identical  %s  %s  BUT NO EVIDENCE FOR A STEP: %s" % (c, check(cc, c + "^", c, False), e), flush=True)
        except identical.Refused as e:
            bad += 1
            print("says nothing  %s  %s" % (c, e), flush=True)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
