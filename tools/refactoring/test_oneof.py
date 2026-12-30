#!/usr/bin/env python
"""Tests of oneof.py: a chain of comparisons against IsOneOf(), with planted faults. No compiler."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import oneof  # noqa: E402

FILE = "src/control/a.cpp"
OLD = """#include "common.h"
#define MI_LAST (-7)
enum { A, B, C, D };

bool
IsDoor(int id)
{
	return id == A || id == B ||
#ifdef MORE
		id == MI_LAST ||
#endif
		id == CCam::FIRST || id == CCam::SECOND || id == 0x3C;
}

void
CThing::Do(CPed *ped, bool on)
{
	if (on && (ped->m_states[i].m_n == A || ped->m_states[i].m_n == B || ped->m_states[i].m_n == D))	// a remark
		Stop();
	if (m_n != A && m_n != B && m_n != C && on)
		Go();
	while (!(m_n == A || m_n == B || m_n == -1))
		m_n--;
	bool b = m_n == A || m_n == B || m_n == C || on;
	b = on ? m_n == A || m_n == B || m_n == D : b;
}
"""
NEW = """#include "common.h"
#include "OneOf.h"
#define MI_LAST (-7)
enum { A, B, C, D };

bool
IsDoor(int id)
{
	return id == A || id == B ||
#ifdef MORE
		id == MI_LAST ||
#endif
		IsOneOf(id, CCam::FIRST, CCam::SECOND, 0x3C);
}

void
CThing::Do(CPed *ped, bool on)
{
	if (on && IsOneOf(ped->m_states[i].m_n, A, B, D))	// a remark
		Stop();
	if (!IsOneOf(m_n, A, B, C) && on)
		Go();
	while (!IsOneOf(m_n, A, B, -1))
		m_n--;
	bool b = IsOneOf(m_n, A, B, C) || on;
	b = on ? IsOneOf(m_n, A, B, D) : b;
}
"""
FAULTS = (
    ("(m_n, A, B, C) || on", "(m_n, A, B, D) || on"),  # another constant
    ("(m_n, A, B, C) || on", "(m_n, A, B, C, D) || on"),  # one more
    ("CCam::SECOND, ", ""), ("CCam::SECOND", "CPed::SECOND"), ("0x3C", "0x3D"), ("A, B, -1", "A, B, 1"),
    ("(m_n, A, B, C) || on", "(m_n, B, A, C) || on"), ("(m_n, A, B, C) || on", "(m_n, A, B, B) || on"),
    ("!IsOneOf(m_n, A, B, C)", "IsOneOf(m_n, A, B, C)"), ("while (!IsOneOf", "while (IsOneOf"), ("on && IsOneOf", "on && !IsOneOf"),
    ("IsOneOf(m_n, A, B, C) || on", "IsOneOf(m_n, A, B, C) && on"), ("IsOneOf(m_n, A, B, C) || on", "IsOneOf(m_n, A, B, C)"), ("on && IsOneOf", "on || IsOneOf"),
    ("IsOneOf(m_n, A, B, C) || on", "on || IsOneOf(m_n, A, B, C)"),  # another order
    ("m_states[i]", "m_states[j]"), ("IsOneOf(ped->m_states[i].m_n", "IsOneOf(m_states[i].m_n"), ("IsOneOf(id", "IsOneOf(ID"),
    ("id == MI_LAST ||\n#endif\n\t\tIsOneOf(id, ", "#endif\n\t\tIsOneOf(id, MI_LAST, "),  # out of its #if
    ("#ifdef MORE", "#ifndef MORE"), ("(-7)", "(-8)"), ("Stop();", "Go();"), ("\tm_n--;", "\tm_n++;"), ("#include \"common.h\"\n", ""),
    ("IsOneOf(m_n, A, B, D) : b", "IsOneOf(m_n, A, B, D) ? b : b"),
)


def why(old, new, file=FILE, macros=""):
    with mock.patch.object(oneof.guard, "git", lambda *a: macros):
        return "; ".join(w for _, w, _ in oneof.check({file: (old, new)}) if w)


def line(old, new):
    return why("void F()\n{\n\t%s\n}\n" % old, "void F()\n{\n\t%s\n}\n" % new)


class OneOf(unittest.TestCase):
    def test_the_same(self):
        self.assertEqual("", why(OLD, NEW))
        with mock.patch.object(oneof.guard, "git", lambda *a: ""):
            self.assertIn("6 chains", oneof.check({FILE: (OLD, NEW)})[0][2])
        self.assertEqual("", line("b = d || (x != A && x != B && x != C);", "b = d || (!IsOneOf(x, A, B, C));"))

    def test_planted_faults(self):
        for a, b in FAULTS:
            self.assertEqual(1, NEW.count(a), a)
            self.assertNotEqual("", why(OLD, NEW.replace(a, b)), (a, b))

    def test_the_operators_beside_it(self):
        chain, call = "x == A || x == B || x == C", "IsOneOf(x, A, B, C)"
        for shape in ("b = %s;", "return %s;", "if (%s) G();", "F(%s, 1);", "b = c || %s;", "b = %s || c;", "b = c ? %s : d;", "b = c ? d : %s;", "b = %s ? c : d;"):
            self.assertEqual("", line(shape % chain, shape % call), shape)
        for shape in ("b = c && %s;", "b = %s && c;", "b = c == %s;", "b = %s == c;", "b = !%s;", "b = c | %s;", "b = c ^ %s;", "b = (bool)%s;", "b = -%s;", "b = %s | c;"):
            self.assertNotEqual("", line(shape % chain, shape % call), shape)
            if "!" not in shape:
                self.assertEqual("", line(shape % ("(%s)" % chain), shape % call), shape)
        other, call = "x != A && x != B && x != C", "!IsOneOf(x, A, B, C)"
        for shape in ("b = %s;", "b = c && %s;", "b = %s && c;", "b = c || %s;", "b = %s || c;", "b = c ? %s : d;"):
            self.assertEqual("", line(shape % other, shape % call), shape)
        for shape in ("b = c == %s;", "b = %s | c;", "b = !%s;"):
            self.assertNotEqual("", line(shape % other, shape % call), shape)
        self.assertEqual("", line("b = !(x == A || x == B || x == C) && c;", "b = !IsOneOf(x, A, B, C) && c;"))
        self.assertNotEqual("", line("b = !(x == A || x == B && x == C);", "b = !IsOneOf(x, A, B, C);"))
        self.assertNotEqual("", line("b = x == A || x == B || x == C && c;", "b = IsOneOf(x, A, B, C) && c;"))

    def test_what_may_not_be_read_once(self):
        for x in ("Next()", "x++", "*p", "a[i++]", "a[F(i)]", "(int)x", "a + b", "x = y", "\"text\"", "1.5f"):
            self.assertIn("the value is more", line("b = %s == A || %s == B || %s == C;" % (x, x, x), "b = IsOneOf(%s, A, B, C);" % x), x)
        for c in ("p->m_a", "Next()", "a[0]", "A + 1", "1.5f", "\"text\"", "*p", "a.b", "this", "x ? 1 : 2"):
            if c != "this":
                self.assertIn("no plain constant", line("b = x == A || x == B || x == %s;" % c, "b = IsOneOf(x, A, B, %s);" % c), c)

    def test_two_constants_are_no_chain(self):
        self.assertIn("only 2 constants", line("b = x == A || x == B;", "b = IsOneOf(x, A, B);"))
        self.assertIn("twice", line("b = x == A || x == B || x == A;", "b = IsOneOf(x, A, B, A);"))

    def test_macros(self):
        self.assertEqual("", why(OLD, NEW, macros="#define A 3\n#define B (1 << 2) // why\n#define D -1\n"))
        for text in ("#define A 1 | 2", "#define A(x) x", "#define A", "#define A (1) | (2)", "#define m_n x == 1 || y"):
            self.assertIn("a macro", why(OLD, NEW, macros=text + "\n"), text)
        self.assertIn("in a macro", why("#define F(x) (x == A || x == B || x == C)\n" + OLD, "#define F(x) IsOneOf(x, A, B, C)\n" + NEW))

    def test_brackets_that_matter(self):
        for a, b in (("b = (c || d) && e;", "b = c || d && e;"), ("b = c && (d || e);", "b = c && d || e;"), ("F((a, b));", "F(a, b);"), ("b = (c && d) == e;", "b = c && d == e;"), ("b = G(c || d);", "b = G c || d;")):
            self.assertNotEqual("", line(a + " z = x == A || x == B || x == C;", b + " z = IsOneOf(x, A, B, C);"), a)

    def test_the_ifs_beside_it(self):
        chain, call = "x == A || x == B || x == C", "IsOneOf(x, A, B, C)"
        for shape, same in (("b = d ||\n#ifdef M\n e ||\n#else\n f ||\n#endif\n %s;", True), ("b = d ||\n#ifdef M\n e &&\n#else\n f ||\n#endif\n %s;", False),
                            ("b = d &&\n#ifdef M\n e ||\n#endif\n %s;", False), ("b = d ||\n#ifdef M\n e &&\n#endif\n %s;", False), ("b = d ||\n#ifdef M\n#ifdef N\n e &&\n#endif\n#endif\n %s;", False),
                            ("b = %s\n#ifdef M\n || e\n#else\n || f\n#endif\n;", True), ("b = %s\n#ifdef M\n || e\n#else\n && f\n#endif\n;", False), ("b = %s\n#ifdef M\n || e\n#endif\n && f;", False),
                            ("b = d ||\n#ifdef M\n %s\n#else\n f\n#endif\n;", True), ("b = d &&\n#ifdef M\n %s\n#else\n f\n#endif\n;", False), ("b = d &&\n#ifdef M\n f\n#else\n %s\n#endif\n;", False),
                            ("b = d ||\n#ifdef M\n %s\n#else\n f\n#endif\n && e;", False), ("b = d ||\n#ifdef M\n f\n#else\n %s\n#endif\n;", True)):
            self.assertEqual(same, not line(shape % chain, shape % call), shape)

    def test_files(self):
        self.assertEqual([oneof.HELPER], [f for f, w, _ in oneof.check({oneof.HELPER: ("", oneof.HELPER_TEXT)}) if not w])
        self.assertNotEqual("", why("", oneof.HELPER_TEXT, oneof.HELPER))  # the helper alone is no step
        self.assertNotEqual("", why("", oneof.HELPER_TEXT.replace("==", "!="), oneof.HELPER))
        self.assertNotEqual("", why("", NEW))
        self.assertNotEqual("", why(NEW, NEW))
        self.assertNotEqual("", why(OLD, OLD))
        self.assertNotEqual("", why(NEW, OLD))
        self.assertNotEqual("", why(OLD, NEW.replace("bool\nIsDoor", "bool IsOneOf;\nbool\nIsDoor")))


if __name__ == "__main__":
    unittest.main(warnings="ignore")
