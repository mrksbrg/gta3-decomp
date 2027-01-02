#!/usr/bin/env python
"""One refactoring step: every check in one command, and the commit if they all pass.

    python tools/refactoring/step.py --recipe E --function CSprite::RenderOneXLUSprite
    python tools/refactoring/step.py --recipe E --function CSprite::RenderOneXLUSprite --commit

Checks the uncommitted changes under src/, cheapest first, and stops at the first failure:

  1. scope    the recipe is in the playbook, the files are this lane's, and for
              one-function recipes no other existing function changed
              a function with two random-number calls in one expression is replayed at
              once, and refused where that is impossible (order.py, drawn.py)
              a new helper gives back at most two values (Recipes E and D: three), and the calls of a helper made by
              Recipe D differ in at most one (outputs.py)
              a split (Recipe S) moves functions and lines unchanged, keeps every static
              and #if condition, and is replayed at once (splits.py)
              grouped arguments and merged near-duplicates (Recipes A and M) only where runs
              execute every changed line, and are replayed at once (reach.py)
              never-compiled code is deleted (Recipe N) only from the blocks that the owner approved,
              and only with identical code (dead.py)
  2. guard    no literal, operator or #if line removed (guard.py)
  3. score    the file's Code Health went up (score.py); with --series, only recorded
  4. mutants  where mutants were tested on the changed lines, some were killed (tested.py)
  5. build    it compiles, with no warning that was not there before
              and, on a Windows computer, each changed file still compiles where it did with each #if
              switch that stands in it turned over (everyswitch.py)
              and, unless the compiled code is the same, no two calls of one expression whose order may matter
              run in another order than before, in any function of the changed files (callorder.py)
  6. replay   the runs that execute the changed functions match the baseline (gate.py)

A function that is not in ready-functions.csv has no test that is known to protect it, and
neither have changed lines whose mutants all survived. Such a step passes if the compiled code
stays exactly the same (identical.py), which takes the place of checks 4 and 6. Otherwise it
passes if runs execute every changed and added line (replayed.py), and is then replayed as a
sensitive step. Both are found out by itself. A computer without the campaign's Windows compiler
commits a step that has only the first kind of evidence as "Evidence: identical code, pending";
a Windows computer checks it before the merge. A Windows computer compares the compiled code of
every other step too, except splits, Recipes A and M and changed headers: where it is the same, the commit says so
and needs no replay of its own. Where it differs, nothing changes for a ready function.
--identical asks for this evidence on a computer without that compiler.

With --commit, a step that passes is committed with its measurements as trailers. On a
computer that does not replay (machine.REPLAYS_HERE), or with --defer-replay, the commit says
"Replay: pending". It must pass gate.py range or combine before it is merged, and gate.py
pending lists it until then. Nothing is ever reverted for you.

Exit code 0 = passed, 1 = a check failed, 2 = setup error, 3 = no harness run executes the
changed code (not committed unless --accept-unprotected).
"""

import argparse
import csv
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import copied  # noqa: E402
import copies  # noqa: E402
import cases  # noqa: E402
import commandtable  # noqa: E402
import cppscan  # noqa: E402
import gate  # noqa: E402
import callcheck  # noqa: E402
import callorder  # noqa: E402
import dead  # noqa: E402
import everybranch  # noqa: E402
import drawn  # noqa: E402
import everyswitch  # noqa: E402
import fromwindows  # noqa: E402
import guard  # noqa: E402
import belowcall  # noqa: E402
import macroname  # noqa: E402
import nomember  # noqa: E402
import halves  # noqa: E402
import handed  # noqa: E402
import identical  # noqa: E402
import leftout  # noqa: E402
import machine  # noqa: E402
import members  # noqa: E402
import order  # noqa: E402
import outputs  # noqa: E402
import reach  # noqa: E402
import own  # noqa: E402
import ready  # noqa: E402
import putback  # noqa: E402
import replayed  # noqa: E402
import sameif  # noqa: E402
import series  # noqa: E402
import settings  # noqa: E402
import shared  # noqa: E402
import splits  # noqa: E402
import tested  # noqa: E402
import trial  # noqa: E402
import unplayed  # noqa: E402
import unproven  # noqa: E402
import unused  # noqa: E402
import wrapped  # noqa: E402
from score import Scorer, fmt  # noqa: E402

DOCS = os.path.join(machine.REPO, "docs", "refactoring")
WARNINGS = os.path.join(DOCS, "warnings-%s.txt" % machine.PLATFORM)
MANY_FUNCTIONS = {"D", "S", "A", "M", handed.RECIPE, shared.RECIPE, dead.RECIPE, own.byprogram.RECIPE, own.familystruct.RECIPE}  # recipes that touch several functions by nature
REPLAYED = {"A", "M", shared.RECIPE}  # change the compiled code of several functions: only where runs execute all of it
COAUTHOR = os.environ.get("GTA3_COAUTHOR", "Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>")


def recipes():
    text = open(os.path.join(DOCS, "PLAYBOOK.md"), encoding="utf-8").read()
    return dict(re.findall(r"^## Recipe (\w+) - (.+)$", text, re.M))


def owners():
    with open(os.path.join(DOCS, "backlog.csv"), encoding="utf-8") as f:
        return {r["file"]: r["owner"] for r in csv.DictReader(f)}


def home(function, files):
    """The changed file that defines the function, before the change."""
    return next((f for f in files if function in splits.names(guard.before_after(f)[0])), None)


def only_calls(f):
    """No function of this file changes its own arguments, and none is new or gone."""
    before, after = guard.before_after(f)
    return splits.names(before) == splits.names(after) and not reach.changed_signatures(before, after)


def unseen(recipe, texts):
    """Why the checks for each function would have nothing to look at: they found none that changed. That is so where the
    functions stand indented, inside a class or a namespace (cppscan.functions reads those that begin in column 0)."""
    if recipe not in ("D", "S", "A", "M") or any(cppscan.changed_functions(before, after)[0] for before, after in texts):
        return None
    return "recipe %s changes functions, but the checks see none that changed: do they stand indented, inside a class or a namespace?" % recipe


def check_scope(recipe, function, files):
    known = recipes()
    if recipe not in known:
        return "recipe %s is not in PLAYBOOK.md (%s)" % (recipe, ", ".join(sorted(known)))
    own = owners()
    own_of = {f: own.get(splits.nearest(f, own), machine.LANE) for f in files}
    foreign = [f for f in files if own_of[f] != machine.LANE]
    if recipe == "A" and own_of.get(home(function, files)) == machine.LANE:
        # callers must change with the function, in whose file ever they are
        foreign = [f for f in foreign if not only_calls(f)]
    why = []
    if recipe in ("C", "E", "V", "X"):  # a class may be another lane's, and get the one line that declares a helper, and with V the one that names its struct
        said = {f: members.foreign(f, files, function, guard.git("show", tested.SOURCE + ":" + f) or "") for f in foreign if f.endswith(".h")}
        foreign, why = [f for f in foreign if said.get(f, "no header")], [w for w in said.values() if w]
    if foreign:
        return "; ".join(why + [""]) + "not lane %s's files (backlog.csv): " % machine.LANE + ", ".join("%s is %s's" % (f, own_of[f]) for f in foreign)
    changed = {f: guard.before_after(f) for f in files}
    low = [p for f in files for p in belowcall.problems(f, *changed[f])] + macroname.of_step(changed) + nomember.of_step(changed)
    if low:
        return "; ".join(low)
    if recipe in MANY_FUNCTIONS:
        return unseen(recipe, [guard.before_after(f) for f in files])
    touched = set()
    for f in files:
        before, after = guard.before_after(f)
        existing = {x.name for x in cppscan.functions(before.replace("\r\n", "\n"))}
        names, _ = cppscan.changed_functions(before, after)
        touched |= {n for n in names if n in existing} - halves.second(before, after)
    if touched != {function} and not (recipe == "J" and len(files) == 1 and function in touched and touched <= commandtable.tied(guard.before_after(files[0])[0], function)):
        return "recipe %s is for one function, --function %s, but these changed: %s" % (
            recipe, function, ", ".join(sorted(touched)) or "none")
    return None


def unprotected_lines(recipe, function, files):
    """The entry for `unready` when all tested mutants on the changed lines survived: only
    identical code allows the step. Recipe S is judged by its own check and gets none."""
    return [] if recipe == "S" else [(files[0], function, "no killed mutants on the changed lines")]


def splits_untested(files):
    """Why a split needs more than the replay, or None."""
    for f in files:
        if f.endswith(".h") and guard.git("cat-file", "-e", "HEAD:" + f) is None:
            return "%s is a new header" % f
    if splits.DECLARED:
        return "%s is declared by a new line" % splits.DECLARED[0]
    scores = ready.file_scores(ready.measure())
    for f in files:
        if f.endswith((".cpp", ".c")) and guard.git("cat-file", "-e", "HEAD:" + f) is not None:
            score = scores.get(splits.root(f))
            if score is None:
                return "%s has no mutation score" % f
            if score < ready.FILE_BAR:
                return "the replay notices only %.1f%% of the tested faults in %s" % (100 * score, f)
    return None


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--recipe", required=True)
    p.add_argument("--function", required=True, help="the function being simplified, e.g. CPed::Wait")
    p.add_argument("--commit", action="store_true")
    p.add_argument("--defer-replay", action="store_true", help="leave the replay to gate.py range")
    p.add_argument("--accept-unprotected", action="store_true")
    p.add_argument("--identical", action="store_true", help="also compare the compiled code of a ready function")
    p.add_argument("--series", help="the open series this step belongs to; the score is judged when it closes")
    p.add_argument("--read-by-eye", default="", help="one line: why old and new do the same, where no tool can follow the step (unproven.py)")
    p.add_argument("--trial", action="append", default=[], choices=trial.KINDS[:3], help="the relaxed rule that this step needs, in a lane for which they hold (trial.py)")
    p.add_argument("--note", default="", help="one sentence for the commit body")
    a = p.parse_args()
    t0 = time.time()

    def say(check, text):
        print("%-7s %s  [%.0fs]" % (check, text, time.time() - t0))
        sys.stdout.flush()

    may_be_unproven = unproven.SWITCH and (a.recipe in unproven.RECIPES or a.recipe in own.RECIPES)
    loose = False  # nothing proves this step, and it is made all the same: unproven.py
    sensitive = ""  # why the step has to be replayed before anything else
    files = guard.changed_files()
    if not files:
        print("nothing changed under src/")
        return 2
    staged = [f for f in (guard.git("diff", "--cached", "--name-only") or "").split("\n") if f and f not in files]
    if a.commit and staged:
        print("other files are staged, commit or unstage them first: " + ", ".join(staged))
        return 2

    row = series.open_series() if a.series else None
    kinds = [k for k in trial.KINDS if k in a.trial] + ([trial.SERIES] if row and row.get(series.TARGET) and not trial.closed() else [])
    if a.trial and trial.closed():
        say("trial", "FAIL: " + trial.closed())
        return 1
    trial.NOW.clear()
    trial.NOW.update(kinds)
    problem = check_scope(a.recipe, a.function, files) or series.problem(a.series, a.function, files, recipe=a.recipe)
    say("scope", "FAIL: " + problem if problem else "ok, " + ", ".join(files))
    if problem:
        return 1
    outside = [] if a.recipe == "S" else sameif.check(files)  # splits.py asks this of a new header
    if outside:
        say("sameif", "FAIL: " + "; ".join(outside[:3]))
        return 1
    for name, f, left in copied.drifting(files) if a.recipe not in ("S", shared.RECIPE) else ():
        say("copied", "WARNING: %s in %s is a copy that a split has made, and %s still %s the old text. Change all copies the same way, or none "
                      "(copied.py lists them)." % (name, os.path.basename(f), ", ".join(os.path.basename(g) for g in left), "has" if len(left) == 1 else "have"))
    try:
        inside = members.of(files) if a.recipe != "S" else []
    except members.Refused as e:
        say("member", "FAIL: %s" % e)
        return 1
    if inside:
        say("member", "ok, %s::%s is declared in %s, which changes nothing in other files" % (inside[0].cls, inside[0].name, os.path.basename(inside[0].header)))
    if a.recipe == "C":
        try:
            say("case", "ok, " + cases.check(files))
        except cases.Refused as e:
            say("case", "FAIL: %s" % e)
            return 1
    if a.recipe in own.RECIPES:
        problems = own.problems(a.recipe, files) if may_be_unproven else ["this recipe needs the owner's word first (unproven.py)"]
        say("table", "FAIL: " + "; ".join(problems[:6]) if problems else "ok, the table says what the cases said, word for word")
        if problems:
            return 1
    if a.recipe in own.ALSO:
        problems = own.problems(a.recipe, files)
        say("struct", "FAIL: " + "; ".join(problems[:6]) if problems else "ok, every field followed as a variable of its own")
        if problems:
            return 1
    glfw = wrapped.needs_the_rule(files) if a.recipe not in own.RECIPES and a.recipe != "S" and trial.LEFT_OUT not in kinds else ""
    if glfw:
        say("trial", "FAIL: %s gets a function under an #if, and no build here compiles it: add --trial left-out, or the round refuses the step" % glfw)
        return 1
    if a.trial:
        problem = trial.problem(kinds, files, recipe=a.recipe)
        say("trial", "FAIL: " + problem if problem else "ok, " + ", ".join(kinds))
        if problem:
            return 1
    elif a.recipe == "E" and not a.identical:
        took = [n for f in files if f.endswith((".cpp", ".c")) and guard.before_after(f)[0] for n, _ in trial.moved_returns(*[t.replace("\r\n", "\n") for t in guard.before_after(f)])]
        if took:
            say("return", "WARNING: %s took a `return` along, so only identical code counts (Recipe E, 5): --identical%s" % (", ".join(took), "" if trial.closed() else ", or --trial return"))
    elif a.recipe in ("V", "R") and not a.identical:
        took = [n for f in files if f.endswith((".cpp", ".c")) and guard.before_after(f)[0] for n in trial.leaves(*[t.replace("\r\n", "\n") for t in guard.before_after(f)])]
        if took:
            say("return", "FAIL: %s took a `return` or `continue` along that leaves the block. The rule for that is one for Recipe E; here only identical code counts: --identical" % ", ".join(took))
            return 1
    if a.recipe == "S":
        problem, moved = splits.check_split(files)
        say("split", "FAIL: " + problem if problem else moved + ", all unchanged: a sensitive step")
        if problem:
            return 1
        sensitive = "split"

    block = None  # the approved never-compiled code that the step deletes from
    if a.recipe == dead.RECIPE:
        try:
            block = dead.check(files, function=a.function)
        except (dead.Refused, splits.Unmatched) as e:
            say("dead", "FAIL: %s" % e)
            return 1
        say("dead", "ok, only never-compiled lines of %s, approved %s" % (block.function, block.approved))
    not_built = unplayed.of(files) if a.recipe not in ("S", dead.RECIPE) else []
    not_same = everybranch.check(files, recipe=a.recipe)[0] if not_built and may_be_unproven else not_built
    if not_same:
        say("played", "FAIL: %s %s. Prove it with a compiler that has this code; then the commit says \"%s\" (unplayed.py). Or make a step that everybranch.py finds the same in every branch" % (", ".join(not_built[:3]), unplayed.SAID, unplayed.TRAILER))
        print("\n".join("  " + x for x in not_same[:6]))
        return 1

    found, together = [], ""  # the second: what shared.py says of a helper that is shared
    if a.recipe == shared.RECIPE:
        problems, together = shared.check(files)
        say("shared", "FAIL: " + "; ".join(problems[:6]) if problems else "ok, " + together + ": a sensitive step")
        if problems:
            return 1
        sensitive = "recipe " + a.recipe
    elif a.recipe in REPLAYED:
        found = reach.lines(files)
        out, bad = [l for l in found if not l.runs], reach.limits(files)
        say("reach", "no run is known to execute %d of %d changed lines" % (len(out), len(found)) if out and not bad and may_be_unproven else "FAIL" if out or bad else "ok, runs execute all %d changed lines: a sensitive step" % len(found))
        if bad or out and not may_be_unproven:
            print("\n".join(["  %s:%d %s: %s" % (l.file, l.line, l.function, l.why) for l in out[:10]] + ["  " + b for b in bad[:10]]))
            return 1
        sensitive = "recipe " + a.recipe

    low = ready.blocked(files)
    # a file whose tests say little or nothing: the compiler has to confirm that its split is one
    log = None  # only the comparison of compiled code writes one
    untested = a.recipe == "S" and splits_untested(files)
    if untested:
        say("tests", untested + ", so every function has to compile to the same code after the split")
        low = []
    unready = [] if a.recipe in ("S", shared.RECIPE) else ready.unready(files)
    if together:  # its own check has asked for runs that execute every line
        low = []
    if a.recipe != "S":  # Recipe E, 5: a test that notices faults does not see where the jump went
        jumps = [(f, replayed.fewer_gotos(*guard.before_after(f))) for f in files]
        unready += [(f, a.function, "`%s` became something else" % j) for f, j in jumps if j]
    if a.recipe == "C":
        unready, low = unready + [(files[0], a.function, "a whole case moves")], []
    if trial.RETURN in kinds and not unready:
        unready, low = [(files[0], a.function, "a block with a `return` moves")], []
    if a.recipe in REPLAYED and may_be_unproven and any(not l.runs for l in found) and not unready:
        unready, low = [(files[0], a.function, "no run is known to execute all its lines")], []
    if low and not unready and may_be_unproven:
        unready, low = [(low[0][0], a.function, "the replay notices only %.1f%% of the tested faults in this file" % (100 * low[0][1]))], []
    if a.recipe in own.RECIPES:
        unready, low = [(files[0], a.function, own.WHAT[a.recipe])], []
    if block:
        unready, low = [(files[0], a.function, "no run can execute what never was compiled")], []
    if a.recipe == "A":  # a caller may do with a test of its changed calls
        reasons = {u: callcheck.allowed(a.function, u[0], u[1], found) for u in unready if u[1] != a.function}
        for u in [u for u, why in reasons.items() if why is None]:
            say("calls", "ok, %s: every fault in its changed calls was noticed" % u[1])
        unready = [u[:2] + (u[2] + "; " + reasons[u] if reasons.get(u) else u[2],) for u in unready if reasons.get(u, "") is not None]
    lines_ok, unread = False if trial.RETURN in kinds or a.recipe in own.RECIPES else None, []  # does "replayed lines" hold? Looked up once, when needed
    empty = unused.of(files) if a.recipe == "E" else []
    if empty:  # nothing but the same compiled code counts for it, and the score may stay as it is
        say("unused", "ok, " + "; ".join(empty))
        unready, low, may_be_unproven, lines_ok = unready or [(files[0], a.function, "a variable that nothing uses goes")], [], False, False

    def by_lines():
        nonlocal lines_ok, unread, found
        if lines_ok is None and replayed.SWITCH and a.recipe != "S" and not block:
            unread, gone, new = replayed.check(files)
            unread = gate.unplayed_splits(files) + unread
            lines_ok = not unread and bool(gone + new)
            if lines_ok:
                found = gone + new
        return bool(lines_ok)

    if unready and a.recipe in REPLAYED and not by_lines() and not may_be_unproven:
        say("tests", "FAIL: " + "; ".join("%s: %s" % u[1:] for u in unready[:5]))
        print("\n".join("  " + u for u in unread[:10]))
        return 1
    if unready:
        say("tests", "%s: %s, so %s" % (", ".join(u[1] for u in unready[:3]), unready[0][2], "the compiled code has to stay identical, or runs execute every line"
                                        if replayed.SWITCH and not block else "the compiled code has to stay identical"))
    elif low:
        say("tests", "FAIL: the replay notices only %.1f%% of the tested faults in %s, the bar is %.0f%%"
            % (100 * low[0][1], low[0][0], 100 * ready.FILE_BAR))
        return 1

    if a.recipe not in ("S", shared.RECIPE, dead.RECIPE) and a.recipe not in own.RECIPES:
        many = ["%s: %s" % (f, p) for f in files for p in outputs.problems(*guard.before_after(f), recipe=a.recipe)]
        if many:
            say("outputs", "FAIL: " + "; ".join(many[:5]))
            return 1

    random = []
    for f in files:
        random += order.in_change(*guard.before_after(f))
    drawn_other = None  # does the order of the random calls stay as it was? Looked up once, when needed

    def other_order():
        nonlocal drawn_other
        if drawn_other is None:
            drawn_other = drawn.problems(files) if random else []
        return drawn_other
    if random and not unready:
        say("random", "SENSITIVE: %s has an expression with %d random-number calls" % (random[0][0], random[0][2]))
        print("  line %d: %s\n  C++ leaves their order to the compiler, and a change nearby can alter it "
              "(PLAYBOOK.md, Batches)." % (random[0][1], random[0][3][:110]))
        sensitive = "random numbers"

    ok, lines = (True, []) if block or a.recipe in own.RECIPES else guard.check(files, together=a.recipe == "S" or bool(together), dedup=a.recipe in ("D", "M") or a.recipe in own.ALSO or bool(together))
    say("guard", "ok" if ok else "FAIL")
    if not ok:
        print("\n".join(l for l in lines if "removed" in l or "FAIL" in l))
        return 1

    scorer = Scorer()
    try:
        scores = {f: scorer.before_after(f) for f in files}
    finally:
        scorer.close()
    text = ", ".join("%s %s -> %s" % (os.path.basename(f), fmt(b), fmt(n)) for f, (b, n) in scores.items()
                     if b is not None or n is not None)
    old = [(b, n) for b, n in scores.values() if b is not None and n is not None]
    up = any(n > b for b, n in old) and not any(n < b for b, n in old)
    say("score", ("UP " if up else "judged with series %s: " % a.series if a.series
                  else "no change, which is enough here " if (block or empty) and not any(n < b for b, n in old) else "FAIL (not better: revert, rule 2, or open a series) ") + text)
    if not up and not a.series and not ((block or empty) and not any(n < b for b, n in old)):
        return 1

    try:
        verdict, killed, survived, rows = tested.check(files)
    except splits.Unmatched as e:
        say("mutants", "FAIL: %s" % e)
        return 1
    say("mutants", "%s, %d of %d killed on the changed lines" % (verdict, killed, killed + survived))
    if verdict == "FAIL" and not unready and not together:
        print("\n".join("  %s:%d" % r[:2] for r in rows))
        unready = [] if a.recipe in REPLAYED and not by_lines() and not may_be_unproven else unprotected_lines(a.recipe, a.function, files)
        print("no fault was noticed here" + (", so this needs identical code, or runs that execute every line" if unready
                                             else ": leave this code alone"))
        if not unready:
            return 1

    new_files = [f for f in files if guard.git("cat-file", "-e", "HEAD:" + f) is None]
    ok, errors, warnings = machine.build(regenerate=bool(new_files))
    if not ok:
        say("build", "FAIL")
        print("\n".join(errors[:10]))
        return 1
    known = set(open(WARNINGS, encoding="utf-8").read().splitlines()) if os.path.exists(WARNINGS) else None
    fresh = splits.new_warnings([w for w in warnings if known is not None and w not in known], machine.SAID, known)
    say("build", "FAIL: new warnings" if fresh else "ok" + ("" if known is not None else " (no warning baseline here)"))
    if fresh:
        print("\n".join(fresh[:10]))
        return 1

    if machine.WINDOWS and not block:
        try:
            odd, count, left = everyswitch.of_step(files)
        except (identical.Refused, RuntimeError) as e:
            say("switches", "FAIL: %s" % e)
            return 1
        broken = [o for o in odd if o[2]]
        say("switches", "FAIL: it compiled before with these settings and does not now" if broken else "ok, each switch in the changed file turned over: %d settings%s" % (
            count, (" compile where they did" if count else "") + ("; NOT turned over, config.h does not decide them: " + ", ".join(left) if left else "")))
        for flag, f, _, errors in broken[:8]:
            print("  %s with %s, line %d: %s" % ((os.path.basename(f), everyswitch.describe(flag)) + errors[0]))
        if broken:
            return 1
        for flag, f, _, errors in odd[:4]:
            print("  READ IT YOURSELF: %s did not compile with %s before either, but line %d has another error now: %s" % (
                (os.path.basename(f), everyswitch.describe(flag)) + errors[0]))

    if not machine.WINDOWS and not block:
        only_same, never, look = fromwindows.refused(files, recipe=a.recipe)
        print("".join("  READ IT YOURSELF: %s\n" % x for x in look[:5]), end="")
        if never or only_same and not a.identical:
            say("windows", "FAIL: a round on Windows would refuse this step (fromwindows.py)")
            print("\n".join("  " + x for x in (never + only_same)[:8]))
            if not never:
                print("  only if you are sure that the compiled code stays the same: --identical. If it doesn't, the round undoes the step")
            return 1
        if only_same:
            say("windows", "WARNING: this step rests on identical code alone, a round undoes it otherwise: %s" % "; ".join(only_same[:3]))

    evidence, proven, back, same_code = shared.EVIDENCE + together if together else "", False, "", False
    needed = bool(unready or untested or a.identical or any(identical.other_home(f) for f in files))
    if unready and a.recipe in REPLAYED:
        loose = may_be_unproven and not by_lines()  # these recipes change the compiled code
    elif unready and not machine.WINDOWS and by_lines() and not random:  # drawn.py needs the compiler
        pass  # a replay can show it, no other computer has to compare the compiled code
    elif random and unready and not machine.WINDOWS:
        say("same", "FAIL: only a Windows computer sees whether the order of the random numbers stays the same, "
                    "and later steps would build on this one: revert")
        return 1
    elif (unready or untested or a.identical) and not machine.WINDOWS:
        evidence = identical.PENDING
        say("same", "pending: a Windows computer compares the compiled code later")
    elif needed or machine.WINDOWS and a.recipe not in REPLAYED | {"S"} and not any(f.endswith(".h") and f not in {m.header for m in inside} for f in files):
        reason = detail = ""
        try:
            cc = identical.Compiler()
            detail = identical.check(cc, files, seen_as=dead.reader(block) if block else None)
        except identical.Refused as e:
            reason = str(e)
        except RuntimeError as e:
            say("same", "ERROR: %s" % e)
            if needed:
                return 2
            reason = "not compared"  # a ready function does without
        else:
            identical.prune()
        if reason != "not compared" and (needed or not reason):
            log = identical.log(cc, "", a.recipe, a.function, files, reason)
        say("same", ("NOT PROVEN IDENTICAL: " if needed else "not the same code, so the replay decides: ") + reason if reason else "identical code, " + detail)
        if reason and untested and may_be_unproven:
            loose = True
        elif reason and untested:
            print("nothing else protects this split: keep the functions together, or test the file first")
            return 1
        if reason and unready and a.recipe in ("C", "E", "P") and not by_lines() and not other_order():
            against = putback.problems(files, recipe=a.recipe) if a.recipe != "C" else []
            try:
                back = "" if against else putback.check(cc, "HEAD", putback.of_working_tree(files))
            except identical.Refused as e:
                print("the compiler does not show it with the function put back either: %s" % e)
            if against:
                print("\n".join(["the function is not put back, because of:"] + ["  " + p for p in against[:10]]))
        if reason and unready and not back and a.recipe in ("C", "D", "E") and not by_lines() and not other_order():
            tip = putback.of_working_tree(files)
            for look in (putback.without_names, putback.on_both_sides):
                try:
                    back = back or look(cc, "HEAD", tip, a.recipe)
                except identical.Refused as e:
                    print("nor in another way: %s" % str(e)[:300])
        if reason and unready and not back and may_be_unproven and (a.recipe in own.RECIPES or not by_lines() and not other_order()):
            loose = True
        elif reason and unready and not back and (not by_lines() or other_order()):
            if replayed.SWITCH and not block:
                print("\n".join(["not executed, or not known to be:"] + ["  " + u for u in unread[:10]]) if unread else
                      "\n".join(["the order of random-number calls in one expression is not shown to stay the same:"] + ["  " + u for u in other_order()[:10]]))
            print("no test protects this function: revert, or try the step another way")
            return 1
        evidence = "" if reason else identical.trailer(cc, a.recipe == "S", files)
        if back:
            evidence, sensitive, unready = putback.EVIDENCE + back, "recipe C" if a.recipe == "C" else "put back", []
            say("putback", "ok, " + back)
        same_code = not reason
        proven = same_code and a.recipe != "S"
        if evidence and identical.COPIED in detail:
            evidence += "\nCopied-helpers: " + detail.split(identical.COPIED, 1)[1]
        if evidence and settings.NOT_COMPARED in detail:
            evidence += "\nNot-compared: " + detail.split(settings.NOT_COMPARED, 1)[1]
            print("Read the block behind the #if yourself: the compiler could not compare it.")

    # neither of the two checks looked at a helper inside an #if. A recipe with a check of its own has compared it in every branch
    if not evidence and not lines_ok and a.recipe not in own.RECIPES:
        why, there = wrapped.in_files(files)
        if why and trial.LEFT_OUT in kinds and not trial.same_everywhere(files, recipe=a.recipe):
            say("settings", "ok, every #if branch says the same as before (the rule for left-out code); no build here compares it: " + why)  # as wrapped.excused() in a round
        elif why:
            say("settings", "FAIL: " + why)
            return 1
        if there:
            say("settings", "ok, no difference under the other settings of the #if that compile here" if machine.WINDOWS
                else "pending: a Windows computer compares the other settings of the #if later")

    if evidence in ("", identical.PENDING):  # the compiled code does not show that it is harmless
        gone = copies.in_files(files)
        if gone:
            say("copies", "FAIL: a new function changes its own copy of a variable")
            print("\n".join("  " + copies.say(*g) for g in gone) + "\n  pass a reference (int &n), or return the new value")
            return 1

    if may_be_unproven and not machine.WINDOWS and (untested or unready and not by_lines()):
        loose = True  # the compiled code may be the same, but only a Windows computer sees that
    # the games are no judge of that: no run may execute the line, or notice what the numbers set
    if random and a.recipe != "S" and not block and not machine.WINDOWS:
        say("random", "FAIL: one expression draws several random numbers, and only a Windows computer sees their order")
        return 1
    if random and not same_code and a.recipe != "S" and not block and other_order():
        say("random", "FAIL: one expression draws several random numbers, and the compiled code does not show the old order")
        print("  " + "\n  ".join(other_order()[:10]) + "\nC++ leaves this order to the compiler: revert, or try the step another way")
        return 1
    read = []
    # a split has the same code without optimisation only: in the smaller file the played build may order its calls otherwise
    if (not same_code or a.recipe == "S") and not block and machine.WINDOWS:
        swapped, read = callorder.problems(files)
        say("calls", "FAIL: the played build calls them in another order than before" if swapped else
            "ok, no order of two calls in one expression is seen to change" + ("; %d to read" % len(read) if read else ""))
        print("".join("  %s\n" % x for x in swapped or ["READ IT YOURSELF: " + r for r in read[:10]]), end="")
        if swapped:
            print("C++ leaves this order to the compiler: revert, or try the step another way")
            return 1

    if not_built:  # this compiler sees nothing of it, so equal machine code says nothing
        loose, evidence, same_code, proven = True, "", False, False
    if loose:
        away = leftout.of(files) if identical.PENDING in evidence else []
        if away and everybranch.check(files, recipe=a.recipe)[0]:
            say("left out", "WARNING: only if a Windows computer finds the same machine code may this step stay, also with the #ifs the other way. "
                            "If it doesn't, the round undoes it: %s" % "; ".join(away[:3]))
        no, why, unclear = unproven.judge(files, recipe=a.recipe, later=bool(away))
        if no:
            say("proof", "FAIL: no kind of evidence, and it may not go without one either")
            print("\n".join("  " + x for x in no[:10]))
            return 1
        unclear += read
        if unclear and not a.read_by_eye.strip():
            say("proof", "FAIL: " + unproven.ASKS)
            print("\n".join("  " + x for x in unclear[:10]))
            return 1
        more = unproven.trailers(why, unclear, a.read_by_eye)
        evidence, sensitive, unready = evidence + "\n" + more if evidence else more, "not proven", []
        if unread:
            print("  replayed lines would be better evidence. In their way: " + "\n    ".join(x[:300] for x in unread[:3]))
        say("proof", "NOT PROVEN: %s%s" % (why, ", read by eye" if unclear else ""))

    if unready and not evidence:  # it rests on the runs that execute every line
        if other_order():
            print("the order of random-number calls in one expression is not shown to stay the same:\n  " + "\n  ".join(other_order()[:10]))
            return 1
        if random:
            say("random", "ok, the compiler calls them in the same order as before")
        changed = len([l for l in found if l.runs])
        evidence = "%s, %d changed or added lines, all executed by some of %d runs" % (replayed.EVIDENCE, changed, len(set().union(*[l.runs for l in found])))
        few = replayed.few_noticed(files, {l.function for l in found})
        sensitive = "replayed lines" + (", " + few if few else "")
        if few:
            say("lines", "WARNING: %s. Look at this step twice." % few)
        say("lines", "ok, " + evidence.split(": ", 1)[1])
        unready = []

    if unready or proven:
        replay, v = "with the batch, identical code", "IDENTICAL"
    elif loose or not machine.REPLAYS_HERE or a.defer_replay and not sensitive:  # nothing proves it: all runs, in a round
        sensitive = sensitive or ("few faults noticed" if verdict == "SENSITIVE" else "")
        replay, v = "pending" + (", sensitive (%s)" % sensitive if sensitive else ""), "PENDING"
        if sensitive:
            print("A sensitive step: push soon, the computer that replays for all lanes should take it first.")
    else:
        if a.defer_replay:
            print("  A sensitive step (%s) is replayed now, despite --defer-replay." % sensitive)
        try:
            v, replay, results = gate.step(os.path.join(machine.REPO, machine.EXE), at_most=20 if a.recipe == "S" else 8, must=found)
        except RuntimeError as e:
            say("replay", "ERROR: %s" % e)
            return 2
        for r in results:
            if r[1] != "ok" or r[2]:
                print("  %s %s %s" % r)
    say("replay", replay)
    if v == "FAIL":
        print("the replay covers all steps since the last batch: if this one looks innocent, run gate.py range without it")
    if v in ("FAIL", "ERROR"):
        return 1 if v == "FAIL" else 2
    if v == "UNPROTECTED" and not a.accept_unprotected:
        print("no harness run executes this code: not committed. See PLAYBOOK.md, 'Unprotected code'.")
        return 3

    if a.commit:
        stem = os.path.splitext(os.path.basename(next((f for f in files if f in scores and scores[f][0]), files[0])))[0]
        what = "split %s off" % ", ".join(sorted(splits.PENDING)) if a.recipe == "S" else "share " + a.function if together else "delete never-compiled code of " + a.function if block else "simplify " + a.function
        extra = [splits.save()] if a.recipe == "S" else []
        if evidence and evidence != identical.PENDING:
            extra += [log] if log else []
        if a.recipe == "S" and splits.SHARED:
            a.note = (a.note + "\n\n" if a.note else "") + "Variables that were static and are shared now: " + ", ".join(splits.SHARED)
        if a.recipe == "S" and splits.CALLED:
            a.note = (a.note + "\n\n" if a.note else "") + "Functions that were static and are called from another file now: " + ", ".join(splits.CALLED)
        body = ("refactor(%s): %s\n\n%sRecipe: %s\nCode-Health: %s\nMutants: %d of %d killed\n"
                "Replay: %s\n%sLane: %s\n%s%s\n") % (
            stem, what, a.note + "\n\n" if a.note else "", a.recipe, text, killed, killed + survived,
            replay, (evidence + "\n" if evidence else "") + ("Approval: the owner, %s\n" % block.approved if block else ""), machine.LANE, ("Series: %s\n" % a.series if a.series else "") + (trial.LINE + ", ".join(kinds) + "\n" if kinds else ""), COAUTHOR)
        subprocess.run(["git", "add", "--"] + files + extra, cwd=machine.REPO, check=True, stderr=subprocess.DEVNULL)
        subprocess.run(["git", "commit", "--quiet", "-m", body], cwd=machine.REPO, check=True)
        say("commit", guard.git("log", "-1", "--format=%h %s").strip())
        if v == "PENDING":
            print("%d commits of this branch wait for their replay (gate.py pending)" % len(gate.pending("HEAD")))
    return 0


if __name__ == "__main__":
    sys.exit(main())
