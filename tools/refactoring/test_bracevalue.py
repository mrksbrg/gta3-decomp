"""Tests of logic.py: a value that a struct hands on stands alone between { , and }, so it needs no brackets."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic  # noqa: E402

FILE = "src/renderer/Any.cpp"
HEAD = """struct Fall
{
	CVector *step;
	CRGBA *color;
};

static bool
Stops(CParticle *particle, const Fall &fall, bool &gone)
{
	return Bump(particle, *fall.step, *fall.color, gone);
}

"""
OLD = HEAD + """void
Update(CParticle *first)
{
	CRGBA color(0, 0, 0, 0);
	CRGBA other(1, 1, 1, 1);
	float slow = Pow(0.5f);

	for (CParticle *particle = first; particle; particle = particle->next) {
		bool gone = false;
		CVector step = particle->pos * slow;
		if (Stops(particle, { &step, &color }, gone))
			continue;
		particle->pos = step;
	}
	Show(other);
}
"""
BODY = """	CVector step = particle->pos * frame.slow;
	if (Stops(particle, { &step, frame.color }, gone))
		return;
	particle->pos = step;
"""
NEW = HEAD + """struct Frame
{
	float slow;
	CRGBA *color;
};

static void
UpdateOne(CParticle *particle, const Frame &frame, bool &gone)
{
""" + BODY + "}\n\n" + OLD[len(HEAD):].replace("""		CVector step = particle->pos * slow;
		if (Stops(particle, { &step, &color }, gone))
			continue;
		particle->pos = step;
""", "		UpdateOne(particle, { slow, &color }, gone);\n")


class BraceValue(unittest.TestCase):
    def same(self, new):
        return not logic.check([FILE], "a", "b", texts_of={FILE: (OLD, new)})

    def test_a_right_step(self):
        self.assertIn("UpdateOne(particle, {", NEW)
        self.assertTrue(self.same(NEW))

    def test_faults(self):
        for a, b in (("{ slow, &color }", "{ slow, &other }"), ("{ &step, frame.color }", "{ frame.step, &color }"), ("{ &step, frame.color }", "{ &particle->pos, frame.color }"),
                     ("		return;\n	particle->pos = step;", "		gone = true;\n	particle->pos = step;"), ("* frame.slow", "+ frame.slow"), ("	particle->pos = step;\n}", "}"),
                     ("{ slow, &color }", "{ slow + slow, &color }"), ("frame.color }, gone))", "frame.color }, other))"), ("if (Stops(particle, { &step", "if (!Stops(particle, { &step"),
                     ("		UpdateOne(particle, { slow, &color }, gone);\n", "		UpdateOne(first, { slow, &color }, gone);\n")):
            self.assertEqual(NEW.count(a), 1, a)
            self.assertFalse(self.same(NEW.replace(a, b)), b)

    def test_brackets_that_count_stay(self):
        old = "void\nA(int a, int b)\n{\n\tB({ C((a, b)), b });\n}\n"
        self.assertTrue(logic.check([FILE], "a", "b", texts_of={FILE: (old, old.replace("(a, b)", "a, b"))}))
        old = HEAD.split("static")[0] + "static void\nGo(int a)\n{\n\tB({ a * 2, a });\n}\n\nvoid\nA(int a, int b)\n{\n\tGo(a + b);\n}\n"
        new = "void\nA(int a, int b)\n{\n\tB({ %s, a + b });\n}\n"
        text = HEAD.split("static")[0]
        self.assertFalse(logic.check([FILE], "a", "b", texts_of={FILE: (old, text + new % "(a + b) * 2")}))
        self.assertTrue(logic.check([FILE], "a", "b", texts_of={FILE: (old, text + new % "a + b * 2")}))


if __name__ == "__main__":
    unittest.main()
