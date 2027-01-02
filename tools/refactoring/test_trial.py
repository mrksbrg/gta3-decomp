#!/usr/bin/env python
"""Tests of the four relaxed rules (trial.py), each with planted faults."""
import contextlib
import os
import re
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import everybranch  # noqa: E402
import fromwindows  # noqa: E402
import gate  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import samewords  # noqa: E402
import series  # noqa: E402
import splits  # noqa: E402
import trial  # noqa: E402
import unproven  # noqa: E402
import wrapped  # noqa: E402


@contextlib.contextmanager
def asks(*kinds):
    trial.NOW.update(kinds)
    try:
        yield
    finally:
        trial.NOW.clear()


class Switch(unittest.TestCase):
    ORDER = "before first in-trial last between second later".split()  # the commits, oldest first
    SINCE = {"mac": (("first", "last"), ("second", trial.FOREVER))}

    @contextlib.contextmanager
    def history(self, message="", lane="mac", head="later"):
        def git(*a):
            if a[0] == "log":
                return message
            x, y = [self.ORDER.index(head if c == "HEAD" else c) for c in a[2:4]]  # merge-base --is-ancestor
            return "" if x <= y else None
        trial.about.cache_clear()
        with mock.patch.object(guard, "git", git), mock.patch.object(trial, "SINCE", self.SINCE), mock.patch.object(machine, "LANE", lane):
            yield
        trial.about.cache_clear()

    def about(self, message, commit="later"):
        with self.history(message):
            return trial.about(commit)

    def test_a_commit_that_may(self):
        for commit in ("in-trial", "last", "later"):
            self.assertEqual(self.about("x\n\nLane: mac\nTrial: return\n", commit), (("return",), ""))
        self.assertEqual(self.about("x\n\nLane: mac\nTrial: declaration, left-out\n"), (("declaration", "left-out"), ""))
        self.assertEqual(self.about("x\n\nLane: mac\n"), ((), ""))

    def test_a_commit_that_may_not(self):
        for lane in ("win", "lap1", "lap2"):
            self.assertIn("lanes mac only", self.about("x\n\nLane: %s\nTrial: return\n" % lane)[1])
        self.assertIn("no such rule", self.about("x\n\nLane: mac\nTrial: everything\n")[1])
        for commit in ("before", "between"):
            self.assertIn("only after second", self.about("x\n\nLane: mac\nTrial: return\n", commit)[1])

    def test_step_py_takes_them(self):
        with self.history():
            self.assertEqual(trial.closed(), "")
        with self.history(head="between"):
            self.assertIn("does not hold second", trial.closed())
        with self.history(lane="lap2"):
            self.assertIn("lanes mac only", trial.closed())

    def test_one_line_opens_them_for_a_lane(self):
        with mock.patch.dict(self.SINCE, lap2=(("second", trial.FOREVER),)), self.history("x\n\nLane: lap2\nTrial: return\n", lane="lap2"):
            self.assertEqual(("", ""), (trial.closed(), trial.about("later")[1]))

    def test_the_real_list(self):
        self.assertEqual(["lap1", "lap2", "mac", "win"], sorted(trial.SINCE))
        for pairs in trial.SINCE.values():
            self.assertTrue(all(re.match("[0-9a-f]{40}$", c) for pair in pairs for c in pair if c))
            self.assertIsNone(pairs[-1][1])
        self.assertIn("lanes lap1 and lap2 and mac and win only", trial.lane_problem("other"))

    def test_nothing_is_allowed_unasked(self):
        self.assertFalse(any(trial.allows(k) for k in trial.KINDS))
        with asks("return"):
            self.assertEqual([k for k in trial.KINDS if trial.allows(k)], ["return"])

    def test_a_round_refuses_what_is_no_part(self):
        with mock.patch.object(trial, "about", lambda c: (("return",), "only lane mac takes part")):
            self.assertIn("does not hold here", trial.of_commit("c"))
            self.assertFalse(trial.allows("return", "c"))


OLD = """void
A::Run(int n)
{
	int k = 0;
	if(n > 3){
		if(k == n)
			return;
		Put(this, n);
		if(m_b)
			return;
	}
	Last();
}
"""
NEW = """static bool
Helper(A *a, int n, int k)
{
	if(n > 3){
		if(k == n)
			return true;
		Put(a, n);
		if(m_b)
			return true;
	}
	return false;
}

void
A::Run(int n)
{
	int k = 0;
	if(Helper(this, n, k))
		return;
	Last();
}
"""


class Returns(unittest.TestCase):
    def why(self, old, new):
        found = trial.moved_returns(old, new)
        return found[0][1] if found else None

    def test_a_block_that_moves(self):
        self.assertEqual(self.why(OLD, NEW), "")
        self.assertEqual(self.why(OLD.replace("return;", "return nil;"), NEW.replace("\t\treturn;", "\t\treturn nil;")), "")

    def test_variables_of_its_own(self):
        old = "void\nA::Run(int n)\n{\n\tfloat a, b;\n\tint k = 0;\n\tif(n > 3){\n\t\ta = Get(n);\n\t\tif(a > 1.0f){\n\t\t\tb = a;\n\t\t\tPut(b);\n\t\t\treturn;\n\t\t}\n\t}\n\tLast(k);\n}\n"
        new = "static bool\nHelper(int n)\n{\n\tfloat a, b;\n\tif(n > 3){\n\t\ta = Get(n);\n\t\tif(a > 1.0f){\n\t\t\tb = a;\n\t\t\tPut(b);\n\t\t\treturn true;\n\t\t}\n\t}\n\treturn false;\n}\n\n" \
              "void\nA::Run(int n)\n{\n\tfloat a, b;\n\tint k = 0;\n\tif(Helper(n))\n\t\treturn;\n\tLast(k);\n}\n"
        self.assertEqual(self.why(old, new), "")
        with mock.patch.object(trial, "OWN_VARIABLES", False):
            self.assertIn("word by word", self.why(old, new))
        for a, b, said in (("Last(k);", "Last(a);", "after the call"), ("\tLast(k);", "\tif(k)\n\t\ta = 1.0f;\n\tLast(a);", "after the call"), ("\t\ta = Get(n);\n", "\t\tif(k)\n\t\t\ta = Get(n);\n", "before it sets it"),
                           ("\t\ta = Get(n);\n", "", "before it sets it"), ("float a, b;", "float a, b;\n\tfloat *p = &a;", "address"), ("float a, b;", "float a, b;\n\tif(k){ int a; }", "not declared once")):
            twice = new.replace(a, b) if a != "float a, b;" else b.join(new.rsplit(a, 1))
            self.assertIn(said, self.why(old.replace(a, b), twice), (a, b))
        self.assertIn("not declared once", self.why(old, new.replace("float a, b;", "int a, b;", 1)))
        self.assertIn("in a loop", self.why(old.replace("\tif(n > 3)", "\twhile(More())\n\tif(n > 3)"), new.replace("\tif(Helper", "\twhile(More())\n\tif(Helper")))
        self.assertEqual(self.why(old.replace("Last(k);", "a = 2.0f;\n\tLast(a);"), new.replace("Last(k);", "a = 2.0f;\n\tLast(a);")), "")

    def test_a_member_function_keeps_every_word(self):
        new = NEW.replace("static bool\nHelper(A *a, ", "bool\nA::Helper(").replace("Put(a,", "Put(this,").replace("Helper(this, ", "Helper(")
        self.assertEqual(self.why(OLD, new), "")

    def test_planted_faults(self):
        for a, b in (("return true;", "return false;"), ("return false;", "return true;"), ("if(Helper", "if(!Helper"), ("static bool", "static int"),
                     ("k == n", "k != n"), ("n > 3", "n > 2"), ("Put(a, n);", "Put(a, k);"), ("Put(a, n);", ""), ("\t\t\treturn true;\n\t\tPut", "\t\t\t;\n\t\tPut"),
                     ("Helper(this, n, k))\n\t\treturn;", "Helper(this, n, k))\n\t\treturn n;")):
            self.assertIn(a, NEW)
            self.assertTrue(self.why(OLD, NEW.replace(a, b, 1)), (a, b))

    def test_different_values(self):
        old = OLD.replace("return;", "return 1;", 1).replace("return;", "return 2;", 1)
        self.assertIn("word by word", self.why(old, NEW.replace("\t\treturn;", "\t\treturn 1;")))

    def test_brackets_around_a_constant(self):
        old, new = (t.replace("\t\treturn;", "\t\treturn(0);") for t in (OLD, NEW))
        self.assertNotEqual(old, OLD)
        self.assertEqual(self.why(old, new), "")
        self.assertEqual(self.why(old, new.replace("return(0);", "return 0;")), "")
        for other in ("return(1);", "return 1;", "return;", "return(n);", "return(0) + 1;"):
            self.assertTrue(self.why(old, new.replace("return(0);", other)), other)
        self.assertTrue(self.why(old.replace("return(0);", "return(n);"), new), "a variable is no constant")

    def test_a_call_that_forgets_the_return_is_no_such_step(self):
        self.assertIsNone(self.why(OLD, NEW.replace("if(Helper(this, n, k))\n\t\treturn;", "Helper(this, n, k);")))

    def test_two_calls(self):
        self.assertIn("called 2 times", self.why(OLD, NEW.replace("\tLast();", "\tif(Helper(this, n, k))\n\t\treturn;\n\tLast();")))

    def test_an_old_helper_or_a_plain_one(self):
        self.assertEqual(trial.moved_returns(NEW, NEW), [])
        self.assertEqual(trial.moved_returns(OLD, OLD + "static bool\nB(int n)\n{\n\treturn n > 3;\n}\n"), [])

    def test_two_functions_of_one_name(self):
        other = "\nvoid\nA::Run(int n, float f)\n{\n\tRun(n);\n}\n"
        for old, new in ((OLD + other, NEW + other), (other + OLD, other + NEW)):  # the other one before it or behind it
            self.assertEqual(self.why(old, new), "")
        fault = NEW.replace("k == n", "k != n")
        self.assertIn("word by word", self.why(OLD + other, fault + other))
        self.assertIn("word by word", self.why(other + OLD, other + fault))
        # the block stood in the function with the other arguments: it has changed its place
        moved = OLD.replace("A::Run(int n)", "A::Run(int n, float f)")
        self.assertIn("word by word", self.why(moved + "\nvoid\nA::Run(int n)\n{\n\tint k = 0;\n\tLast();\n}\n", NEW + other))
        self.assertIn("is new", self.why(OLD.replace("int n", "int m") + other, NEW + other))  # nothing tells which one it was

    def test_new_arguments_of_a_single_function(self):
        self.assertEqual(self.why(OLD, NEW.replace("A::Run(int n)", "A::Run(int n, int unused)")), "")

    def problem(self, new, logic=(), away=()):
        import leftout
        import logic as reader
        with mock.patch.object(trial, "texts", lambda f, b, t: (OLD, new)), mock.patch.object(reader, "check", lambda *a: list(logic)), \
                mock.patch.object(leftout, "of", lambda *a: list(away)), mock.patch.object(identical, "other_home", lambda f, t: None), \
                mock.patch.object(samewords, "has_settings", lambda *a: False):
            return trial.problem(["return"], ["src/a.cpp"], "b", "t", "E"), trial.problem(["return"], ["src/a.cpp"], "b", "t", "D")

    def test_the_whole_rule(self):
        self.assertEqual(self.problem(NEW)[0], "")
        self.assertIn("not for Recipe D", self.problem(NEW)[1])
        self.assertIn("does not find old and new the same", self.problem(NEW, logic=["line 4"])[0])
        self.assertIn("leaves out", self.problem(NEW, away=["src/a.cpp A::Run"])[0])
        self.assertIn("leave out --trial return", self.problem(OLD)[0])

    def test_nobody_reads_instead_of_logic_py(self):
        with open(unproven.__file__, encoding="utf-8") as f:
            text = f.read()
        self.assertRegex(text, r'if trial\.allows\(trial\.RETURN, tip\):\n\s+odd = trial\.returns_problem\(files, base, tip\).*\n\s+return \(\[odd\] if odd else \[\]\), "" if odd else why, \[\]\n')


HEADER = """
class CBase
{
protected:
	int m_nBase;
	void Reset(void);
};
class CThing { public: int m_nBest; int m_nCount; void Sort(int); };
class CList : public CBase
{
	int m_nCount, m_nBest, m_nLast;
	CThing m_aList[8];
	CThing *m_pOther;
	void Sort(int);
	void Add(int index, CThing *other);
};
"""
OLD_MEMBER = """
int m_nFree;
void
CList::Add(int index, CThing *other)
{
	int near = 0;
	if(m_nCount > 3){
		int k = index;
		if(m_aList[index].m_nCount < m_nBest || other->m_nBest == near)
			return;
		m_nBest = index;
		Sort(index);
		Reset();
		m_nBase = m_nFree + k;
	}
	m_nLast = near;
}
"""
NEW_MEMBER = """
int m_nFree;
static bool
IsFull(CList *list, int index, CThing *other, int near)
{
	if(list->m_nCount > 3){
		int k = index;
		if(list->m_aList[index].m_nCount < list->m_nBest || other->m_nBest == near)
			return true;
		list->m_nBest = index;
		list->Sort(index);
		list->Reset();
		list->m_nBase = m_nFree + k;
	}
	return false;
}

void
CList::Add(int index, CThing *other)
{
	int near = 0;
	if(IsFull(this, index, other, near))
		return;
	m_nLast = near;
}
"""


class MembersOfThis(unittest.TestCase):
    """`list->m_x` in a static helper for the `m_x` of the member function that it came from"""
    FAULTS = (("list->m_nBest = index", "other->m_nBest = index"), ("list->m_nCount > 3", "other->m_nCount > 3"), ("< list->m_nBest", "< list->m_nLast"), ("< list->m_nBest", "< m_nBest"),
              ("other->m_nBest == near", "list->m_nBest == near"), ("other->m_nBest == near", "m_nBest == near"), ("list->m_nBest = index", "list->m_nBest = near"), ("list->Sort(index)", "Sort(index)"),
              ("list->Sort(index)", "other->Sort(index)"), ("list->Sort(index)", "list->m_pOther->Sort(index)"), ("list->Reset()", "Reset()"), ("list->m_nBase", "m_nBase"), ("[index].m_nCount", "[index].m_nBest"),
              ("list->m_aList[index].m_nCount", "list->m_nCount"), ("== near", "== list->near"), ("> 3", "> 4"), ("\t\tlist->Sort(index);\n", ""), ("return true;", "return false;"), ("IsFull(this,", "IsFull(other,"),
              ("== near", "== index"), ("[index]", "[list->index]"), ("m_aList[index]", "m_aList[near]"), ("+ k", "+ list->k"), ("m_nFree +", "list->m_nFree +"), ("list->m_nCount > 3", "CList::m_nCount > 3"),
              ("\t\tlist->m_nBest = index;\n\t\tlist->Sort(index);\n", "\t\tlist->Sort(index);\n\t\tlist->m_nBest = index;\n"))

    def setUp(self):
        import names
        self.classes = names.Classes(lambda word: {f: t for f, t in {"src/List.h": self.header, "src/List.cpp": OLD_MEMBER}.items() if word in t})

    header, right = HEADER, ""  # right: what is said to a right step

    def why(self, old, new, known=True):
        found = trial.moved_returns(old, new, self.classes if known else None)
        return found[0][1] if found else None

    def test_the_block(self):
        self.assertEqual(self.why(OLD_MEMBER, NEW_MEMBER), "")
        self.assertEqual(self.why(OLD_MEMBER.replace("m_nBest = index", "this->m_nBest = index"), NEW_MEMBER), "")

    def test_a_case_before_the_pointer(self):
        old = OLD_MEMBER.replace("\tif(m_nCount > 3){", "\tswitch(index){\n\tcase KIND_A:\n\t\tm_nBest = near;\n\t}\n\tif(m_nCount > 3){").replace("\tint near = 0;\n", "\tint near = 0;\n\tUse(near);\n")
        new = NEW_MEMBER.replace("\tif(list->m_nCount > 3){", "\tswitch(index){\n\tcase KIND_A:\n\t\tlist->m_nBest = near;\n\t}\n\tif(list->m_nCount > 3){").replace("\tint near = 0;\n", "\tint near = 0;\n\tUse(near);\n")
        self.assertEqual(self.why(old, new), self.right)
        for a, b in (("list->m_nBest = near", "other->m_nBest = near"), ("list->m_nBest = near", "m_nBest = near"), ("list->m_nBest = near", "list->m_nLast = near"),
                     ("list->m_nBest = near", "list->near = near"), ("list->m_nBest = near", "CList::m_nBest = near"), ("KIND_A", "KIND_B")):
            self.assertIn(a, new)
            self.assertTrue(self.why(old, new.replace(a, b, 1)), (a, b))

    def test_two_conditions_are_no_declaration(self):
        for condition in ("near && m_nBest", "near && m_nBest == 2", "(near && m_nBest) || near", "near & m_nBest"):
            old = OLD_MEMBER.replace("m_nCount > 3", condition)
            new = NEW_MEMBER.replace("list->m_nCount > 3", condition.replace("m_nBest", "list->m_nBest"))
            if "&&" in condition:
                self.assertEqual(self.why(old, new), self.right, condition)
            self.assertTrue(self.why(old, new.replace("near && list->m_nBest", "near && other->m_nBest").replace("near & list->m_nBest", "near & other->m_nBest")), condition)
            self.assertTrue(self.why(old, new.replace("list->m_nBest", "m_nBest", 1)), condition)
        for text, names in (("{ a && b ; }", set()), ("{ if ( a && b == c ) ; }", set()), ("{ T & b = c ; T * d ; T * const e = c ; const T * * f = c ; T g ; T h [ 3 ] ; }", set("bdefgh"))):
            self.assertEqual(names, trial.declared(trial.tokens(text)), text)

    def test_the_names_of_a_class(self):
        text = """enum eKind { KIND_A, KIND_B = LAST };
            union { int one; float two; };
            struct Inner { int deep; } inner[SIZE];
            CThis() : m_a(0) { for(int i = 0; i < SIZE; i++) { if(i){ m_a = SIZE; } else { Use(i); } } }
            virtual void Go(CPed *ped, int n = NONE) const { int k[2] = { 1, TWO }; m_a = SOME; }
            void (*handler)(int code);
            static int ms_n, *ms_p; uint8 bit : 1; int m_a;"""
        found = trial.members([text])
        self.assertLessEqual({"KIND_A", "KIND_B", "one", "two", "inner", "Go", "handler", "ms_n", "ms_p", "bit", "m_a", "CThis"}, found)
        self.assertFalse(found & {"SIZE", "LAST", "NONE", "TWO", "SOME", "ped", "n", "k", "i", "Use"}, found)

    def test_without_the_classes(self):
        self.assertIn("word by word", self.why(OLD_MEMBER, NEW_MEMBER, known=False))

    def test_planted_faults(self):
        for a, b in self.FAULTS:
            self.assertIn(a, NEW_MEMBER)
            self.assertTrue(self.why(OLD_MEMBER, NEW_MEMBER.replace(a, b, 1)), (a, b))

    def test_a_free_function_with_the_name_of_a_member(self):
        self.assertTrue(self.why("void Sort(int);\n" + OLD_MEMBER, "void Sort(int);\n" + NEW_MEMBER.replace("list->Sort(index)", "Sort(index)")))

    def test_a_variable_that_hides_a_member(self):
        for here in ("int near = 0, m_nBest = 1;", "int near = 0; CThing *m_nBest = other;", "int near = 0; for(int m_nBest = 0; near; near--) Use(m_nBest);"):
            self.assertTrue(self.why(OLD_MEMBER.replace("int near = 0;", here), NEW_MEMBER), here)
        self.assertTrue(self.why(OLD_MEMBER.replace("int index, CThing *other)", "int index, CThing *other, int m_nBest)"), NEW_MEMBER))

    def test_the_helper_declares_the_name_itself(self):
        self.assertTrue(self.why(OLD_MEMBER, NEW_MEMBER.replace("\tif(list->m_nCount > 3){", "\tint m_nBest = 0;\n\tif(list->m_nCount > 3){").replace("< list->m_nBest", "< m_nBest")))

    def test_a_pointer_to_the_base_class(self):  # there the name could mean a member that the class hides
        self.assertTrue(self.why(OLD_MEMBER, NEW_MEMBER.replace("IsFull(CList *list", "IsFull(CBase *list")))

    def test_the_wrong_object_in_a_chain(self):
        old = OLD_MEMBER.replace("Reset();", "other->list->m_nBest = 1;")
        self.assertTrue(self.why(old, NEW_MEMBER.replace("list->Reset();", "other->m_nBest = 1;")))


class UnclearClass(MembersOfThis):
    """A class that cannot be read, with a macro as its base or defined twice, proves nothing"""
    header = HEADER.replace("public CBase", "public Base<int>")
    right = "its block does not stand in the old CList::Add word by word, with `return;` at the same places"
    test_planted_faults = MembersOfThis.test_planted_faults

    def test_the_block(self):
        self.assertIn("word by word", self.why(OLD_MEMBER, NEW_MEMBER))


OLD_STATIC = """
int ms_nFree;
bool
CPool::Load(int id, CPool *other)
{
	int near = 0;
	if(!HasLoaded(ms_aInfo[id].next)){
		Remove(id);
		Request(other->id, KIND_A);
		ms_nLast = near + ms_nFree;
		return false;
	}
	near = ms_nUsed;
	return near > 1;
}
"""
NEW_STATIC = """
int ms_nFree;
static bool
IsMissing(int id, CPool *other, int near)
{
	if(!CPool::HasLoaded(CPool::ms_aInfo[id].next)){
		CPool::Remove(id);
		CPool::Request(other->id, CPool::KIND_A);
		CPool::ms_nLast = near + ms_nFree;
		return true;
	}
	return false;
}

bool
CPool::Load(int id, CPool *other)
{
	int near = 0;
	if(IsMissing(id, other, near))
		return false;
	near = ms_nUsed;
	return near > 1;
}
"""
POOL = """
class CStore { public: static void Discard(int); static int ms_nLast; static void Remove(int); };
class CPool : public CStore
{
public:
	enum { KIND_A, KIND_B };
	int id, next;
	static CPool ms_aInfo[8];
	static int ms_nLast, ms_nUsed;
	static bool HasLoaded(int id) { return ms_aInfo[id].next != 0; }
	static void Remove(int);
	static void Request(int, int);
	static void Withdraw(int);
	static bool Load(int id, CPool *other);
};
"""


class StaticMembers(unittest.TestCase):
    """`CPool::Remove(id)` in a static helper for the `Remove(id)` of the member function that it came from"""
    FAULTS = (("CPool::Remove(id)", "CPool::Withdraw(id)"), ("CPool::Remove(id)", "CStore::Remove(id)"), ("CPool::Remove(id)", "Remove(id)"), ("CPool::Remove(id)", "CPool::Remove(near)"), ("\t\tCPool::Remove(id);\n", ""),
              ("CPool::ms_nLast", "CStore::ms_nLast"), ("CPool::ms_nLast", "ms_nLast"), ("CPool::ms_nLast", "CPool::ms_nUsed"), ("CPool::ms_nLast", "other->ms_nLast"), ("+ ms_nFree", "+ CPool::ms_nFree"),
              ("CPool::KIND_A", "CPool::KIND_B"), ("CPool::KIND_A", "KIND_A"), ("!CPool::HasLoaded", "CPool::HasLoaded"), ("CPool::ms_aInfo[id]", "CPool::ms_aInfo[near]"), ("[id].next", "[id].id"), ("other->id", "id"),
              ("return true;", "return false;"), ("return false;\n}", "return true;\n}"), ("if(IsMissing", "if(!IsMissing"), ("static bool\nIsMissing", "bool\nIsMissing"), ("CPool::Remove(id)", "::Remove(id)"),
              ("CPool::Remove(id)", "Other::CPool::Remove(id)"), ("IsMissing(int id, CPool *other, int near)\n{\n", "IsMissing(int id, CPool *other, int near)\n{\n\tint Remove = 0;\n"),
              ("\t\tCPool::Remove(id);\n\t\tCPool::Request(other->id, CPool::KIND_A);\n", "\t\tCPool::Request(other->id, CPool::KIND_A);\n\t\tCPool::Remove(id);\n"))

    def why(self, old, new, header=POOL):
        import names
        classes = names.Classes(lambda word: {f: t for f, t in {"src/Pool.h": header, "src/Pool.cpp": old}.items() if word in t}) if header else None
        found = trial.moved_returns(old, new, classes)
        return found[0][1] if found else None

    def test_the_block(self):
        self.assertEqual(self.why(OLD_STATIC, NEW_STATIC), "")

    def test_planted_faults(self):
        for a, b in self.FAULTS:
            self.assertIn(a, NEW_STATIC)
            self.assertNotEqual(self.why(OLD_STATIC, NEW_STATIC.replace(a, b, 1)), "", (a, b))

    def test_without_the_class(self):
        for header in (None, "class CPool;", POOL + POOL, POOL.replace("static void Remove(int);\n\tstatic void Request", "static void Request").replace("static void Remove(int); };", "};")):
            self.assertIn("word by word", self.why(OLD_STATIC, NEW_STATIC, header))

    def test_a_variable_that_hides_a_member(self):
        for a, b in (("int near = 0;", "int near = 0, ms_nLast = 1;"), ("int id, CPool *other)", "int id, CPool *other, int ms_nLast)")):
            self.assertIn("word by word", self.why(OLD_STATIC.replace(a, b), NEW_STATIC.replace("other, near))", "other, near))")))

    def test_another_class(self):  # the block came from CStore, where Remove() is another function
        self.assertIn("word by word", self.why(OLD_STATIC.replace("CPool::Load", "CStore::Load"), NEW_STATIC.replace("CPool::Load", "CStore::Load")))
        self.assertIn("word by word", self.why(OLD_STATIC.replace("CPool::Load", "Load"), NEW_STATIC.replace("CPool::Load", "Load")))


TABLES = """#include "common.h"

const char Files[][6+1] = {
	"one",
	"two"
};
static int n;

void
First()
{
	n = Load(Files[0]);
}

void
Second(const char *name)
{
	Show(Files[1], name);
}

void
Third()
{
	n = 0;
	Second("x");
}
"""


class Splits(unittest.TestCase):
    ONE = TABLES.replace("""void
Second(const char *name)
{
	Show(Files[1], name);
}
""", "void Second(const char *name);\n")
    TWO = """#include "common.h"

const char Files[][6+1] = {
	"one",
	"two"
};

void
Second(const char *name)
{
	Show(Files[1], name);
}
"""

    def why(self, one=None, two=None):
        with mock.patch.object(splits, "name_is_taken", lambda *a, **k: None):
            return splits.split_problem("src/a.cpp", TABLES, one or self.ONE, {"src/b.cpp": two or self.TWO})

    def test_glfw_needs_the_rule(self):
        old = "void\nF(void)\n{\n#ifdef A\n\tOne();\n\tTwo();\n#endif\n}\n"
        plain = "static void\nG(void)\n{\n\tOne();\n\tTwo();\n}\n\n" + old.replace("\tOne();\n\tTwo();", "\tG();")
        under = "#ifdef A\n" + plain.replace("}\n\nvoid", "}\n#endif\n\nvoid")
        ask = lambda f, new, was=old: wrapped.needs_the_rule([f], lambda x: (was, new))  # noqa: E731
        f = "src/skel/glfw/glfw.cpp"
        self.assertEqual(ask(f, under), f)
        self.assertEqual(ask(f, under.replace("\n", "\r\n")), f)
        self.assertEqual(ask(f, "#ifdef B\n" + under[len("#ifdef A\n"):]), f)  # under another #if: refused in any case, and here, too
        for path, new, was in ((f, plain, old), (f, old, old), (f, under, ""), ("src/skel/win/win.cpp", under, old), ("src/skel/glfw/glfw.h", under, old)):
            self.assertEqual(ask(path, new, was), "", (path, new[:20]))

    def test_a_function_in_if_0_needs_the_rule(self):
        old = "void\nF(int a)\n{\n#if 0\n\tif(a > 1 && a < 9)\n\t\tOne();\n#endif\n}\n"
        new = "#if 0\nstatic bool\nG(int a)\n{\n\treturn a > 1 && a < 9;\n}\n#endif\n\n" + old.replace("a > 1 && a < 9", "G(a)")
        ask = lambda now, was=old: wrapped.needs_the_rule(["src/control/a.cpp"], lambda x: (was, now))  # noqa: E731
        self.assertEqual(ask(new), "src/control/a.cpp")
        self.assertEqual(ask(old), "")
        self.assertEqual(ask(new.replace("#if 0", "#ifdef B"), old.replace("#if 0", "#ifdef B")), "")  # a build may have it
        self.assertEqual(ask(new.replace("#if 0", "#ifndef B"), old.replace("#if 0", "#ifndef B")), "")
        self.assertTrue(wrapped.under_zero("#if 0\n#ifdef B\n", 2))
        self.assertFalse(wrapped.under_zero("#if 0\n#else\n#ifdef B\n", 3))
        self.assertFalse(wrapped.under_zero("#if 0\n#endif\n#ifdef B\n", 3))

    def test_only_in_the_trial(self):
        self.assertTrue(self.why())
        with asks("declaration"):
            self.assertIsNone(self.why())
            self.assertEqual(splits.DECLARED, ["Second"])

    def test_planted_faults(self):
        with asks("declaration"):
            for a, b in (('"two"', '"too"'), ('\t"one",\n\t"two"', '\t"two",\n\t"one"'), ("6+1", "7+1"), ("const char Files", "char Files"), ("Files[1]", "Files[0]")):
                self.assertTrue(self.why(two=self.TWO.replace(a, b, 1)), (a, b))
            self.assertTrue(self.why(one=self.ONE.replace("const char *name);", "char *name);")))
            self.assertTrue(self.why(two=self.TWO + "static int n;\n"))
            self.assertTrue(self.why(one=self.ONE.replace("static int n;", "static int n = 1;")))

    def test_two_new_lines(self):
        two = mock.patch.object(splits, "new_prototypes", lambda o, b, p, t: (p, ["A", "B"], None))
        with asks("declaration"), two, mock.patch.object(splits, "NEW_LINES", False):
            self.assertIn("one new line", self.why())
        with asks("declaration"), two:  # each of them is compared with its function, so their number says nothing
            self.assertNotIn("one new line", self.why())

    def test_a_table_in_one_line(self):
        self.assertEqual(trial.joined(TABLES).count("\n"), TABLES.count("\n"))
        self.assertIn('Files[][6+1] = { "one", "two" };', trial.joined(TABLES))
        self.assertEqual(trial.repeated(TABLES, [self.ONE, self.TWO]), ["Files"])
        self.assertEqual(trial.repeated(TABLES, [TABLES]), [])


LEFT = """void
Run(int n)
{
#ifdef NOBODY_HAS_THIS
	for(int i = 0; i < n; i++)
		Put(i);
#endif
	Last();
}
"""
MOVED = """#ifdef NOBODY_HAS_THIS
static void
PutAll(int n)
{
	for(int i = 0; i < n; i++)
		Put(i);
}
#endif

void
Run(int n)
{
#ifdef NOBODY_HAS_THIS
	PutAll(n);
#endif
	Last();
}
"""


class LeftOut(unittest.TestCase):
    def odd(self, new):
        return everybranch.by_logic({"src/a.cpp": (LEFT, new)}, "HEAD", None) and samewords.outside({"src/a.cpp": (LEFT, new)}) + ["logic"]

    def test_an_if_with_only_a_new_function_is_no_other_text(self):
        self.assertEqual(samewords.outside({"src/a.cpp": (LEFT, MOVED)}), [])
        self.assertTrue(samewords.outside({"src/a.cpp": (LEFT, MOVED.replace("static void\nPutAll", "static int count = 3;\nstatic void\nPutAll"))}))

    def test_the_rule_asks_every_branch(self):
        with mock.patch.object(everybranch, "check", lambda *a: (["other words"], "", [])):
            self.assertEqual(trial.same_everywhere(["src/a.cpp"]), "other words")

    def test_a_helper_that_nobody_compiles(self):
        with mock.patch.object(trial, "allows", lambda k, t=None: t == "in"), mock.patch.object(trial, "files_of", lambda *a: ["src/a.cpp"]), \
                mock.patch.object(guard, "git", lambda *a: "x\n\nRecipe: E\n"):
            with mock.patch.object(trial, "same_everywhere", lambda *a: ""):
                self.assertTrue(wrapped.excused("in"))
                self.assertFalse(wrapped.excused("out"))
            with mock.patch.object(trial, "same_everywhere", lambda *a: "another"):
                self.assertFalse(wrapped.excused("in"))

    def test_the_same_in_the_working_tree(self):
        for on, odd, may in ((True, "", True), (True, "another", False), (False, "", False), (False, "another", False)):
            with mock.patch.object(trial, "allows", lambda k, t=None: on), mock.patch.object(trial, "same_everywhere", lambda *a: odd):
                self.assertIs(wrapped.excused_now(["src/a.cpp"]), may)


class Long(unittest.TestCase):
    row = dict(id="mac-1", file="src/a.cpp", goal="smell x", start="c", start_score="5.0", target="9.0")

    def test_how_many(self):
        self.assertEqual(series.most(self.row, ""), 60)
        self.assertEqual(series.most(self.row, "the trial is over"), 20)
        self.assertEqual(series.most(dict(self.row, target=""), ""), 20)

    def test_a_list_without_a_goal_score_stays_as_it_was(self):
        import tempfile
        plain = dict.fromkeys(series.FIELDS, "x")
        with tempfile.TemporaryDirectory() as d, mock.patch.object(series.machine, "REPO", d):
            series.save([plain])
            self.assertNotIn("target", open(os.path.join(d, series.log_path())).read())
            series.save([plain, dict(plain, target="9.0")])
            rows = series.load()
            self.assertEqual([r["target"] for r in rows], ["", "9.0"])

    def close(self, score, target):
        row = dict.fromkeys(series.FIELDS, "")
        row.update(self.row, target=target, result="open")
        with mock.patch.object(series, "load", lambda: [row]), mock.patch.object(series, "save"), mock.patch.object(series, "commit"), \
                mock.patch.object(series, "steps", lambda r: []), mock.patch.object(series, "headers", lambda r: set()), \
                mock.patch.object(series, "split_step", lambda *a: None), mock.patch.object(guard, "git", lambda *a: ""), mock.patch("builtins.print"):
            return series.do_close(score)["result"]

    def test_a_series_that_misses_its_goal_is_undone(self):
        self.assertEqual(self.close(8.9, "9.0"), "undone")
        self.assertEqual(self.close(9.0, "9.0"), "kept")
        self.assertEqual(self.close(8.9, ""), "kept")


class Round(unittest.TestCase):
    def test_the_gate_asks(self):
        with open(gate.__file__, encoding="utf-8") as f:
            self.assertTrue(re.search(r"each_alone\(trial\.of_commit", f.read()))
        with mock.patch.object(gate, "known", lambda lane: {}), mock.patch.object(identical, "message", lambda c: "x\n\nLane: win\nTrial: return\n"), \
                mock.patch.object(trial, "of_commit", lambda c: "no part"), mock.patch.object(gate.unplayed, "refused", lambda *a: ""), \
                mock.patch.object(gate.callorder, "of_commits", lambda cs: []), mock.patch("builtins.print"):
            self.assertEqual(gate.check_texts("mac", ["c" * 40]), [("c" * 40, "trial: no part")])

    def test_left_out_code_is_asked_side_by_side(self):
        """The checks of steps in code that the played build leaves out take up to a minute each; a refused one goes no further"""
        with open(gate.__file__, encoding="utf-8") as f:
            self.assertTrue(re.search(r"slow = each_alone\(left_out, ", f.read()))
        with mock.patch.object(gate, "known", lambda lane: {}), mock.patch.object(identical, "message", lambda c: "x\n\nNot-proven: 3 of 3 lines\nLane: win\n"), \
                mock.patch.object(gate.unplayed, "of_commit", lambda c: [] if c[0] == "c" else ["f"]), \
                mock.patch.object(gate.unproven, "refused", lambda c: self.assertEqual(c[0], "c")), \
                mock.patch.object(gate.unplayed, "refused", lambda c, m: "other words" if c[0] == "b" else ""), \
                mock.patch.object(gate, "inside_if", lambda c: self.assertNotEqual(c[0], "b")), mock.patch.object(gate.unset, "of_commit", lambda c: ""), \
                mock.patch.object(guard, "git", lambda *a: ""), mock.patch.object(gate.callorder, "of_commits", lambda cs: []), mock.patch("builtins.print"):
            self.assertEqual(gate.check_texts("win", ["a" * 40, "b" * 40, "c" * 40]), [("b" * 40, "other words")])

    def test_the_list_for_the_mac(self):
        self.assertIn("trial.allows(trial.LEFT_OUT", open(fromwindows.__file__, encoding="utf-8").read())


if __name__ == "__main__":
    unittest.main()
