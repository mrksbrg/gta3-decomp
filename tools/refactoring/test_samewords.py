#!/usr/bin/env python
"""python -m unittest tools/refactoring/test_samewords.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import samewords  # noqa: E402

OLD = """void
cRadio::Report(CZone *zone, float x, float y)
{
	float halfX;
	float halfY;
	bool8 done = FALSE;
	int32 i;

	if (!m_bReady) return;
	Add(SFX_SUSPECT);
	halfX = 0.5f * (zone->maxx - zone->minx);
	halfY = 0.5f * (zone->maxy - zone->miny);
	if (y > halfY) {
		Add(SFX_NORTH);
		done = TRUE;
	}
	if (x > halfX)
		Add(SFX_EAST);
	else if (x < -halfX)
		Add(SFX_WEST);
	else if (!done)
		Add(SFX_CENTRAL);
	for (i = 0; i < 3; i++) {
		if (x > 0.0f && y < 7.0f) {
			Add(SFX_END);
			Play(i);
		}
	}
}
"""
HELPER = """static void
AddSide(CZone *zone, float x, float y)
{
	float halfX;
	float halfY;
	bool8 done = FALSE;

	halfX = 0.5f * (zone->maxx - zone->minx);
	halfY = 0.5f * (zone->maxy - zone->miny);
	if (y > halfY) {
		Add(SFX_NORTH);
		done = TRUE;
	}
	if (x > halfX)
		Add(SFX_EAST);
	else if (x < -halfX)
		Add(SFX_WEST);
	else if (!done)
		Add(SFX_CENTRAL);
}

"""
EXTRACTED = HELPER + """void
cRadio::Report(CZone *zone, float x, float y)
{
	int32 i;

	if (!m_bReady) return;
	Add(SFX_SUSPECT);
	AddSide(zone, x, y);
	for (i = 0; i < 3; i++) {
		if (x > 0.0f && y < 7.0f) {
			Add(SFX_END);
			Play(i);
		}
	}
}
"""
NAMED = "static bool\nIsAhead(float x, float y)\n{\n\treturn x > 0.0f && y < 7.0f;\n}\n\n" + OLD.replace("if (x > 0.0f && y < 7.0f)", "if (IsAhead(x, y))")
GUARDED = OLD.replace("""		if (x > 0.0f && y < 7.0f) {
			Add(SFX_END);
			Play(i);
		}
""", """		if (x <= 0.0f || y >= 7.0f)
			continue;
		Add(SFX_END);
		Play(i);
""")


def ask(new, old=OLD):
    both = {"a.cpp": (old, new)}
    return samewords.compare(both) + samewords.outside(both)


class SameWords(unittest.TestCase):
    def swap(self, text, *pairs):
        for a, b in pairs:
            self.assertIn(a, text)
            said = ask(text.replace(a, b, 1))
            self.assertTrue(said, "%s -> %s" % (a, b))
        return said

    def test_right_steps(self):
        for new in (OLD, EXTRACTED, NAMED, GUARDED):
            self.assertEqual([], ask(new))

    def test_swaps_in_a_helper(self):
        """2026-12-26: SFX_EAST for SFX_WEST passed every check but the reading by eye."""
        said = ask(EXTRACTED.replace("Add(SFX_WEST)", "Add(SFX_EAST)"))
        self.assertEqual(1, len(said))
        self.assertIn("`SFX_WEST` became `SFX_EAST`", said[0])
        self.swap(EXTRACTED, ("maxx", "minx"), ("maxy", "maxx"), ("0.5f", "0.25f"), ("x > halfX", "x > halfY"), ("x < -halfX", "x < halfX"), ("y > halfY", "y >= halfY"),
                  ("done = TRUE", "done = FALSE"), ("done = FALSE", "done = TRUE"), ("else if (!done)", "else if (done)"), ("AddSide(zone, x, y)", "AddSide(zone, y, x)"),
                  ("float y)", "int32 y)"), ("Add(SFX_SUSPECT);\n\tAddSide(zone, x, y);", "AddSide(zone, x, y);\n\tAdd(SFX_SUSPECT);"),
                  ("\t\tAdd(SFX_NORTH);\n\t\tdone = TRUE;", "\t\tdone = TRUE;\n\t\tAdd(SFX_NORTH);"), ("\tfloat halfX;", "\tint32 halfX;"), ("\tAddSide(zone, x, y);\n", ""))

    def test_swaps_in_a_named_condition(self):
        self.swap(NAMED, ("x > 0.0f && y", "x > 0.0f || y"), ("return x >", "return y >"), ("7.0f", "0.7f"), ("if (IsAhead", "if (!IsAhead"), ("IsAhead(x, y))", "IsAhead(y, x))"))

    def test_swaps_in_a_guard(self):
        self.swap(GUARDED, ("x <= 0.0f || y >= 7.0f", "x > 0.0f && y < 7.0f"), ("x <= 0.0f ||", "x <= 0.0f &&"), ("x <= 0.0f", "x < 0.0f"), ("continue", "break"),
                  ("\t\t\tcontinue;\n\t\tAdd(SFX_END);", "\t\t\tAdd(SFX_END);\n\t\tcontinue;"))

    def test_a_macro_without_a_semicolon(self):
        old = "void\nCMenu::Draw(int a)\n{\n\tRESET_FONT\n\tif (a == ONE)\n\t\tPrint(a);\n\tRESET_FONT\n\tswitch (a) {\n\tcase TWO: Use(a); break;\n\t}\n}\n"
        new = ("static void\nStart(int a)\n{\n\tRESET_FONT\n\tif (a == ONE)\n\t\tPrint(a);\n}\n\nvoid\nCMenu::Draw(int a)\n{\n\tStart(a);\n"
               "\tRESET_FONT\n\tswitch (a) {\n\tcase TWO: Use(a); break;\n\t}\n}\n")
        self.assertEqual([], ask(new, old))
        for a, b in (("RESET_FONT", "RESET_ALL"), ("RESET_FONT\n\tif", "if"), ("ONE", "TWO"), ("a == ONE", "a != ONE"), ("\tRESET_FONT\n\tswitch", "\tswitch"), ("\tRESET_FONT\n\tif (a == ONE)", "\tif (a == ONE) RESET_FONT")):
            self.assertIn(a, new)
            self.assertTrue(ask(new.replace(a, b, 1), old), (a, b))
        words = [samewords.Word(w, 1) for w in "{ RESET_FONT if ( a ) b ; RESET_FONT return ; T k ; U * m = c ; }".split()]
        self.assertEqual({"k", "m"}, samewords.own_names(words))

    def test_a_pointer_for_the_value(self):
        old = "void\nCPed::Go(void)\n{\n\tm_a.x = 1.0f;\n\tm_a.y = 2.0f;\n}\n"
        new = "static void\nSetBoth(CVector *v)\n{\n\tv->x = 1.0f;\n\tv->y = 2.0f;\n}\n\nvoid\nCPed::Go(void)\n{\n\tSetBoth(&m_a);\n}\n"
        self.assertEqual([], ask(new, old))
        self.assertTrue(ask(new.replace("v->y", "v->x"), old))
        self.assertTrue(ask(new.replace("&m_a", "&m_b"), old))

    def test_a_value_that_comes_back(self):
        old = "int\nGet(int a)\n{\n\tint n;\n\tif (a == ONE) n = TWO; else n = THREE;\n\treturn n + 1;\n}\n"
        new = "static int\nPick(int a)\n{\n\tif (a == ONE) return TWO; else return THREE;\n}\n\nint\nGet(int a)\n{\n\tint n;\n\tn = Pick(a);\n\treturn n + 1;\n}\n"
        self.assertEqual([], ask(new, old))
        self.assertTrue(ask(new.replace("return TWO; else return THREE", "return THREE; else return TWO"), old))
        self.assertTrue(ask(new.replace("n = Pick(a);", "Get(Pick(a));"), old))  # several returns inside an expression

    THERE = ("static bool\nCanJoin(CPed *ped)\n{\n\treturn ped && !ped->IsPlayer() && ped->m_nType != TYPE_COP;\n}\n\n"
             "static void\nAdd(CPed *ped, int which)\n{\n\tif (CanJoin(ped)) {\n\t\tint slot = FindFree();\n\t\tif (slot > -1) {\n\t\t\tList[slot].which = which;\n\t\t\tList[slot].ped = ped;\n\t\t}\n\t}\n}\n\n")
    CALLER = "void\nAddAll(CCar *car, int number)\n{\n\tCPed *driver = car->pDriver;\n%s\tFinish(number);\n}\n"
    BLOCK = "\tif (%s) {\n\t\tint slot = FindFree();\n\t\tif (slot > -1) {\n\t\t\tList[slot].which = number;\n\t\t\tList[slot].ped = driver;\n\t\t}\n\t}\n"
    ALL = "driver && !driver->IsPlayer() && driver->m_nType != TYPE_COP"

    def test_a_function_that_is_there_already(self):
        """2026-12-26: a block became a call of a helper from an earlier step, and the check named every word of it as gone."""
        new = self.THERE + self.CALLER % "\tAdd(driver, number);\n"
        for old in (self.THERE + self.CALLER % (self.BLOCK % c) for c in (self.ALL, "CanJoin(driver)")):
            self.assertEqual([], ask(new, old))
            for a, b in (("TYPE_COP", "TYPE_GANG"), ("slot > -1", "slot > 0"), (".which = number", ".which = driver"), ("driver;\n\t\t}", "car;\n\t\t}"), ("(slot >", "(number >"),
                         ("\tFinish", "\tStart")):
                was = old.replace(self.THERE, "")
                if a in was:
                    self.assertTrue(ask(new, self.THERE + was.replace(a, b)), a)
            self.assertTrue(ask(new.replace("Add(driver, number)", "Add(car->pOther, number)"), old))
            self.assertTrue(ask(new.replace("\tAdd(driver, number);\n", ""), old))
            self.assertTrue(ask(new.replace("slot > -1", "slot > 0"), old))  # the helper itself may not change in the same step
        self.assertEqual([], ask(self.THERE + self.CALLER % (self.BLOCK % "CanJoin(driver)"), self.THERE + self.CALLER % (self.BLOCK % self.ALL)))
        self.assertTrue(ask(self.THERE.replace("static void", "void") + self.CALLER % "\tAdd(driver, number);\n", self.THERE.replace("static void", "void") + self.CALLER % (self.BLOCK % self.ALL)))

    def test_a_name_with_another_meaning(self):
        there, caller = "static void\nCount(int n)\n{\n\ttotal += n;\n}\n\n", "void\nF(int a)\n{\n%s%s\tG();\n}\n"
        self.assertEqual([], ask(there + caller % ("", "\tCount(a);\n"), there + caller % ("", "\ttotal += a;\n")))
        self.assertIn("another thing in Count", " ".join(ask(there + caller % ("\tint total;\n", "\tCount(a);\n"), there + caller % ("\tint total;\n", "\ttotal += a;\n"))))

    def test_a_variable_of_the_helper_with_the_name_of_an_argument(self):
        old = "void\nF(int slot)\n{\n\tint n = Find();\n\tList[n] = slot;\n}\n"
        new = "static void\nPut(int which)\n{\n\tint %s = Find();\n\tList[%s] = which;\n}\n\nvoid\nF(int slot)\n{\n\tPut(slot);\n}\n"
        self.assertEqual([], ask(new % ("n", "n"), old))
        self.assertTrue(ask(new % ("slot", "slot"), "void\nF(int slot)\n{\n\tint slot = Find();\n\tList[slot] = slot;\n}\n"))

    def test_an_array_as_parameter(self):
        old = "void\nF(void)\n{\n\twchar name[24];\n\tname[0] = 0;\n\tG(name);\n}\n"
        new = "static void\nMake(wchar (&name)[24])\n{\n\tname[0] = 0;\n}\n\nvoid\nF(void)\n{\n\twchar name[24];\n\tMake(name);\n\tG(name);\n}\n"
        self.assertEqual([], ask(new, old))
        self.assertTrue(ask(new.replace("name[0] = 0", "name[1] = 0"), old))

    def test_outside_functions(self):
        old = "static int limit = 5;\n\n" + OLD
        self.assertEqual([], ask("static int limit = 5;\nstatic void AddSide(CZone *zone, float x, float y);\n\n" + EXTRACTED, old))
        self.assertEqual([], ask("static int limit = 5;\n\n#ifdef EXTRA\n" + HELPER + "#endif\n" + EXTRACTED[len(HELPER):], old))
        for new in ("static int limit = 6;\n\n" + EXTRACTED, "static int limit = 5;\n\n" + HELPER + "#ifdef EXTRA\n" + EXTRACTED[len(HELPER):] + "#endif\n"):
            self.assertTrue(ask(new, old))

    def test_a_helper_right_behind_a_case(self):
        old = "void\nF(int a, int x)\n{\n\tG(a ? x : 3);\n\tswitch (a) {\n\tcase ONE:\n\t\tH(x);\n\t\tG(x);\n\t\tbreak;\n\tcase TWO:\n\t\tG(4);\n\t}\n}\n"
        new = "static void\nBoth(int x)\n{\n\tH(x);\n\tG(x);\n}\n\n" + old.replace("H(x);\n\t\tG(x);", "Both(x);")
        self.assertEqual([], ask(new, old))
        for a, b in (("Both(x);", "Both(a);"), ("case ONE", "case TWO"), ("\tH(x);\n\tG(x);", "\tG(x);\n\tH(x);"), ("a ? x : 3", "a ? 3 : x"), ("\t\tbreak;\n", "")):
            self.assertTrue(ask(new.replace(a, b, 1), old), a)

    def test_which_colon_chooses(self):
        for text, answer in (("case A:", False), ("default:", False), ("n = a ? b : c", True), ("G(a ? b : c)", True), ("G(a ? b : c); case A:", False),
                             ("n = a ? b ? 1 : 2 : 3", True), ("case A: n = a ? b : c", True), ("x = f(a ? 1 : 2); end:", False), ("case (A ? 1 : 2):", False)):
            t = [samewords.Word(w, 1) for w, _ in samewords.words(text)]
            k = max(i for i, w in enumerate(t) if w.text == ":")
            self.assertEqual(answer, samewords.chooses(t, k), text)

    def test_a_class_variable_is_no_declaration(self):
        old = "void\nF(void)\n{\n\tCWorld::bDead = true;\n\tG();\n\tCWorld::bDead = false;\n}\n"
        self.assertTrue(ask(old.replace("true", "false"), old))
        self.assertTrue(ask(old.replace("true", "x").replace("false", "true").replace("x", "false"), old))

    def test_a_goto_is_left_to_the_reader(self):
        old = "void\nF(int a)\n{\n\tif (a) goto end;\n\tG();\nend:\n\tH();\n}\n"
        self.assertEqual([], ask("static bool\nTry(int a)\n{\n\tif (a) return;\n\tG();\n}\n\nvoid\nF(int a)\n{\n\tTry(a);\n\tH();\n}\n", old))

    def test_a_variable_declared_in_the_loop(self):
        new = OLD.replace("\tint32 i;\n", "").replace("for (i = 0", "for (int32 i = 0")
        self.assertEqual([], ask(new))
        self.assertTrue(ask(new.replace("int32 i", "uint8 i")))
        self.assertTrue(ask(new.replace("i = 0", "i = 1")))

    def test_what_cannot_be_read(self):
        self.assertTrue(ask(EXTRACTED.replace("AddSide(zone, x, y);", "AddSide(zone, x);")))
        self.assertIn("is gone", ask(OLD.replace("cRadio::Report", "cRadio::Say"))[0])


if __name__ == "__main__":
    unittest.main()
