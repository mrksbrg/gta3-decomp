"""A struct literal for a struct of a header is read field by field (logic.from_headers): right steps pass, planted mistakes don't."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import logic  # noqa: E402
import packed  # noqa: E402

HEADER = "struct Ball\n{\n\tfloat x;\n\tfloat radius;\n\tCEntity *skip;\n\tbool some;\n\tint32 count;\n};\n"
OLD = """CEntity *
Find(float x, float radius, CEntity *skip, int32 count, const Wanted &things)
{
	CEntity *found = nil;
	if(things.cars) {
		found = Look(1, { x, radius, skip, things.some, count });
		if(found) return found;
		found = Look(2, { x, radius, skip, things.some, count });
		if(found) return found;
	}
	return nil;
}
"""
NEW = """static bool
FindsCar(const Ball &ball, const Wanted &things, CEntity *&found)
{
	found = Look(1, { ball.x, ball.radius, ball.skip, things.some, ball.count });
	if(found) return true;
	found = Look(2, { ball.x, ball.radius, ball.skip, things.some, ball.count });
	if(found) return true;
	return false;
}

CEntity *
Find(float x, float radius, CEntity *skip, int32 count, const Wanted &things)
{
	CEntity *found = nil;
	if(things.cars) {
		if(FindsCar({ x, radius, skip, false, count }, things, found))
			return found;
	}
	return nil;
}
"""
F = "src/core/A.cpp"
FAULTS = [
    ("{ ball.x, ball.radius, ball.skip, things.some, ball.count });\n\tif(found) return true;\n\tfound", "{ ball.radius, ball.x, ball.skip, things.some, ball.count });\n\tif(found) return true;\n\tfound"),
    ("Look(2, { ball.x", "Look(2, { ball.radius"),
    ("Look(2, { ball.x", "Look(1, { ball.x"),
    ("ball.skip, things.some, ball.count });\n\tif(found) return true;\n\treturn false", "ball.skip, ball.some, ball.count });\n\tif(found) return true;\n\treturn false"),
    ("ball.skip, things.some, ball.count });\n\tif(found) return true;\n\treturn false", "nil, things.some, ball.count });\n\tif(found) return true;\n\treturn false"),
    ("{ x, radius, skip, false, count }", "{ radius, x, skip, false, count }"),
    ("{ x, radius, skip, false, count }", "{ x, x, skip, false, count }"),
    ("{ x, radius, skip, false, count }", "{ x, radius, nil, false, count }"),
    ("{ x, radius, skip, false, count }", "{ x, radius, skip, false, count + 1 }"),
    ("{ x, radius, skip, false, count }", "{ x, count, skip, false, count }"),
    ("{ x, radius, skip, false, count }", "{ x, radius, skip, false, x }"),
    ("{ x, radius, skip, false, count }", "{ x, radius, skip, false }"),
    ("{ x, radius, skip, false, count }", "{ x, radius, skip, false, count++ }"),
    ("\tif(found) return true;\n\treturn false", "\treturn false"),
    ("\tif(found) return true;\n\treturn false", "\tif(!found) return true;\n\treturn false"),
    ("\t\t\treturn found;\n", "\t\t\treturn nil;\n"),
]


def look(new, header=HEADER, old=OLD):
    own = packed.structs([header]).get("Ball")
    with mock.patch.object(logic, "from_header", lambda names, tip: {"Ball": ("src/core/A.h", own)} if "Ball" in names and own else {}):
        return logic.compared([F], texts_of={F: (old, new)}, alone=True, deep=False, outer=True)


class HeaderStruct(unittest.TestCase):
    def test_the_right_step_passes(self):
        self.assertEqual(look(NEW), [])

    def test_without_the_header_it_does_not(self):
        self.assertTrue(logic.compared([F], texts_of={F: (OLD, NEW)}, alone=True))

    def test_every_fault_is_found(self):
        for a, b in FAULTS:
            self.assertEqual(NEW.count(a), 1, a)
            self.assertTrue(look(NEW.replace(a, b)), b)

    def test_other_field_types(self):
        for a, b in (("float radius", "int32 radius"), ("int32 count", "uint8 count"), ("int32 count", "float count"), ("float x;", "float x = 1.0f;"), ("float x;", "float x[1];"),
                     ("float x;", "const float &x;"), ("bool some;", "bool some;\n\tBall(void);"), ("float x;\n\tfloat radius;", "float radius;\n\tfloat x;")):
            self.assertEqual(HEADER.count(a), 1, a)
            self.assertTrue(look(NEW, HEADER.replace(a, b)), b)


class OneDefinition(unittest.TestCase):
    def found(self, **texts):
        files = {k.replace("_", "."): v for k, v in texts.items()}
        logic.from_header.cache_clear()
        with mock.patch.object(logic, "lines_with", lambda names, tip: [(f, l) for f, t in files.items() for l in t.split("\n") if "Ball" in l]), \
                mock.patch.object(logic.splits, "text_of", lambda f, tip: files[f]):
            out = logic.from_header(frozenset(["Ball"]), "x").get("Ball")
        logic.from_header.cache_clear()
        return out

    def test_only_one_plain_struct_in_a_header(self):
        self.assertTrue(self.found(a_h=HEADER, b_cpp="void F(const Ball &ball);\nstruct Ball;\n"))
        for other in (HEADER, "typedef struct { int a; } Ball;\n", "class Ball\n{\n};\n", "#define Ball Cube\n", "using Ball = Cube;\n", "typedef Cube Ball;\n", "union Ball { int a; };\n", "typedef\nBall;\n", "struct alignas16 Ball // here\n{\n};\n"):
            self.assertIsNone(self.found(a_h=HEADER, b_h=other), other)
        self.assertIsNone(self.found(a_cpp=HEADER))

    def test_a_header_of_the_step_does_not_count(self):
        with mock.patch.object(logic, "from_header", lambda names, tip: {n: ("src/core/A.h", 1) for n in names}):
            self.assertEqual(logic.from_headers([NEW], None, {"src/core/A.h"}), {})
            self.assertEqual(set(logic.from_headers([NEW], None, {F})), {"Ball", "Wanted"})
            self.assertEqual(set(logic.from_headers([NEW, "struct Ball { int a; };"], None, {F})), {"Wanted"})


if __name__ == "__main__":
    unittest.main()
