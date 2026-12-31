"""Tests for loops over a table, `for(const Row &row : aRows)`: logic.over_table() and what taken.py leaves whole.

    python -m unittest discover -s tools/refactoring -p "test_rangefor.py"
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic  # noqa: E402
import taken  # noqa: E402

F = "src/a.cpp"
HEAD = """struct Row { int kind; float start; float end; };
static const Row aRows[] = { { 1, 0.5f, 0.6f }, { 2, 0.1f, 0.2f } };
static const Row aOther[] = { { 1, 0.5f, 0.6f }, { 2, 0.1f, 0.2f } };

"""
OLD = """void
Play(Car *car, int kind, float time)
{
	float last = 0.0f;
	for(const Row &row : aRows){
		if(row.kind == kind){
			Open(car, time, row.start, row.end);
			car->n++;
			return;
		}
		if(row.start == last)
			Shake(car);
		last = row.start;
	}
	Stop(car);
}
"""
OPEN = "\t\t\tOpen(car, time, row.start, row.end);\n\t\t\tcar->n++;\n"
WITH_ROW = "static void\nOpenWith(Car *car, float time, const Row &row)\n{\n\tOpen(car, time, row.start, row.end);\n\tcar->n++;\n}\n\n"
WITH_VALUES = "static void\nOpenWith(Car *car, float time, float start, float end)\n{\n\tOpen(car, time, start, end);\n\tcar->n++;\n}\n\n"
WITH_STRUCT = ("struct Opening\n{\n\tCar *car;\n\tfloat time;\n\tint kind;\n};\n\nstatic void\nOpenWith(const Opening &opening, const Row &row)\n{\n"
               "\tOpen(opening.car, opening.time, row.start, row.end);\n\topening.car->n++;\n}\n\n")
LOOP = OLD[OLD.index("\tfor("):OLD.index("\tStop")]


class RangeFor(unittest.TestCase):
    def wrong(self, *changes, before="", old=OLD):
        new = old
        for a, b in changes:
            self.assertEqual(new.count(a), 1, a)
            new = new.replace(a, b)
        return logic.compared([F], texts_of={F: (HEAD + old, HEAD + before + new)}, alone=True)

    def test_right_steps(self):
        self.assertEqual(self.wrong((OPEN, "\t\t\tOpenWith(car, time, row);\n"), before=WITH_ROW), [])
        self.assertEqual(self.wrong((OPEN, "\t\t\tOpenWith(car, time, row.start, row.end);\n"), before=WITH_VALUES), [])
        self.assertEqual(self.wrong(("if(row.kind == kind)", "if(IsKind(row, kind))"), before="static bool\nIsKind(const Row &row, int kind)\n{\n\treturn row.kind == kind;\n}\n\n"), [])

    def test_the_whole_loop_moves(self):
        old = OLD.replace("\t\t\treturn;\n", "")
        loop = LOOP.replace("\t\t\treturn;\n", "")
        helper = "static void\nTryRows(Car *car, int kind, float time, float &last)\n{\n" + loop + "}\n\n"
        self.assertEqual(self.wrong((loop, "\tTryRows(car, kind, time, last);\n"), before=helper, old=old), [])
        self.assertNotEqual(self.wrong((loop, "\tTryRows(car, kind, time, last);\n"), before=helper.replace("aRows", "aOther"), old=old), [])

    def test_two_loops_and_one_in_the_other(self):
        old = OLD.replace("\tStop(car);", "\tfor(const Row &row : aOther)\n\t\tfor(const Row &other : aRows)\n\t\t\tif(row.end == other.end)\n\t\t\t\tShake(car);\n\tStop(car);")
        helper = "static void\nShakeIfSame(Car *car, const Row &row, const Row &other)\n{\n\tif(row.end == other.end)\n\t\tShake(car);\n}\n\n"
        part = "\t\t\tif(row.end == other.end)\n\t\t\t\tShake(car);\n"
        self.assertEqual(self.wrong((part, "\t\t\tShakeIfSame(car, row, other);\n"), before=helper, old=old), [])
        self.assertNotEqual(self.wrong((part, "\t\t\tShakeIfSame(car, row, row);\n"), before=helper, old=old), [])

    def test_a_value_that_the_loop_compares(self):
        """FindSpriteInTable(menuManager->m_nPrevScreen, sprite): the value is read once now, and nothing in the loop can change it"""
        loop = "\tfor(const Row &row : aRows){\n\t\tif(row.kind == car->kind){\n\t\t\tfound = row.start;\n\t\t\treturn;\n\t\t}\n\t}\n"
        old = "void\nFind(Car *car, float &found)\n{\n" + loop + "\tfound = car->last;\n}\n"
        helper = "static bool\nFindRow(int kind, float &found)\n{\n" + loop.replace("car->kind", "kind").replace("return;", "return true;") + "\treturn false;\n}\n\n"
        change = (loop, "\tif(FindRow(car->kind, found))\n\t\treturn;\n")
        self.assertEqual(self.wrong(change, before=helper, old=old), [])
        for a, b in (("return true", "return false"), ("return false", "return true"), ("row.start", "row.end"), ("row.kind == kind", "row.kind != kind"), (": aRows", ": aOther"), ("found = row.start;", "found = kind;")):
            self.assertNotEqual(self.wrong(change, before=helper.replace(a, b, 1), old=old), [], b)
        for a, b in (("car->kind, found", "car->last, found"), ("if(FindRow", "if(!FindRow"), ("\n\t\treturn;\n", "\n\t\tfound = 0.0f;\n")):
            self.assertNotEqual(self.wrong((loop, change[1].replace(a, b)), before=helper, old=old), [], b)
        for extra, fine in (("", True), ("car->n = row.start;", True), ("car->kind = row.kind;", False), ("car->kind++;", False), ("Shake(car);", False)):  # may it change between two turns?
            loop_ = loop.replace("\t\tif(row", "\t\t" + extra + "\n\t\tif(row")
            helper_ = helper.replace("(int kind", "(Car *car, int kind").replace("\t\tif(row", "\t\t" + extra + "\n\t\tif(row")
            found = self.wrong((loop_, change[1].replace("(car->kind", "(car, car->kind")), before=helper_, old=old.replace(loop, loop_))
            self.assertEqual(found == [], fine and extra == "", extra)

    def test_a_row_read_too_early(self):
        """`row.end` of this turn is not that of the next one"""
        old = OLD.replace("\t\tif(row.start == last)\n\t\t\tShake(car);\n", "\t\tShakeAt(car, row.end);\n")
        self.assertNotEqual(self.wrong(("\t\tShakeAt(car, row.end);\n", "\t\tShakeAt(car, before);\n\t\tbefore = row.end;\n"), ("\tfloat last = 0.0f;\n", "\tfloat last = 0.0f;\n\tfloat before = aRows[0].end;\n"), old=old), [])

    def test_faults(self):
        last = "\t\tif(row.start == last)\n\t\t\tShake(car);\n\t\tlast = row.start;\n"
        for before, change in ((WITH_VALUES, (OPEN, "\t\t\tOpenWith(car, time, row.end, row.start);\n")),
                               (WITH_ROW.replace("row.start, row.end", "row.end, row.start"), (OPEN, "\t\t\tOpenWith(car, time, row);\n")),
                               (WITH_ROW, (OPEN, "\t\t\tOpenWith(car, time, aRows[0]);\n")),
                               ("", (": aRows", ": aOther")),
                               ("", ("if(row.start == last)", "if(last == last)")),  # the row of the turn before is not this one
                               ("", (last, "\t\tlast = row.start;\n\t\tif(row.start == last)\n\t\t\tShake(car);\n")),
                               ("", ("last = row.start", "last = aRows[0].start")),
                               ("", ("return;", "break;")),
                               ("", ("return;", "continue;")),
                               ("", ("row.kind == kind", "row.start == kind")),
                               ("", ("\tfor(const Row &row : aRows){", "\t{ const Row &row = aRows[0];")),
                               ("", ("\t\tlast = row.start;\n\t}\n", "\t}\n\tlast = 1.0f;\n"))):
            with self.subTest(change[1]):
                self.assertNotEqual(self.wrong(change, before=before), [])

    def test_what_is_not_read(self):
        for head in ("for(const Row &row : Rows())", "for(const Row &row : car->rows)", "for(const Row &row : kind ? aRows : aOther)"):
            with self.subTest(head):
                old = OLD.replace("for(const Row &row : aRows)", head)
                self.assertIn("a for", str(self.wrong((OPEN, "\t\t\tOpenWith(car, time, row);\n"), before=WITH_ROW, old=old)))

    def of_recipe_v(self, new):
        """As own.py and everybranch.py ask it"""
        both = {F: (HEAD + OLD, new)}
        return taken.problems("V", both) or logic.check([F], texts_of=both, structs=True)

    def test_a_struct_beside_the_row(self):
        new = HEAD + WITH_STRUCT + OLD.replace(OPEN, "\t\t\tOpenWith({ car, time, kind }, row);\n")
        self.assertEqual(self.of_recipe_v(new), [])
        for a, b in (("{ car, time, kind }, row", "{ car, time, kind }, aRows[0]"),
                     ("{ car, time, kind }, row", "{ car, last, kind }, row"),
                     ("{ car, time, kind }, row", "{ time, car, kind }, row"),
                     ("opening.time, row.start, row.end", "opening.time, row.end, row.start"),
                     ("\topening.car->n++;", "\tKeep(&opening);\n\topening.car->n++;"),  # the step's own struct still has to come apart
                     ("int kind; float start;", "float start; int kind;")):  # a struct that changes is no older one
            self.assertEqual(new.count(a), 1, a)
            with self.subTest(b):
                self.assertNotEqual(self.of_recipe_v(new.replace(a, b)), [])


if __name__ == "__main__":
    unittest.main()
