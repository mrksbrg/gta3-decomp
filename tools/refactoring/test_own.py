#!/usr/bin/env python
"""Tests of own.py: that step.py, everybranch.py and unproven.py ask the checks of Recipes T, J, W, O, X and F. No game, no compiler."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constants  # noqa: E402
import everybranch  # noqa: E402
import groupfirst  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import names  # noqa: E402
import own  # noqa: E402
import step  # noqa: E402
import test_commandtable as commands  # noqa: E402
import test_constants as values  # noqa: E402
import test_filetable as tables  # noqa: E402
import test_oneof as chains  # noqa: E402
import test_splitswitch as switches  # noqa: E402
import trial  # noqa: E402
import unproven  # noqa: E402
import wrapped  # noqa: E402

FILE = "src/control/Some.cpp"
CHECK = tables.filetable.check
CASES = {"J": (commands.OLD, commands.NEW, commands.FAULTS), "W": (values.OLD, values.NEW, values.FAULTS), "O": (chains.OLD, chains.NEW, chains.FAULTS),
         "X": (switches.OLD, switches.ISIT, [("ped->b = 1;", "ped->b = 2;"), ("return IsOther(ped, what);", "return false;"), ("			return true;\n", "			return false;\n")]),
         "F": (tables.OLD, tables.NEW, tables.FAULTS)}

# A draft that was refused (ParticleInitialise.cpp): a type without a case left the entry alone, and the table would now read its field
RASTER_OLD = """static void
ChooseRaster(tParticleSystemData *entry, int32 type)
{
	switch ( type )
	{
		case PARTICLE_BLOOD:
			entry->m_ppRaster = &gpBloodRaster;
			break;

		case PARTICLE_GUNSMOKE:
		case PARTICLE_SPLASH:
			entry->m_ppRaster = nil;
			break;
	}
}
"""
RASTER_NEW = """static const ValueRow<int32, RwRaster**> RastersOfTypes[] = {
	{ PARTICLE_BLOOD, &gpBloodRaster },
	{ PARTICLE_GUNSMOKE, nil },
	{ PARTICLE_SPLASH, nil },
};

static void
ChooseRaster(tParticleSystemData *entry, int32 type)
{
	entry->m_ppRaster = FindValue<int32, RwRaster**>(RastersOfTypes, type, entry->m_ppRaster);
}
"""


def asked(recipe, old, new, what, *args, windows=False, file=FILE):
    """What a tool says of a step with these texts"""
    with mock.patch.object(trial, "texts", lambda f, base, tip: (old, new)), mock.patch.object(names, "classes", lambda commit: commands.KNOWN), \
            mock.patch.object(machine, "WINDOWS", windows), mock.patch.object(identical, "other_home", lambda *a: None), mock.patch("oneof.loose_macros", lambda *a: []), \
            mock.patch("splits.grep", tables.grep), mock.patch("filetable.check", lambda both, tip=None: CHECK(both, tip, tables.grep, lambda *a: None)):
        return what(*args)


class Own(unittest.TestCase):
    def test_every_recipe_is_known(self):
        said = step.recipes()
        for r, tool in own.RECIPES.items():
            self.assertIn(r, said)  # the playbook
            self.assertTrue(r in unproven.RECIPES or r in {m.RECIPE for m in own.LATER}, r)
            self.assertIn(r, own.WHAT)
            self.assertTrue(os.path.exists(os.path.join(machine.REPO, "tools", "refactoring", tool)))
            self.assertEqual(r in ("CC", "DD", "FF"), r in step.MANY_FUNCTIONS)  # CC and FF need two functions at least; with DD every function of the step is in the program

    def test_the_same_and_planted_faults(self):
        for r, (old, new, faults) in CASES.items():
            self.assertEqual([], asked(r, old, new, own.problems, r, [FILE]))
            self.assertEqual(([], own.RECIPES[r]), asked(r, old, new, everybranch.check, [FILE], "HEAD", None, r))
            for a, b in faults:
                wrong = new.replace(a, b, 1)
                self.assertNotEqual([], asked(r, old, wrong, own.problems, r, [FILE]), (r, a, b))
            self.assertNotEqual([], asked(r, old, wrong, everybranch.check, [FILE], "HEAD", None, r)[0])

    def test_the_three_with_a_switch(self):
        """Z, AA and BB: asked through own.py they take the right step and refuse one planted fault; while they are off no step may use them"""
        import test_groupfirst, test_lookrow, test_starttable  # noqa: E401
        for test, fault in ((test_lookrow, ("SFX_BELL", "SFX_BEEP")), (test_groupfirst, ("IsOneOf(", "!IsOneOf(")), (test_starttable, ("strncmp(", "strcmp("))):
            check = next(m for m in own.LATER if "test_" + m.__name__ == test.__name__)
            self.assertEqual(check.ON, check.RECIPE in own.RECIPES)
            self.assertIn(fault[0], test.NEW)
            with mock.patch.object(check, "ON", True), mock.patch.object(groupfirst, "FILES", {FILE}):
                self.assertEqual([], asked(check.RECIPE, test.OLD, test.NEW, own.problems, check.RECIPE, [FILE]))
                self.assertNotEqual([], asked(check.RECIPE, test.OLD, test.NEW.replace(*fault, 1), own.problems, check.RECIPE, [FILE]))
            with mock.patch.object(check, "ON", False):
                self.assertNotEqual([], asked(check.RECIPE, test.OLD, test.NEW, own.problems, check.RECIPE, [FILE]))

    def test_unseen(self):
        """A function inside a class or a namespace is found if it stands one tab in for each of them. In another
        layout the checks do not find it, so its step is refused."""
        old, new = "void\nDraw(void)\n{\n\tone();\n\ttwo();\n}\n", "void\nDraw(void)\n{\n\tboth();\n}\n"
        inside = lambda t: "namespace n\n{\n\tclass C\n\t{\n\t\t" + t.replace("\n", "\n\t\t") + "\n\t};\n}\n"
        tabs, inside_ = inside, lambda t: inside(t).replace("\t", "  ")
        for r in "DSAM":
            self.assertIsNone(step.unseen(r, [(old, new)]))
            self.assertIsNone(step.unseen(r, [(tabs(old), tabs(new))]))
            self.assertIn("see none that changed", step.unseen(r, [(inside_(old), inside_(new))]))
            self.assertIsNone(step.unseen(r, [(inside_(old), inside_(new)), (old, new)]))
        self.assertIsNone(step.unseen("N", [(inside_(old), inside_(new))]))

    def test_judge(self):
        with mock.patch("leftout.of", lambda *a: []), mock.patch("unplayed.of", lambda *a: []), mock.patch("unused.of", lambda *a: []):
            for r, (old, new, faults) in CASES.items():
                no, why, read = asked(r, old, new, unproven.judge, [FILE], "HEAD", None, r)
                self.assertEqual(([], []), (no, read))
                self.assertIn(own.WHAT[r], why)
                no, why, _ = asked(r, old, new.replace(*faults[0]), unproven.judge, [FILE], "HEAD", None, r)
                self.assertEqual((True, ""), (bool(no), why))

    def test_the_program_decides_where_it_can_run(self):
        for said, no in ((([], "every input"), []), ((["another result"], "x"), ["another result"])):
            with mock.patch.object(constants, "played", lambda *a: said):
                bad, why = asked("W", values.OLD, values.NEW, own.proof, "W", [FILE], windows=True)
            self.assertEqual(no, [b.split(": ", 1)[1] for b in bad])
            self.assertEqual(not no, "every input" in why)

        def away(*a):
            raise constants.NotBuilt("not there")
        with mock.patch.object(constants, "played", away):
            bad, why = asked("W", values.OLD, values.NEW, own.proof, "W", [FILE], windows=True)
        self.assertEqual([], bad)
        self.assertIn("as the played build leaves it out", why)
        with mock.patch.object(constants, "played", mock.Mock(side_effect=constants.Refused("no"))):
            self.assertNotEqual([], asked("W", values.OLD, values.NEW, own.proof, "W", [FILE], windows=True)[0])

    def test_the_draft_that_reads_more_than_before(self):
        bad = asked("W", RASTER_OLD, RASTER_NEW, own.problems, "W", [FILE])
        self.assertIn("entry -> m_ppRaster is now read for every input", " ".join(bad))
        # with a default the old field is not read, and the same table is right
        old = RASTER_OLD.replace("\t}\n}\n", "\t\tdefault:\n\t\t\tentry->m_ppRaster = nil;\n\t\t\tbreak;\n\t}\n}\n")
        self.assertEqual([], asked("W", old, RASTER_NEW.replace("type, entry->m_ppRaster)", "type, nil)"), own.problems, "W", [FILE]))

    def test_nothing_else_may_change(self):
        for r in ("J", "W", "O", "L", "X", "F"):
            self.assertNotEqual([], own.problems(r, []))
            self.assertNotEqual([], asked(r, "", "int a;\n", own.problems, r, ["src/control/New.cpp"]))
            self.assertNotEqual([], asked(r, "int a;\n", "int b;\n", own.problems, r, ["src/control/Some.h"]))

    def test_rows_of_a_table_under_an_if_that_no_build_compiles(self):
        def excused(new):
            with mock.patch.object(guard, "git", lambda *a: "x\n\nRecipe: J\n"), mock.patch.object(trial, "files_of", lambda *a: [FILE]):
                return asked("J", commands.OLD, new, wrapped.excused, "it")
        self.assertIn("#ifdef LONG", commands.NEW)
        self.assertTrue(excused(commands.NEW))
        row, function = "#ifdef LONG\n\t{ COMMAND_STOP, Stop },\n#endif\n", "#ifdef LONG\nstatic int8\nStop"
        for a, b in ((row, row.replace("LONG", "SHORT")), (row, row.replace("ifdef", "ifndef")), (row, "\t{ COMMAND_STOP, Stop },\n"), (row, ""), (function, function.replace("LONG", "SHORT")),
                     (row, row.replace("Stop }", "Last }"))):
            self.assertEqual(1, commands.NEW.count(a))
            self.assertFalse(excused(commands.NEW.replace(a, b)), b)

    def test_step_asks(self):
        with open(os.path.join(guard.REPO, "tools", "refactoring", "step.py"), encoding="utf-8") as f:
            text = f.read()
        self.assertIn("own.problems(a.recipe, files) if may_be_unproven else", text)
        self.assertNotIn("phrases.", text)


class EachRecipe(unittest.TestCase):
    """A recipe that own.py lists without asking its check falls to another one, which refuses right steps and could accept wrong ones"""

    def test_reaches_its_own_check(self):
        for check in own.LATER:
            self.assertIn(check.RECIPE, own.RECIPES)
            with mock.patch.object(own.trial, "texts", lambda *a: ("old", "new")), mock.patch.object(own.handed, "sources", lambda tip: {}), \
                    mock.patch.object(check, "check", lambda *a, **k: [(FILE, "asked " + check.__name__, "")]):
                self.assertEqual((["%s: asked %s" % (FILE, check.__name__)], ""), own.compared(check.RECIPE, [FILE], "old", "new"))

    def test_unknown(self):
        with mock.patch.object(own.trial, "texts", lambda *a: ("old", "new")):
            self.assertRaises(KeyError, own.compared, "QQ", [FILE], "old", "new")


if __name__ == "__main__":
    unittest.main(warnings="ignore")
