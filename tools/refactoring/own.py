#!/usr/bin/env python
"""The recipes that have a check of their own, which reads the whole change: one place that knows them all.

    python tools/refactoring/own.py RECIPE [COMMIT]     # the working tree, or a commit

  T  phrases.py       a switch that only chooses a phrase becomes a table
  J  commandtable.py  a switch over the script commands becomes a table with one function per command
  W  constants.py     a switch that only gives constants becomes a table of values
  O  oneof.py         a chain of comparisons with constants becomes IsOneOf()
  L  rowtable.py      a switch whose cases differ in constants or in the function they call becomes a table with rows
  F  filetable.py     a constant table moves from the body of its function to the place in front of it
  X  splitswitch.py   a switch with many cases is split over several functions
  Q  picknum.py       a switch over 0, 1, 2, ... whose cases only read a value becomes a choice by number
  K  fixedorder.py    each random number of one statement gets a variable of its own, in the order in which the played build draws them
  Z  lookrow.py       cases that only set constants become rows of a table, and a function looks the row up
  AA groupfirst.py    labels of a switch that do the same are asked for with IsOneOf() first, in three files
  BB starttable.py    a chain of strncmp() becomes a table with one row per text
  CC handed.py        functions that differ in the one they call share a body, which gets that function handed in
  DD compared.py      a program compares the old and the new functions, where no text check can follow the change

  EE vectorform.py    the form with the vector holds the code, and the one with loose numbers hands on

  FF familystruct.py  a struct for the arguments of a virtual function in all its classes, or of all functions in one table

  GG deadblock.py     a block that no path reaches goes, since each way to it has just asked the same and left

Z, AA, BB, CC, DD, EE, FF and GG count only while ON is True in their file. Two recipes are asked here in addition to all that step.py and unproven.py ask of any step:

  V, R  taken.py      three or more values, or results, go through a small struct: every field is followed as a variable of its own

Other tools compare a step by its lines or its logic, and none of them can follow a switch into a table. So step.py, everybranch.py
and unproven.py ask here. problems() compares the texts, for every way to choose the #if lines, on any computer. proof() also runs
the check's program, if it has one and this computer has the compiler; a round on Windows asks it again for every such step.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import compared as byprogram  # noqa: E402
import constants  # noqa: E402
import filetable  # noqa: E402
import fixedorder  # noqa: E402
import groupfirst  # noqa: E402
import guard  # noqa: E402
import handed  # noqa: E402
import lateset  # noqa: E402
import lookrow  # noqa: E402
import machine  # noqa: E402
import oneof  # noqa: E402
import phrases  # noqa: E402
import picknum  # noqa: E402
import rowtable  # noqa: E402
import splitswitch  # noqa: E402
import starttable  # noqa: E402
import taken  # noqa: E402
import trial  # noqa: E402
import familystruct  # noqa: E402
import deadblock  # noqa: E402
import vectorform  # noqa: E402

RECIPES = {phrases.RECIPE: "phrases.py", commandtable.RECIPE: "commandtable.py", constants.RECIPE: "constants.py", oneof.RECIPE: "oneof.py", rowtable.RECIPE: "rowtable.py", splitswitch.RECIPE: "splitswitch.py",
           filetable.RECIPE: "filetable.py", picknum.RECIPE: "picknum.py", fixedorder.RECIPE: "fixedorder.py"}
WHAT = {phrases.RECIPE: "a table instead of a switch", commandtable.RECIPE: "a table with one function per command instead of a switch", constants.RECIPE: "a table of values instead of a switch", oneof.RECIPE: "IsOneOf() instead of a chain of comparisons",
        rowtable.RECIPE: "a table with several values per row instead of a switch", splitswitch.RECIPE: "a switch split over several functions",
        filetable.RECIPE: "a constant table in front of its function", picknum.RECIPE: "a value chosen by its number instead of a switch",
        fixedorder.RECIPE: "a variable for each random number of a statement"}

LATER = {lookrow: "a row that is looked up instead of cases that set constants", groupfirst: "the labels of a switch asked for with IsOneOf() first", starttable: "a table instead of a chain of strncmp",
         handed: "one body for functions that differ in the one they call", byprogram: "functions that a program has compared",
         vectorform: "the form with a vector that holds the code",
         familystruct: "a struct for the arguments of all functions that are called in one way",
         deadblock: "a block that no path reaches"}
for _check, _what in LATER.items():  # each has a switch of its own
    if _check.ON:
        RECIPES[_check.RECIPE], WHAT[_check.RECIPE] = _check.__name__ + ".py", _what

ALSO = {taken.VALUES: "a struct for values that go together", taken.RESULTS: "a struct for the results of a block"}


def fields_followed(recipe, files, base, tip):
    """([problems], what was compared): the struct is of the kind that the recipe allows, and with each field as a variable of its own
    logic.py finds the same statements, with the same values, in every way to choose the #if lines"""
    import everybranch
    both = {f: tuple((t or "").replace("\r\n", "\n") for t in trial.texts(f, base, tip)) for f in files if f.endswith((".cpp", ".c", ".h"))}
    if everybranch.FIELDS_SUFFICE:
        both = {f: tuple(everybranch.never_built(t) for t in ab) for f, ab in both.items()}
    late = lambda texts: lateset.problems(texts, tip) if lateset.ON else []  # a field without a start value (rule J)  # noqa: E731
    if lateset.ON and recipe != taken.RESULTS and lateset.declared({f: b for f, (_, b) in both.items()}, set(taken.defined({f: b for f, (_, b) in both.items()})) - set(taken.defined({f: a for f, (a, _) in both.items()}))):
        return ["a struct without start values is only for Recipe R"], ""
    parted = taken.with_settings(both)
    if parted:  # an #if inside the struct: it is another struct in each setting, so all is asked for each
        also = set().union(*[everybranch.atoms(c) - {"0", "1"} for cs in parted.values() for c in cs])
        most = []
        bad = everybranch.by_logic(both, base, tip, taken.without_definitions(both, set(parted)), also, lambda texts: taken.of_one_setting(recipe, texts, set(parted), most) or late(texts))
        bad = bad or (["%s has fewer than %d fields in every setting" % (", ".join(sorted(parted)), taken.LEAST)] if max(most or [0]) < taken.LEAST else [])
    else:
        bad = taken.problems(recipe, both) or everybranch.by_logic(both, base, tip, taken.without_definitions(both), first=late if lateset.ON else None)
    return bad, "" if bad else "every field followed as a variable of its own, through every call and every #if branch"


def with_ifs(files, base, tip):
    """The new structs of a step that have an #if inside"""
    both = {f: tuple((t or "").replace("\r\n", "\n") for t in trial.texts(f, base, tip)) for f in files if f.endswith((".cpp", ".c", ".h"))}
    return set(taken.with_settings(both))


def of_texts(found, files):
    """([problems], what was compared) of the (file, problem, what was compared) of a check"""
    if not files:
        return ["nothing has changed"], ""
    return ["%s: %s" % (f, why) for f, why, _ in found if why], "; ".join(s for _, why, s in found if s and not why)


def with_more(found, more):
    """The result with some more problems"""
    return (found[0] + more, "" if more else found[1])


def compared(recipe, files, base, tip, root=None):
    if recipe in ALSO:
        return fields_followed(recipe, files, base, tip)
    both = {f: trial.texts(f, base, tip) for f in files}
    if recipe == constants.RECIPE:
        return with_more(of_texts(constants.check(both, root), files), [] if tip else rowtable.only_default(both))
    if recipe == rowtable.RECIPE:
        return with_more(of_texts(rowtable.check(both, root), files), [] if tip else rowtable.only_default(both))
    if recipe == splitswitch.RECIPE:
        return of_texts(splitswitch.check(both, base, tip), files)
    if recipe == filetable.RECIPE:
        return of_texts(filetable.check(both, tip), files)
    if recipe == fixedorder.RECIPE:
        return of_texts(fixedorder.check(both), files)
    if recipe == picknum.RECIPE:
        return of_texts(picknum.check(both, guard.git("show", "%s:%s" % (base, picknum.PAD))), files)
    if recipe == oneof.RECIPE:
        return of_texts(oneof.check(both, tip), files)
    if recipe == groupfirst.RECIPE:
        return of_texts(groupfirst.check(both), files)
    if recipe == handed.RECIPE:
        return of_texts(handed.check(both, handed.sources(tip)), files)
    if recipe == byprogram.RECIPE:
        return of_texts(byprogram.check(both, tip, root), files)
    if recipe in (lookrow.RECIPE, starttable.RECIPE):
        return of_texts((lookrow if recipe == lookrow.RECIPE else starttable).check(both, root), files)
    for check in (vectorform, familystruct, deadblock):
        if recipe == check.RECIPE:
            return of_texts(check.check(both, tip), files)
    if recipe != commandtable.RECIPE:
        raise KeyError("own.py knows no check for Recipe %s" % recipe)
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
    if recipe in ALSO:
        bad, said = fields_followed(recipe, files, base, tip)
        return bad, "" if bad else ALSO[recipe] + ": " + said
    root = (identical.snapshot(tip) if tip else guard.REPO) if recipe in (constants.RECIPE, rowtable.RECIPE, lookrow.RECIPE, starttable.RECIPE, byprogram.RECIPE) and machine.WINDOWS else None
    bad, said = compared(recipe, files, base, tip, root)
    if recipe == fixedorder.RECIPE and not bad:  # the text is fine; the order is in the compiled code
        bad, said = fixedorder.problems(files, base, tip), said + ", and they stand in the order of the played build"
    return bad, "" if bad else WHAT[recipe] + ": " + said


def main(argv):
    if not argv or argv[0] not in {**RECIPES, **ALSO}:
        print(__doc__)
        return 2
    tip = argv[1] if len(argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    bad, said = proof(argv[0], trial.files_of(base, tip), base, tip)
    print("\n".join("REFUSED, " + b for b in bad) or said)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
