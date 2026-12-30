#!/usr/bin/env python
"""Recipe N: delete code that no build setting compiles.

    python tools/refactoring/dead.py            # may the uncommitted changes be such a step?
    python tools/refactoring/dead.py COMMIT...  # were these?

Only blocks in APPROVED, each approved by the owner of the campaign, and only if

  - the block is under `#if 0`, or under a macro that its own file defines, once and before its first
    use. If a condition is around the #define (`#ifndef PS2_MENU` around a whole file), every use is
    within the same branch of it, so that no use is compiled without the #define. The macro is undefined nowhere, and defined nowhere else in
    src or the build files. Another .cpp file may define it for itself if no file includes that file
  - with this one condition resolved, the file is the same, line by line, before and after
  - nothing is added, except # lines of the condition itself, and something is deleted
  - for a macro, all that changes is in the approved function, or is its #define, once nothing uses it
  - the compiled code is identical (step.py and the round check that with identical.py)
"""

import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import splits  # noqa: E402

RECIPE = "N"
# file: the one it was in at the start. macro: None for `#if 0`, whose block has to hold `text`
Block = collections.namedtuple("Block", "function file macro text approved")
APPROVED = (
    Block("CStreaming::LoadAllRequestedModels", "src/core/Streaming.cpp", None, "CStreaming::LoadAllRequestedModels(bool priority)", "2026-12-24 09:51"),
    Block("CMenuManager::ProcessButtonPresses", "src/core/Frontend.cpp", "TIDY_UP_PBP", None, "2026-12-24 09:51"),
)
WORDS = re.compile(r"\s*#\s*(\w+)\s*(.*?)\s*$")


class Refused(Exception):
    pass


def closing(rows, i):
    """The line of the #endif of the #if in line `i`."""
    depth = 0
    for k in range(i, len(rows)):
        m = WORDS.match(rows[k])
        if m and m.group(1) in ("if", "ifdef", "ifndef"):
            depth += 1
        elif m and m.group(1) == "endif":
            depth -= 1
            if not depth:
                return k
    raise Refused("an #if without its #endif")


def resolve(text, block):
    """[(line number, line)] of what is left of a file when the block's condition is decided."""
    text = text.replace("\r\n", "\n")
    raw, rows = text.split("\n"), cppscan.blank(text).split("\n")
    out, stack, defined, macro = [], [], None, block.macro  # stack: [(ours, compiled, which branch)]
    word = re.compile(r"\b%s\b" % re.escape(macro)) if macro else None
    for i, row in enumerate(rows):
        m = WORDS.match(row)
        kind, rest = m.groups() if m else ("", "")
        rest = re.sub(r"//.*|/\*.*?\*/", "", rest).strip()
        live = all(on for _, on, _ in stack)
        if kind in ("if", "ifdef", "ifndef"):
            on = None
            if macro and word.search(rest):
                if defined is None or [w for _, _, w in stack][:len(defined)] != defined:
                    raise Refused("line %d uses %s where it may not be defined" % (i + 1, macro))
                on = {"ifdef " + macro: True, "ifndef " + macro: False, "if defined(%s)" % macro: True, "if !defined(%s)" % macro: False}.get(
                    kind + " " + re.sub(r"\s", "", rest))
                if on is None:
                    raise Refused("line %d is more than a test of %s" % (i + 1, macro))
            elif not macro and kind == "if" and rest == "0" and block.text in "\n".join(raw[i:closing(rows, i)]):
                on = False
            stack.append((on is not None, on is not False, i))
            if on is not None:
                continue
        elif kind in ("else", "elif", "endif"):
            if not stack:
                raise Refused("line %d: an #%s without its #if" % (i + 1, kind))
            ours, on, _ = stack.pop()
            if ours and kind == "elif":
                raise Refused("line %d: an #elif of the condition" % (i + 1))
            if kind != "endif":
                stack.append((ours, not on if ours else True, i))
            if ours:
                continue
        elif macro and kind and word.search(rest):
            if kind != "define" or rest != macro or defined is not None or any(ours for ours, _, _ in stack):
                raise Refused("line %d: %s has to be defined once, without a value" % (i + 1, macro))
            defined = [w for _, _, w in stack]
            continue
        elif macro and word.search(row):
            raise Refused("line %d uses %s outside a condition" % (i + 1, macro))
        if live:
            out.append((i + 1, raw[i].rstrip()))
    if stack:
        raise Refused("an #if without its #endif")
    return out


def around(text, block):
    """The lines before and after the approved function, without the macro's #define."""
    left = resolve(text, block)
    found = [f for f in splits.functions("\n".join(l for _, l in left)) if f.name == block.function]
    if len(found) != 1:
        raise Refused("%s is there %d times" % (block.function, len(found)))
    a, b = left[found[0].start - 1][0], left[found[0].end - 1][0]
    rows = text.replace("\r\n", "\n").split("\n")
    define = re.compile(r"\s*#\s*define\s+%s\b" % re.escape(block.macro))
    return [[l.rstrip() for l in part if not define.match(l)] for part in (rows[:a - 1], rows[b:])]


def elsewhere(macro, rel, tip=None):
    """Raises Refused if something outside `rel` can decide the macro."""
    ref = [tip] if tip else []
    names = (guard.git("grep", "-l", "-w", "-e", macro, *(ref + ["--", ".", ":!docs", ":!tools"])) or "").split("\n")
    for n in [n[len(tip) + 1:] if tip else n for n in names if n]:
        if n == rel:
            continue
        name = re.escape(os.path.basename(n))
        if not (n.startswith("src/") and n.endswith(".cpp")):
            raise Refused("%s is also in %s" % (macro, n))
        if guard.git("grep", "-l", "-E", "-e", r"#[[:space:]]*include.*[^[:alnum:]_]%s" % name, *(ref + ["--", "src"])):
            raise Refused("%s is also in %s, which another file includes" % (macro, n))
    name = re.escape(os.path.basename(rel))
    if guard.git("grep", "-l", "-E", "-e", r"#[[:space:]]*include.*[^[:alnum:]_]%s" % name, *(ref + ["--", "src"])):
        raise Refused("%s is included by another file" % rel)


def compare(before, after, block):
    """Raises Refused if the two versions of a file differ in more than the block's dead lines."""
    a, b = resolve(before, block), resolve(after, block)
    for (n, x), (_, y) in zip(a, b):
        if x != y:
            raise Refused("line %d is compiled, or is not part of the approved block: %s" % (n, x.strip()[:80]))
    if len(a) != len(b):
        raise Refused("%d lines are left with the condition decided, %d before" % (len(b), len(a)))
    old, new = [collections.Counter(l.rstrip() for l in t.replace("\r\n", "\n").split("\n")) for t in (before, after)]
    for l in new - old:
        if not (block.macro and re.match(r"\s*#\s*(ifdef|ifndef|else|endif)\b", l)):
            raise Refused("a new line: %s" % l.strip()[:80])
    if sum(new.values()) >= sum(old.values()):
        raise Refused("nothing is deleted")
    if block.macro and around(before, block) != around(after, block):
        raise Refused("something outside %s is deleted, which is not approved" % block.function)


def approved(rel, tip=None, function=None):
    """The approved blocks of a file, wherever a split has moved them."""
    return [b for b in APPROVED if b.file == splits.root(rel, tip) and function in (None, b.function)]


def check(files, base="HEAD", tip=None, function=None):
    """-> the approved Block that these changes delete from, or raises Refused."""
    if len(files) != 1:
        raise Refused("one file at a time")
    rel = files[0]
    before = guard.git("show", "%s:%s" % (base, rel))
    after = guard.git("show", "%s:%s" % (tip, rel)) if tip else guard.before_after(rel, base)[1]
    if not before or not after:
        raise Refused("%s is new or gone" % rel)
    blocks, why = approved(rel, tip, function), "nothing in %s%s is on the list of approved blocks" % (rel, " for " + function if function else "")
    for b in blocks:
        try:
            compare(before, after, b)
            if b.macro:
                elsewhere(b.macro, rel, base)
                elsewhere(b.macro, rel, tip)
            return b
        except Refused as e:
            why = str(e)
    raise Refused(why)


def reader(block):
    """For identical.check(): a file's text with empty lines for what goes when the condition is decided."""
    def read(rel, text):
        left = dict(resolve(text, block))
        return "\n".join(left.get(n, "") for n in range(1, text.count("\n") + 2))
    return read


def is_one(message):
    return "\nRecipe: %s\n" % RECIPE in message


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        files = guard.git("diff", "--name-only", c + "^", c, "--", "src").split() if c else guard.changed_files()
        try:
            b = check(files, c + "^" if c else "HEAD", c)
            print("%sok, only never-compiled lines of %s, approved %s" % (c + " " if c else "", b.function, b.approved))
        except (Refused, splits.Unmatched) as e:
            print("%sREFUSED: %s" % (c + " " if c else "", e))
            bad += 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
