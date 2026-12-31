"""Tests of the check for Recipes V and R: taken.py, and what logic.py and ownrefs.py learned for it.

    python -m unittest discover -s tools/refactoring -p "test_taken.py"
"""
import os
import re
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic  # noqa: E402
import ownrefs  # noqa: E402
import starts  # noqa: E402
import taken  # noqa: E402

F = "src/a.cpp"
OLD = """
static void Use(float a, float b, bool c);

void
Move(CEntity *e)
{
	float way = 0.0f;
	float turn = 1.0f;
	bool done = false;
	for(int i = 0; i < 4; i++){
		way += e->m_fSpeed;
		turn -= way;
		done |= e->bDone;
	}
	Use(way, turn, done);
}
"""
NEW = """
static void Use(float a, float b, bool c);

struct Motion
{
	float way;
	float turn;
	bool done;
};

static void
AddMotion(CEntity *e, Motion &motion)
{
	motion.way += e->m_fSpeed;
	motion.turn -= motion.way;
	motion.done |= e->bDone;
}

void
Move(CEntity *e)
{
	Motion motion = { 0.0f, 1.0f, false };
	for(int i = 0; i < 4; i++)
		AddMotion(e, motion);
	Use(motion.way, motion.turn, motion.done);
}
"""
VOLD = """
void
Push(CEntity *e, float gas)
{
	float grip = e->m_fGrip;
	float brake = e->m_fBrake;
	float bias = 0.5f;
	e->m_fLeft = grip*bias + gas*brake;
	e->m_fRight = grip*bias - gas*brake;
}
"""
VNEW = """
struct Forces
{
	float grip;
	float brake;
	float bias;
};

static void
PushSides(CEntity *e, float gas, const Forces &forces)
{
	e->m_fLeft = forces.grip*forces.bias + gas*forces.brake;
	e->m_fRight = forces.grip*forces.bias - gas*forces.brake;
}

void
Push(CEntity *e, float gas)
{
	float grip = e->m_fGrip;
	float brake = e->m_fBrake;
	float bias = 0.5f;
	PushSides(e, gas, { grip, brake, bias });
}
"""


def verdict(recipe, old, new):
    both = {F: (old, new)}
    bad = taken.problems(recipe, both)
    if bad:
        return bad
    with mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: []), mock.patch.object(ownrefs, "texts", lambda name, tip: []):
        return logic.check([F], None, None, texts_of=both, structs=True)


class Whole(unittest.TestCase):
    def test_right_ones(self):
        self.assertEqual(verdict("R", OLD, NEW), [])
        self.assertEqual(verdict("V", VOLD, VNEW), [])
        self.assertEqual(verdict("V", VOLD, VNEW.replace("const Forces &forces", "Forces forces")), [])

    def faults(self, recipe, old, new, *pairs):
        for a, b in pairs:
            with self.subTest(b):
                self.assertEqual(new.count(a), 1, a)
                self.assertTrue(verdict(recipe, old, new.replace(a, b)))

    def test_faults_in_results(self):
        self.faults("R", OLD, NEW,
                    ("{ 0.0f, 1.0f, false }", "{ 0.0f, 1.0f }"),  # a field left unset
                    (" = { 0.0f, 1.0f, false }", ""),
                    ("{ 0.0f, 1.0f, false }", "{ 1.0f, 0.0f, false }"),  # two swapped
                    ("{ 0.0f, 1.0f, false }", "{ 0.0f, 1.0f, true }"),
                    ("\tfloat way;\n\tfloat turn;", "\tfloat turn;\n\tfloat way;"),
                    ("Use(motion.way, motion.turn,", "Use(motion.turn, motion.way,"),
                    ("\tmotion.way += e->m_fSpeed;\n\tmotion.turn -= motion.way;", "\tmotion.turn -= motion.way;\n\tmotion.way += e->m_fSpeed;"),  # read before it is written
                    ("Motion &motion", "Motion motion"),  # changed and not brought back
                    ("\tmotion.turn -= motion.way;\n", ""),
                    ("\tmotion.done |=", "\tmotion.done ="),
                    ("\t\tAddMotion(e, motion);", "\t\t{ Motion other = { 0.0f, 1.0f, false }; AddMotion(e, other); }"))

    def test_faults_in_values(self):
        self.faults("V", VOLD, VNEW,
                    ("{ grip, brake, bias }", "{ brake, grip, bias }"),
                    ("{ grip, brake, bias }", "{ grip, brake }"),
                    ("{ grip, brake, bias }", "{ grip, brake, 1 }"),  # another type
                    ("\tfloat brake;\n\tfloat bias;\n};", "\tfloat bias;\n\tfloat brake;\n};"),
                    ("gas*forces.brake;\n\te", "gas*forces.bias;\n\te"),
                    ("\tfloat bias = 0.5f;\n\tPushSides(e, gas, { grip, brake, bias });", "\tfloat bias;\n\tPushSides(e, gas, { grip, brake, bias });\n\tbias = 0.5f;"))

    def test_a_value_that_the_helper_changes(self):
        old = VOLD.replace("\te->m_fRight", "\tgrip *= 2.0f;\n\te->m_fRight").replace("gas*brake;\n}", "gas*brake;\n\te->m_fGrip = grip;\n}")
        new = VNEW.replace("const Forces &forces", "Forces forces").replace("\te->m_fRight", "\tforces.grip *= 2.0f;\n\te->m_fRight")
        new = new.replace("bias });\n}", "bias });\n\te->m_fGrip = grip;\n}")
        self.assertTrue(verdict("V", old, new))


TOLD = """
void
Page(CMenu *m, bool walks)
{
	if(walks){
		Say(m->x, "FET_FIR");
		Say(m->y, "FET_JUM");
		Say(m->z, "FET_RUN");
	}else{
		Say(m->x, "FET_HRN");
		Say(m->y, "FET_BRK");
		Say(m->z, "FET_GAS");
	}
}
"""
TNEW = """
struct Texts
{
	const char *first;
	const char *second;
	const char *third;
};

static void
SayTexts(CMenu *m, const Texts &texts)
{
	Say(m->x, texts.first);
	Say(m->y, texts.second);
	Say(m->z, texts.third);
}

void
Page(CMenu *m, bool walks)
{
	if(walks){
		SayTexts(m, { "FET_FIR", "FET_JUM", "FET_RUN" });
	}else{
		SayTexts(m, { "FET_HRN", "FET_BRK", "FET_GAS" });
	}
}
"""


class QuotedTexts(unittest.TestCase):
    """Texts in quotes among the values that a call writes between braces"""
    def test_right_ones(self):
        self.assertEqual(verdict("V", TOLD, TNEW), [])
        self.assertEqual(verdict("V", TOLD, TNEW.replace("const Texts &texts", "Texts texts")), [])
        self.assertEqual(verdict("V", TOLD.replace("FET_BRK", "a, {b}"), TNEW.replace("FET_BRK", "a, {b}")), [])

    def test_faults(self):
        first, second = '{ "FET_FIR", "FET_JUM", "FET_RUN" }', '{ "FET_HRN", "FET_BRK", "FET_GAS" }'
        for a, b in ((first, '{ "FET_JUM", "FET_FIR", "FET_RUN" }'), (first, first.replace("RUN", "RUM")), (first, '{ "FET_FIR", "FET_JUM" }'), (first, first.replace(" }", ', "FET_RUN" }')),
                     (first, second), (second, first), (first, first.replace("FIR", "fir")), (first, first.replace('"FET_RUN"', '"FET_" "RUN"')), (first, first.replace('"FET_RUN"', 'L"FET_RUN"')),
                     (first, first.replace('"FET_RUN"', "")), (first, first.replace('"FET_RUN"', "Next()")), (first, first.replace('"FET_RUN"', "nil")),
                     ("\tconst char *second;", "\tchar *second;"), ("\tconst char *second;", "\tconst wchar *second;"), ("\tconst char *second;", "\tbool second;"),
                     ("\tconst char *second;", "\tconst char second[8];"), ("\tconst char *second;\n\tconst char *third;", "\tconst char *third;\n\tconst char *second;"),
                     ("texts.second);", "texts.third);"), ("\tSay(m->x, texts.first);\n", ""), ("\tSay(m->y, texts.second);", "\tif(texts.second != texts.first) Say(m->y, texts.second);"),
                     ("\tSay(m->y, texts.second);", "\tSay(m->y, (char*)texts.second);"), ("\tSay(m->y, texts.second);", "\tSay(m->y, texts.second+1);")):
            with self.subTest(b):
                self.assertEqual(TNEW.count(a), 1, a)
                self.assertTrue(verdict("V", TOLD, TNEW.replace(a, b)))

    def test_compared_or_cast_in_both(self):
        """Where the old code compares the address, too, the texts of two calls may have one address or two."""
        for line in ("\tif(%s == m->last) Stop();\n", "\tm->last = (char*)%s;\n"):
            old = TOLD.replace('\tSay(m->y, "FET_JUM");', '\tSay(m->y, "FET_JUM");\n\t' + line % '"FET_JUM"').replace('\tSay(m->y, "FET_BRK");', '\tSay(m->y, "FET_BRK");\n\t' + line % '"FET_BRK"')
            self.assertTrue(verdict("V", old, TNEW.replace("\tSay(m->y, texts.second);\n", "\tSay(m->y, texts.second);\n" + line % "texts.second")), line)


EOLD = """
void
Look(CPed *p)
{
	CVector near;
	bool found = false;
	int least = 999;
	for(int i = 0; i < 4; i++){
		CVector here = p->Place(i);
		if(here.x < least){
			near = here;
			found = true;
			least = here.x;
		}
	}
	if(found)
		p->SetPosition(near);
}
"""
ENEW = """
struct Closest
{
	CVector near;
	bool found;
	int least;
};

static void
KeepIfCloser(const CVector &here, Closest &closest)
{
	if(here.x < closest.least){
		closest.near = here;
		closest.found = true;
		closest.least = here.x;
	}
}

void
Look(CPed *p)
{
	Closest closest = { CVector(), false, 999 };
	for(int i = 0; i < 4; i++){
		CVector here = p->Place(i);
		KeepIfCloser(here, closest);
	}
	if(closest.found)
		p->SetPosition(closest.near);
}
"""
VECTOR = """
class CVector : public RwV3d
{
public:
	CVector(void) {}
	CVector(float x, float y, float z) { this->x = x; this->y = y; this->z = z; }
	const CVector &operator+=(CVector const &right) { x += right.x; return *this; }
};
"""


class Empty(unittest.TestCase):
    """`CVector()` between the braces, for a variable that the old code left unset as well"""
    def test_the_same(self):
        self.assertEqual(verdict("R", EOLD, ENEW), [])

    def test_the_real_class(self):
        self.assertTrue(taken.sets_nothing("CVector"))
        self.assertFalse(taken.sets_nothing("CVector2D"))

    def test_faults(self):
        for old, a, b in ((EOLD.replace("CVector near;", "CVector near(0.0f, 0.0f, 0.0f);"), "", ""),  # the old code set it
                          (EOLD.replace("CVector near;", "CVector near(p->Place(0));"), "", ""),
                          (EOLD, "CVector()", "CVector(0.0f, 0.0f, 0.0f)"),
                          (EOLD, "CVector()", "CVector(1.0f, 0.0f, 0.0f)"),
                          (EOLD, "{ CVector(), false, 999 }", "{ CVector(), true, 999 }"),
                          (EOLD, "{ CVector(), false, 999 }", "{ CVector(), false, 0 }"),
                          (EOLD, "{ CVector(), false, 999 }", "{ CVector(), false }"),
                          (EOLD, "\t\tclosest.near = here;\n", ""),
                          (EOLD, "\t\tclosest.found = true;\n", ""),
                          (EOLD, "Closest &closest", "Closest closest"),
                          (EOLD, "if(closest.found)", "if(!closest.found)")):
            with self.subTest(b or old[20:60]):
                self.assertTrue(not a or ENEW.count(a) == 1)
                self.assertTrue(verdict("R", old, ENEW.replace(a, b) if a else ENEW))

    def test_a_constructor_that_sets_something(self):
        self.assertTrue(taken.sets_nothing("CVector", VECTOR))
        a = "CVector(void) {}"
        for x, y in ((a, "CVector(void) { x = 0.0f; }"), (a, "CVector(void) : RwV3d() {}"), (a, "CVector(void) = default;"), (a, "CVector(void);"), (a, ""),
                     (a, a + "\n\tfloat w = 0.0f;"), (a, "#ifdef FIX_BUGS\n\tCVector(void) {}\n#else\n\tCVector(void) { x = 1.0f; }\n#endif"),
                     (a, "CVector(float x = 0.0f) {}"), ("public RwV3d", "public CZero"), (" : public RwV3d", "")):
            with self.subTest(y):
                self.assertFalse(taken.sets_nothing("CVector", VECTOR.replace(x, y)))
                with mock.patch.object(taken.splits, "text_of", lambda f, tip=None: VECTOR.replace(x, y)):
                    self.assertTrue(verdict("R", EOLD, ENEW))


class Behind(unittest.TestCase):
    """The struct is made right behind an #if, an #else or an #endif"""
    MADE = "\tClosest closest = { CVector(), false, 999 };\n"
    HEAD = "\tCVector near;\n\tbool found = false;\n\tint least = 999;\n"

    def both(self, a, b):
        self.assertEqual((ENEW.count(self.MADE), EOLD.count(self.HEAD)), (1, 1))
        return verdict("R", EOLD.replace(self.HEAD, a + self.HEAD + b), ENEW.replace(self.MADE, a + self.MADE + b))

    def test_right_ones(self):
        for a, b in (("#ifndef NEW_WAY\n\tp->Old();\n#else\n\tp->New();\n#endif\n", ""), ("#ifdef NEW_WAY\n\tp->Old();\n#endif\n", ""), ("#ifdef NEW_WAY\n#endif\n", "")):
            with self.subTest(a):
                self.assertEqual(self.both(a, b), [])

    def test_the_rest_of_the_function_in_an_else(self):
        first = lambda t, line: t.replace(line, "#ifndef NEW_WAY\n\tp->Old();\n#else\n" + line)[:-2] + "#endif\n}\n"  # noqa: E731
        old, new = first(EOLD, self.HEAD), first(ENEW, self.MADE)
        self.assertEqual(verdict("R", old, new), [])
        for a, b in (("false, 999 }", "true, 999 }"), ("\t\tclosest.found = true;\n", ""), ("\tp->Old();\n", "")):
            self.assertEqual(new.count(a), 1, a)
            self.assertTrue(verdict("R", old, new.replace(a, b)), a)

    def test_the_signs(self):
        for text, signs in (("a;\n#ifndef X\nfoo(\n#else\n", ";"), ("a =\n#ifndef X\nfoo;\n#else\n", "="), ("a;\n#if X\nb;\n#else\nc\n#endif\n", ";c"), ("a,\n#if X\nb;\n#endif\n", ";,"),
                            ("a,\n#if X\nb;\n#else\nc;\n#endif\n\t", ";"), ("a;\n#if X\n#if Y\nq\n#endif\n#else\nc;\n#endif\n", ";q"), ("a(\n#if A\nb;\n#elif B\n", "("), ("{\n#if A\nb,\n#endif\n", "{,"),
                            ("a;\n\n#define X 1\n\n", ";"), ("a =\n#include \"x.h\"\n", "="), ("a =\n#if A\n#endif\n", "=")):
            with self.subTest(text):
                self.assertEqual(taken.signs_before(text.split("\n")), set(signs))
        self.assertRaises(taken.Left, taken.signs_before, ["a;", "#else", ""])


class Kind(unittest.TestCase):
    def refused(self, recipe, old, new, why):
        self.assertIn(why, " ".join(taken.problems(recipe, {F: (old, new)})))

    def test_the_struct(self):
        self.refused("R", OLD, NEW.replace("\tbool done;\n", "\tbool &done;\n"), "no plain struct")
        self.refused("R", OLD, NEW.replace("\tbool done;\n", "\tbool done;\n\tMotion(void) {}\n"), "")
        self.refused("V", OLD, NEW, "no plain struct")
        self.refused("R", VOLD, VNEW, "no plain struct")
        self.assertTrue(taken.problems("R", {F: (OLD, NEW.replace("\tbool done;\n", "\tbool done[2];\n"))}))

    def test_too_few_fields(self):
        new = VNEW.replace("\tfloat bias;\n", "", 1).replace("forces.bias", "0.5f").replace("brake, bias }", "brake }")
        self.refused("V", VOLD, new, "2 fields")

    def test_a_header(self):
        a, b = NEW.index("struct"), NEW.index("};") + 3
        both = {F: (OLD, NEW[:a] + NEW[b:]), "src/a.h": ("", NEW[a:b])}
        self.assertIn("not in a .cpp file", " ".join(taken.problems("R", both)))

    def test_other_uses(self):
        call = "\t\tAddMotion(e, motion);"
        for more, why in (("\t\tMotion m = motion;", "another way"), ("\t\tKeep(&motion);", "as a whole"), ("\t\tmotion = motion;", "as a whole")):
            with self.subTest(more):
                self.refused("R", OLD, NEW.replace(call, more + "\n" + call), why)

    def test_the_same_twice(self):
        new = NEW.replace("Motion &motion)", "Motion &motion, Motion &other)").replace("(e, motion)", "(e, motion, motion)")
        self.refused("R", OLD, new, "twice")


class Looking(unittest.TestCase):
    """What the bodies of other functions say"""

    def with_(self, code, ask, *a):
        for x in (logic.bodies, logic.only_reads_it, logic.fills):
            x.cache_clear()
            self.addCleanup(x.cache_clear)
        with mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: [code] if name == "Get" else []), mock.patch.object(logic, "takes_a_value", lambda *a: False):
            return ask(*a)

    def test_fills(self):
        for body, ok in (("bool b = false; v = CVector(0.0f, 0.0f, 0.0f); if(b) return b; v.x = 1.0f;", True), ("v.x = 1.0f;", False), ("v = v*2.0f;", False),
                         ("if(ms_on) v = CVector(0.0f, 0.0f, 0.0f);", False), ("return; v = CVector(0.0f, 0.0f, 0.0f);", False), ("Show(v); v = CVector(0.0f, 0.0f, 0.0f);", False),
                         ("v += CVector(0.0f, 0.0f, 0.0f);", False), ("float f = v.x; v = CVector(f, f, f);", False), ("", False)):
            with self.subTest(body):
                self.assertEqual(self.with_("Get(CVector &v)\n{ %s }" % body, logic.fills, "Get", 0, 1, None), ok)
        self.assertFalse(self.with_("Get(CVector v)\n{ v = CVector(0.0f, 0.0f, 0.0f); }", logic.fills, "Get", 0, 1, None))
        self.assertFalse(self.with_("", logic.fills, "Other", 0, 1, None))  # nobody knows it

    def test_only_reads(self):
        for body, ok in (("m_f = v.x;", True), ("v.x = 1.0f;", False), ("v += m_v;", False), ("m_p = &v;", False), ("Set(v);", False), ("CVector &w = v; w.x = 1.0f;", False),
                         ("v.Normalise();", False), ("return v;", False), ("(m_b ? v : m_v).x = 1.0f;", False), ("m_file >> v;", False), ("return v.x;", True), ("float f = v.x + v.y; f += 1.0f;", True), ("Get(v);", False)):
            with self.subTest(body):
                self.assertEqual(self.with_("Get(CVector &v)\n{ %s }" % body, logic.only_reads_it, "Get", 0, None), ok)


class Private(unittest.TestCase):
    HEAD = "void\nMove(CEntity *e, float &brake)\n{\n\tbrake = 1.0f;\n}\n"

    def private(self, *texts):
        ownrefs.private.cache_clear()
        self.addCleanup(ownrefs.private.cache_clear)
        with mock.patch.object(ownrefs, "texts", lambda name, tip: texts), mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: [self.HEAD[5:]] if name == "Move" else []):
            return set(ownrefs.private("Move"))

    def test_private(self):
        user = "void\nGo(CEntity *e)\n{\n\t%s\n\tMove(e, %s);\n}\n"
        self.assertEqual(self.private(self.HEAD, user % ("float brake = 0.0f;", "brake")), {"brake"})
        for made, given in (("", "e->m_fBrake"), ("static float b;", "b"), ("float &b = e->m_fBrake;", "b"), ("", "ms_fBrake"), ("float b = 0.0f; m_p = &b;", "b"),
                            ("float b[2];", "b[1]"), ("float b = 0.0f; Keep(&b);", "b")):
            with self.subTest(made + given):
                self.assertEqual(self.private(self.HEAD, user % (made, given)), set())

    def test_a_struct_written_at_the_call(self):
        struct = "struct Row\n{\n\tint i;\n\tfloat width, height;\n\twchar *text;\n#ifdef MORE\n\tbool on;\n#endif\n};\n"
        head = "static void\nMove(CMenu *menu, const Row &row, float &y)\n{\n\tShow(row.i);\n}\n"
        user = "void\nGo(CMenu *menu)\n{\n\t%s\n\tMove(menu, %s, menu->y);\n}\n"

        def ask(struct=struct, head=head, made="", given="{ i, a, b, nil }", more=""):
            text = struct + head + user % (made, given) + more
            for f in (ownrefs.private, ownrefs.only_values):
                f.cache_clear()
                self.addCleanup(f.cache_clear)
            with mock.patch.object(ownrefs, "texts", lambda name, tip: [text] if re.search(r"\b%s\b" % name, text) else []), \
                    mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: []):
                return set(ownrefs.private("Move"))
        self.assertEqual(ask(), {"row"})
        self.assertEqual(ask(head=head.replace("const Row &row", "Row const &row")), {"row"})
        self.assertEqual(ask(more="static void\nUse(const Row &r)\n{\n\tMore(r.i && r.on);\n}\n"), {"row"})
        self.assertEqual(ask(more="void\nMove2(void)\n{\n\tMove(nil, { 1, a, b, nil }, y);\n}\n"), {"row"})
        for why, asked in (("a variable that others may know", dict(made="Row r = { 1 };", given="r")), ("a global one", dict(given="gRow")), ("not const", dict(head=head.replace("const ", ""))),
                           ("one call hands on another", dict(more="void\nMore(void)\n{\n\tMove(nil, gRow, y);\n}\n")), ("a reference inside", dict(struct=struct.replace("int i;", "int &i;"))),
                           ("a member function", dict(struct=struct.replace("int i;", "int i;\n\tvoid Set(void) const { gRow = this; }"))), ("mutable", dict(struct=struct.replace("int i;", "mutable int i;"))),
                           ("an unknown type inside", dict(struct=struct.replace("int i;", "CRect i;"))), ("another struct below", dict(struct=struct.replace("struct Row\n", "struct Row : Base\n"))),
                           ("a pointer to one", dict(more="static Row *pRow;\n")), ("a cast", dict(head=head.replace("Show(row.i);", "((Row&)row).i = 1;"))),
                           ("another cast", dict(head=head.replace("Show(row.i);", "const_cast<Row&>(row).i = 1;"))), ("its address", dict(head=head.replace("Show(row.i);", "memset((void*)&row, 0, 4);"))),
                           ("its address in brackets", dict(head=head.replace("Show(row.i);", "Clear(&(row));"))), ("the address elsewhere", dict(more="static void\nUse(const Row &r)\n{\n\tKeep(&r);\n}\n")),
                           ("the address of a field", dict(head=head.replace("Show(row.i);", "Set((int*)&row.i);"))), ("a second one of the name", dict(more="struct Row { int k; };\n")),
                           ("another name for it", dict(more="typedef Row Other;\n")), ("in a macro", dict(more="#define ROW Row\n")), ("not all of the argument", dict(given="{ 1, a, b, nil }.i")),
                           ("the function's address", dict(more="void *p = (void*)Move;\n")), ("never called", dict(given="{ 1 }", head=head.replace("Move(", "Moved(")))):
            with self.subTest(why):
                self.assertEqual(ask(**asked), set())

    def test_handed_on(self):
        middle = "static void\nMiddle(CEntity *e, float &b, float &c)\n{\n\t%s\n}\n"
        user = "void\nGo(CEntity *e)\n{\n\tfloat x = 0.0f;\n\tfloat y = 0.0f;\n\t%s\n}\n"

        def ask(body, call, more=""):
            text = {"a": self.HEAD, "b": middle % body, "c": user % call + more}
            ownrefs.private.cache_clear()
            self.addCleanup(ownrefs.private.cache_clear)
            find = lambda name, tip=None, least=0: [t.split("\n", 1)[1] for k, t in (("Move", text["a"]), ("Middle", text["b"])) if name == k]  # noqa: E731
            with mock.patch.object(ownrefs, "texts", lambda name, tip: [t for t in text.values() if name in t]), mock.patch.object(starts, "bodies", find):
                return set(ownrefs.private("Move"))
        self.assertEqual(ask("Move(e, b);", "Middle(e, x, y);"), {"brake"})
        for body, call, more in (("Move(e, b);", "Middle(e, e->m_f, y);", ""), ("Move(e, b);", "Middle(e, x, x);", ""), ("Move(e, b);", "Middle(e, gBrake, y);", ""), ("Move(e, b);", "", ""),
                                 ("m_p = &b;\n\tMove(e, b);", "Middle(e, x, y);", ""), ("Keep(&b);\n\tMove(e, b);", "Middle(e, x, y);", ""), ("float &d = b;\n\tMove(e, d);", "Middle(e, x, y);", ""),
                                 ("Move(e, b);", "Middle(e, x, y);", "void\nMore(void)\n{\n\tMiddle(nil, ms_f, ms_g);\n}\n"), ("Move(e, b);", "Middle(e, x, y);", "void (*p)(CEntity*, float&, float&) = Middle;\n"),
                                 ("Move(e, b);\n\tMiddle(e, b, c);", "", ""), ("{ float b = 1.0f; m_p = &b; }\n\tMove(e, b);", "Middle(e, x, y);", "")):
            with self.subTest(body + call + more):
                self.assertEqual(ask(body, call, more), set())
        self.assertEqual(ownrefs.asked, [])

    def test_who_knows(self):
        user = "void\nGo(CEntity *e)\n{\n\tfloat brake = 0.0f;\n\tMove(e, brake);\n}\n"
        self.assertEqual(self.private(self.HEAD, user), {"brake"})
        for more in ("void (*move)(CEntity*, float&) = Move;\n", "#define GO Move(e, x)\n", self.HEAD):
            with self.subTest(more):
                self.assertEqual(self.private(self.HEAD, user, more), set())

    def test_one_block_with_two_heads(self):
        both = "#ifdef FIX_BUGS\n\tfor(int i = 0; i < 3; i++){\n#else\n\tfor(int i = 0; i < 4; i++){\n#endif\n"
        head = "\tfor(int i = 0; i < 4; i++){\n"
        seen = taken.seen_as(OLD.replace(head, both))
        self.assertEqual((len(seen), seen.count("{"), seen.count("}")), (len(OLD.replace(head, both)), 2, 2))
        twin = "\nvoid\nOther(void)\n{\n" + both + "\t\tGo(i);\n\t}\n}\n"
        self.assertEqual(taken.problems("R", {F: (OLD + twin, NEW + twin)}), taken.problems("R", {F: (OLD, NEW)}))
        self.assertEqual(taken.both_apart({F: (OLD + twin, NEW + twin)})[1], {})
        self.assertIn("motion__way", taken.both_apart({F: (OLD + twin, NEW + twin)})[0][F][1])

    def test_a_struct_handed_on(self):
        """`const S &` that a function hands on as it got it: nobody changes it if every call at the start writes it there and then"""
        struct, inner = "struct Row\n{\n\tint i;\n\tbool on;\n};\n", "static void\nMove(int x, const Row &row)\n{\n\tShow(x, row.i);\n}\n"
        middle = "static void\nWalk(int n, const Row &all)\n{\n\tfor(int k = 0; k < n; k++)\n\t\tMove(k, all);\n}\n"
        user = "void\nGo(void)\n{\n\tWalk(3, { 1, true });\n\tMove(2, { 2, false });\n}\n"

        def ask(more="", **new):
            text = struct + new.get("inner", inner) + new.get("middle", middle) + new.get("user", user) + more
            for f in (ownrefs.private, ownrefs.only_values):
                f.cache_clear()
                self.addCleanup(f.cache_clear)
            with mock.patch.object(ownrefs, "texts", lambda name, tip: [text] if re.search(r"\b%s\b" % name, text) else []), \
                    mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: []):
                return set(ownrefs.private("Move"))
        self.assertEqual(ask(), {"row"})
        self.assertEqual(ask(middle=middle.replace("const Row &all", "Row const &all")), {"row"})
        for why, new in (("the caller gets a variable", dict(user=user.replace("{ 1, true }", "gRow"))), ("not const in the caller", dict(middle=middle.replace("const Row", "Row"))),
                         ("a copy that the caller may change", dict(middle=middle.replace("Row &all", "Row all"))), ("another variable of the name", dict(middle=middle.replace("\tfor", "\tRow all = { 0 };\n\tfor"))),
                         ("the address in the caller", dict(middle=middle.replace("\tfor", "\tKeep(&all);\n\tfor"))), ("a cast in the caller", dict(middle=middle.replace("\tfor", "\t((Row&)all).i = 2;\n\tfor"))),
                         ("a second call with a variable", dict(more="void\nMore(void)\n{\n\tWalk(1, gRow);\n}\n")), ("a field of something", dict(middle=middle.replace("(k, all)", "(k, all.next)"))),
                         ("nobody calls the caller", dict(user=user.replace("\tWalk(3, { 1, true });\n", ""))), ("they only call each other", dict(inner=inner.replace("\tShow", "\tWalk(x, row);\n\tShow"), user="")),
                         ("the caller's address", dict(more="void *p = (void*)Walk;\n"))):
            with self.subTest(why):
                self.assertEqual(ask(**new), set())


class OlderBeside(unittest.TestCase):
    """The changed function also names an older struct that an untouched function returns: GenerateOneRandomCar() with its SpawnArea"""
    AREA = "struct Area\n{\n\tfloat near;\n\tfloat far;\n\tbool test;\n};\n\nstatic Area\nChoose(void)\n{\n\tArea area;\n\tarea.near = 1.0f;\n\tarea.far = 2.0f;\n\tarea.test = true;\n\treturn area;\n}\n\n"
    GO = "void\nGo(CEntity *e, float a, float b, int n)\n{\n\tArea area = Choose();\n\tif(a > area.far)\n\t\treturn;\n%s}\n"
    DO = "\tShow(e, a, b);\n\tif(area.test)\n\t\tHide(e, n);\n"
    PUT = "struct Put\n{\n\tfloat a;\n\tfloat b;\n\tbool test;\n\tint n;\n};\n\nstatic void\nSettle(CEntity *e, const Put &put)\n{\n\tShow(e, put.a, put.b);\n\tif(put.test)\n\t\tHide(e, put.n);\n}\n\n"
    CALL = "\tSettle(e, { a, b, area.test, n });\n"

    def test_the_step(self):
        self.assertEqual(taken.problems("V", {F: (self.AREA + self.GO % self.DO, self.AREA + self.PUT + self.GO % self.CALL)}), [])

    def test_a_new_struct_is_asked_as_before(self):
        for why, changes in (("returned", (("static void\nSettle(CEntity *e, const Put &put)", "static Put\nSettle(CEntity *e, const Put &put)"),)), ("two fields", (("\tbool test;\n\tint n;\n};\n\nstatic void", "};\n\nstatic void"),)),
                             ("written", (("const Put &put", "Put &put"),)), ("a pointer", (("const Put &put", "const Put *put"),)), ("another type", (("int n;\n};\n\nstatic", "uint32 n;\n};\n\nstatic"),)),
                             ("too few values", (("{ a, b, area.test, n }", "{ a, b, area.test }"),)), ("a call as a value", (("{ a, b,", "{ Next(), b,"),))):
            with self.subTest(why):
                self.assertTrue(taken.problems("V", {F: (self.AREA + self.GO % self.DO, self.changed(changes))}))

    def changed(self, changes):
        new = self.AREA + self.PUT + self.GO % self.CALL
        for a, b in changes:
            assert a in new, a
            new = new.replace(a, b, 1)
        return new

    def test_the_older_one_changed_too(self):
        for a, b in (("float far;", "float far2;"), ("float near;\n\tfloat far;", "float far;\n\tfloat near;"), ("bool test;", "int test;")):
            with self.subTest(b):
                self.assertTrue(taken.problems("V", {F: (self.AREA + self.GO % self.DO, self.changed(((a, b),)))}))

    def test_the_logic_still_sees_what_changed(self):
        old = self.AREA + self.GO % self.DO
        for a, b, same in (("", "", True), ("Show(e, put.a, put.b)", "Show(e, put.b, put.a)", False), ("if(put.test)", "if(!put.test)", False), ("{ a, b, area.test", "{ b, a, area.test", False), ("a > area.far)", "a > area.near)", False)):
            with self.subTest(b):
                self.assertEqual(verdict("V", old, self.changed(((a, b),))) == [], same)

    def test_nothing_new(self):
        old = self.AREA + self.GO % self.DO
        self.assertTrue(taken.problems("V", {F: (old, old.replace("Show(e, a, b)", "Show(e, b, a)"))}))
        self.assertTrue(taken.problems("R", {F: (old, self.changed(()))}))


class UnderAnIf(unittest.TestCase):
    """A struct that stands alone under an #ifdef, because all that use it do: LooksOfTransition in CameraProcess.cpp"""
    IF, END = "#ifdef OLD_WAY\n", "#endif\n"
    OLD = VOLD.replace("\nvoid", "\n#ifdef OLD_WAY\nvoid", 1) + "#endif\n"
    NEW = VNEW.replace("struct Forces", "#ifdef OLD_WAY\n// how hard it holds and stops\nstruct Forces", 1).replace("};\n\nstatic", "};\n#endif\n\n#ifdef OLD_WAY\nstatic", 1) \
        .replace("}\n\nvoid", "}\n#endif\n\n#ifdef OLD_WAY\nvoid", 1) + "#endif\n"

    def said(self, old, new):
        import everybranch
        both = {F: (old, new)}
        with mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: []), mock.patch.object(ownrefs, "texts", lambda name, tip: []):
            return taken.problems("V", both) or everybranch.by_logic(both, "HEAD", None, taken.without_definitions(both))

    def left(self, new):
        import replayed
        return replayed.outside("int a;\n", replayed.without_plain_structs("int a;\n", new + "int a;\n", lambda name: False))

    def test_right_ones(self):
        self.assertEqual(self.said(self.OLD, self.NEW), [])
        apart = taken.without_definitions({F: (self.OLD, self.NEW)})[F][1]
        self.assertNotIn("struct", apart)
        self.assertEqual([apart.count(w) for w in ("#ifdef", "#endif")], [2, 2])
        self.assertEqual(apart.count("\n"), self.NEW.count("\n"))  # the lines keep their numbers
        for new in ("#ifdef X\nstruct Box\n{\n\tbool on;\n};\n#endif\n", "#if defined X && !Y\n\n// a box\nstruct Box\n{\n\tbool on;\n};\n\n#endif\n",
                    "#ifndef X\nstruct Box\n{\n\tfloat x, y;\n\tBox(float a, float b) : x(a), y(b) { }\n};\n#endif\n"):
            self.assertIsNone(self.left(new), new)

    def test_faults(self):
        for a, b in (("gas*forces.brake;\n\te", "gas*forces.grip;\n\te"), ("- gas", "+ gas"), ("{ grip, brake, bias }", "{ brake, grip, bias }"), ("bias = 0.5f", "bias = 0.6f"),
                     ("#ifdef OLD_WAY\nvoid", "#ifndef OLD_WAY\nvoid"), ("#ifdef OLD_WAY\nvoid", "#ifdef NEW_WAY\nvoid"), ("};\n#endif", "};\nint count;\n#endif"),
                     ("#ifdef OLD_WAY\n// how", "#ifdef OLD_WAY\nstatic int count = 3;\n// how"), ("};\n#endif", "};\n#else\n#define OLD_WAY\n#endif")):
            with self.subTest(b):
                self.assertEqual(self.NEW.count(a), 1, a)
                self.assertTrue(self.said(self.OLD, self.NEW.replace(a, b)))

    def test_what_is_more_than_the_struct_stays(self):
        box = "struct Box\n{\n\tbool on;\n};\n"
        for new in ("#ifdef X\nint b;\n" + box + "#endif\n", "#ifdef X\n" + box + "int b;\n#endif\n", "#ifdef X\n" + box + "#else\nint b;\n#endif\n", "#ifdef X\n#else\n" + box + "#endif\n",
                    "#ifdef X\n#include \"b.h\"\n" + box + "#endif\n", "#ifdef X\n" + box + "#define B 1\n#endif\n", "#ifdef X\n" + box.replace("on;", "on = true;") + "#endif\n",
                    "#ifdef X\n" + box + "#elif Y\n#endif\n"):
            self.assertIsNotNone(self.left(new), new)


class StartValueToo(unittest.TestCase):
    """A local with a constant start value goes with the loop into the helper that takes a new struct: `decided` of LocateCollectiveCommand"""
    OLD = """
void
Judge(CPed *all, int n, int command)
{
	bool wide, result, decided = false;
	float x, y, z;
	wide = IsWide(command);
	if(wide)
		Read(1);
	x = Param(0);
	y = Param(1);
	z = Param(2);
	result = true;
	for(int i = 0; i < n && result; i++){
		Decide(&all[i], command, result, decided);
		if(!decided)
			result = IsNear(wide, x, y, z);
	}
	Tell(result);
}
"""
    NEW = """
struct Place
{
	bool wide;
	float x;
	float y;
	float z;
};

static bool
AreAllThere(CPed *all, int n, int command, const Place &place)
{
	bool result, decided = false;
	result = true;
	for(int i = 0; i < n && result; i++){
		Decide(&all[i], command, result, decided);
		if(!decided)
			result = IsNear(place.wide, place.x, place.y, place.z);
	}
	return result;
}

void
Judge(CPed *all, int n, int command)
{
	bool wide, result;
	float x, y, z;
	wide = IsWide(command);
	if(wide)
		Read(1);
	x = Param(0);
	y = Param(1);
	z = Param(2);
	result = AreAllThere(all, n, command, { wide, x, y, z });
	Tell(result);
}
"""
    DECIDE = "\nstatic void\nDecide(CPed *ped, int command, bool &result, bool &decided)\n{\n\tif(command == 1){\n\t\tresult = ped->bStopped;\n\t\tdecided = result;\n\t}\n}\n"

    def said(self, old, new):
        both = {F: (self.DECIDE + old, self.DECIDE + new)}
        with mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: [self.DECIDE.strip()] if name == "Decide" else []), mock.patch.object(ownrefs, "texts", lambda name, tip: []):
            return taken.problems("V", both) or logic.check([F], None, None, texts_of=both, structs=True)

    def test_right(self):
        self.assertEqual(self.said(self.OLD, self.NEW), [])

    def test_faults(self):
        for a, b in (("result, decided = false;", "result, decided = true;"), ("result, decided = false;", "result, decided;"), ("{ wide, x, y, z }", "{ wide, y, x, z }"), ("place.y, place.z", "place.z, place.y"),
                     ("	for(int i = 0; i < n && result; i++){\n", "	for(int i = 0; i < n && result; i++){\n\t\tdecided = false;\n"), ("	result = true;\n", ""), ("if(!decided)", "if(decided)"),
                     ("	return result;", "	return decided;"), ("i < n && result", "i < n"), ("	z = Param(2);\n	result = AreAllThere(all, n, command, { wide, x, y, z });", "	result = AreAllThere(all, n, command, { wide, x, y, z });\n	z = Param(2);")):
            with self.subTest(b):
                self.assertEqual(self.NEW.count(a), 1, a)
                self.assertTrue(self.said(self.OLD, self.NEW.replace(a, b)))

    def test_the_value_was_needed_elsewhere(self):
        for old, new in (("	Tell(result);", "	Tell(decided);"), ("	if(wide)\n", "	if(decided)\n")):
            self.assertTrue(self.said(self.OLD.replace(old, new), self.NEW.replace(old, new.replace("decided", "result"))))
        inside = self.OLD.replace("	result = true;\n	for", "	for(int k = 0; k < 2; k++){\n	result = true;\n	for").replace("	Tell(result);\n", "	Tell(result);\n	}\n")
        again = self.NEW.replace("	result = AreAllThere", "	for(int k = 0; k < 2; k++){\n	result = AreAllThere").replace("	Tell(result);\n", "	Tell(result);\n	}\n")
        self.assertTrue(self.said(inside, again))  # each turn would begin with the start value


if __name__ == "__main__":
    unittest.main()
