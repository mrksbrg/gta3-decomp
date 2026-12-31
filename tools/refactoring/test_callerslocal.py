"""Tests of callerslocal.py (each caller of a static function gives a variable of its own), and of two repairs in heldcopy.py."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callerslocal  # noqa: E402
import callorder  # noqa: E402
import heldcopy  # noqa: E402

F = "src/a.cpp"
TOP = """struct Hit { CVector point; int n; };
Hit gHit;
CVector gPlace;
CVector *gKept;
struct Threat { float dist; CPed *ped; };

float
Far(const CVector &a, CVector b)
{
	gHit.point = CVector(a.x, b.y, 0.0f);
	return gHit.point.x;
}

void
Measure(CVector &where, int n)
{
	where.z = n;
	Far(where, where);
}

void
Keep(CVector &where)
{
	gKept = &where;
}

void
Cast(const CVector &where)
{
	((CVector*)&where)->x = 1.0f;
}

void
Through(CVector *where)
{
	where->x = 1.0f;
}

"""
OLD = TOP + """static bool
IsNear(int n, int m, const CVector &pos, const CVector &goal, Threat &threat)
{
	threat.dist = Far(goal, pos);
	return Far(pos, goal) < pos.x + goal.y;
}

static bool
Look(int n, const CVector &pos, Threat &threat)
{
	CVector goal = pos;
	goal.x += 2.0f;
	Measure(goal, 1);
	return IsNear(n, 1, pos, goal, threat);
}

bool
CPed::Scan(Threat &threat)
{
	CVector pos = GetPosition();
	Measure(pos, 3);
	if (Look(1, pos, threat))
		return true;
	return Look(2, pos, threat);
}
"""


def packed(old):
    text = old.replace("int m, const CVector &pos, const CVector &goal, Threat", "int m, const Places &places, Threat").replace("Far(goal, pos)", "Far(places.goal, places.pos)")
    text = text.replace("Far(pos, goal) < pos.x + goal.y", "Far(places.pos, places.goal) < places.pos.x + places.goal.y").replace("IsNear(n, 1, pos, goal, threat)", "IsNear(n, 1, { pos, goal }, threat)")
    return text.replace("static bool\nIsNear", "struct Places\n{\n	CVector pos;\n	CVector goal;\n};\n\nstatic bool\nIsNear")


def why(old, name="pos", function="IsNear"):
    return callerslocal.why_not(function, name, "CVector", old, callorder.effects_of({F: old}))


def step(old, new=None):
    return argmap.compare({F: old}, {F: new or packed(old)}, {}, callorder.effects_of({F: old}))[0]


class CallersLocal(unittest.TestCase):
    def test_a_variable_of_each_caller(self):
        self.assertIsNone(why(OLD))
        self.assertIsNone(why(OLD, "goal"))
        self.assertEqual(step(OLD), [])

    def test_somebody_else_may_write_to_it(self):
        for a, b in (("Look(2, pos, threat)", "Look(2, gPlace, threat)"), ("Look(2, pos, threat)", "Look(2, gHit.point, threat)"), ("Look(2, pos, threat)", "Look(2, m_pos, threat)"),
                     ("Look(2, pos, threat)", "Look(2, *gKept, threat)"), ("CVector pos = GetPosition();", "static CVector pos = GetPosition();"), ("CVector pos = GetPosition();", "CVector &pos = gPlace;"),
                     ("Measure(pos, 3);", "Keep(pos);"), ("Measure(pos, 3);", "gKept = &pos;"), ("Measure(pos, 3);", "Cast(pos);"), ("Measure(pos, 3);", "Through(&pos);"), ("Measure(pos, 3);", "CVector &other = pos;"),
                     ("Measure(pos, 3);", "gTaker(pos);"), ("Measure(pos, 3);", "auto f = [&]() { pos.x = 1.0f; };"), ("Measure(pos, 3);", "CVector &r = gB ? pos : gPlace;"),
                     ("	CVector goal = pos;\n", "	CVector goal = pos;\n	Keep(goal);\n"), ("	CVector goal = pos;\n", "	CVector goal = pos;\n	gKept = (CVector*)&pos;\n"),
                     ("Look(int n, const CVector &pos,", "Look(int n, CVector &pos,"), ("static bool\nLook", "bool\nLook"), ("goal, threat);\n}\n\nbool", "goal, threat);\n}\n\nbool (*gLook)(int, const CVector&, Threat&) = Look;\n\nbool"),
                     ("return Far(pos, goal)", "Cast(pos);\n	return Far(pos, goal)")):
            old = OLD.replace(a, b)
            self.assertNotEqual(old, OLD, a)
            self.assertTrue(why(old) or why(old, "goal"), b)
            self.assertTrue(step(old), b)

    def test_the_step_itself_is_still_compared(self):
        new = packed(OLD)
        for a, b in (("{ pos, goal }", "{ goal, pos }"), ("Far(places.goal, places.pos)", "Far(places.pos, places.goal)"), ("CVector pos;\n	CVector goal;", "CVector goal;\n	CVector pos;"), ("{ pos, goal }", "{ pos, pos }")):
            self.assertEqual(new.count(a), 1, a)
            self.assertTrue(step(OLD, new.replace(a, b)), a)

    def test_a_number_of_a_struct(self):
        fine = "struct T { float dist; CPed *ped; uint32 flags; };"
        ask = lambda text, words=("t", "dist"), given="T &t": heldcopy.number_of_a_struct(list(words), given, (text,))  # noqa: E731
        for field in ("dist", "ped", "flags"):
            self.assertTrue(ask(fine, ("t", field)))
        for text in ("struct T { CVector dist; };", "union T { float dist; };\nunion T { CVector v; };", "struct T : CVector { float dist; };", "struct T { union { float dist; }; };", "struct T { float &dist; };",
                     "struct T { float dist[3]; };", "struct T;", fine + fine, "struct T { float a, dist; };", "struct T { T() {} float dist; };", "typedef CVector T;" + fine):
            self.assertFalse(ask(text), text)
        for words, given in ((("t", "x"), "T &t"), (("u", "dist"), "T &t"), (("t", "a", "dist"), "T &t"), (("t", "dist"), "T *t"), (("t", "dist"), "")):
            self.assertFalse(ask(fine, words, given), words)

    def test_a_constructor_sets_its_own_object(self):
        ask = lambda body, fresh: heldcopy.writes(body, "const CVector &p0, CVector *p1", "CVector", frozenset(["p0", "pos"]), fresh=fresh)  # noqa: E731
        self.assertIsNone(ask("{ this->p0 = p0; this->pos.x = 1.0f; }", True))
        self.assertTrue(ask("{ this->p0 = p0; }", False))
        for body in ("{ p1->x = 0.0f; }", "{ gLine.p0 = p0; }", "{ this->next->p0 = p0; }", "{ *this->pos = p0; }", "{ this->list[0].x = 1.0f; }"):
            self.assertTrue(ask(body, True), body)


if __name__ == "__main__":
    unittest.main()
