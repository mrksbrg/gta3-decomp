#!/usr/bin/env python
"""A trial of four relaxed rules: one lane, one round, then never again without the owner's word.

    python tools/refactoring/trial.py                       # is the trial open, and how many steps has it?
    python tools/refactoring/trial.py --list BASE..TIP      # its steps: commit, rule, files, gain, undone or not
    python tools/refactoring/step.py --trial return ...     # a step that needs one of the rules

  return        a block with a `return` in it may move into a function, word by word, although the compiled code may
                differ: the helper returns true where the block returned and false at its end, the call reads
                if(Helper(...)) return <constant>; or a bare return. logic.py has to find old and new the same, nobody's
                reading replaces that, and the step is "not proven". Not in code that the played build leaves out.
  declaration   a split may add one line that declares a function of the original, and constant tables of several
                lines may stand unchanged in both files. The compiled code still has to be the same.
  left-out      code that the played build leaves out may move, and a new helper may stand in an #if that no build
                here compiles, if everybranch.py finds old and new the same in every branch.
  long series   a series with a goal score (series.py open --target 9.0) may have up to 60 steps. It is undone if it
                does not reach that score.

Every such commit says so in a line "Trial: ...". A step without that line is judged by the usual rules, and so is a
commit that says it but is no part of the trial. step.py stops taking them when the time is over or the number is reached.
"""

import argparse
import collections
import csv
import functools
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

ROUND = 41
LANE = "mac"
AFTER = "71c33399e2b1ef25fb82cbd9f25801eb68a40095"  # the last commit of round 40: trial steps come after it
UNTIL = 1798408800  # 27 December 2026, 23:00 in Central Europe
LAST = "778db939c3a6c2468747c132260f5bd92d908d61"  # the trial ended here, before that time: nothing later is part of it
MOST = 100  # steps
LONG = 60  # steps of a series with a goal score
RETURN, DECLARATION, LEFT_OUT, SERIES = KINDS = ("return", "declaration", "left-out", "long series")
LINE = "Trial: "
NOW = set()  # the rules that the step in the working tree asks for (step.py --trial)


def kinds_in(message):
    m = re.search(r"(?m)^%s(.*)$" % LINE, message or "")
    return [k.strip() for k in m.group(1).split(",")] if m else []


@functools.lru_cache(None)
def about(commit):
    """(its rules, why it is no part of the trial or "")"""
    text = guard.git("log", "-1", "--format=%ct%n%B", commit) or "0\n"
    when, _, message = text.partition("\n")
    kinds, lane = kinds_in(message), (re.search(r"(?m)^Lane: (\S+)", message) or ["", ""])[1]
    if not kinds:
        return (), ""
    odd = [k for k in kinds if k not in KINDS]
    why = "there is no such rule: %s" % ", ".join(odd) if odd else "only lane %s takes part" % LANE if lane != LANE else \
        "it was made after the end of the trial" if int(when) > UNTIL else \
        "it does not come after %s" % AFTER[:10] if guard.git("merge-base", "--is-ancestor", AFTER, commit) is None else \
        "the trial ended at %s" % LAST[:10] if guard.git("merge-base", "--is-ancestor", commit, LAST) is None else ""
    return tuple(kinds), why


def allows(kind, tip=None):
    """May this step use the rule? `tip`: its commit, or None for the working tree"""
    if tip is None:
        return kind in NOW
    kinds, why = about(tip)
    return kind in kinds and not why


def steps(tip="HEAD"):
    """The trial steps that are in this branch and were not taken back"""
    if guard.git("merge-base", "--is-ancestor", AFTER, tip) is None:
        return []
    found = (guard.git("log", "--format=%H", "--grep=^" + LINE, AFTER + ".." + tip, "--", "src") or "").split()
    gone = guard.reverted(AFTER + ".." + tip) if found else set()
    return [c for c in found if c not in gone]


def closed(now=None, count=None):
    """Why step.py takes no more of these steps, or "" """
    if machine.LANE != LANE:
        return "the trial is for lane %s only" % LANE
    if LAST and now is None and count is None:
        return "the trial ended at %s: the usual rules hold until the owner decides" % LAST[:10]
    if (time.time() if now is None else now) > UNTIL:
        return "the trial is over since %s: the usual rules hold until the owner decides" % time.strftime("%Y-%m-%d %H:%M", time.localtime(UNTIL))
    if count is None and guard.git("merge-base", "--is-ancestor", AFTER, "HEAD") is None:
        return "this branch does not hold %s, after which the trial begins" % AFTER[:10]
    n = len(steps()) if count is None else count
    return "the trial has its %d steps: the usual rules hold until the owner decides" % MOST if n >= MOST else ""


# ---------------------------------------------------------------------------
# what a step does

CONSTANT = r"(?:true|false|nil|NULL|-?\d+(?:\.\d*)?[fF]?|[A-Z][A-Z0-9_]+)"
ARGS = r"\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)"


def tokens(code):
    return " ".join(re.findall(r"\w+|[^\w\s]", code))


def moved_returns(before, after):
    """[(new function, why the rule does not cover it or "")] of those that took a `return` along: they have one before their
    end, and the call decides about a `return` of its caller."""
    old = {f.name: cppscan.blank(f.text) for f in cppscan.functions(before)}
    now = [(f, cppscan.blank(f.text)) for f in cppscan.functions(after)]
    out = []
    for f, code in now:
        if f.name in old or "{" not in code:
            continue
        head, body = code[:code.index("{")], code[code.index("{") + 1:code.rindex("}")]
        if len(re.findall(r"\breturn\b", body)) < 2 and not re.search(r"\breturn\s*;", body):
            continue
        call = r"\bif\s*\(\s*(!?)\s*(?:\w+(?:\.|->|::))*%s\s*(%s)\s*\)\s*\{?\s*return\b([^;]*);" % (re.escape(f.name.split("::")[-1]), ARGS)
        found = [(g.name, m) for g, text in now if g is not f for m in re.finditer(call, text)]
        if found:
            out.append((f.name, uncovered(head, body, found, old)))
    return out


def uncovered(head, body, calls, old):
    """The block has to move word by word, with one constant for every `return` in it"""
    values = [v.strip() for v in re.findall(r"\breturn\b([^;]*);", body)]
    if len(calls) != 1:
        return "it is called %d times: only a block that moves has one call" % len(calls)
    caller, m = calls[0]
    value = m.group(3).strip()
    if m.group(1) or not re.match(r"\s*(static\s+)?bool\b", head) or not re.search(r"\breturn\s+false\s*;\s*$", body) or set(values[:-1]) != {"true"}:
        return "it has to return true where the block returned and false at its end, and the call reads if(Helper(...)) return <constant>;"
    if value and not re.match(CONSTANT + "$", value):
        return "the call returns `%s`, which is no constant" % value
    if caller not in old:
        return "%s, which calls it, is new" % caller
    block = tokens(re.sub(r"\breturn\s+true\s*;", "return %s;" % value, body[:body.rindex("return")]))
    given, taken = m.group(2)[1:-1].split(","), re.findall(r"(\w+)\s*(?=,|$)", head[head.index("(") + 1:head.rindex(")")])
    if len(given) == len(taken) and given[0].strip() == "this" and "this" not in block.split():  # a static helper gets the object as its first parameter
        block = re.sub(r"\b%s\b" % re.escape(taken[0]), "this", block)
    if (" " + block + " ") not in " " + tokens(old[caller]) + " ":
        return "its block does not stand in the old %s word by word, with `return%s;` at the same places" % (caller, " " + value if value else "")
    return ""


TABLE = re.compile(r"^(?:static )?const \w[\w ]*[ *]\w+[ \t]*(?:\[[^\]\n]*\])+[ \t]*=[ \t]*\n?\{\n.*?^\};", re.M | re.S)


def joined(text):
    """The text with each constant table outside a function in one line, so that it is moved or repeated as a whole. The lines keep their numbers."""
    return TABLE.sub(lambda m: " ".join(cppscan.blank(m.group(0), True).split()) + "\n" * m.group(0).count("\n"), text)


def repeated(old, parts):
    """The tables that stand in more than one file of a split"""
    name = lambda t: re.search(r"(\w+)[ \t]*\[", t).group(1)  # noqa: E731
    n = collections.Counter(name(m.group(0)) for t in parts for m in TABLE.finditer(t))
    return sorted(k for k in n if n[k] > 1 and any(name(m.group(0)) == k for m in TABLE.finditer(old)))


def files_of(base, tip):
    return guard.git("diff", "--name-only", "--no-renames", base, *([tip] if tip else []), "--", "src").split() if tip else guard.changed_files()


def texts(f, base, tip):
    import splits
    return (guard.git("show", "%s:%s" % (base, f)) or "").replace("\r\n", "\n"), (splits.text_of(f, tip) or "").replace("\r\n", "\n")


def helper_inside(f, base, tip):
    """Does the file get a function inside an #if of its own?"""
    import wrapped
    try:
        return f.endswith(".cpp") and bool(wrapped.found(*texts(f, base, tip)))
    except wrapped.Refused:
        return True


def same_everywhere(files, base="HEAD", tip=None, recipe="E"):
    """Why code that the played build leaves out may not change like this, or "" """
    import everybranch
    return "; ".join(everybranch.check(files, base, tip, recipe)[0][:3])


def returns_problem(files, base="HEAD", tip=None):
    """Why a step with the rule "return" may not stay, or "". What logic.py cannot confirm stays refused."""
    import everybranch
    import identical
    import leftout
    import logic
    import samewords
    pairs = {f: texts(f, base, tip) for f in files}
    took = [(n, why) for f, p in pairs.items() if f.endswith((".cpp", ".c")) and p[0] for n, why in moved_returns(*p)]
    if not took:
        return "no block with a return moves here: leave out --trial return"
    odd = ["%s: %s" % x for x in took if x[1]]
    if odd:
        return "; ".join(odd)
    away = leftout.of(files, base, tip) or [f for f in files if identical.other_home(f, tip)]
    if away:
        return "the rule about blocks with a return is not for code that the played build leaves out: " + "; ".join(away[:3])
    odd = logic.check(files, base, tip)
    if not odd and samewords.has_settings(files, base, tip):
        odd = everybranch.by_logic({f: p for f, p in pairs.items() if f.endswith((".cpp", ".c", ".h"))}, base, tip)
    return "logic.py does not find old and new the same: " + "; ".join(odd[:3]) if odd else ""


def problem(kinds, files, base="HEAD", tip=None, recipe="E"):
    """Why the step may not use these rules, or "" """
    import leftout
    import splits
    import unplayed
    if RETURN in kinds:
        why = returns_problem(files, base, tip) if recipe == "E" else "the rule about blocks with a return is not for Recipe %s" % recipe
        if why:
            return why
    if DECLARATION in kinds:
        if recipe != "S":
            return "only a split may add a declaration or repeat a table"
        new = [f for f in files if guard.git("cat-file", "-e", "%s:%s" % (base, f)) is None]
        old = [f for f in files if f not in new and f.endswith((".cpp", ".c"))]
        why = splits.recheck(tip) if tip else splits.check_split(files)[0]
        if why:
            return why
        if not splits.DECLARED and not (old and repeated(texts(old[0], base, tip)[0], [texts(f, base, tip)[1] for f in old + new if f.endswith((".cpp", ".c"))])):
            return "it adds no declaration and repeats no table: leave out --trial declaration"
    if LEFT_OUT in kinds:
        import identical
        if not leftout.of(files, base, tip) and not unplayed.of(files, base, tip) and not any(identical.other_home(f, tip) or helper_inside(f, base, tip) for f in files):
            return "it changes nothing that the played build leaves out: leave out --trial left-out"
        return same_everywhere(files, base, tip, recipe)
    return ""


def of_commit(commit):
    """What a round has against a commit that says "Trial:", or "" """
    kinds, why = about(commit)
    if not kinds:
        return ""
    if why:
        return "no part of the trial: " + why
    recipe = (re.search(r"(?m)^Recipe: (\S+)", guard.git("log", "-1", "--format=%B", commit)) or ["", "E"])[1]
    return problem(kinds, files_of(commit + "^", commit), commit + "^", commit, recipe)


def table(span):
    base, _, tip = span.partition("..")
    gone, out = guard.reverted(span), []
    for c in (guard.git("log", "--reverse", "--format=%H", "--grep=^" + LINE, span, "--", "src") or "").split():
        text = guard.git("log", "-1", "--format=%B", c)
        field = lambda n: (re.search(r"(?m)^%s: (.*)" % n, text) or ["", ""])[1]  # noqa: E731
        out.append([c, field("Trial"), field("Recipe"), " ".join(files_of(c + "^", c)), field("Code-Health"), "undone" if c in gone else "kept"])
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--list", metavar="BASE..TIP")
    a = p.parse_args()
    if a.list:
        w = csv.writer(sys.stdout, lineterminator="\n")
        w.writerows([["commit", "rule", "recipe", "files", "score", "result"]] + table(a.list))
        return 0
    why = closed()
    print(why or "open for lane %s until %s, %d of %d steps made. The trial round is %d." % (
        LANE, time.strftime("%Y-%m-%d %H:%M", time.localtime(UNTIL)), len(steps()), MOST, ROUND))
    return 1 if why else 0


if __name__ == "__main__":
    sys.exit(main())
