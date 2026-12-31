"""Tests of starts.py and logic.py: a start value from a list of names moves into a helper whose call writes a struct."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic  # noqa: E402
import starts  # noqa: E402

FILE = "src/control/Any.cpp"
OLD = """static void
Decide(int pos, bool &result, bool &decided)
{
	if (pos == 7) {
		result = true;
		decided = true;
	}
}

void
Check(int command)
{
	bool b3D, result, debug, decided = false;
	float infX, supX;
	b3D = command > 3;
	infX = Params[0];
	supX = Params[1];
	debug = Params[2] != 0;
	result = true;
	for (int i = 0; i < 20 && result; i++) {
		Decide(Places[i], result, decided);
		if (!decided)
			result = b3D && infX <= Places[i] && supX >= Places[i];
	}
	Update(result);
	if (debug)
		Show(infX, supX);
}
"""
LOOP = OLD[OLD.index("\tresult = true;\n\tfor"):OLD.index("\tUpdate(")]
HELPER = """struct Area
{
	bool b3D;
	float infX;
	float supX;
};

static bool
IsInside(const Area &area)
{
	bool result, decided = false;
%s	return result;
}

""" % LOOP.replace("b3D &&", "area.b3D &&").replace("infX <=", "area.infX <=").replace("supX >=", "area.supX >=")
CALL = "\tresult = IsInside({ b3D, infX, supX });\n"
NEW = OLD.replace("debug, decided = false", "debug").replace(LOOP, CALL).replace("void\nCheck", HELPER + "void\nCheck")


class List(unittest.TestCase):
    def same(self, new, old=OLD):
        self.assertNotEqual(old, new)
        return not logic.check([FILE], "a", "b", texts_of={FILE: (old, new)})

    def test_a_right_step(self):
        self.assertTrue(self.same(NEW))
        self.assertTrue(self.same(NEW.replace("bool result, decided = false;", "bool result;\n\tbool decided = false;")))
        alone = OLD.replace("debug, decided = false;", "debug;\n\tbool decided = false;")
        self.assertTrue(self.same(NEW, alone))

    def test_another_start_value(self):
        for a, b in (("bool result, decided = false", "bool result, decided = true"), ("bool result, decided = false", "bool result, decided"),
                     ("bool result, decided = false", "int result, decided = false"), ("bool result, decided = false", "static bool result, decided = false")):
            self.assertFalse(self.same(NEW.replace(a, b)), b)

    def test_in_the_loop(self):
        """Each turn would begin with the value"""
        self.assertFalse(self.same(NEW.replace("result, decided = false;", "result;").replace("i++) {\n", "i++) {\n\t\tbool decided = false;\n")))

    def test_other_faults(self):
        for a, b in (("{ b3D, infX, supX }", "{ b3D, supX, infX }"), ("{ b3D, infX", "{ debug, infX"), ("area.infX <=", "area.supX <="), ("return result", "return decided"),
                     ("if (!decided)", "if (decided)"), ("i < 20", "i < 21"), ("\tresult = true;\n\tfor", "\tresult = false;\n\tfor")):
            self.assertIn(a, NEW)
            self.assertFalse(self.same(NEW.replace(a, b, 1)), a)

    def test_it_is_still_used(self):
        more = lambda t: t.replace("\tif (debug)", "\tif (debug || decided)")  # noqa: E731
        self.assertFalse(self.same(more(NEW).replace("result, debug;", "result, debug, decided = false;"), more(OLD)))

    def test_what_it_reads(self):
        def read(line):
            m = starts.DECLARED.fullmatch(line)
            return m and (m.group("type")[:len(m.group("type")) - len(m.group("more") or "")].strip(), m.group("name"))
        self.assertEqual(("bool", "c"), read("bool a, b, c = false;"))
        self.assertEqual(("unsigned int", "b"), read("unsigned int a, b = 0;"))
        self.assertEqual(("bool", "a"), read("bool a = false;"))
        for line in ("int *a, b = 0;", "int a, *b = nil;", "int a = 1, b = 2;", "a, b = false;", "int a[2], b = 0;", "int a, b;", "Go(a), b = 0;"):
            self.assertIsNone(read(line), line)


if __name__ == "__main__":
    unittest.main()
