"""pointed.py: Recipe A with the address of what was a reference"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callorder  # noqa: E402
import packed  # noqa: E402
import pointed  # noqa: E402

OLD = """#define TWICE(v) (v[0] + v[1])
#define SQR(x) ((x) * (x))

static void
Draw(CVector &pos, const CVector &dir, float &size, float far, CEntity *who)
{
	size = pos.x + SQR(size);
	pos.y = dir.y * far;
	size++;
	Go(who, size, pos);
}

void
CLine::Render(CVector &at, float *sizes)
{
	CVector dir(1.0f, 0.0f, 0.0f);
	float size = 1.0f;
	Draw(at, dir, size, 2.0f, m_who);
	Draw(m_spots[2].pos, m_dir, sizes[3], 2.0f, m_who);
}
"""
STRUCT = """struct Spot
{
	CVector *pos;
	const CVector *dir;
	float *size;
	float far;
};

"""
NEW = OLD.replace("static void\nDraw(CVector &pos, const CVector &dir, float &size, float far, CEntity *who)", STRUCT + "static void\nDraw(const Spot &spot, CEntity *who)") \
    .replace("size = pos.x + SQR(size);", "*spot.size = spot.pos->x + SQR((*spot.size));").replace("pos.y = dir.y * far;", "spot.pos->y = spot.dir->y * spot.far;") \
    .replace("size++;", "(*spot.size)++;").replace("Go(who, size, pos);", "Go(who, *spot.size, *spot.pos);") \
    .replace("Draw(at, dir, size, 2.0f, m_who)", "Draw({ &at, &dir, &size, 2.0f }, m_who)").replace("Draw(m_spots[2].pos, m_dir, sizes[3], 2.0f, m_who)", "Draw({ &m_spots[2].pos, &m_dir, &sizes[3], 2.0f }, m_who)")
EFFECTS = callorder.Effects({"src/a.cpp": OLD}) if hasattr(callorder, "Effects") else None


class Pointed(unittest.TestCase):
    def go(self, new=NEW, old=OLD, others=None, on=True):
        with mock.patch.object(pointed, "SWITCH", on):
            bad, _ = argmap.compare({"src/a.cpp": old}, {"src/a.cpp": new}, others or {}, EFFECTS or mock.MagicMock(classes=()))
        self.assertFalse(packed.REFERENCES)
        return " ".join(bad)

    def test_it_follows_the_addresses(self):
        self.assertEqual("", self.go())
        self.assertEqual("", self.go(NEW.replace("Go(who, *spot.size", "Go(who, (*spot.size)")))
        self.assertIn("exactly the types", self.go(on=False))

    def test_faults(self):
        for a, b, says in (
                ("{ &at, &dir, &size", "{ &dir, &at, &size", "not the old text"), ("{ &at, &dir, &size", "{ &at, &at, &size", "not the old text"),
                ("&sizes[3]", "&sizes[2]", "not the old text"), ("&sizes[3]", "sizes + 3", "not the address"), ("&sizes[3]", "sizes", "not the address"),
                ("&sizes[3]", "&sizes[n++]", "not the address"), ("&sizes[3]", "&sizes[Next()]", "not the address"),
                ("&dir, &size", "&CVector(dir), &size", "not the address"), ("&dir, &size", "&GetDir(), &size", "not the address"), ("&dir, &size", "nil, &size", "not the address"),
                ("&dir, &size", "&dir + 1, &size", "not the address"), ("{ &at, &dir, &size, 2.0f }", "{ &at, &dir, &size }", "needs 4 values"),
                ("	const CVector *dir;", "	CVector *dir;", "exactly the types"), ("	CVector *pos;", "	const CVector *pos;", "exactly the types"),
                ("	float *size;", "	double *size;", "exactly the types"), ("	float *size;", "	float *const size;", ""), ("	float *size;", "	float *size = nil;", ""),
                ("	float *size;", "	float *size, *other;", "line of its own"), ("	float far;", "#ifdef A\n	float far;\n#endif", "#if"),
                ("	(*spot.size)++;\n", "", "more than names"), ("	(*spot.size)++;\n", "	(*spot.size)++;\n	(*spot.size)++;\n", "more than names"),
                ("	(*spot.size)++;", "	*spot.size++;", "used as a value"), ("	(*spot.size)++;", "	spot.size++;", "used as a value"),
                ("	(*spot.size)++;", "	(*spot.pos)++;", ""), ("spot.pos->x", "spot.pos[1].x", "used as a value"), ("spot.pos->x", "(spot.pos + 1)->x", "used as a value"),
                ("	(*spot.size)++;", "	static float *last = spot.size;\n	(*spot.size)++;", "used as a value"), ("*spot.size, *spot.pos", "*spot.size, spot.pos", "used as a value"),
                ("	(*spot.size)++;", "	if(spot.size)\n		(*spot.size)++;", "used as a value"), ("	(*spot.size)++;", "	static Spot last = spot;\n	(*spot.size)++;", "more than names"),
                ("SQR((*spot.size))", "SQR(*spot.size)", "brackets around it"), ("SQR((*spot.size))", "TWICE(*spot.size)", "brackets around it"),
                ("const Spot &spot", "Spot &spot", "not const"), ("const Spot &spot", "Spot spot", ""), ("const Spot &spot", "const Spot *spot", ""),
                ("	Draw({ &at, &dir, &size, 2.0f }, m_who);", "	Spot spot = { &at, &dir, &size, 2.0f };\n	Draw(spot, m_who);", "made in the call"),
                ("#define SQR", "#define PLACE(a, b, c, d) Spot{ a, b, c, d }\n#define SQR", "in a macro"), ("*spot.size = spot.pos->x", "*spot.size = spot.dir->x", "")):
            with self.subTest(a=a, b=b):
                self.assertIn(a, NEW)
                found = self.go(NEW.replace(a, b, 1))
                self.assertTrue(found)
                self.assertIn(says, found)

    def test_outside_the_step(self):
        self.assertIn("leaves alone", self.go(others={"src/b.cpp": "void F(const Spot &spot);\n"}))
        self.assertIn("operator&", self.go(others={"src/b.h": "class A\n{\n	A *operator&(void);\n};\n"}))
        self.assertEqual("", self.go(others={"src/b.h": "class A\n{\n	int operator&(int x);\n};\n"}))

    def test_a_struct_that_stands_already(self):
        """Step 2 of a series: the caller gives its own pointers on, and the struct is not new"""
        more = "\nstatic void\nDrawAll(CVector &pos, const CVector &dir, float &size, float far, CEntity *who)\n{\n	Draw({ &pos, &dir, &size, far }, who);\n}\n"
        now = "\nstatic void\nDrawAll(const Spot &spot, CEntity *who)\n{\n	Draw(%s, who);\n}\n"
        self.assertEqual("", self.go(NEW + now % "{ spot.pos, spot.dir, spot.size, spot.far }", NEW + more))
        self.assertEqual("", self.go(NEW + now % "{ &*spot.pos, spot.dir, spot.size, spot.far }", NEW + more))
        self.assertEqual("", self.go(NEW + now % "spot", NEW + more))
        self.assertNotEqual("", self.go(NEW + now % "{ spot.dir, spot.pos, spot.size, spot.far }", NEW + more))
        self.assertNotEqual("", self.go(NEW.replace("*pos;\n	const CVector *dir", "*dir;\n	const CVector *pos") + now % "spot", NEW + more))

    def test_what_was_a_pointer_stays_one(self):
        old, new = OLD.replace("float &size", "float *size"), NEW
        self.assertNotEqual("", self.go(new, old))


if __name__ == "__main__":
    unittest.main()
