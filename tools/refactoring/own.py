#!/usr/bin/env python
"""The recipes that have a check of their own, which reads the whole change: one place that knows them all.

    python tools/refactoring/own.py RECIPE [COMMIT]     # the working tree, or a commit

  T  phrases.py       a switch that only chooses a phrase becomes a table
  J  commandtable.py  a switch over the script commands becomes a table with one function per command
  W  constants.py     a switch that only gives constants becomes a table of values
  O  oneof.py         a chain of comparisons with constants becomes IsOneOf()

Other tools compare a step by its lines or its logic, and none of them can follow a switch into a table. So step.py, everybranch.py
and unproven.py ask here. problems() compares the texts, for every way to choose the #if lines, on any computer. proof() also runs
the check's program, if it has one and this computer has the compiler; a round on Windows asks it again for every such step.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import constants  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import oneof  # noqa: E402
import phrases  # noqa: E402
import trial  # noqa: E402

RECIPES = {phrases.RECIPE: "phrases.py", commandtable.RECIPE: "commandtable.py", constants.RECIPE: "constants.py", oneof.RECIPE: "oneof.py"}
WHAT = {phrases.RECIPE: "a table instead of a switch", commandtable.RECIPE: "a table with one function per command instead of a switch", constants.RECIPE: "a table of values instead of a switch", oneof.RECIPE: "IsOneOf() instead of a chain of comparisons"}


def of_texts(found, files):
    """([problems], what was compared) of the (file, problem, what was compared) of a check"""
    if not files:
        return ["nothing has changed"], ""
    return ["%s: %s" % (f, why) for f, why, _ in found if why], "; ".join(s for _, why, s in found if s and not why)


def compared(recipe, files, base, tip, root=None):
    both = {f: trial.texts(f, base, tip) for f in files}
    if recipe == constants.RECIPE:
        return of_texts(constants.check(both, root), files)
    if recipe == oneof.RECIPE:
        return of_texts(oneof.check(both, tip), files)
    return of_texts(commandtable.of_step(both, base), files)


def problems(recipe, files, base="HEAD", tip=None):
    """[why the texts of old and new are not the same]"""
    if recipe == phrases.RECIPE:
        return phrases.check(phrases.texts(files, base, tip))
    return compared(recipe, files, base, tip)[0]


def proof(recipe, files, base="HEAD", tip=None):
    """([problems], "what shows that old and new are the same")"""
    import identical
    if recipe == phrases.RECIPE:
        both = phrases.texts(files, base, tip)
        bad = phrases.check(both)
        if bad or not machine.WINDOWS:
            return bad, "" if bad else WHAT[recipe] + ", the texts are the same row for row"
        try:
            bad, ran = phrases.played(both, identical.snapshot(tip) if tip else guard.REPO)
        except RuntimeError as e:
            return [str(e)], ""
        return bad, "" if bad else WHAT[recipe] + ": " + ran
    root = (identical.snapshot(tip) if tip else guard.REPO) if recipe == constants.RECIPE and machine.WINDOWS else None
    bad, said = compared(recipe, files, base, tip, root)
    return bad, "" if bad else WHAT[recipe] + ": " + said


def main(argv):
    if not argv or argv[0] not in RECIPES:
        print(__doc__)
        return 2
    tip = argv[1] if len(argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    bad, said = proof(argv[0], trial.files_of(base, tip), base, tip)
    print("\n".join("REFUSED, " + b for b in bad) or said)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
