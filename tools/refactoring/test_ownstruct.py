"""ownstruct.py: Recipe A with a struct that an earlier step has made"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callorder  # noqa: E402
import ownstruct  # noqa: E402
import packed  # noqa: E402

SPOT = """struct Spot
{
	const CVector *pos;
	float *size;
	float *depth;
	float far;
};
"""
OTHER = """bool
CLine::Cut(const Spot &spot)
{
	return spot.pos->x > spot.far;
}

void
CLine::CutAll(CVector &at, float s)
{
	Cut({ &at, &s, &s, 3.0f });
}
"""
OLD = """static void
Hit(const CVector &pos, float &size, float &depth, float far, CEntity *who)
{
	size = pos.x + far;
	depth = pos.y * far;
	Go(who, size);
}

void
CLine::Render(CVector &at, float *sizes)
{
	float size = 1.0f;
	float depth = 2.0f;
	Hit(at, size, depth, 2.0f, m_who);
	Hit(m_spots[2].pos, sizes[3], sizes[4], depth, m_who);
}
"""
NEW = OLD.replace("const CVector &pos, float &size, float &depth, float far,", "const Spot &spot,").replace("size = pos.x + far;", "*spot.size = spot.pos->x + spot.far;") \
    .replace("depth = pos.y * far;", "*spot.depth = spot.pos->y * spot.far;").replace("Go(who, size);", "Go(who, *spot.size);") \
    .replace("Hit(at, size, depth, 2.0f, m_who)", "Hit({ &at, &size, &depth, 2.0f }, m_who)").replace("Hit(m_spots[2].pos, sizes[3], sizes[4], depth, m_who)", "Hit({ &m_spots[2].pos, &sizes[3], &sizes[4], depth }, m_who)")


class OwnStruct(unittest.TestCase):
    def go(self, new=NEW, old=OLD, head=SPOT, after=None, others=None, on=True):
        """The struct stands in a header that the step changes only in `after`; another file uses it"""
        was, now = {"src/a.cpp": old}, {"src/a.cpp": new}
        rest = {"src/b.cpp": OTHER, **(others or {})}
        if after is None:
            rest["src/a.h"] = head
        else:
            was["src/a.h"], now["src/a.h"] = head, after
        with mock.patch.object(ownstruct, "SWITCH", on):
            bad, _ = argmap.compare(was, now, rest, callorder.Effects({**rest, **was}) if hasattr(callorder, "Effects") else mock.MagicMock(classes=()))
        self.assertFalse(packed.REFERENCES)
        return " ".join(bad)

    def test_a_struct_that_others_use(self):
        self.assertEqual("", self.go())
        self.assertEqual("", self.go(after=SPOT))
        self.assertNotEqual("", self.go(on=False))

    def test_faults(self):
        for a, b in (("*spot.size = spot.pos->x", "*spot.depth = spot.pos->x"), ("*spot.depth = spot.pos->y", "*spot.size = spot.pos->y"), ("spot.pos->y * spot.far", "spot.pos->x * spot.far"),
                     ("&size, &depth, 2.0f", "&depth, &size, 2.0f"), ("&sizes[3], &sizes[4]", "&sizes[4], &sizes[3]"), ("&sizes[4], depth", "&sizes[4], size"), ("&depth, 2.0f", "&depth, 3.0f"),
                     ("{ &at, &size", "{ &m_spots[2].pos, &size"), ("Go(who, *spot.size)", "Go(who, *spot.depth)"), ("spot.pos->x + spot.far", "spot.pos->x - spot.far"), (", 2.0f }", " }"),
                     ("	Go(who", "	spot.size++;\n	Go(who"), ("	Go(who", "	CutIt(spot);\n	Go(who"), ("&at, &size", "&GetAt(), &size")):
            self.assertIn(a, NEW)
            self.assertNotEqual("", self.go(NEW.replace(a, b)), a)

    def test_another_struct(self):
        for a, b in (("	float *size;\n	float *depth;\n", "	float *depth;\n	float *size;\n"), ("float far;", "int far;"), ("float far;", "float far;\n	float near;"), ("const CVector *pos", "CVector *pos"),
                     ("	float far;\n", "	float far;\n	Spot(void) { far = 1.0f; }\n"), ("	float far;\n", "#ifdef X\n	float far;\n#endif\n"), ("struct Spot", "struct Spot : CBase")):
            self.assertIn(a, SPOT)
            self.assertNotEqual("", self.go(head=SPOT.replace(a, b)), a)

    def test_the_struct_has_to_stay(self):
        self.assertNotEqual("", self.go(after=SPOT.replace("	float *size;\n	float *depth;\n", "	float *depth;\n	float *size;\n")))
        self.assertNotEqual("", self.go(after=SPOT.replace("float far;", "float far;\n	float near;")))

    def test_two_of_that_name(self):
        for text in (SPOT, "class Spot\n{\npublic:\n	float far;\n};\n", "struct Spot { float far; };\n"):
            self.assertNotEqual("", self.go(others={"src/c.h": text}))

    def test_one_that_somebody_else_has_made(self):
        new = NEW.replace("	Hit({ &at", "	Spot all = { &at, &size, &depth, 2.0f };\n	Hit(all, m_who);\n	Hit({ &at", 1)
        self.assertNotEqual("", self.go(new))

    def test_the_name_of_the_copy(self):
        self.assertNotEqual("", self.go(others={"src/c.h": "struct SpotOfThisStep { int a; };\n"}))


if __name__ == "__main__":
    unittest.main()
