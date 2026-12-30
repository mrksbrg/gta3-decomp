"""Tests of two readings of logic.py: a truth value that is copied, and start values in a function with a switch.

   python -m unittest discover -s tools/refactoring -p "test_truths.py"
"""
import functools
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic  # noqa: E402
import ownrefs  # noqa: E402
from test_taken import verdict  # noqa: E402

OLD = """
void
Hurt(CPed *ped, int method)
{
	float delta = 4.0f;
	float speed = 0.0f;
	int anim = 7;
	bool head = false;
	bool stays = false;
	if(ped->bGone)
		return;
	switch(method){
	case 1:
		if(ped->bProof)
			return;
		anim = 8;
		break;
	case 2:
		delta = delta*2.0f;
		speed = ped->m_fSpeed;
		anim = 9;
		head = true;
		stays = ped->bStays;
		break;
	default:
		break;
	}
	if(stays)
		ped->m_nTime = 3;
	Fall(ped, anim, delta, speed);
	if(head)
		ped->m_nHead = anim;
	Tell(ped, head);
}
"""
NEW = """
struct Blow
{
	bool head;
	int anim;
	float delta;
	float speed;
	bool stays;
};

static void
HitHead(CPed *ped, Blow &blow)
{
	blow.delta = blow.delta*2.0f;
	blow.speed = ped->m_fSpeed;
	blow.anim = 9;
	blow.head = true;
	blow.stays = ped->bStays;
}

void
Hurt(CPed *ped, int method)
{
	Blow blow = { false, 7, 4.0f, 0.0f, false };
	if(ped->bGone)
		return;
	switch(method){
	case 1:
		if(ped->bProof)
			return;
		blow.anim = 8;
		break;
	case 2:
		HitHead(ped, blow);
		break;
	default:
		break;
	}
	bool head = blow.head;
	if(blow.stays)
		ped->m_nTime = 3;
	Fall(ped, blow.anim, blow.delta, blow.speed);
	if(head)
		ped->m_nHead = blow.anim;
	Tell(ped, head);
}
"""


class Truths(unittest.TestCase):
    def test_right_ones(self):
        self.assertEqual(verdict("R", OLD, NEW), [])
        self.assertEqual(verdict("R", OLD, NEW.replace("	bool head = blow.head;\n", "").replace("(head)", "(blow.head)").replace(", head)", ", blow.head)")), [])

    def test_faults(self):
        for a, b in (("{ false, 7, 4.0f, 0.0f, false }", "{ true, 7, 4.0f, 0.0f, false }"), ("{ false, 7, 4.0f, 0.0f, false }", "{ false, 7, 4.0f, 0.0f, true }"),
                     ("{ false, 7, 4.0f, 0.0f, false }", "{ false, 7, 0.0f, 4.0f, false }"), ("{ false, 7, 4.0f, 0.0f, false }", "{ false, 9, 4.0f, 0.0f, false }"),
                     ("bool head = blow.head;", "bool head = blow.stays;"), ("bool head = blow.head;", "bool head = !blow.head;"), ("bool head = blow.head;", "bool head = false;"),
                     ("bool head = blow.head;", "bool head = blow.anim;"), ("if(blow.stays)", "if(head)"), ("if(head)", "if(blow.stays)"), ("Tell(ped, head)", "Tell(ped, blow.stays)"),
                     ("	bool head = blow.head;\n	if(blow.stays)", "	bool head = blow.head;\n	head = blow.stays;\n	if(blow.stays)"),
                     ("	bool head = blow.head;\n	if(blow.stays)", "	bool head = blow.head;\n	blow.stays = head;\n	if(blow.stays)"),
                     ("	bool head = blow.head;\n	if(blow.stays)", "	bool head = blow.stays;\n	blow.stays = blow.head;\n	if(blow.stays)")):
            with self.subTest(b):
                self.assertEqual(NEW.count(a), 1, a)
                self.assertTrue(verdict("R", OLD, NEW.replace(a, b)))

    def test_copied_too_early(self):
        """The copy keeps the old value where the variable gets a new one"""
        copy = "	bool head = blow.head;\n"
        early = NEW.replace(copy, "").replace("	switch(method){\n", copy + "	switch(method){\n")
        self.assertTrue(verdict("R", OLD, early))

    def test_a_reference_is_read_when_it_was(self):
        """`now` is read once before Change(), the old code reads it behind it"""
        for kind in ("bool", "int"):
            old = "static void\nTold(%s &now, int &n)\n{\n	Change();\n	n = 1;\n	if(now)\n		Tell();\n}\n" % kind
            new = old.replace("	Change();", "	%s then = now;\n	Change();" % kind).replace("if(now)", "if(then)")
            with self.subTest(kind):
                with mock.patch.object(ownrefs, "private", functools.lru_cache(None)(lambda *a: frozenset())):  # nobody knows what the reference refers to
                    self.assertTrue(plain(old, new))

    def test_copies_of_start_values(self):
        """A copy of a variable that still has its start value has that one, and no longer when it is set"""
        old = "void\nGo(CPed *ped)\n{\n	int a = 0;\n	int b = 1;\n	Tell(ped);\n	Tell(a);\n	Tell(b);\n}\n"
        new = "void\nGo(CPed *ped)\n{\n	int b = 1;\n	int a = 0;\n	int c = a;\n	Tell(ped);\n	Tell(c);\n	Tell(b);\n}\n"
        go = lambda x: logic.compared(["src/a.cpp"], None, None, {"src/a.cpp": (old, x)}, deep=False, begin=True)  # noqa: E731
        self.assertEqual(go(new), [])
        for a, b in (("int c = a", "int c = b"), ("	Tell(ped);", "	c = ped->n;\n	Tell(ped);"), ("	int c = a;", "	a = ped->n;\n	int c = a;"), ("	Tell(ped);", "	c = b;\n	Tell(ped);"), ("	Tell(ped);", "	Get(c);\n	Tell(ped);"),
                     ("int a = 0", "int a = 2"), ("	int c = a;", "	int c = a;\n	if(ped->n)\n		c = b;"), ("	int c = a;", "	int c = ped->n;\n	if(ped->n)\n		c = a;"), ("	int c = a;", "	int c;\n	if(ped->n)\n		c = a;")):
            with self.subTest(b):
                self.assertTrue(go(new.replace(a, b)))

    def test_plain_copies(self):
        old = "void\nShow(CPed *ped)\n{\n	bool a = false;\n	if(ped->n)\n		a = true;\n	Tell(ped);\n	Tell(a);\n}\n"
        new = old.replace("	Tell(ped);", "	bool b = a;\n	Tell(ped);").replace("Tell(a)", "Tell(b)")
        self.assertEqual(plain(old, new), [])
        self.assertTrue(plain(old, new.replace("bool b = a;", "bool b = !a;")))
        self.assertTrue(plain(old, new.replace("bool b = a;", "int b = a;")))

    def test_a_label_still_counts(self):
        """With a goto nobody knows what runs once"""
        old, new = ("void\nGo(CPed *ped)\n{\nagain:\n	%s\n	%s\n	Use(a, b);\n	if(ped->n--)\n		goto again;\n}\n" % x for x in (("float a = 0.0f;", "float b = 1.0f;"), ("float b = 1.0f;", "float a = 0.0f;")))
        self.assertTrue(logic.compared(["src/a.cpp"], None, None, {"src/a.cpp": (old, new)}, deep=False, begin=True))
        old, new = (x.replace("again:\n", "").replace("	if(ped->n--)\n		goto again;\n", "	switch(ped->n){\n	case 1: Tell(a); break;\n	}\n") for x in (old, new))
        self.assertEqual(logic.compared(["src/a.cpp"], None, None, {"src/a.cpp": (old, new)}, deep=False, begin=True), [])


def plain(old, new):
    return logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (old, new)})


if __name__ == "__main__":
    unittest.main()
