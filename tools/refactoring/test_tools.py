#!/usr/bin/env python
"""Tests of the campaign tools. A small stub stands in for the game: nothing is launched
that opens a window, and nothing outside a temporary folder is written.

    python tools/refactoring/test_tools.py
"""

import collections
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import backlog  # noqa: E402
import covmap  # noqa: E402
import copies  # noqa: E402
import cppscan  # noqa: E402
import drawn  # noqa: E402
import find_blocks  # noqa: E402
import gate  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import order  # noqa: E402
import outputs  # noqa: E402
import machine  # noqa: E402
import members  # noqa: E402
import randoms  # noqa: E402
import reach  # noqa: E402
import ready  # noqa: E402
import series  # noqa: E402
import settings  # noqa: E402
import splits  # noqa: E402
import tested  # noqa: E402

SRC = """#include "common.h"

int32 CFoo::ms_n = 3;

void
CFoo::Tick(CPed *ped)
{
	// a "comment" with 7
	if(ped->m_fHealth > 1.0f){
		ms_n += 2;
#ifdef FIX_BUGS
		ped->m_fHealth = 100.0f;
#endif
	}
}

CFoo::CFoo(void)
 : m_x(4)
{
}
"""

STUB = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* behaves like re3 -harness: writes a trace, stops where it differs from -harness-expect */
int main(int c, char **v) {
	const char *trace = 0, *expect = 0; int i, seed = 0, state = 0;
	for (i = 1; i < c; i++) {
		if (!strncmp(v[i], "-harness-trace=", 15)) trace = v[i] + 15;
		if (!strncmp(v[i], "-harness-expect=", 16)) expect = v[i] + 16;
		if (!strncmp(v[i], "-harness-seed=", 14)) seed = atoi(v[i] + 14);
		if (!strcmp(v[i], "-harness-state")) state = 1;
	}
	FILE *env = fopen("environment.txt", "r"); int shift = 0;
	if (env) { fscanf(env, "%d", &shift); fclose(env); }
	if (NOSTART) { FILE *n = fopen("starts.txt", "a+"); int k = 0; fseek(n, 0, 0); while (fgetc(n) != EOF) k++; fputc('x', n); fclose(n); if (k < NOSTART) return 1; }
	int bug = BUG;
	if (ONCE) { FILE *n = fopen("odd.txt", "a+"); int k = 0; fseek(n, 0, 0); while (fgetc(n) != EOF) k++; fputc('x', n); fclose(n); bug = ONCE == 1 ? k == 0 : k % 7 == 0; }
	if (!NODRAWS) { char name[600]; sprintf(name, "%s.draws.csv", trace); FILE *d = fopen(name, "w"); fprintf(d, "frame,state2d\n0,%d\n", OTHERDRAWS); fclose(d); }
	if (state && STATE) { char name[600]; sprintf(name, "%s.state.csv", trace); FILE *d = fopen(name, "w"); fprintf(d, "frame,shadows,peds\n0,1,1\n1,%d,1\n", STATE); fclose(d); }
	FILE *t = fopen(trace, "w"), *e = expect ? fopen(expect, "r") : 0;
	for (i = 0; i < 10; i++) {
		char line[64], want[64];
		sprintf(line, "%d,%d\n", i, i * seed + shift + (i == 6 ? bug : 0));
		fputs(line, t);
		if (e && (!fgets(want, 64, e) || strcmp(line, want))) { fprintf(t, "# diverged at frame %d\n", i); return 0; }
	}
	if (!CRASH) fprintf(t, "# end frames=10\n"); else fprintf(t, "# crash: stub\n");
	return 0;
}
"""


def setUpModule():
    """What the tools keep for their next call goes to a folder of the tests' own."""
    import replayed
    global kept
    kept = replayed.KEPT, tempfile.mkdtemp()
    for f in os.listdir(kept[0]) if os.path.isdir(kept[0]) else ():
        if re.match(r"switches-\w+\.json$", f):  # the real table takes a minute to make
            shutil.copy(os.path.join(kept[0], f), kept[1])
    replayed.KEPT = kept[1]


def tearDownModule():
    import replayed
    replayed.KEPT = kept[0]
    shutil.rmtree(kept[1], ignore_errors=True)


class Scan(unittest.TestCase):
    def test_functions(self):
        self.assertEqual([f.name for f in cppscan.functions(SRC)], ["CFoo::Tick", "CFoo::CFoo"])

    def test_changed(self):
        after = SRC.replace("ms_n += 2;", "Bump();").replace("void\nCFoo::Tick", "static void\nBump(void)\n{\n\tCFoo::ms_n += 2;\n}\n\nvoid\nCFoo::Tick")
        self.assertEqual(cppscan.changed_functions(SRC, after), (["CFoo::Tick", "Bump"], False))
        self.assertEqual(cppscan.changed_functions(SRC, SRC.replace("ms_n = 3", "ms_n = 4")), ([], True))
        self.assertEqual(cppscan.changed_functions(SRC, SRC.replace("\n", "\r\n")), ([], False))

    def test_two_alternative_headers(self):
        text = "#ifdef A\nvoid C::F(int a,\n int b)\n#else\nvoid C::F(int a)\n#endif\n{\n}\n#endif\n\nvoid\nC::G()\n{\n}\n"
        self.assertEqual([(f.name, f.start, f.end) for f in cppscan.functions(text)], [("C::F", 1, 8), ("C::G", 11, 14)])
        self.assertEqual(cppscan.functions("#ifdef A\nclass ALIGN(16) C\n#else\nclass C\n#endif\n{\n\tint a;\n};\n"), [])

    def test_header_of_a_real_function(self):
        found = []  # a split may have moved it
        for rel in ["src/control/CarCtrl.cpp"] + [r for r in splits.load() if splits.root(r) == "src/control/CarCtrl.cpp"]:
            path = os.path.join(machine.REPO, rel)
            if os.path.exists(path):
                with open(path, encoding="utf-8", errors="replace") as f:
                    found += [x.name for x in cppscan.functions(f.read())]
        self.assertEqual(found.count("CCarCtrl::PickNextNodeToChaseCar"), 1)

    def test_numbers(self):
        self.assertEqual(cppscan.number("0x10"), cppscan.number("16"))
        self.assertNotEqual(cppscan.number("1.0f"), cppscan.number("1.0"))
        self.assertNotEqual(cppscan.number("010"), cppscan.number("10"))


class Guard(unittest.TestCase):
    def removed(self, after, **kw):
        return guard.compare(SRC, after, **kw)[0]

    def test_same(self):
        self.assertEqual(self.removed(SRC.replace("\t", "    ")), [])

    def test_literal(self):
        self.assertTrue(self.removed(SRC.replace("100.0f", "100.1f")))
        self.assertTrue(self.removed(SRC.replace("1.0f", "1.0")))

    def test_comment_is_ignored(self):
        self.assertEqual(self.removed(SRC.replace("with 7", "with 8")), [])

    def test_operator(self):
        self.assertTrue(self.removed(SRC.replace("+= 2", "-= 2")))

    def test_moved_out_of_ifdef(self):
        moved = SRC.replace("#ifdef FIX_BUGS\n\t\tped->m_fHealth = 100.0f;\n#endif",
                            "\t\tped->m_fHealth = 100.0f;\n#ifdef FIX_BUGS\n#endif")
        self.assertIn("inside ifdef FIX_BUGS", self.removed(moved)[0])

    def test_the_copy_that_stays_stands_further_out(self):
        """Recipe D, CTimer::Update: one copy inside `#ifdef _WIN32`, the other behind it. What stays is compiled wherever the removed one was."""
        old = "#ifndef PS2\nvoid f()\n{\n#ifdef _WIN32\n\tif(a)\n\t\tx = b * 50.0f;\n\telse\n#endif\n\t\ty = b * 50.0f;\n}\n#endif\n"
        new = "#ifndef PS2\nfloat g(float b)\n{\n\treturn b * 50.0f;\n}\nvoid f()\n{\n#ifdef _WIN32\n\tif(a)\n\t\tx = g(b);\n\telse\n#endif\n\t\ty = g(b);\n}\n#endif\n"
        self.assertEqual(guard.compare(old, new, True)[0], [])
        self.assertNotEqual(guard.compare(old, new)[0], [])  # only for the recipes that take a copy out
        inside = "#ifndef PS2\n#ifdef _WIN32\nfloat g(float b)\n{\n\treturn b * 50.0f;\n}\n#endif\n" + new[new.index("void f()"):]
        for a, b in ((old, new.replace("50.0f", "60.0f")), (old, old.replace("y = b * 50.0f", "y = 0")), (old, inside),  # the inner one alone is not enough
                     (old, new.replace("ifndef PS2", "ifndef PS3")), (old, new.replace("ifndef PS2", "ifdef PS2")),
                     (old.replace("y = b * 50.0f", "y = b"), old.replace("y = b * 50.0f", "y = 7").replace("x = b * 50.0f", "x = b").replace("7", "b * 50.0f")),  # moved out, no second copy
                     (old, new.replace("#ifdef _WIN32\n", "").replace("\telse\n#endif", "\telse"))):  # a line with # is no copy
            self.assertNotEqual(guard.compare(a, b, True)[0], [], b)

    def test_one_switch_in_other_words(self):
        """The #else of `#ifdef X` is `#ifndef X`, and `#if defined(X)` is `#ifdef X`."""
        old = "void f()\n{\n#ifdef X\n\ta(1);\n#else\n\tb(2);\n#endif\n}\n"
        new = "#%s\nvoid g()\n{\n\t%s\n}\n#endif\nvoid f()\n{\n#ifdef X\n\t%s\n#else\n\t%s\n#endif\n}\n"
        ok = lambda a, b: self.assertEqual(guard.compare(a, b)[0], [], b)  # noqa: E731
        bad = lambda a, b: self.assertTrue(guard.compare(a, b)[0], b)  # noqa: E731
        for no in ("ifndef X", "if !defined(X)", "if !defined X", "if ! defined ( X )", "if !(defined(X))"):
            ok(old, new % (no, "b(2);", "a(1);", "g();"))
            bad(old, new % (no, "a(1);", "g();", "b(2);"))  # planted: under the other condition
        for yes in ("ifdef X", "if defined(X)", "if defined X"):
            ok(old, new % (yes, "a(1);", "g();", "b(2);"))
            bad(old, new % (yes, "b(2);", "a(1);", "g();"))
        for other in ("ifndef Y", "if !defined(X) && !defined(Y)", "if !defined(X) || defined(Y)", "if !X", "if X == 0", "if !(defined(Y))", "if !(defined(X) || defined(Y))"):
            bad(old, new % (other, "b(2);", "a(1);", "g();"))
        # nested, and the #else of an #ifndef
        deep = "void f()\n{\n#ifndef Y\n#ifndef X\n\ta(1);\n#else\n\tb(2);\n#endif\n#else\n\tc(3);\n#endif\n}\n"
        apart = "#ifdef X\n#if !defined(Y)\nvoid g()\n{\n\tb(2);\n}\n#endif\n#endif\n" + deep.replace("\tb(2)", "\tg()")
        bad(deep, apart)  # the order of the two is not the same: as before
        apart = "#if !defined(Y)\n#ifdef X\nvoid g()\n{\n\tb(2);\n}\n#endif\n#endif\n" + deep.replace("\tb(2)", "\tg()")
        ok(deep, apart)
        bad(deep, apart.replace("#ifdef X", "#ifndef X", 1))
        bad(deep, apart.replace("!defined(Y)", "defined(Y)"))
        # numbers, && and || stay as they were written, and so does what follows an #elif
        for c in ("if X", "if defined(X) && defined(Y)", "if GTA_VERSION >= 3"):
            a = old.replace("ifdef X", c)
            ok(a, a)
            bad(a, a.replace(c, "ifndef X").replace("a(1)", "Q").replace("b(2)", "a(1)").replace("Q", "b(2)"))
        a = old.replace("#else", "#elif defined(Y)")
        bad(a, a.replace("#elif defined(Y)", "#else"))
        self.assertEqual([guard.cppscan.plainly(c) for c in ("else of ifdef X", "else of ifndef X", "else of if !defined(X)", "else of if defined(X) && Y", "if defined(X)", "if X")],
                         ["ifndef X", "ifdef X", "ifdef X", "else of if defined(X) && Y", "ifdef X", "if X"])

    def test_the_other_half(self):
        """`#if !(X)` is the #else of `#if X`, however long X is."""
        plainly, branch = guard.cppscan.plainly, guard.cppscan.branch
        long = "defined A || defined(B)"
        self.assertEqual([plainly(c) for c in ("if !(%s)" % long, "if ! (%s)" % long, "else of if !(%s)" % long, "if !(defined A)", "if !(A > 2)", "if !(!(A))", "if !((A) && (B))")],
                         ["else of if " + long, "else of if " + long, "if " + long, "ifndef A", "else of if A > 2", "if A", "else of if (A) && (B)"])
        for c in ("if !(A) || B", "if !(A) || !(B)", "if !A", "if (!(A))", "elif !(A)", "if !()"):
            self.assertEqual(plainly(c), c)
        self.assertEqual([plainly(c) for c in ("if !(A) && B", "if !(A) && (B)")], ["elif B after if A", "elif (B) after if A"])  # test_secondhalf.py
        self.assertEqual(branch(["if " + long, "else"]), branch(["if !(%s)" % long]))
        self.assertEqual(branch(["if !(%s)" % long, "else"]), branch(["if " + long]))
        self.assertEqual([branch(c) for c in (["ifdef X", "else"], ["if !(defined X)"], ["ifndef X"], ["if X"], ["if X", "elif Y"], ["if X", "elif Y", "else"])],
                         ["ifndef X", "ifndef X", "ifndef X", "if X", "if X / elif Y", "if X / elif Y / else"])
        for other in ("if !(defined A || defined C)", "if !(defined A)", "if !(defined(A) || defined(B))", "if !(defined B || defined(A))", "if " + long, "if !(%s) && C" % long, "if !defined A || defined(B)"):
            self.assertNotEqual(branch(["if " + long, "else"]), branch([other]), other)

    def test_guard_clause_is_only_added(self):
        removed, added = guard.compare(SRC, SRC.replace("ms_n += 2;", "if(ms_n == 0) return;\n\t\tms_n += 2;"))
        self.assertEqual((removed, len(added)), ([], 1))

    def test_dedup(self):
        twice = SRC.replace("ms_n += 2;", "ms_n += 2; ms_n += 2;")
        self.assertTrue(guard.compare(twice, SRC)[0])
        self.assertEqual(guard.compare(twice, SRC, dedup=True)[0], [])


class Tested(unittest.TestCase):
    A = "int f()\n{\n\tif(a){\n\t\tb();\n\t}\n\tc();\n}\n"

    def test_moved_indentation_is_no_change(self):
        self.assertEqual(tested.changed_lines(self.A, self.A.replace("\t\tb", "\tb")), set())

    def test_changed_line_and_mapping(self):
        b = "// new\n" + self.A.replace("c();", "d();")
        self.assertEqual(tested.changed_lines(self.A, b), {6})
        m = tested.mapping(self.A, b)
        self.assertEqual((m[5], m.get(7)), (4, None))

    def test_full_run_wins_over_the_sample(self):
        r = tested.load({"src/peds/Ped.cpp"})["src/peds/Ped.cpp"]
        self.assertEqual(sum(sum(c.values()) for c in r.values()), 2312)

    def test_judge(self):
        self.assertEqual([tested.judge(*x) for x in ((0, 0), (0, 1), (1, 2), (1, 1))],
                         ["no mutants", "FAIL", "SENSITIVE", "ok"])


class Randoms(unittest.TestCase):
    def count(self, statement, extra=""):
        return [x[:3] for x in randoms.find(extra + "void\nf(void)\n{\n\tint i;\n\t%s\n}\n" % statement)]

    def test_two_in_one_expression(self):
        self.assertEqual(self.count("x = (CGeneral::GetRandomNumberInRange(0, 1) + b) *\n\t\tCGeneral::GetRandomNumber();"),
                         [("f", 5, 2)])
        self.assertEqual(self.count("g(myrand(), h(myrand()));"), [("f", 5, 2)])

    def test_order_is_fixed(self):
        for s in ("a = myrand();\n\tb = myrand();", "if(myrand() & 1)\n\t\ta = myrand();", "a = myrand(); // + myrand()"):
            self.assertEqual(self.count(s), [], s)

    def test_through_a_function_of_the_file(self):
        self.assertEqual(self.count("a = pick() + pick();", "static int\npick(void)\n{\n\treturn myrand();\n}\n"), [("f", 10, 2)])

    def test_argument_before_its_function(self):
        self.assertEqual(self.count("pick(myrand());", "static void\npick(int a)\n{\n\tb = myrand();\n}\n"), [])

    def test_change(self):
        b = "void\nf(void)\n{\n\tif(a && b)\n\t\tg(myrand(), myrand());\n}\nvoid\nh(void)\n{\n\tc();\n}\n"
        self.assertTrue(randoms.in_change(b, b.replace("a && b", "both(a, b)")))
        self.assertFalse(randoms.in_change(b, b.replace("c()", "d()")))


class Ready(unittest.TestCase):
    def test_bars(self):
        from collections import Counter as C
        r = {"good.cpp": {"f": C(killed=5, survived=1), "few": C(killed=4), "weak": C(killed=2, survived=4)},
             "low.cpp": {"f": C(killed=5, survived=1), "g": C(survived=5)}, "none.cpp": {"f": C(no_coverage=9)}}
        self.assertEqual([x[:4] for x in ready.rows(r)], [["good.cpp", "f", 6, 5]])
        self.assertEqual([f for f, _ in ready.blocked(["good.cpp", "low.cpp", "none.cpp", "new.cpp"], r)], ["low.cpp"])


def compiler():
    try:
        return identical.Compiler() if machine.WINDOWS else None
    except RuntimeError:
        return None


class Identical(unittest.TestCase):
    OLD = "#ifdef A\nint\nF(int a)\n{\n\treturn a;\n}\n#else\nint x;\n#endif\n"

    def test_static_variables_in_other_blocks(self):
        """A block fewer before a static variable renames it; another variable's use still shows."""
        try:
            cc = identical.Compiler()
        except (RuntimeError, OSError):
            self.skipTest("no build with this compiler here")
        old = "int g(int*);\nint f(int a)\n{\n\tif(a){ g(0); }\n\tif(a > 2){ static int n; g(&n); }\n\tif(a > 3){ static int n; return g(&n); }\n\treturn 1;\n}\n"
        one, two = "\tif(a > 2){ static int n; g(&n); }\n", "\tif(a > 3){ static int n; return g(&n); }\n"
        go = lambda text: identical.compile_text(cc, "src/core/World.cpp", text.encode())  # noqa: E731
        self.assertEqual(identical.differences(go(old), go(old.replace("if(a){ g(0); }", "if(a) g(0);"))), [])
        shared = old.replace(one, "\tstatic int n;\n" + one.replace("static int n; ", "")).replace(two, two.replace("static int n; ", ""))
        self.assertNotEqual(identical.differences(go(old), go(shared)), [])

    MILES = "src/audio/sampman_miles.cpp"
    MSS = "#ifdef AUDIO_MSS\n#include <windows.h>\n#include \"mss.h\"\nint gTotal;\nint Load(int a, int b)\n{\n\tif(a > 1 && b > 2)\n\t\tgTotal += AIL_startup() * a - b;\n" \
          "\treturn gTotal;\n}\nint Other(int a)\n{\n\treturn a * 7 + AIL_startup();\n}\n#endif\n"

    def compared(self, old, new, rows=None, **patches):
        """identical.check of {file: text} before and after; `rows`: the recorded splits."""
        import splits
        rows = {f: {"new_file": f, "original": o} for f, o in (rows or {}).items()}
        with tempfile.TemporaryDirectory() as d:
            for side, files in (("old", old), ("new", new)):
                for f, text in files.items():
                    os.makedirs(os.path.dirname(os.path.join(d, side, f)), exist_ok=True)
                    identical.write(os.path.join(d, side, f), text)
            with mock.patch.object(identical, "snapshot", lambda c: os.path.join(d, c)), mock.patch.object(splits, "load", lambda tip=None: rows), \
                    mock.patch.object(splits, "split_problem", lambda *a: None):
                return identical.check(compiler(), sorted(set(old) | set(new)), "old", "new")

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_file_the_played_build_leaves_empty(self):
        """sampman_miles.cpp is compared as AUDIO_MSS sees it, and stays empty for the game."""
        old, miles = self.MSS, self.MILES
        helper = old.replace("int Load(", "static bool Both(int a, int b)\n{\n\treturn a > 1 && b > 2;\n}\nint Load(").replace("if(a > 1 && b > 2)", "if(Both(a, b))")
        self.assertIn("AUDIO_MSS instead of AUDIO_OAL", self.compared({miles: old}, {miles: helper}))
        wrong = {"another operator": old.replace("a > 1", "a >= 1"), "differs": helper.replace("b > 2;", "b < 2;"),
                 "no longer empty": old + "int gLeft = 3;\n"}
        for name, text in wrong.items():
            with self.subTest(name), self.assertRaises(identical.Refused):
                self.compared({miles: old}, {miles: text})
        with self.assertRaisesRegex(identical.Refused, "does not compile with AUDIO_MSS"):
            self.compared({miles: old.replace("AIL_startup() *", "AIL_none() *")}, {miles: old})

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_file_split_off_an_empty_one(self):
        old, miles, new = self.MSS, self.MILES, "src/audio/sampman_miles_other.cpp"
        i, j = old.index("int Other("), old.index("#endif")
        other = "#ifdef AUDIO_MSS\n#include <windows.h>\n#include \"mss.h\"\n" + old[i:j] + "#endif\n"
        self.assertIn("AUDIO_MSS", self.compared({miles: old}, {miles: old[:i] + old[j:], new: other}))
        with self.assertRaisesRegex(identical.Refused, "Other differs"):
            self.compared({miles: old}, {miles: old[:i] + old[j:], new: other.replace("* 7", "* 6")})
        # a later step in the new file is known by the recorded split; without it, it counts as switched off
        later = other.replace("a * 7 + AIL_startup()", "AIL_startup() * 0 + a")
        with self.assertRaisesRegex(identical.Refused, "not the same code"):
            self.compared({new: other}, {new: later}, {new: miles})
        self.assertEqual((identical.other_home(miles), identical.other_home("src/audio/sampman_oal.cpp")), (miles, None))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_file_split_off_is_known_without_being_told(self):
        """everyswitch.py compiled the parts of sampman_miles.cpp with AUDIO_OAL and called them broken."""
        import everyswitch
        import splits
        part, told = "src/audio/sampman_milesBanks.cpp", []
        rows = {part: [{"new_file": part, "original": self.MILES, "before": "x"}]}
        with mock.patch.object(identical, "other_home", lambda f, tip=None, rows=None: self.MILES if f in (part, self.MILES) else None), \
                mock.patch.object(splits, "load", lambda tip=None: rows):
            cc = compiler()
            self.assertNotIn("AUDIO_OAL", cc.options(part))
            self.assertIn("AUDIO_MSS", cc.options(part))
            self.assertIn("AUDIO_OAL", cc.options("src/core/Game.cpp"))
            self.assertIn("AUDIO_OAL", cc.options(part, True))
        with mock.patch.object(identical.Compiler, "learn", lambda s, files, tip=None, original=None: told.append(tip)), \
                mock.patch.object(everyswitch, "Tree", side_effect=KeyError), mock.patch.object(everyswitch.shutil, "rmtree"), self.assertRaises(KeyError):
            everyswitch.check("new", "old", 1)
        self.assertEqual(told, ["new", "old"])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_options_of_every_other_file(self):
        cc = compiler()
        cc.learn([], None)
        self.assertEqual(cc.options("src/audio/sampman_oal.cpp"), cc.options("src/audio/sampman_oal.cpp", True))
        self.assertIn("AUDIO_OAL", cc.options("src/audio/sampman_oal.cpp"))
        self.assertNotIn("AUDIO_OAL", cc.options(self.MILES))
        self.assertIn("with AUDIO_MSS instead of AUDIO_OAL)", identical.trailer(cc, files=[self.MILES]))
        self.assertNotIn("AUDIO", identical.trailer(cc, files=["src/audio/sampman_oal.cpp"]))

    def test_switched_off_code(self):
        a, seen = self.OLD, {2, 3, 4, 5, 6}
        self.assertIsNone(identical.first_change(identical.unseen(a, seen), identical.unseen(a.replace("return a", "return +a"), seen)))
        self.assertEqual(identical.first_change(identical.unseen(a, seen), identical.unseen(a.replace("int x", "int y"), seen)), (8, "int x;"))
        self.assertEqual(identical.first_change(identical.unseen(a, seen), identical.unseen(a.replace("ifdef A", "ifdef B"), seen))[0], 1)

    def test_outside_functions(self):
        old = identical.outside("static int F(int a);\nint table[] = { 1, 2 };\n")
        self.assertEqual([n for n, _ in old], [2])

    def test_asserts_keep_their_text(self):
        text = b'#line 5 "x.cpp"\nre3_assert("a == \\"b\\"", "f:\\\\x.cpp", 5, __FUNCTION__), n = 5;\n'
        self.assertEqual(identical.neutral(text), b're3_assert("a == \\"b\\"", "",0, __FUNCTION__), n = 5;\n')
        # the line number that librw puts into a text; another text with a number stays as it is
        text = b'm = New(3, 4, "file: " "R\\\\a.cpp" " line: " "369");\nf("line: " "12");\n'
        self.assertEqual(identical.neutral(text), text.replace(b"369", b"0"))

    def test_visible_lines(self):
        text = b'#line 3 "C:\\\\t\\\\src\\\\a.h"\nint a;\n\nint b;\n#line 1 "C:\\\\other.h"\nint c;\n'
        self.assertEqual(dict(identical.visible(text, "C:\\t")), {"SRC/A.H": {3, 5}})

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_object_files(self):
        cc = compiler()

        def differ(a, b):
            a, b = [identical.compile_text(cc, "src/renderer/Sprite.cpp", t.encode()) for t in (a, b)]
            return identical.differences(a, b)
        old = "extern int g(const char*); int f(int a) { if(a > 3 && a < 9) return g(\"%s one\"); return 0; }\n" % ("x" * 60)
        helper = "static bool In(int a) { return a > 3 && a < 9; }\n" + old.replace("a > 3 && a < 9", "In(a)")
        self.assertEqual(differ(old, helper), [])
        self.assertTrue(differ(old, old.replace("a < 9", "a < 8")))
        self.assertTrue(differ(old, helper.replace("static bool", "bool")))
        self.assertTrue(differ(old, old.replace("one", "two")), "strings with the same beginning")
        data = "float t[] = { 1.0f, 2.0f }; float h(int i) { return t[i] * 3.0f; }\n"
        self.assertTrue(differ(data, data.replace("2.0f", "2.5f")))
        self.assertTrue(differ(data, data.replace("3.0f", "3.5f")))


    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_split_with_lambdas_of_the_library(self):
        cc = compiler()
        whole = "#include <string>\n%s"
        see = lambda t: identical.compile_text(cc, "src/renderer/Sprite.cpp", (whole % t).encode(), identical.pieces, " /Od")  # noqa: E731
        types = "typedef std::string S; int use(int (*)(int)); "
        f = "void F(S &s) { s.append(\"abc\", 3); s.push_back('x'); } "
        g = "void G(S &s) { s.append(\"abcd\", 4); } "
        own = "int H(int n) { return use([](int a) { return a * 3; }) + n; } "
        # the numbers are those of one compiled file: another lambda before it changes them
        first = "inline int Before(int n) { return use([](int a) { return a + 1; }) + n; } int B(int n) { return Before(n); } "
        whole = "#include <stddef.h>\nint use(int (*)(int)); " + first + "\n#include <string>\n%s"
        old = see(types + f + g + own)
        whole = "#include <string>\n%s"
        new = see(types + g + own)
        lambdas = lambda x: sorted(set(identical.LAMBDA.findall(" ".join(x))))  # noqa: E731
        self.assertTrue([n for n in new if "basic_string" in n and lambdas([n])])
        self.assertNotEqual([n for n in new if "Reallocate_grow" in n and n not in old], [])
        a, b = identical.library_lambdas(old), identical.library_lambdas(new)
        shared = [n for n in b if "lambda_std_" in n]
        self.assertTrue(shared)
        for n in shared:
            self.assertEqual(a[n], b[n])
        # a lambda of the game keeps its number, also in a function that takes a type of std::
        game = identical.library_lambdas(see(types + "void K(S &s) { use([](int a) { return a * 7; }); } "))
        self.assertTrue([n for n in game if n.startswith("??R<lambda_") and "std_" not in n])
        self.assertFalse(identical.in_std("?K@@YAXAAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z"))
        # other code in the lambda: another name, so the function that uses it is refused
        l = "??R" + lambdas([next(n for n in new if "Reallocate_grow_by" in n)])[0]
        l = next(n for n in new if n.startswith(l))
        p = new[l]
        broken = dict(new)
        broken[l] = p._replace(value={k: (v[0], v[1][:-1] + b"\x90") + tuple(v[2:]) for k, v in p.value.items()})
        self.assertFalse(any(d.startswith("lambda") for d in identical.split_differences(new, {"b.cpp": new})))
        self.assertEqual(identical.split_differences(new, {"b.cpp": new}), [])
        self.assertNotEqual(identical.split_differences(new, {"b.cpp": broken}), [])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_split(self):
        cc = compiler()
        see = lambda t: identical.compile_text(cc, "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        types = "struct T { int a, b; }; extern int count; int G(T *t); int F(T *t); "
        f, g = "int F(T *t) { return Small(t->b) + count; } ", "int G(T *t) { static int calls = 5; return F(t) + calls++; } "
        small, data = "static int Small(int a) { return a * 2; } ", "int count = 7; float zeros[4]; "
        old = see(types + small + data + f + g)

        def ask(a, b):
            return identical.split_differences(old, {"a.cpp": see(types + a), "b.cpp": see(types + b)}, {"F", "G", "Small"})
        self.assertEqual(ask(small + data + f, g), [])
        self.assertEqual(ask(g, data + small + f), [])  # another order, other places in .data
        self.assertEqual(ask(small + data + f, small + "int (*use)(int) = Small; " + g), ["use is new in b.cpp"])  # the copy is fine
        self.assertEqual(ask(small + data + f, g.replace("+ calls", "- calls")), ["G differs in b.cpp"])
        self.assertEqual(ask(small + data + f.replace("t->b", "t->a"), g), ["F differs in a.cpp"])
        self.assertEqual(ask(small + data + f, ""), ["G is gone", "calls in G is gone"])
        self.assertEqual(ask(small + data + f, small + f + g), ["F is there 2 times: a.cpp, b.cpp"])
        self.assertEqual(ask(small + data + f, data + g), ["count is there 2 times: a.cpp, b.cpp", "zeros is there 2 times: a.cpp, b.cpp"])
        self.assertEqual(ask(small + data.replace("7", "8") + f, g), ["count differs in a.cpp"])
        self.assertEqual(ask(small + data + f, g.replace("= 5", "= 6")), ["calls in G differs in b.cpp"])
        # an extern line: the type is part of the compiled name
        old = see("int far = 1; " + types + "int H() { return far; }")
        for line, want in (("extern int far; ", []), ("extern float far; ", ["H differs in b.cpp"])):
            self.assertEqual(identical.split_differences(old, {"a.cpp": see("int far = 1; "), "b.cpp": see(line + types + "int H() { return far; }")}), want)
        old = see(types + small + data + f + g)
        # the same text means something else in a file with another type or macro
        moved = identical.split_differences(old, {"a.cpp": see(types + small + data + f), "b.cpp": see(
            types.replace("int a, b", "int b, a") + g)}, ())
        self.assertEqual(moved, [])  # G does not look into T
        moved = identical.split_differences(old, {"a.cpp": see(types.replace("int a, b", "int b, a") + small + data + f), "b.cpp": see(types + g)}, ())
        self.assertEqual(moved, ["F differs in a.cpp"])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_lambdas(self):
        """A declaration before them renames all lambdas. That is no change, another body is one."""
        cc = compiler()
        see = lambda t: identical.compile_text(cc, "src/renderer/Sprite.cpp", t.encode())  # noqa: E731
        text = "struct G { void A();%s }; typedef int (*F)(int); void Menu(F, F); void H() { Menu([](int a) { return a * %d; }, [](int a) { return a - %d; }); }"
        old = see(text % ("", 5, 7))
        self.assertNotEqual(old, {})
        self.assertIsNone(identical.differences(old, see(text % (" void New();", 5, 7))) or None)
        for a, b in ((6, 7), (5, 8), (7, 5)):
            self.assertIn("lambda no. ", " ".join(identical.differences(old, see(text % (" void New();", a, b)))))
        swapped = text.replace("a * %d", "a - %d", 1).replace("[](int a) { return a - %d; })", "[](int a) { return a * %d; })")
        self.assertTrue(identical.differences(old, see(swapped % ("", 7, 5))))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_split_and_start_up(self):
        cc = compiler()
        see = lambda t: identical.compile_text(cc, "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        v = "struct V { float x; V(float a) { x = a; } }; float Far(); extern float other; "
        own = see(v + "V one(2.0f);")
        objects, problems = identical.early_objects(own)
        self.assertEqual((len(objects), problems), (1, []))
        for bad in ("V one(Far());", "V one(other);", "float here = 3; V one(here++);"):
            self.assertTrue(identical.early_objects(see(v + bad))[1], bad)
        graph = lambda *ps: {n: identical.runs(n, p, {"?Use@@YAMXZ"}) for q in ps for n, p in q.items()}  # noqa: E731
        early = see(v + "extern V one; float Use() { return one.x; } float now = Use();")
        late = see(v + "extern V one; float Use() { return one.x; }")
        self.assertEqual(len(identical.early_use(graph(own, early), objects)), 1)
        self.assertEqual(identical.early_use(graph(own, late), objects), [])
        stored = see(v + "extern V one; float Use() { return one.x; } float (*Pick())() { return Use; } float (*use)() = Pick();")
        self.assertEqual(identical.early_use(graph(own, stored), objects), [])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_split_with_copied_constants(self):
        cc = compiler()
        see = lambda t: identical.compile_text(cc, "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        c = "struct C { int r, g; C(int r, int g) : r(r), g(g) { } }; const C ONE(1, 2); const C TWO(ONE.r, 3); const C THREE = TWO; "
        f, g, names = "int F() { return ONE.r + TWO.g; } ", "int G() { return THREE.r; } ", ("ONE", "TWO", "THREE")
        a, b = see(c + f), see(c + g)
        self.assertEqual(identical.split_differences(see(c + f + g), {"a.cpp": a, "b.cpp": b}, (), names), [])
        self.assertTrue(identical.split_differences(see(c + f + g), {"a.cpp": a, "b.cpp": b}))
        self.assertTrue(identical.split_differences(see(c + f + g), {"a.cpp": a, "b.cpp": see(c.replace("(1, 2)", "(1, 4)") + g)}, (), names))
        objects, problems = identical.early_objects(b, names)
        self.assertEqual((len(objects), problems), (3, []))
        self.assertTrue(identical.early_objects(b)[1])  # one uses another
        graph = lambda *ps: {n: identical.runs(n, p, {"?G@@YAHXZ"}) for q in ps for n, p in q.items()}  # noqa: E731
        self.assertEqual(identical.early_use(graph(b), objects), [])
        self.assertEqual(len(identical.early_use(graph(b, see("int G(); int now = G();")), objects)), 1)  # used before main
        self.assertEqual(len(identical.early_use(graph(see(c + g + "int now = THREE.r; ")), objects)), 1)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_constants_of_the_same_name(self):
        """a.cpp was split into itself and b.cpp. Both have ONE; TWO is in a.cpp only and reads ONE."""
        cc = compiler()
        see = lambda t: identical.compile_text(cc, "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        kind = "struct C { int r, g; C(int r, int g) : r(r), g(g) { } }; "
        c = kind + "const C ONE(1, 2); "
        a, b = see(c + "const C TWO = ONE; int F() { return TWO.r; } "), see(c + "int G() { return ONE.r; } ")

        def used(third, own=True, b=b, names=("ONE",)):
            parts, moved = {"a.cpp": a, "b.cpp": b, "c.cpp": see(third)}, {}
            for f in ("a.cpp", "b.cpp"):
                objects, problems = identical.early_objects(parts[f], ("ONE", "TWO"))
                self.assertEqual(problems, [])
                moved.update({identical.node(f, s, parts[f]): identical.node(f, o, parts[f]) for s, o in objects.items() if identical.object_of(s, names) or f == "b.cpp"})
            stays = {identical.node("a.cpp", n, a) for n in a if identical.START in n}
            return [n.replace("\0", " ") for n in identical.early_use(identical.merged(parts), moved, stays if own else ())]
        self.assertEqual(used("int H() { return 1; }"), [])
        self.assertEqual([n[:5] for n in used("int H() { return 1; }", False)], ["a.cpp"])  # TWO's own start-up code reads it
        # an earlier split has a copy too, with start-up code of its own
        self.assertEqual(used(c + "const C TWO = ONE; int H() { return TWO.r + ONE.g; }"), [])
        self.assertEqual(used(c + "static int Mine() { return ONE.r; } int now = Mine();"), [])
        # another file really uses one of them before main, also in code with a name that is in a.cpp too
        self.assertEqual([n[:5] for n in used("int G(); int now = G();")], ["b.cpp"])
        self.assertEqual([n[:5] for n in used(kind + "int G(); const C TWO(G(), 1); int H() { return TWO.r; }")], ["b.cpp"])
        self.assertEqual([n[:5] for n in used(c + "int G(); int now = G() + ONE.r;")], ["b.cpp"])
        # a shared one is one thing for all files, whether a header or the file says `extern`
        shared = see(kind + "extern const C ALL; const C ALL(1, 2); int G() { return ALL.r; }")
        reads = kind + "extern const C ALL; int now = ALL.r;"
        self.assertEqual(len(used(reads, b=shared)), 1)
        self.assertEqual(used(kind + "const C ALL(3, 4); int now = ALL.r;", b=shared), [])  # its own of that name

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_static_variable_of_a_copied_function(self):
        cc = compiler()
        see = lambda t: identical.compile_text(cc, "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        n, f, g = "static int Next() { static int n; return ++n; } ", "int F() { return Next(); } ", "int G() { return Next(); } "
        self.assertEqual(identical.split_differences(see(n + f + g), {"a.cpp": see(n + f), "b.cpp": see(n + g)}), ["n in Next is there 2 times: a.cpp, b.cpp"])

    def test_table_of_files(self):
        text = ready.file_table([["b.cpp", "f", 3, 1, "0.33", 0], ["b.cpp", "g", 1, 0, "0.00", 0], ["a.cpp", "h", 2, 2, "1.00", 0]])
        self.assertIn("2 files, 6 faults tested, 3 noticed (50%), 1 files under 50%.", text)
        self.assertLess(text.index("| b.cpp | 4 | 1 | 25% |"), text.index("| a.cpp | 2 | 2 | 100% |"))

    def test_untested_splits(self):
        import step
        with mock.patch.object(ready, "measure", lambda: {}), mock.patch.object(ready, "file_scores", lambda r: {"a.cpp": 0.4, "b.cpp": 0.6}), \
                mock.patch.object(guard, "git", lambda *a: None if "new" in a[-1] else ""), mock.patch.object(splits, "load", lambda tip=None: {}):
            self.assertIn("40.0%", step.splits_untested(["a.cpp", "new.cpp", "a.h"]))
            self.assertIsNone(step.splits_untested(["b.cpp", "new.cpp"]))
            self.assertIn("no mutation score", step.splits_untested(["c.cpp", "new.cpp"]))


BLOCKS = """void
CFoo::Tick(CPed *ped)
{
	int i;
	float far;

	m_n = 0;

	// all near ones
	for(i = 0; i < 4; i++){
		if(ped->m_near[i])
			m_n++;
		Look("i", ped);
	}

	far = 1.0f;
	while(m_n > 2){
		if(far > 5.0f)
			break;
		far += 1.0f;
		m_n--;
	}
	if(far > 3.0f){
		Look("far", ped);
		if(m_n == 0)
			return;
		m_n = 0;
	}
#ifdef FIX_BUGS
	if(m_n == 1){
		m_n = 0;
		Look("one", ped);
	}
#endif
}
"""


class Settings(unittest.TestCase):
    """Code behind an #if: the other settings of its switches are compared as well."""
    CONFIG = "#define GTA3_PC_10\t310\n#define GTA3_PC_11\t311\n#define GTA3_PC_STEAM\t312\n#define GTA_VERSION GTA3_PC_11\n" \
             "#define FIX\n//#define PORT\n//#define OTHER\n//#define PS2\n#ifdef VANILLA_DEFINES\n#endif // VANILLA_DEFINES\n" \
             "#ifdef PS2\n#error no compiler for it here\n#endif\n"
    HEAD = "#include \"../core/config.h\"\nvoid A(int); void B(int); int C(int);\n"
    FIX = "#ifdef FIX\n\tA(%s);\n#else\n\tB(%s);\n#endif\n"

    def go(self, before, after, config=CONFIG, moved=False):
        """(the usual rule refuses it, the reason that stays, what was compared)"""
        cc = compiler()
        os.makedirs(identical.WORK, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=identical.WORK) as d:  # the system's may have a short name, which visible() does not know
            roots, texts, normal, rel = [], [self.HEAD + before, self.HEAD + after], [], "src/x/a.cpp"
            for name, text in zip(("old", "new"), texts):
                root = os.path.join(d, name)
                for f, content in (("src/core/config.h", config), (rel, text)):
                    os.makedirs(os.path.dirname(os.path.join(root, f)), exist_ok=True)
                    identical.write(os.path.join(root, f), content)
                roots.append(root)
                normal.append(identical.visible(identical.preprocess(cc, root, rel), root)[rel.upper()])
            usual = identical.first_change(*[identical.unseen(t, s) for t, s in zip(texts, normal)])
            if moved:
                self.assertIsNone(usual)
                self.assertTrue(identical.moved_unseen(*texts, normal))
            return (usual is not None,) + settings.check(cc, roots[0], roots[1], rel, texts, normal, moved)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_accepted(self):
        old = "void F(int a)\n{\n\tif(a > 1){\n" + self.FIX % ("a", "a") + "\t}\n\tC(a);\n}\n"
        guard_ = "void F(int a)\n{\n\tif(!(a > 1)){\n\t\tC(a);\n\t\treturn;\n\t}\n" + self.FIX % ("a", "a") + "\tC(a);\n}\n"
        self.assertEqual(self.go(old, guard_)[1:], ("", "the same with 1 other settings of FIX"))
        # a helper takes a block with it, past another one: the usual rule cannot see that
        port = "#ifdef PORT\n\tC(7);\n#endif\n"
        old = "void G(int a)\n{\n" + port + "\tA(1);\n" + self.FIX % ("a", "a") + "}\n"
        helper = "static void Report(int a)\n{\n" + self.FIX % ("a", "a") + "}\n\nvoid G(int a)\n{\n" + port + "\tA(1);\n\tReport(a);\n}\n"
        self.assertEqual(self.go(old, helper), (True, "", "the same with 3 other settings of FIX, PORT"))
        # one version for each way the condition can turn out, the closest one
        test = "int V(int a)\n{\n#if GTA_VERSION >= GTA3_PC_11\n\tif(a > 1) return C(a);\n\treturn 0;\n#else\n\tif(a > 1) return C(a + 1);\n\treturn 0;\n#endif\n}\n"
        after = test.replace("if(a > 1) return C(a + 1);", "if(a > 1){\n\t\treturn C(a + 1);\n\t}")
        self.assertEqual(self.go(test, after), (True, "", "the same with 1 other settings of GTA_VERSION"))
        self.assertEqual(settings.versions(["GTA_VERSION >= GTA3_PC_11"], self.CONFIG), ["GTA3_PC_10"])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_refused(self):
        def refused(why, *texts, **more):
            usual, reason, _ = self.go(*texts, **more)
            self.assertTrue(usual)
            self.assertIn(why, reason)
        old = "void F(int a)\n{\n" + self.FIX % ("a", "a") + "\tC(a);\n}\n"
        # other code where the build does not look
        refused("not the same code in src/x/a.cpp with FIX off", old, "void F(int a)\n{\n" + self.FIX % ("a", "a + 1") + "\tC(a);\n}\n")
        refused("does not compile with FIX off after", old, "void F(int a)\n{\n" + self.FIX % ("a", "b") + "\tC(a);\n}\n")
        # two blocks that change places are the same one by one, but not when both are on
        one, two = "#ifdef PORT\n\tA(1);\n#endif\n", "#ifdef OTHER\n\tB(2);\n#endif\n"
        refused("with OTHER on, PORT on", "void F()\n{\n" + one + two + "}\n", "void F()\n{\n" + two + one + "}\n")
        # a setting that did not compile before proves nothing, and neither does code that is never on
        ps2 = "void F(int a)\n{\n#ifdef PS2\n\tA(%s);\n#endif\n\tC(a);\n}\n"
        refused("does not compile with PS2 on before", ps2 % "a", ps2 % "a + 1")
        refused("compiled with none of these settings", ps2.replace("ifdef PS2", "if 0") % "a", ps2.replace("ifdef PS2", "if 0") % "a + 1")
        # a function that leaves nothing in the object file, also with the other setting
        idle = "#ifdef PORT\nstatic int Idle(int a)\n{\n\treturn C(a%s);\n}\n#endif\nvoid F()\n{\n\tA(1);\n}\n"
        refused("leaves nothing in the object file", idle % "", idle % " + 1")
        define = "void F(int a)\n{\n#define N %s\n#ifdef PORT\n\tA(N);\n#endif\n\tC(a);\n}\n"
        refused("but no condition", define % 1, define % 2)
        refused("outside the changed functions", "#ifdef PORT\nextern int x;\n#endif\n" + old, "#ifdef PORT\nextern int y;\n#endif\n" + old.replace("C(a)", "C((a))"))
        # config.h switches PORT off again, so the two blocks were never on together
        refused("PORT does not stay as set with OTHER on, PORT on", "void F()\n{\n" + one + two + "}\n", "void F()\n{\n" + two + one + "}\n",
                config=self.CONFIG + "#ifdef OTHER\n#undef PORT\n#endif\n")
        value = "void F(int a)\n{\n#if LEVEL > 1\n\tA(%s);\n#endif\n\tC(a);\n}\n"
        refused("compared by its value: LEVEL", value % 1, value % 2)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_setting_that_config_h_refuses(self):
        """PS2 has never compiled here. It says nothing against a step that leaves its text alone, and all against one that does not."""
        old = "void G(int a)\n{\n#ifdef PS2\n\tC(a);\n#else\n\tA(a);\n\tB(a);\n#endif\n\tC(7);\n}\n"
        helper = "#ifndef PS2\nstatic void Both(int a)\n{\n\tA(a);\n\tB(a);\n}\n#endif\n\n"
        new = helper + old.replace("\tA(a);\n\tB(a);\n", "\tBoth(a);\n")
        self.assertEqual(self.go(old, new)[1:], ("", "the same with 1 other settings of PS2"))
        for bad in (new.replace("\tC(a);", "\tC(a + 1);"), new.replace("\tC(a);\n", ""), new.replace("\tC(a);", "\tA(3);\n\tC(a);")):
            self.assertTrue(self.go(old, bad)[1], bad)
        # without the #error it still has to be the text of that setting that is compared
        self.assertIn("does not compile with PS2 on before", self.go(old, new.replace("\tC(a);", "\tC((a));"))[1])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_block_moved_right_above(self):
        """The lines behind the #if stay in the same order, but they are in another function."""
        def moved(block, parameters, arguments, **more):
            old = "void G(int a, int b)\n{\n\tint n = a + b;\n" + block + "\tC(n);\n}\n"
            new = "static void Help(%s)\n{\n" % parameters + block + "}\n\nvoid G(int a, int b)\n{\n\tint n = a + b;\n\tHelp(%s);\n\tC(n);\n}\n" % arguments
            return self.go(old, new, moved=True, **more)[1:]
        self.assertEqual(moved(self.FIX % ("a", "a"), "int a", "a"), ("", "the same with 1 other settings of FIX"))
        # the other branch uses something the helper does not have, or gets another value
        self.assertIn("does not compile with FIX off after", moved(self.FIX % ("a", "n"), "int a", "a")[0])
        self.assertIn("not the same code in src/x/a.cpp with FIX off", moved(self.FIX % ("a", "n"), "int a, int n", "a, a")[0])
        # what did not compile before the step is named, and the rest is compared all the same
        ps2 = "#ifdef PS2\n\tB(a);\n#endif\n"
        said = settings.NOT_COMPARED + "src/x/a.cpp with "
        self.assertEqual(moved(ps2 + self.FIX % ("a", "a"), "int a", "a"), ("", "the same with 1 other settings of FIX, PS2; " + said + "PS2 on"))
        self.assertIn("does not compile with FIX off after", moved(ps2 + self.FIX % ("a", "n"), "int a", "a")[0])
        self.assertEqual(moved("#if LEVEL > 1\n\tA(a);\n#else\n\tB(a);\n#endif\n", "int a", "a"), ("", settings.NOT_COMPARED + "src/x/a.cpp, a switch that is compared by its value: LEVEL"))
        self.assertIsNone(identical.moved_unseen("int F()\n{\n#ifdef A\n\tB();\n#endif\n}\n", "int F()\n{\n\tC();\n#ifdef A\n\tB();\n#endif\n}\n", ({1, 2, 6}, {1, 2, 3, 7})))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_seen_code_moves_past_a_block(self):
        """The hidden lines stay as they are, and this build gets the same code: only another setting shows it."""
        import splits
        rel, off, on = "src/core/World.cpp", "#ifdef PORT\n\tB(a);\n#endif\n", "#ifdef FIX\n\tB(a);\n#endif\n"
        ps2, level = off.replace("PORT", "PS2"), off.replace("#ifdef PORT", "#if LEVEL > 1")

        def go(before, after, name=rel):
            os.makedirs(identical.WORK, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=identical.WORK) as d:
                for side, text in (("old", before), ("new", after)):
                    for f, content in (("src/core/config.h", self.CONFIG), (name, self.HEAD + text)):
                        os.makedirs(os.path.dirname(os.path.join(d, side, f)), exist_ok=True)
                        identical.write(os.path.join(d, side, f), content)
                with mock.patch.object(identical, "snapshot", lambda c: os.path.join(d, c)), mock.patch.object(splits, "load", lambda tip=None: {}):
                    return identical.check(compiler(), [name], "old", "new")
        f = "void F(int a)\n{\n%s}\n"
        one, helper = "\tif(a > 1 && a < 9)\n\t\tA(a);\n", "static bool In(int a)\n{\n\treturn a > 1 && a < 9;\n}\n\n"
        wrong = {"past a block": (f % ("\tA(a);\n" + off), f % (off + "\tA(a);\n"), "with PORT on"),
                 "into a block": (f % ("\tA(a);\n" + on), f % on.replace("\tB", "\tA(a);\n\tB"), "with FIX off"),
                 "out of a block": (f % (on + "\tA(a);\n"), f % on.replace("(a);\n", "(a);\n\tA(a);\n"), "with FIX off"),
                 "past a block, in a helper": (f % (one + off), helper + f % (off + one.replace("a > 1 && a < 9", "In(a)")), "with PORT on"),
                 "a value the block reads": (f % ("\ta = C(1);\n" + off + "\ta = C(2);\n\tA(a);\n"), f % ("\tC(1);\n" + off + "\ta = C(2);\n\tA(a);\n"), "with PORT on"),
                 "a new #if around a helper, and the block moves": (
                     f % (off + on.replace("B(a)", "C(a)")), "#ifdef FIX\nstatic void Help(int a)\n{\n\tC(a);\n}\n#endif\n\n" + f % (on.replace("B(a)", "Help(a)") + off), "PORT on"),
                 }
        other = "void G(int a)\n{\n%s}\n"  # with another change in the same file, and without
        for name, (before, after, why) in wrong.items():
            for more in (("", ""), (other % one, other % "\tif(a > 1){\n\t\tif(a < 9)\n\t\t\tA(a);\n\t}\n")):
                with self.subTest(name), self.assertRaisesRegex(identical.Refused, why):
                    go(before + more[0], after + more[1])
        # the same step without the move
        self.assertIn("the same with 1 other settings of PORT", go(f % (one + off), helper + f % (one.replace("a > 1 && a < 9", "In(a)") + off)))
        # what no compiler can compare here is named, so that a person reads it
        for block, said in ((ps2, "PS2 on"), (level, "LEVEL")):
            self.assertRegex(go(f % ("\tA(a);\n" + block), f % (block + "\tA(a);\n")), settings.NOT_COMPARED + ".*" + said)
        # a change in another function than the one with the #if needs no other setting
        self.assertNotIn("other settings", go(f % off + "void G(int a)\n{\n" + one + "}\n", f % off + helper + "void G(int a)\n{\n" + one.replace("a > 1 && a < 9", "In(a)") + "}\n"))

    def test_types_of_variables(self):
        text = "void F(const CVector &pos, float *p)\n{\n\tCVector a, *b = Get(pos, p), c;\n\tfloat x[3], y = 1.0f;\n\tfor(int i = 0; i < 3; i++)\n\t\ty = x[i];\n" \
               "\tif(y > 1.0f){\n\t\tint z = 1;\n\t}else{\n\t\tfloat z = 2.0f;\n\t}\n\treturn;\n}\n"
        for name, kind in (("pos", "CVector"), ("p", "float *"), ("a", "CVector"), ("b", "CVector *"), ("c", "CVector"), ("x", None), ("y", "float"),
                           ("i", "int"), ("z", None), ("nobody", None)):
            with self.subTest(name):
                self.assertEqual(settings.type_of(text, name), kind)
        # a conversion that only the hidden lines would show
        call = "void G(float a)\n{\n\tfloat r = H(a);\n}\n"
        for good in ("static float\nH(float a)\n{\n\treturn a;\n}\n", "static bool H(float a)\n{\n\treturn a > 1.0f && Is(a);\n}\n", "static void H(const float &a)\n{\n\treturn;\n}\n"):
            self.assertEqual(settings.plain_arguments("", good + call), "")
        for bad in ("static int H(float a)\n{\n\treturn a;\n}\n", "static float H(float a)\n{\n\treturn a * 2;\n}\n", "static bool H(float a)\n{\n\treturn Bits(a) & 4;\n}\n",
                    "static bool H(float a)\n{\n\treturn a > 1.0f ? 2 : 3;\n}\n", "static void H(int a)\n{\n\tB(a);\n}\n", "static void H(float *a)\n{\n\tB(a);\n}\n"):
            with self.subTest(bad):
                self.assertTrue(settings.plain_arguments("", bad + call))
                # the same for a function that was there, but took or returned something else
                self.assertTrue(settings.plain_arguments("static float H(float a, int b)\n{\n\treturn a;\n}\n" + call, bad + call))
        self.assertTrue(settings.plain_arguments("", "static float H(float a)\n{\n\treturn a;\n}\n" + call.replace("H(a)", "H(a + 1)")))
        self.assertTrue(settings.plain_arguments("", "static float H(float a)\n{\n\treturn a;\n}\n" + call.replace("H(a)", "H(Get(a))")))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_other_code_but_the_same_text(self):
        """The compiler fills a helper in where the build is played and calls it with the other setting."""
        hidden = "".join("\tB(x * %d);\n\ty += C(y + x);\n" % n for n in range(3, 40))
        block = "#ifdef FIX\n\ty = C(x);\n#else\n" + hidden + "#endif\n"
        old = "void F(int x, int y)\n{\n\tA(1);\n" + block + "\tA(y);\n" + block + "\tA(y);\n}\n"
        helper = "static void Help(int x, int &y)\n{\n" + block + "}\n\n"
        call = "void F(int x, int y)\n{\n\tA(1);\n\tHelp(x, y);\n\tA(y);\n\tHelp(x, y);\n\tA(y);\n}\n"
        new = helper + call

        def go(after, same_code=True, strict=False):
            whole = settings.check

            def with_it(cc, *a, **k):
                class Other(object):
                    def __getattr__(self, name):
                        return getattr(cc, name)
                other = Other()
                other.strict = strict
                return whole(other, *a, same_code=same_code, **k)
            with mock.patch.object(settings, "check", with_it):
                return self.go(old, after)[1:]
        reason, said = go(new)
        self.assertEqual(reason, "")
        self.assertIn("other code with FIX off, but the same text", said)
        self.assertIn("the same with 0 other settings", said)
        # only if the played build has the very same code, and never for putback.py
        self.assertIn("not the same code", go(new, same_code=False)[0])
        self.assertIn("not the same code", go(new, strict=True)[0])
        # planted in the hidden lines, or in what they get
        faults = {"another number": new.replace("x * 7", "x * 8"),
                  "a line less": new.replace("\tB(x * 9);\n", ""),
                  "another order": new.replace("\tB(x * 9);\n\ty += C(y + x);\n", "\ty += C(y + x);\n\tB(x * 9);\n"),
                  "a copy instead of a reference": new.replace("int &y", "int y"),
                  "another type": new.replace("Help(int x", "Help(short x"),
                  "arguments that changed places": new.replace("(int x, int &y)\n{", "(int y, int &x)\n{", 1),
                  "the wrong variable": new.replace("\tHelp(x, y);\n\tA(y);\n}", "\tHelp(y, y);\n\tA(y);\n}"),
                  "one call less": new.replace("\tHelp(x, y);\n\tA(y);\n}", "\tA(y);\n}")}
        for name, text in faults.items():
            with self.subTest(name):
                self.assertNotEqual(text, new)
                self.assertIn("not the same code", go(text)[0])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_same_line_further_down(self):
        """A helper takes its #if past another function's. The file has more lines with the same text, one of
        them its last #endif, and none of those may be taken for the one that moved."""
        part = "#ifndef FIX\n\tB(%s);\n#endif\n"
        first = "static void First(int a)\n{\n\tA(2);\n" + part % "a" + "}\n\n"
        body = "void G(int a)\n{\n" + part % "7" + "\tC(a);\n%s}\n"
        last = "\nvoid Z(int a)\n{\n" + part % "a" + "\tC(a + 1);\n}\n"
        file = "#ifndef OTHER\n" + first + "%s" + body + last + "#endif\n"
        file = file.replace("\tC(a);\n", "\tFirst(a);\n\tC(a);\n")
        helper = "static void Help(int a)\n{\n\tA(a);\n" + part + "}\n\n"

        def go(inside, more="", after=None, arguments="a"):
            old = file % ("", "\tA(a);\n" + part % "a")
            new = file % (more + helper % inside, "\tHelp(%s);\n" % arguments)
            return self.go(old, after(new) if after else new)
        self.assertEqual(go("a"), (True, "", "the same with 3 other settings of FIX, OTHER"))
        # planted: other code behind the #if, a condition turned round, a block left behind or doubled
        self.assertIn("not the same code in src/x/a.cpp with FIX off", go("a + 1")[1])
        self.assertIn("not the same code", go("a", after=lambda t: t.replace(helper % "a", (helper % "a").replace("ifndef", "ifdef")))[1])
        self.assertIn("not the same code", go("a", after=lambda t: t.replace(part % "7", ""))[1])
        self.assertIn("not the same code", go("a", after=lambda t: t.replace("\tHelp(a);\n", "\tHelp(a);\n" + part % "a"))[1])
        # planted: the line outside the functions is another one, or has another place
        for word in ("#ifdef OTHER", "#ifndef PORT"):
            self.assertIn("outside the changed functions", go("a", after=lambda t: t.replace("#ifndef OTHER", word))[1])
        moved = go("a", after=lambda t: t.replace("#ifndef OTHER\n" + first, first + "#ifndef OTHER\n"))
        self.assertIn("outside the changed functions", moved[1])  # First() is compiled with OTHER on now

    def test_a_file_for_one_graphics_library(self):
        head = "defined RW_D3D9 || defined RWLIBS || defined __MWERKS__"
        text = "#if " + head + "\nvoid f()\n{\n#ifdef MENU\n\ta();\n#else\n\tb();\n#endif\n}\n#endif\n"
        both = [head, "defined(MENU)"]

        def fixed(t=text, conditions=both, config=self.CONFIG, on=("RW_D3D9",)):
            return settings.always([text, t], conditions, config, set(on))
        self.assertEqual({head}, fixed())
        # planted: a second half, a switch of config.h, none of them on, another kind of condition, set in the file
        self.assertEqual(set(), fixed(text[:-7] + "#else\n#endif\n"))
        self.assertEqual(set(), fixed(text[:-7] + "#elif defined X\n#endif\n"))
        self.assertEqual(set(), fixed(config=self.CONFIG + "\n#define RW_D3D9\n"))
        self.assertEqual(set(), fixed(config=self.CONFIG + "\n//#define RW_D3D9\n"))
        self.assertEqual(set(), fixed(on=()))
        self.assertEqual(set(), fixed(on=("MENU",)))
        for other in (head.replace("||", "&&"), "!" + head, "(" + head + ")", head + " || X > 1"):
            self.assertEqual(set(), fixed(text.replace(head, other), [other, "defined(MENU)"]))
        for line in ("#define RW_D3D9\n", "#undef RW_D3D9\n", "#undef RWLIBS\n"):
            self.assertEqual(set(), fixed(line + text))

    def test_too_many(self):
        conditions = ["defined(S%d)" % i for i in range(7)]
        with self.assertRaises(settings.identical.Refused):
            settings.combinations(conditions, self.CONFIG, set())  # 127
        self.assertEqual(len(settings.combinations(conditions[:2], self.CONFIG, {"S0"})), 3)
        one = settings.combinations(conditions, self.CONFIG, {"S0"}, True)
        self.assertEqual((len(one), one[0]["S0"], one[1]), (7, False, {"S0": True, "S1": True, "S2": False, "S3": False, "S4": False, "S5": False, "S6": False}))
        self.assertEqual(63, len(settings.combinations(conditions[:6], self.CONFIG, set())))
        self.assertEqual(127, len(settings.combinations(conditions, self.CONFIG, set(), most=settings.MOST_PUT_BACK)))
        with self.assertRaises(settings.identical.Refused):
            settings.combinations(conditions + ["defined(T0)"], self.CONFIG, set(), most=settings.MOST_PUT_BACK)
        self.assertEqual(settings.names("defined(A) || !defined B && GTA_VERSION < GTA3_PC_11"), ({"A", "B"}, {"GTA_VERSION", "GTA3_PC_11"}))


class LongBlanks(unittest.TestCase):
    def test_a_long_empty_stretch(self):
        """Preprocessed code has tens of thousands of empty lines in a row; the search must not go back over them."""
        import time
        import settings
        mark, blank = settings.MARK.encode(), b"\r\n" * 60000 + b" " * 60000 + b"\n"
        began = time.time()
        for end in (b"\n", b"\r\n", b" \t\r\n", b""):
            self.assertTrue(settings.marked("ABC", blank + b"  " + mark + b"ABC" + end))
        for line in (mark + b"ABCD", mark + b"AB", b"x " + mark + b"ABC", mark + b"ABC x"):
            self.assertFalse(settings.marked("ABC", blank + line + b"\n" + blank))
        self.assertLess(time.time() - began, 5)


class FindBlocks(unittest.TestCase):
    def setUp(self):
        self.function, = cppscan.functions(BLOCKS)
        self.found = {(b.first, b.last): b for b in find_blocks.blocks(BLOCKS, self.function)}

    def test_what_is_tried(self):
        self.assertIn((10, 14), self.found)  # the for
        self.assertIn((17, 22), self.found)  # its break stays inside
        for first, last in self.found:
            self.assertFalse(first <= 26 <= last, "a return would leave another function")
            self.assertLess(last, 29, "it is inside an #ifdef")

    def test_extract(self):
        block = self.found[10, 14]
        block.members = {"m_n", "Look"}  # what the compiler would miss
        out = find_blocks.extract(BLOCKS, block, "CountNear")
        self.assertTrue(out.startswith("""static void
CountNear(CFoo *foo, CPed *ped)
{
	int i;

	for(i = 0; i < 4; i++){
		if(ped->m_near[i])
			foo->m_n++;
		foo->Look("i", ped);
	}
}

void
CFoo::Tick(CPed *ped)
{
	float far;
"""), out)
        self.assertIn("	// all near ones\n	CountNear(this, ped);\n\n	far = 1.0f;\n", out)

    def test_enum_values_are_constants(self):
        headers = "class CFoo {\n\tenum State {\n\t\tIDLE = 0, // or BUSY\n\t\tLIFTING\n\t};\n\tint m_n;\n};\n"
        self.assertEqual(find_blocks.constants({"LIFTING", "BUSY", "m_n"}, headers), {"LIFTING"})
        block = self.found[10, 14]
        block.members, block.statics = {"m_n"}, {"Look"}  # so a constant is written like a static
        self.assertIn("\tCFoo::Look(\"i\", ped);\n", find_blocks.extract(BLOCKS, block, "CountNear"))

    def test_changed_value_comes_back(self):
        block = self.found[17, 22]
        block.members = {"m_n"}
        out = find_blocks.extract(BLOCKS, block, "Shrink")
        self.assertIn("Shrink(CFoo *foo, float &far)\n", out)
        self.assertIn("	Shrink(this, far);\n", out)
        self.assertIn("	float far;\n", out[out.index("CFoo::Tick"):])

    LOST = """void
CFoo::Count(CPed *ped)
{
	int n = 0;
	int k = 0;

	if(ped->m_near){
		Look("k", ped);
		Look("k", ped);
		Next(k);
	}

	n = n + k;
	Look("n", n);
}
"""

    def lost(self, text, lines):
        function, = cppscan.functions(text)
        block, = [b for b in find_blocks.blocks(text, function) if (b.first, b.last) == lines]
        file = find_blocks.File.__new__(find_blocks.File)
        file.text, compiled = text, []

        def compile(new):  # like the compiler: Next takes a reference, which a const cannot be
            compiled.append(new)
            if "int const k" in new:
                raise RuntimeError("error C2664")
        file.compile = compile
        return file.loses_a_change(block), compiled

    def test_lost_change_is_refused(self):
        lost, compiled = self.lost(self.LOST, (7, 11))
        self.assertTrue(lost)
        self.assertIn("(CPed *ped, int const k)", compiled[0])
        lost, compiled = self.lost(self.LOST.replace("n + k", "n"), (7, 11))  # nobody reads it
        self.assertFalse(lost)
        self.assertEqual(compiled, [])

    def test_set_from_itself_is_a_use(self):
        for after, reference in (("n = n + 1;", "int &n"), ("n = 1;", None)):
            text = self.LOST.replace("Next(k);", "n++;").replace("n = n + k;", after)
            function, = cppscan.functions(text)
            block, = [b for b in find_blocks.blocks(text, function) if (b.first, b.last) == (7, 11)]
            block.statics = {"Look"}
            out = find_blocks.extract(text, block, "Step")
            header = out[:out.index("{")]
            self.assertEqual("int &n" in header, reference is not None, header)


class Copies(unittest.TestCase):
    """A new function that changes its own copy of a variable, while the caller reads the old one."""
    def test_a_call_that_sets_it(self):
        """`vec` of FrameUpdate.cpp: `node->Update(vec, q, w)` gives it a value before all else."""
        import copies
        first, second = "\tfor(node = nodes; *node; node++){\n\t\t(*node)->Now(vec, w);\n\t\tcur += vec;\n\t}\n", "\tfor(node = nodes; *node; node++){\n\t\t(*node)->Update(vec, q, w);\n\t\tpos += vec;\n\t}\n\tShow(cur, pos);\n"
        old = "void\nFrame(Node **nodes, float w)\n{\n\tCVector vec, cur, pos;\n\tNode **node;\n" + first + second + "}\n"
        helper = "static void\nAddCurrent(Node **nodes, float w, CVector &cur)\n{\n\tCVector vec;\n\tNode **node;\n" + first + "}\n\n"
        new = helper + old.replace(first, "\tAddCurrent(nodes, w, cur);\n")
        sets = "void\nNode::Update(CVector &trans, CQuaternion &rot, float w)\n{\n\tint n = 0;\n\n\ttrans = CVector(0.0f, 0.0f, 0.0f);\n\tif(w > 0.0f)\n\t\ttrans.x = w;\n}\n\nvoid\nGame::Update(void)\n{\n\tRun();\n}\n\nvoid\nPickup::Update(CPed *ped, int a, int b)\n{\n\tRun();\n}\n\nvoid\nNode::Now(CVector &trans, float w)\n{\n\ttrans = CVector(w, 0.0f, 0.0f);\n}\n"
        def go(new=new, sets=sets, old=old):  # noqa: E306
            found = collections.defaultdict(list)
            for g in copies.cppscan.functions(sets):
                found[g.name.split("::")[-1]].append(g)
            copies.sets_at_once.cache_clear()
            try:
                with mock.patch.object(copies, "bodies", lambda: found), mock.patch.object(copies, "by_reference", lambda: {"Now": {0}, "Update": {0, 1}}):
                    return [x.argument for x in copies.lost(old, new)]
            finally:
                copies.sets_at_once.cache_clear()
        self.assertEqual(go(), [])
        for why, a, b in (("it is set in some cases only", "\ttrans = CVector(0.0f, 0.0f, 0.0f);\n\tif(w > 0.0f)\n", "\tif(w > 0.0f)\n"), ("it is read first", "\tint n = 0;\n", "\tint n = trans.x;\n"), ("the function may leave first", "\tint n = 0;\n", "\tif(w < 0.0f)\n\t\treturn;\n"),
                          ("set with its old value", "trans = CVector(0.0f, 0.0f, 0.0f)", "trans = trans * w"), ("another place", "(CVector &trans, CQuaternion &rot,", "(CQuaternion &rot, CVector &trans,"), ("a copy", "CVector &trans, CQuaternion", "CVector trans, CQuaternion"),
                          ("another function of this name does not", "void\nGame::Update(void)", "void\nGame::Update(CVector &a, int b, int c)"), ("nobody has its text", "Node::Update", "Node::Other")):
            self.assertEqual(sets.count(a), 1, why)
            self.assertEqual(go(sets=sets.replace(a, b)), ["vec"], why)
        for why, a, b in (("read before the call", "\tAddCurrent(nodes, w, cur);\n", "\tAddCurrent(nodes, w, cur);\n\tpos = vec;\n"), ("called in some cases only", "\t\t(*node)->Update(vec, q, w);\n", "\t\tif(w > 1.0f)\n\t\t\t(*node)->Update(vec, q, w);\n"),
                          ("also read by the call", "Update(vec, q, w)", "Update(vec, q, vec.x)"), ("behind a condition", "(*node)->Update(vec, q, w);\n\t\tpos += vec;", "if(w > 1.0f && (*node)->Update(vec, q, w))\n\t\t\tw = 0.0f;\n\t\tpos += vec;"),
                          ("the helper reads its own first", "\tCVector vec;\n\tNode **node;\n", "\tCVector vec;\n\tNode **node;\n\tcur = vec;\n")):
            self.assertEqual(new.count(a), 1, why)
            self.assertEqual(go(new.replace(a, b)), ["vec"], why)

    OLD = "void\nCFoo::Count(CPed *ped)\n{\n\tint n = 0;\n\t%s\n}\n"
    NEW = "static void\nStep(CPed *ped, %s)\n{\n\t%s\n}\n\n"

    def lost(self, old, parameter, inside, new):
        return [x.argument for x in copies.lost(self.OLD % old, self.NEW % (parameter, inside) + self.OLD % new)]

    def test_lost(self):
        for want, *case in (
                (["n"], "if(ped){\n n++;\n Look(ped);\n}\nLook(n);","int n","n++; Look(ped);","if(ped)\n Step(ped, n);\nLook(n);"),  # lost
                ([], "if(ped){\n n++;\n Look(ped);\n}\nLook(n);","int &n","n++; Look(ped);","if(ped)\n Step(ped, n);\nLook(n);"),  # ref
                ([], "if(ped){\n n++;\n Look(n);\n}\nLook(ped);","int n","n++; Look(n);","if(ped)\n Step(ped, n);\nLook(ped);"),  # not read
                ([], "n++;\n Look(n);\nn = 3;\nLook(n);","int n","n++; Look(n);","Step(ped, n);\nn = 3;\nLook(n);"),  # set again
                (["n"], "while(ped->Next()){\n Look(n);\n n++;\n Look(n);\n}","int n","Look(n); n++; Look(n);","while(ped->Next()){\n Step(ped, n);\n}"),  # loop
                (["n"], "while(ped->Next())\n Look(n++);","int n","Look(n++);","while(ped->Next())\n Step(ped, n);"),  # loop bare
                ([], "for(n = 0; n < 3; n++)\n Look(n);\nfor(n = 0; n < 3; n++)\n Look(n);","int n","for(n = 0; n < 3; n++)\n Look(n);","Step(ped, n);\nfor(n = 0; n < 3; n++)\n Look(n);"),  # for again
                ([], "if(ped){\n n++;\n Look(n);\n}else{\n Look(n);\n}","int n","n++; Look(n);","if(ped){\n Step(ped, n);\n}else{\n Look(n);\n}"),  # else
                ([], "if(ped){\n n++;\n Look(n);\n return;\n}\nLook(n);","int n","n++; Look(n);","if(ped){\n Step(ped, n);\n return;\n}\nLook(n);"),  # return
                (['ped->m_n'], "ped->m_n++;\nLook(ped);","int m","m++; Look(ped);","Step(ped, ped->m_n);"),  # member
                ([], "int m = ped->m_n;\nm++;\nLook(m);","int m","m++; Look(m);","Step(ped, ped->m_n);"),  # local cpy
                (['v'], "CVector v;\nv.z += 1.0f;\nLook(v);","CVector v","v.z += 1.0f;","CVector v;\nStep(ped, v);\nLook(v);"),  # vector
                (['v'], "CVector v;\nv.Normalise();\nLook(v);","CVector v","v.Normalise();","CVector v;\nStep(ped, v);\nLook(v);"),  # normalise
                ([], "n++;\nLook(ped);\nLook(n);","int n","n++; Look(ped); return n;","n = Step(ped, n);\nLook(n);"),  # assigned
                (['ped'], "ped = ped->Next();\nLook(ped);\nLook(n);","int n","ped = ped->Next(); Look(ped);","Step(ped, n);\nLook(ped);"),  # pointer
                ([], "ped->m_n++;\nLook(ped);","int n","ped->m_n++;","Step(ped, n);\nLook(ped);"),  # ptr memb
                (['e'], "CColPoint p;\nCEntity *e;\nCWorld::ProcessLineOfSight(a, b, p, e, true);\nLook(e);","CEntity *e","CColPoint p; CWorld::ProcessLineOfSight(a, b, p, e, true);","CColPoint p;\nCEntity *e;\nStep(ped, e);\nLook(e);"),  # out ref
                (["n"], "n++;\nLook(ped);\nn = n + 1;","int n","n++; Look(ped);","Step(ped, n);\nn = n + 1;"),  # self set
                ([], "Look(n);\nLook(n);","int n","Look(n);","Step(ped, n);\nLook(n);"),  # reads
                ([], "do {\n for(n = 0; n < 3; n++)\n  Look(n);\n n++;\n Look(n);\n} while(ped);", "int n", "n++; Look(n);",
                 "do {\n for(n = 0; n < 3; n++)\n  Look(n);\n Step(ped, n);\n} while(ped);"),  # set again in every turn
                ([], "*ped = 0;\n++ped->m_n;\nLook(&ped->m_n);\nLook(ped);", "int n", "*ped = 0; ++ped->m_n; Look(&ped->m_n);",
                 "Step(ped, n);\nLook(ped);"),  # what a pointer points to
                ([], "if(ped){\n n++;\n Look(ped);\n return n;\n}\nLook(n);", "int n", "n++; Look(ped); return n;",
                 "if(ped)\n return Step(ped, n);\nLook(n);")):
            self.assertEqual(self.lost(*case), want, case)
        self.OLD, self.NEW = ("static " + x.replace("static ", "") for x in (self.OLD, self.NEW))  # says nothing about n
        self.assertEqual(self.lost("n++;\nLook(n);", "int n", "n++;\nLook(n);", "Step(ped, n);"), [])

    def test_hidden(self):
        """The function declares the variable again, and the caller reads its own afterwards."""
        sight = "if(CWorld::ProcessLineOfSight(a, b, p, e, true))\n Look(ped);"
        for want, *case in (
                (["p"], "CColPoint p;\n%s\nLook(p.z);" % sight, "int k", "CColPoint p;\n" + sight, "CColPoint p;\nStep(ped, 1);\nLook(p.z);"),
                ([], "CColPoint p;\n%s\nLook(ped);" % sight, "int k", "CColPoint p;\n" + sight, "CColPoint p;\nStep(ped, 1);\nLook(ped);"),
                ([], "CColPoint p;\n%s\nLook(p.z);" % sight, "CColPoint &p", sight, "CColPoint p;\nStep(ped, p);\nLook(p.z);"),
                ([], "CColPoint p;\n%s\nLook(ped);" % sight, "int k", "CColPoint p;\n" + sight, "Step(ped, 1);\nLook(ped);"),  # moved along
                (["m"], "int m = 0;\nif(ped)\n m = 3;\nLook(m);", "int k", "int m = 3;", "int m = 0;\nif(ped)\n Step(ped, 1);\nLook(m);"),
                ([], "int m;\nm = 3;\nLook(m);", "int k", "int m = 3; return m;", "int m;\nm = Step(ped, 1);\nLook(m);"),
                ([], "int m;\nm = 3;\nm = 4;\nLook(m);", "int k", "int m = 3;", "int m;\nStep(ped, 1);\nm = 4;\nLook(m);"),
                (["m"], "int m = 0;\nwhile(ped->Next()){\n Look(m);\n m = 3;\n}", "int k", "int m;\nm = 3;", "int m = 0;\nwhile(ped->Next()){\n Look(m);\n Step(ped, 1);\n}"),
                (["total"], "total = 3;\nLook(ped);", "int k", "int total;\ntotal = 3;", "Step(ped, 1);\nLook(ped);"),  # no variable of the function
                ([], "int m = 0;\nif(ped){\n m = 3;\n Look(m);\n return;\n}\nLook(m);", "int k", "int m = 3;\nLook(m);", "int m = 0;\nif(ped){\n Step(ped, 1);\n return;\n}\nLook(m);")):
            self.assertEqual(self.lost(*case), want, case)



class Series(unittest.TestCase):
    ROW = {"id": "win-001", "file": "src/peds/Ped.cpp", "goal": "function CPed::Wait", "start": "c00f8a95", "result": "open"}

    def ask(self, sid, function, files, rows=None, count=0):
        return series.problem(sid, function, files, [self.ROW] if rows is None else rows, count)

    def test_allowed(self):
        self.assertIsNone(self.ask("win-001", "CPed::Wait", ["src/peds/Ped.cpp", "src/peds/Ped.h"]))
        self.assertIsNone(self.ask("win-001", "AHelperMadeSince", ["src/peds/Ped.cpp"]))
        self.assertIsNone(self.ask(None, "X", ["src/core/Cam.cpp"]))

    def test_refused(self):
        for args in (("win-001", "CPed::Flee", ["src/peds/Ped.cpp"]), ("win-001", "CPed::Wait", ["src/core/Cam.cpp"]),
                     ("win-002", "CPed::Wait", ["src/peds/Ped.cpp"]), (None, "CPed::Wait", ["src/peds/Ped.cpp"]),
                     ("win-001", "CPed::Wait", ["src/peds/Ped.cpp"], []), ("win-001", "CPed::Wait", ["src/peds/Ped.cpp"], None, 20)):
            self.assertIsNotNone(self.ask(*args), args)

    def test_better(self):
        for start, now, fine in (([8.0], [8.1], 1), ([8.0], [8.0], 0), ([8.0, 9.0], [8.0, 9.5], 1), ([8.0, 9.0], [7.9, 9.9], 0), ([8.0, 9.0], [8.0, 9.0], 0), ([8.0, 9.0], [9.0], 0)):
            self.assertEqual(series.better(start, now), bool(fine), (start, now))
        self.assertEqual(series.scores_of(series.in_words([8.25, 10.0])), [8.25, 10.0])
        self.assertEqual(series.in_words(8.25), "8.25")

    def test_a_second_folder_counts_from_its_own_number(self):
        rows = [{"id": "win-007", "result": "kept"}, {"id": "win-009", "result": "undone"}]
        for start, first in ((None, "win-010"), ("5", "win-010"), ("10", "win-010"), ("200", "win-200")):
            with mock.patch.dict(os.environ, {series.NUMBERS_FROM: start} if start else {}), mock.patch.object(series, "load", lambda: rows), \
                    mock.patch.object(series, "save"), mock.patch.object(series, "commit"), mock.patch.object(guard, "git", lambda *a: "0" * 40), \
                    mock.patch.object(machine, "LANE", "win"):
                if not start:
                    os.environ.pop(series.NUMBERS_FROM, None)
                self.assertEqual(first, series.do_open("src/core/Cam.cpp", "smell Many", 8.0)["id"])

    def test_the_files_of_a_copied_helper(self):
        text = {"a": Copied.A, "b": Copied.B, "c": "int x;\n"}.get
        ask = lambda name, files: series.not_all_copies(name, files, [["a", "b", "c"]], text)  # noqa: E731
        self.assertIsNone(ask("Twice", ["a", "b"]))
        self.assertIn("have a copy of Twice: a, b", ask("Twice", ["a"]))
        self.assertIn("have a copy of Twice: a, b", ask("Twice", ["a", "b", "c"]))
        self.assertIn("no static function", ask("CPed::F", ["a", "b"]))

    def test_a_series_over_several_files(self):
        """Opened, stepped and closed in a repository of its own: kept, and undone."""
        with tempfile.TemporaryDirectory() as d:
            git = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t"] + list(a), cwd=d, check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)  # noqa: E731
            put = lambda f, t: (os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True), identical.write(os.path.join(d, f), t))  # noqa: E731
            git("init", "-q")
            for k, v in (("user.name", "t"), ("user.email", "t@t"), ("core.autocrlf", "false")):
                git("config", k, v)
            more = "static int\nOnce(int a)\n{\n\treturn a;\n}\n\n"
            for f, t in (("a", Copied.A), ("b", Copied.B), ("c", "int x;\n")):
                put("src/%s.cpp" % f, (more + t.replace("return a * 2", "return Once(a) * 2")))
            git("add", ".")
            git("commit", "-q", "-m", "start")
            with mock.patch.object(machine, "REPO", d), mock.patch.object(guard, "REPO", d), mock.patch.object(machine, "LANE", "win"):
                files = ["src/a.cpp", "src/b.cpp"]
                for now, result in (([8.0, 9.5], "kept"), ([7.0, 9.5], "undone")):
                    row = series.do_open(" ".join(files), "helper Twice", [8.0, 9.0])
                    sid = row["id"]
                    self.assertIn("is open in", series.problem(None, "X", ["src/b.cpp"]))
                    self.assertIsNone(series.problem(None, "X", ["src/c.cpp"]))
                    self.assertIsNone(series.problem(sid, "Twice", files))
                    self.assertIsNone(series.problem(sid, "Once", files), "it calls this one")
                    self.assertIn("not CPed::F", series.problem(sid, "CPed::F", files))
                    self.assertIn("is for", series.problem(sid, "Twice", files + ["src/c.cpp"]))
                    header = "src/aShared%s.h" % result
                    put(header, "#pragma once\n")
                    self.assertIn("is for", series.problem(sid, "Twice", files + [header]), "nobody includes it")
                    before = {f: open(os.path.join(d, f)).read() for f in files}
                    for f in files:
                        put(f, "#include \"%s\"\n" % os.path.basename(header) + before[f])
                    self.assertIsNone(series.problem(sid, "Twice", files + [header]))
                    git("add", "src")
                    git("commit", "-q", "-m", "step\n\nSeries: " + sid)
                    row = series.do_close(now)
                    self.assertEqual((row["result"], row["steps"], row["end_score"]), (result, "1", series.in_words(now)))
                    self.assertEqual(open(os.path.join(d, files[0])).read() == before[files[0]], result == "undone")
                    self.assertEqual(os.path.exists(os.path.join(d, header)), result == "kept")
            for folder, _, names in os.walk(d):  # git's objects are read-only, and then Windows deletes none
                for n in names:
                    os.chmod(os.path.join(folder, n), 0o600)


class SeriesWithPackedArguments(unittest.TestCase):
    """A Recipe A step of a series may change the declaration and the calls in other files, and nothing else there."""
    HEAD = "struct CPlace { float x; float y; };\n\nclass CLinks\n{\npublic:\n\tvoid Link(int32 a, float x, float y, int32 b);\n};\n"
    OWN = "void\nCLinks::Link(int32 a, float x, float y, int32 b)\n{\n\tKeep(a, x);\n\tKeep(b, y);\n}\n"
    USER = "void\nCLinks::All(void)\n{\n\tfloat u, v;\n\tLink(1, u, v, 2);\n}\n"

    def packed(self):
        kinds = (self.HEAD, self.OWN, self.USER)
        return [t.replace("float x, float y, int32 b", "const CPlace &place, int32 b").replace("(a, x)", "(a, place.x)").replace("(b, y)", "(b, place.y)").replace("u, v, 2", "{ u, v }, 2") for t in kinds]

    def test_kept_and_undone(self):
        d = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, d, onerror=lambda f, path, e: (os.chmod(path, 0o600), f(path)))
        git = lambda *a: subprocess.run(["git"] + list(a), cwd=d, check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.decode()  # noqa: E731
        put = lambda f, t: (os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True), identical.write(os.path.join(d, f), t))  # noqa: E731
        for a in (["init", "-q"], ["config", "user.name", "t"], ["config", "user.email", "t@t"], ["config", "core.autocrlf", "false"]):
            git(*a)
        head, own, user = files = ["src/control/PathFind.h", "src/control/PathLinks.cpp", "src/control/PathUser.cpp"]
        for f, t in zip(files, (self.HEAD, self.OWN, self.USER)):
            put(f, t)
        git("add", ".")
        git("commit", "-q", "-m", "start")
        with mock.patch.object(machine, "REPO", d), mock.patch.object(guard, "REPO", d), mock.patch.object(machine, "LANE", "win"):
            for score, others, undo, result in ((9.0, [(8.0, 8.0)], False, "kept"), (9.0, [(8.0, 7.9)], False, "undone"), (8.0, [], False, "undone"), (9.0, [], True, "undone")):
                sid = series.do_open(own, "smell many arguments", 8.0)["id"]
                before = {f: open(os.path.join(d, f)).read() for f in files}
                for f, t in zip(files, self.packed()):
                    put(f, t)
                self.assertIsNone(series.problem(sid, "CLinks::Link", files, recipe="A"))
                self.assertIn("only", series.problem(sid, "CLinks::Link", files, recipe="E"))
                self.assertIn("nothing else", series.problem(sid, "CLinks::Link", [head, own], recipe="A"), "a call is left the old way")
                for bad in (self.packed()[2].replace("{ u, v }", "{ v, u }"), self.packed()[2].replace("float u, v;", "float u, v;\n\tStop();")):
                    put(user, bad)
                    self.assertIn("nothing else", series.problem(sid, "CLinks::Link", files, recipe="A"))
                put(user, self.packed()[2])
                self.assertIn("only", series.problem(sid, "CLinks::Link", [head, user], recipe="A"))
                git("add", ".")
                git("commit", "-q", "-m", "step\n\nRecipe: A\nSeries: " + sid)
                self.assertEqual([head, user], series.elsewhere(series.open_series(), series.steps(series.open_series())))
                if undo:  # another step beside the series
                    put("src/control/PathUser.cpp", self.packed()[2] + "\nint32 more;\n")
                    git("commit", "-q", "-a", "-m", "beside it")
                    before[user] += "\nint32 more;\n"
                self.assertEqual(result, series.do_close(score, undo, others)["result"])
                self.assertEqual({f: open(os.path.join(d, f)).read() for f in files} == before, result == "undone")
                if result == "kept":
                    git("revert", "--no-edit", "HEAD^")


class SeriesOfCases(unittest.TestCase):
    """Recipe C: whole cases move to functions, and one split takes these out at the end."""
    FILE, NEW, HEAD = "src/peds/Order.cpp", "src/peds/OrderCases.cpp", "src/peds/Ped.h"
    F = "void\nCPed::%s(void)\n{\n\t%s\n}\n\n"
    S = "static int\n%s(void)\n{\n\treturn 1;\n}\n\n"

    def setUp(self):
        d = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, d, onerror=lambda f, path, e: (os.chmod(path, 0o600), f(path)))
        self.dir = d
        for a in (["init", "-q"], ["config", "user.name", "t"], ["config", "user.email", "t@t"], ["config", "core.autocrlf", "false"]):
            self.git(*a)
        S, F = self.S, self.F
        self.start = S % "One" + S % "Two" + F % ("Stay", "Two();") + F % ("Order", "switch(m_o){ case 1: One(); case 2: Two(); }")
        self.first = S % "One" + S % "Two" + F % ("Stay", "Two();") + F % ("DoOne", "One();") + F % ("Order", "switch(m_o){ case 1: DoOne(); case 2: Two(); }")
        self.after = S % "Two" + F % ("Stay", "Two();") + F % ("Order", "switch(m_o){ case 1: DoOne(); case 2: Two(); }")
        self.out = S % "One" + F % ("DoOne", "One();")
        self.put(self.FILE, self.start)
        self.put(self.HEAD, Members.HEAD)
        self.put("src/peds/Other.cpp", "int x;\n")
        self.git("add", ".")
        self.git("commit", "-q", "-m", "start")
        for p in (mock.patch.object(machine, "REPO", d), mock.patch.object(guard, "REPO", d), mock.patch.object(machine, "LANE", "win")):
            p.start()
            self.addCleanup(p.stop)
        self.sid = series.do_open(self.FILE, "cases CPed::Order", 3.69)["id"]

    def git(self, *a):
        return subprocess.run(["git"] + list(a), cwd=self.dir, check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout.decode()

    def put(self, f, text):
        os.makedirs(os.path.dirname(os.path.join(self.dir, f)), exist_ok=True)
        identical.write(os.path.join(self.dir, f), text)

    def ask(self, recipe, files=None, function="CPed::Order"):
        return series.problem(self.sid, function, files or guard.changed_files(), recipe=recipe)

    def commit(self, recipe):
        self.git("add", ".")
        self.git("commit", "-q", "-m", "step\n\nRecipe: %s\nSeries: %s" % (recipe, self.sid))

    def case(self):
        self.put(self.FILE, self.first)
        self.assertIsNone(self.ask("C"))
        self.commit("C")

    def split(self):
        self.put(self.FILE, self.after)
        self.put(self.NEW, self.out)
        self.assertIsNone(self.ask("S"))
        self.commit("S")

    def test_kept(self):
        self.case()
        self.split()
        self.assertIn("has had its split", self.ask("C", [self.FILE]))
        self.assertEqual(series.open_at("HEAD"), [self.sid])  # gate.py lets no branch pass with it
        row = series.do_close([3.82, 9.1])
        self.assertEqual((row["result"], row["steps"], row["end_score"]), ("kept", "2", "3.82 9.1"))
        self.assertEqual(series.open_at("HEAD"), [])

    def test_undone_with_its_split(self):
        for score in ([3.69, 9.1], [3.5, 9.1], [3.82, 3.68]):
            self.case()
            self.split()
            self.assertEqual(series.do_close(score)["result"], "undone", score)
            self.assertEqual(open(os.path.join(self.dir, self.FILE)).read(), self.start)
            self.assertFalse(os.path.exists(os.path.join(self.dir, self.NEW)))
            self.sid = series.do_open(self.FILE, "cases CPed::Order", 3.69)["id"]

    def test_without_the_split(self):
        for steps in ((), (self.case,)):
            for s in steps:
                s()
            with self.assertRaisesRegex(SystemExit, "exactly one split"):
                series.do_close(4.0)
        self.assertEqual(series.open_series()["id"], self.sid)
        self.assertEqual(series.do_close(4.0, undo=True)["result"], "undone")
        self.assertEqual(open(os.path.join(self.dir, self.FILE)).read(), self.start)

    def test_the_split_moves_other_functions(self):
        self.put(self.FILE, self.after)
        self.put(self.NEW, self.out)
        self.assertIn("no Recipe C step", self.ask("S"))
        self.put(self.FILE, self.start)
        os.remove(os.path.join(self.dir, self.NEW))
        self.case()
        stay, two = self.F % ("Stay", "Two();"), self.S % "Two"
        for now, why in ((self.after.replace(stay, ""), "moves CPed::Stay, which no step"),
                         (self.after.replace(two, ""), "moves Two, which .* still uses"),
                         (self.first.replace(self.S % "One", ""), "leaves CPed::DoOne")):
            self.put(self.FILE, now)
            self.put(self.NEW, self.out)
            self.assertRegex(self.ask("S"), why)
        self.commit("S")  # a commit by hand: closing looks again
        with self.assertRaisesRegex(SystemExit, "leaves CPed::DoOne"):
            series.do_close([9.0, 9.0])

    def test_steps_that_do_not_belong(self):
        self.put(self.FILE, self.first)
        self.assertIn("not CPed::Stay", self.ask("C", function="CPed::Stay"))
        self.assertIn("not Recipe E", self.ask("E"))
        self.assertIn("is for", self.ask("C", [self.FILE, "src/peds/Other.cpp"]))
        self.assertIn("is open in", series.problem(None, "CPed::Order", [self.FILE], recipe="C"))
        self.commit("C")
        self.put(self.FILE, self.after)
        self.assertIn("one new .cpp", self.ask("S"))
        self.put(self.NEW, self.out)
        self.assertIn("one new .cpp", self.ask("S", [self.FILE, self.NEW, "src/peds/Third.cpp"]))
        self.assertIn("is for", self.ask("S", [self.FILE, self.NEW, "src/peds/Other.cpp"]))
        self.commit("S")
        self.put(self.FILE, self.after + "// x\n")
        self.commit("C")
        with self.assertRaisesRegex(SystemExit, "as its last step"):
            series.do_close([9.0, 9.0])


class SeriesThatEndsInASplit(SeriesOfCases):
    """A series for a function: its helpers move to a new file at the end, or stay."""
    def setUp(self):
        super().setUp()
        series.do_close(0, undo=True)
        self.sid = series.do_open(self.FILE, "function CPed::Order", 5.48)["id"]
        self.start = open(os.path.join(self.dir, self.FILE)).read()

    def case(self):
        self.put(self.FILE, self.first)
        self.assertIsNone(self.ask("E"))
        self.commit("E")

    def test_kept(self):
        self.case()
        self.split()
        self.assertIn("has had its split", self.ask("E", [self.FILE]))
        row = series.do_close([5.88, 9.1])
        self.assertEqual((row["result"], row["steps"], row["end_score"]), ("kept", "2", "5.88 9.1"))

    def test_undone_with_its_split(self):
        for score in ([5.48, 9.1], [5.3, 9.1], [5.88, 5.4]):
            self.case()
            self.split()
            self.assertEqual(series.do_close(score)["result"], "undone", score)
            self.assertEqual(open(os.path.join(self.dir, self.FILE)).read(), self.start)
            self.assertFalse(os.path.exists(os.path.join(self.dir, self.NEW)))
            self.sid = series.do_open(self.FILE, "function CPed::Order", 5.48)["id"]

    def test_without_the_split(self):
        self.case()
        self.assertEqual(series.do_close(5.5)["result"], "kept")

    def test_the_split_moves_other_functions(self):
        self.put(self.FILE, self.after)
        self.put(self.NEW, self.out)
        self.assertIn("moves no function that the series has made", self.ask("S"))
        self.put(self.FILE, self.start)
        os.remove(os.path.join(self.dir, self.NEW))
        self.case()
        self.put(self.NEW, self.out)
        self.put(self.FILE, self.after.replace(self.F % ("Stay", "Two();"), ""))
        self.assertIn("moves CPed::Stay", self.ask("S"))
        self.put(self.FILE, self.after.replace(self.S % "Two", ""))
        self.assertIn("moves Two", self.ask("S"))
        self.put(self.FILE, self.after)
        self.assertIn("one new .cpp", self.ask("S", [self.FILE, self.NEW, "src/peds/Third.cpp"]))

    def test_steps_that_do_not_belong(self):
        self.case()
        self.split()
        self.put(self.FILE, self.after + "// x\n")
        self.commit("E")
        with self.assertRaisesRegex(SystemExit, "as its last step"):
            series.do_close([9.0, 9.0])


class SeriesWithMember(unittest.TestCase):
    """A class is declared in a header with another name than the file of the series."""

    def test_the_line_of_a_member_function(self):
        with tempfile.TemporaryDirectory() as d:
            git = lambda *a: subprocess.run(["git"] + list(a), cwd=d, check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)  # noqa: E731
            put = lambda f, t: (os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True), identical.write(os.path.join(d, f), t))  # noqa: E731
            git("init", "-q")
            for k, v in (("user.name", "t"), ("user.email", "t@t"), ("core.autocrlf", "false")):
                git("config", k, v)
            code, header, other = "src/v/MenuDraw.cpp", "src/v/Menu.h", "src/v/Bus.cpp"
            put(code, Members.OLD)
            put(header, Members.HEAD)
            put(other, "int x;\n")
            put("vendor/x.h", "int y;\n")
            put("tools/refactoring/members.py", "")  # the rule is there: members.of() asks for it
            git("add", ".")
            git("commit", "-q", "-m", "start")
            line = Members.HEAD.replace(Members.LINE, Members.LINE + "\tvoid DrawRow();\n")
            with mock.patch.object(machine, "REPO", d), mock.patch.object(guard, "REPO", d), mock.patch.object(machine, "LANE", "win"):
                for now, result in ((7.0, "undone"), (8.5, "kept")):
                    sid = series.do_open(code, "function CMenu::Draw", 8.0)["id"]
                    ask = lambda head, new=Members.NEW, more=(), name="CMenu::Draw": (  # noqa: E731
                        put(header, head), put(code, new), series.problem(sid, name, [code, header] + list(more)))[-1]
                    # planted: the header changes by something else, or by more than the one line
                    for wrong in (Members.HEAD.replace("int m_nRow", "long m_nRow"), Members.HEAD.replace(Members.LINE, Members.LINE + "\tint m_nMore;\n"),
                                  line.replace("int m_nRow", "long m_nRow"), line.replace("\tvoid DrawRow", "\tvirtual void DrawRow"),
                                  line.replace("DrawRow();\n", "DrawRow();\n\tvoid DrawAll();\n"), Members.HEAD.replace("\tint Fade(int a);\n", "\tint Fade(int a);\n\tvoid DrawRow();\n")):
                        self.assertIn("not " + header, ask(wrong) or "accepted", wrong)
                    # planted: it is not called, not defined, or a third file comes along
                    self.assertIn("not " + header, ask(line, Members.NEW.replace("\tDrawRow();\n", "\t;\n")) or "accepted")
                    self.assertIn("not " + header, ask(line, Members.OLD) or "accepted", "declared, not defined")
                    self.assertIn("not " + other, ask(line, more=[other]) or "accepted")
                    self.assertIsNone(ask(line))
                    self.assertIn("is open in", series.problem(None, "CMenu::Draw", [code, header]))
                    git("add", "src")
                    git("commit", "-q", "-m", "step\n\nSeries: " + sid)
                    row = series.do_close(now)
                    self.assertEqual((row["result"], row["steps"]), (result, "1"))
                    text = open(os.path.join(d, header)).read()
                    self.assertEqual(text, Members.HEAD if result == "undone" else line)
            for folder, _, names in os.walk(d):
                for n in names:
                    os.chmod(os.path.join(folder, n), 0o600)


class PickRuns(unittest.TestCase):
    def test_greedy(self):
        e = {"regions": 4, "runs": {"s1_seed1": "3", "s1_seed2": "3", "s2_seed1": "c", "s3_seed1": "1"}}
        runs, hit, total = covmap.pick_runs([e], at_least=2)
        self.assertEqual((sorted(runs), hit, total), (["s1_seed2", "s2_seed1"], 4, 4))

    def test_none(self):
        self.assertEqual(covmap.pick_runs([{"regions": 3, "runs": {}}]), ([], 0, 3))

    def test_names(self):
        self.assertEqual(covmap.short_name("?CalcHorizonCoors@CSprite@@SAMXZ"), "CSprite::CalcHorizonCoors")
        self.assertEqual(covmap.short_name("??1CSprite2d@@QEAA@XZ"), "CSprite2d::~CSprite2d")


class Deal(unittest.TestCase):
    def test_deal(self):
        import io
        import contextlib
        old = backlog.CSV
        tmp = tempfile.mkdtemp(prefix="gta3deal_")
        try:
            shutil.copy(old, os.path.join(tmp, "backlog.csv"))
            shutil.copy(os.path.join(os.path.dirname(old), "BASE"), tmp)
            backlog.CSV = os.path.join(tmp, "backlog.csv")
            with open(backlog.CSV, encoding="utf-8", newline="") as f:
                text = f.read()
            with open(backlog.CSV, "w", encoding="utf-8", newline="") as f:  # a file that belongs to nobody stays so; this one has an owner since 1 January 2027
                f.write(re.sub(r"(,src/core/skyfs\.c,)\w+,", r"\1none,", text))
            before = backlog.load()
            # as at the start: files that a lane has begun stay with it, and then nothing is even
            with mock.patch.object(guard, "git", lambda *a: ""), contextlib.redirect_stdout(io.StringIO()):
                backlog.deal(["win", "win2", "lap1", "mac"], "2345")
            after = backlog.load()
            self.assertEqual([r["file"] for r in before], [r["file"] for r in after])
            own = {r["file"]: r["owner"] for r in after}
            self.assertEqual(own["src/skel/glfw/glfw.cpp"], "mac")
            self.assertNotEqual(own["src/skel/win/win.cpp"], "mac")
            self.assertEqual(own["src/core/skyfs.c"], "none")
            self.assertEqual([own[r["file"]] for r in before if r["phase"] == "1"], [r["owner"] for r in before if r["phase"] == "1"])  # not dealt
            lines = {l: sum(int(r["loc"]) for r in after if r["owner"] == l and r["phase"] == "2")
                     for l in ("win", "win2", "lap1", "mac")}
            self.assertLess(max(lines.values()) - min(lines.values()), 2000)
        finally:
            backlog.CSV = old
            shutil.rmtree(tmp)


class BacklogSplits(unittest.TestCase):
    def test_split_files_get_a_row(self):
        t = {"task": "G005", "file": "src/vehicles/Automobile.cpp", "owner": "lap2", "phase": "2", "baseline": "1.00",
             "loc": "4000", "line_coverage": "0.7"}
        new = "src/vehicles/Door.cpp"  # stands for a split-off file: it exists
        with open(os.path.join(machine.REPO, new), "rb") as f:
            loc = sum(1 for _ in f)
        with mock.patch.object(splits, "load", lambda tip=None: {new: {"original": t["file"]},
                                                                "src/vehicles/Gone.cpp": {"original": t["file"]}}):
            rows = backlog.with_splits([t])
        self.assertEqual([(r["task"], r["file"], r["owner"], r["loc"]) for r in rows],
                         [("G005", t["file"], "lap2", str(4000 - loc)), ("G005a", new, "lap2", str(loc))])
        with mock.patch.object(splits, "load", lambda tip=None: {"b.cpp": {"original": "a.cpp"}, "c.cpp": {"original": "b.cpp"}}):
            self.assertEqual([splits.nearest("c.cpp", k) for k in ({"a.cpp"}, {"a.cpp", "b.cpp"}, {"d.cpp"})], ["a.cpp", "b.cpp", None])
        # a row of its own gives a split-off file another owner; without the file it does not count
        own = [dict(t, task="G005a", file=new, owner="mac", loc=str(loc)),
               dict(t, task="G005b", file="src/vehicles/Gone.cpp", owner="mac", loc="7")]
        with mock.patch.object(splits, "load", lambda tip=None: {new: {"original": t["file"]}}):
            rows = backlog.with_splits([t] + own)
        self.assertEqual([(r["task"], r["owner"], r["loc"]) for r in rows],
                         [("G005", "lap2", str(4000 - loc)), ("G005a", "mac", str(loc))])

    def test_more_split_files_than_letters(self):
        t = {"task": "G005", "file": "a.cpp", "owner": "lap2", "phase": "2", "baseline": "1.00", "loc": "4000", "line_coverage": "0.7"}
        real = sorted(os.path.relpath(f, machine.REPO).replace("\\", "/") for f in glob.glob(os.path.join(machine.REPO, "src", "core", "*.cpp")))[:30]
        with mock.patch.object(splits, "load", lambda tip=None: {f: {"original": "a.cpp"} for f in real}):
            rows = backlog.with_splits([t])
            again = backlog.with_splits([t, dict(t, task="G005ab", file=real[27], owner="mac")])
        self.assertEqual(["G005", "G005a", "G005z", "G005aa", "G005ad"], [rows[k]["task"] for k in (0, 1, 26, 27, 30)])
        self.assertEqual({r["file"]: r["owner"] for r in again}[real[27]], "mac")


class Plan(unittest.TestCase):
    COV = {"runs": {"s1_seed1": "newgame", "s2_seed1": "menu"}, "files": {
        "src/a.cpp": {"CFoo::Tick@5": {"regions": 2, "runs": {"s1_seed1": "3"}},
                      "CFoo::Dead@50": {"regions": 9, "runs": {}},
                      "CFoo::Draw@90": {"regions": 1, "runs": {"s2_seed1": "1"}}}}}

    def setUp(self):
        self.old = guard.before_after
        guard.before_after = lambda rel, base="HEAD": ("", SRC)  # holds CFoo::Tick

    def tearDown(self):
        guard.before_after = self.old

    def test_known_function(self):
        self.assertEqual(gate.plan({"src/a.cpp": (["CFoo::Draw"], False)}, self.COV)[0], ["s2_seed1"])

    def test_dead_function(self):
        self.assertEqual(gate.plan({"src/a.cpp": (["CFoo::Dead"], False)}, self.COV)[:3], ([], 0, 9))

    def test_helper_extracted_earlier(self):
        self.assertEqual(len(gate.plan({"src/a.cpp": (["Bump"], False)}, self.COV)[0]), 2)

    def test_header_adds_runs_to_those_of_the_files(self):
        cov = {"runs": {"s1_seed1": "newgame", "s1_seed2": "newgame"}, "files": {
            "src/a.cpp": {"CFoo::Tick@5": {"regions": 2, "runs": {"s1_seed2": "3"}}}}}
        changes = {"src/a.cpp": (["CFoo::Tick"], False), "src/b.h": ([], True)}
        self.assertEqual(gate.plan(changes, cov)[0], ["s1_seed1", "s1_seed2"])

    def test_split_file(self):
        old = splits.trace
        splits.trace = lambda *a: None
        splits.PENDING["src/a_tick.cpp"] = {"new_file": "src/a_tick.cpp", "original": "src/a.cpp", "before": "x"}
        try:
            self.assertEqual(gate.plan({"src/a_tick.cpp": (["CFoo::Tick"], False)}, self.COV)[0], ["s1_seed1"])
            self.assertEqual(gate.plan({"src/a_tick.cpp": (["Bump"], False)}, self.COV)[0], ["s1_seed1"])
            self.assertEqual(splits.root("src/a_tick.cpp"), "src/a.cpp")
        finally:
            splits.trace = old
            splits.PENDING.clear()

    def test_one_hang_is_not_a_certain_kill(self):
        import ready
        r = lambda by, s="killed": {"status": s, "by": by}  # noqa: E731
        self.assertEqual([ready.uncertain(x) for x in (r("s1 seed 2: timeout"), r("s1 seed 2: incomplete"), r("s1 seed 2: timeout twice"),
                          r("s1 seed 2: timeout (rerun after baseline drift)"), r("s1 seed 2: diverged:4"), r(None, "survived"))],
                         [True, True, False, False, False, False])

    def test_range_names_become_commits(self):
        seen, old = [], (gate.need_replay, gate.prepare_worktree, gate.plan, gate.changed)
        gate.need_replay = lambda: None
        gate.plan = lambda *x, **k: (["s1_seed1"], 1, 1, "")
        gate.changed = lambda *x: {}

        def stop(worktree, commit):
            seen.append(commit)
            raise KeyboardInterrupt
        gate.prepare_worktree = stop
        try:
            with self.assertRaises(KeyboardInterrupt):
                gate.range_check("b826b3a6~40..b826b3a6", "x")
            with self.assertRaises(RuntimeError):
                gate.range_check("nothing..HEAD", "x")
        finally:
            gate.need_replay, gate.prepare_worktree, gate.plan, gate.changed = old
        self.assertEqual(len(seen[0]), 40)

    def test_new_file_without_a_split_is_refused(self):
        with self.assertRaises(splits.Unmatched):
            gate.plan({"src/a_tick.cpp": (["CFoo::Tick"], False)}, self.COV)


class Outputs(unittest.TestCase):
    """What a new helper gives back, and in how many values its calls differ (outputs.py)."""
    OLD = "void\nF(CPed *ped)\n{\n\tint a, b, c;\n\tCVector v;\n\tG(a, b, c);\n}\n"

    def count(self, head, body, call, after="G(a, b, c);", old=None):
        new = "static %s\n{\n\t%s\n}\n\nvoid\nF(CPed *ped)\n{\n\tint a, b, c;\n\tCVector v;\n\t%s\n\t%s\n}\n" % (head, body, call, after)
        out = outputs.outputs(old or self.OLD, new)
        self.assertEqual(list(out), ["H"])
        return len(out["H"])

    def test_counts(self):
        three = "x = 1; y++; z += 2;"
        self.assertEqual(self.count("void\nH(int &x, int &y, int &z)", three, "H(a, b, c);"), 3)
        self.assertEqual(self.count("void\nH(int &x, int &y, int &z)", three, "H(a, b, c);", "G(a, b);"), 2, "c is not read afterwards")
        self.assertEqual(self.count("void\nH(int &x, int &y, int &z)", three, "H(a, b, c);", "c = 5; G(a, b, c);"), 2, "c is set again first")
        self.assertEqual(self.count("void\nH(int &x, int &y, int &z)", three, "for(;;) H(a, b, c);", ""), 3, "the next turn of the loop goes on from them")
        self.assertEqual(self.count("void\nH(int &x, int &y, int &z)", "x = 1; y = z;", "H(a, b, c);"), 2, "z is only read")
        self.assertEqual(self.count("void\nH(int &x, const int &y, int z)", "x = 1;", "H(a, b, c);"), 1)
        self.assertEqual(self.count("int\nH(int &x, int &y)", "x = 1; y = 2; return 3;", "c = H(a, b);"), 3, "a returned value counts")
        self.assertEqual(self.count("static int*\nH(int x)", "return &t[x];", "c = *H(a);"), 1)

    def test_pointers(self):
        self.assertEqual(self.count("void\nH(int *x, int *y)", "*x = 1; y[2] = 3;", "H(&a, m_buffer);"), 2, "a buffer to fill is one")
        self.assertEqual(self.count("void\nH(CPed *p, int *y)", "p->m_x = 1; int n = *y;", "H(ped, &a);"), 0, "a member of an object, and a pointer that is only read")
        self.assertEqual(self.count("void\nH(CVector *p)", "p->x = 1;", "H(&v);", "K(v);"), 1, "a member of the caller's own variable")
        self.assertEqual(self.count("void\nH(CVector &p)", "p.x = 1;", "H(v);", "K(v);"), 1)
        self.assertEqual(self.count("void\nH(CPed *&p)", "p = nil;", "H(ped);", "K(ped);"), 1)

    def test_limits(self):
        new = "static void\nH(int &x, int &y, int &z)\n{\n\tx = y = z = 1;\n}\n\n" + self.OLD.replace("\tG(", "\tH(a, b, c);\n\tG(")
        for recipe in "CMPR":
            self.assertIn("gives back 3 values (a, b, c): at most 2", outputs.problems(self.OLD, new, recipe)[0])
        for recipe in "ED":  # three, since 30 December 2026
            self.assertEqual(outputs.problems(self.OLD, new, recipe), [])
            four = new.replace("static void\nH", "static int\nH").replace("= 1;\n}", "= 1;\n\treturn 4;\n}")
            self.assertIn("gives back 4 values (the returned value, a, b, c): at most 3", outputs.problems(self.OLD, four, recipe)[0])
        self.assertEqual(outputs.problems(new, new.replace("G(a, b, c)", "G(a, b, c + 1)"), "E"), [], "only new helpers count")
        self.assertEqual(outputs.problems(self.OLD, new.replace("int &z", "int z"), "E"), [])
        # Recipe M: at most four arguments, unless the function had as many before
        many = lambda n: "static void\nH(%s)\n{\n}\n\n" % ", ".join("int a%d" % i for i in range(n))  # noqa: E731
        self.assertEqual(outputs.problems(self.OLD, many(5) + self.OLD, "M"), ["H takes 5 arguments: at most 4, Recipe M"])
        self.assertEqual(outputs.problems(many(5) + self.OLD, many(6) + self.OLD, "M"), ["H takes 6 arguments: at most 4, Recipe M"])
        for old, now, recipe in ((self.OLD, many(4), "M"), (many(5), many(5), "M"), (many(6), many(5), "M"), (self.OLD, many(5), "E")):
            self.assertEqual(outputs.problems(old, now + self.OLD, recipe), [])

    def test_recipe_d(self):
        def go(*calls):
            return outputs.problems(self.OLD, "static void\nH(int x, int y, CPed *p)\n{\n\tG(x, y, p);\n}\n\n" + self.OLD.replace("\tG(", "\t%s\n\tG(" % "\n\t".join(calls)), "D")
        self.assertEqual(go("H(a, 1, ped);", "H( a, 2, ped);"), [])
        self.assertIn("differ in 2 values (x, y): Recipe D allows one, use Recipe M", go("H(a, 1, ped);", "H(b, 2, ped);")[0])
        self.assertEqual(len(go("H(a, 1, ped);", "H(a, 2, ped);", "H(b, 1, ped);")), 1, "over all calls together")


class Owned(unittest.TestCase):
    """owned.py: a call means the static function of its own file only if nothing else has the name"""
    FILE = "#include \"common.h\"\n\nstatic void\nSparks(CColPoint *point, int count)\n{\n\tUse(point, count);\n}\n\nvoid\nCWeapon::Hit(CColPoint *point)\n{\n\tSparks(point, 8);\n\tif(point)\n\t\tSparks(point, 2);\n}\n"
    HEADERS = frozenset(["CWeapon", "CColPoint", "Hit"])

    def owned(self, *edits, headers=HEADERS):
        import owned
        text = self.FILE
        for a, b in edits:
            self.assertEqual(text.count(a), 1, a)
            text = text.replace(a, b)
        return bool(owned.body("Sparks", text, headers))

    def test_the_own_function(self):
        self.assertTrue(self.owned())
        self.assertTrue(self.owned(("\tif(point)\n\t\tSparks(point, 2);", "\tif(point && !Is(1)) // Sparks\n\t\tSparks(point, 2);\n\telse Sparks(point, 3);\n\tLog(\"Sparks\");")))
        self.assertTrue(self.owned(("\tUse(point, count);", "\tif(count)\n\t\tSparks(point, count - 1);")))

    def test_each_condition(self):
        head, call = "static void\nSparks(CColPoint *point, int count)", "\tSparks(point, 8);"
        for why, edit in (
                ("it is not static", (head, "void\nSparks(CColPoint *point, int count)")),
                ("an overload in the file", ("void\nCWeapon::Hit", "static void\nSparks(CColPoint &point)\n{\n}\n\nvoid\nCWeapon::Hit")),
                ("an overload that is only declared", ("void\nCWeapon::Hit", "void Sparks(CColPoint &point);\n\nvoid\nCWeapon::Hit")),
                ("another one in a branch that is not compiled", ("void\nCWeapon::Hit", "#if 0\nstatic void\nSparks(CColPoint &point)\n{\n}\n#endif\n\nvoid\nCWeapon::Hit")),
                ("the call stands above its body", ("static void\nSparks", "void\nEarly(CColPoint *point)\n{\n\tSparks(point, 1);\n}\n\nstatic void\nSparks")),
                ("a macro", ("void\nCWeapon::Hit", "#define Sparks(p, n) Set(p)\nvoid\nCWeapon::Hit")),
                ("a macro inside a function", (call, "#define Sparks(p, n) Set(p)\n" + call)),
                ("a macro that calls it", ("void\nCWeapon::Hit", "#define TWICE(p) Sparks(p, 1)\nvoid\nCWeapon::Hit")),
                ("a local variable", (call, "\tFunctor Sparks;\n" + call)),
                ("a local variable with a value", (call, "\tFunctor Sparks(3);\n" + call)),
                ("a local pointer", (call, "\tFunctor *Sparks(Find());\n" + call)),
                ("a local reference", (call, "\tFunctor &Sparks(Find());\n" + call)),
                ("a function pointer", (call, "\tvoid (*Sparks)(CColPoint &, int) = Other;\n" + call)),
                ("a parameter", ("CWeapon::Hit(CColPoint *point)", "CWeapon::Hit(CColPoint *point, Functor Sparks)")),
                ("a global variable", ("void\nCWeapon::Hit", "Functor Sparks;\n\nvoid\nCWeapon::Hit")),
                ("a member of a class in the file", ("void\nCWeapon::Hit", "class CBase\n{\n\tvoid Sparks(CColPoint &point, int);\n};\n\nvoid\nCWeapon::Hit")),
                ("a member function defined here", ("void\nCWeapon::Hit", "void\nCWeapon::Sparks(CColPoint &point, int)\n{\n}\n\nvoid\nCWeapon::Hit")),
                ("a call of a member", (call, "\tpoint->Sparks(point, 8);")),
                ("a call of a member of a class", (call, "\tCOther::Sparks(point, 8);")),
                ("its address is taken", (call, "\tDo(Sparks);")),
                ("a template", (call, "\tSparks<int>(point, 8);")),
                ("a namespace", ("void\nCWeapon::Hit", "using namespace rw;\n\nvoid\nCWeapon::Hit")),
                ("code from another file", ("#include \"common.h\"", "#include \"common.h\"\n#include \"more.inc\""))):
            self.assertFalse(self.owned(edit), why)
        # a header declares it: a function, or a member of the class or of one that it is derived from
        self.assertFalse(self.owned(headers=self.HEADERS | {"Sparks"}))
        self.assertFalse(self.owned(headers=None))  # the headers cannot be read

    def test_the_headers(self):
        import owned
        with mock.patch.object(owned, "library_words", lambda: frozenset(["RwFrame"])):
            self.assertEqual(owned.header_words({"src/a.h": "class CBase { void Sparks(int); }; // Other", "src/b.cpp": "int Else;"}),
                             {"RwFrame", "class", "CBase", "void", "Sparks", "int"})
            self.assertIsNone(owned.header_words({"src/b.cpp": "int Else;"}))
        with mock.patch.object(owned, "library_words", lambda: None):  # a copy without the submodule
            self.assertIsNone(owned.header_words({"src/a.h": "int a;"}))

    OTHER = "static void\nSparks(CColPoint &point)\n{\n\tpoint.x = 1;\n}\n"

    def test_logic_judges_by_it(self):
        """The same name takes a reference in another file, which says nothing about this one."""
        import callorder
        import logic
        import owned
        texts = {"src/a.h": "class CWeapon;", "src/a.cpp": self.FILE, "src/b.cpp": self.OTHER}

        def judged(text=self.FILE, also=(), headers=texts):
            with mock.patch.object(logic.guard, "git", lambda *a, **k: self.OTHER), mock.patch.object(owned, "library_words", lambda: frozenset()), \
                    mock.patch.object(callorder, "src_texts", lambda tip: headers):
                safe = logic.harmless({"Sparks"}, "c", [])
                self.assertEqual(("Sparks" in safe, safe.places), (False, {"Sparks": frozenset([0])}))
                return logic.in_its_file({"Sparks"}, safe, "c", [("src/a.cpp", self.FILE), ("src/a.cpp", text)] + list(also))
        call = "Sparks ( point , 8 )".split()
        self.assertFalse(logic.may_set(call, 2, judged()))
        self.assertTrue(logic.may_set("Sparks ( & point , 8 )".split(), 3, judged()))
        reference = self.FILE.replace("CColPoint *point, int count", "CColPoint *&point, int count")
        self.assertEqual(judged(reference).places, {"Sparks": frozenset([0])})  # it may set it itself
        for refused in (judged(self.FILE + "void Sparks(int &a);\n"),  # after the step only
                        judged(also=[("src/b.cpp", self.OTHER + "void\nG(CColPoint &p)\n{\n\tSparks(p);\n}\n")]),  # the step has both files: each counts
                        judged(also=[("src/w.h", "void Sparks(CColPoint &point, int);")]),
                        judged(headers=dict(texts, **{"src/w.h": "void Sparks(CColPoint &point, int);"}))):
            self.assertTrue(logic.may_set(call, 2, refused))

    def test_callorder_finds_it_by_the_same_rule(self):
        import callorder
        import owned
        other = "void\nSparks(CColPoint &point, int count)\n{\n\tgLast = 0;\n}\n"
        with mock.patch.object(owned, "library_words", lambda: frozenset()):
            for header, count in (("class CWeapon;", 1), ("void Sparks(CColPoint &point, int count);", 2)):
                known = callorder.effects_of({"src/a.h": header, "src/a.cpp": self.FILE, "src/b.cpp": other})
                self.assertEqual(len(known.named("", "Sparks", "src/a.cpp")), count, header)


class CallOrder(unittest.TestCase):
    """callorder.py: two calls of one expression, one of which sets what the other reads or sets"""
    GAME = {"src/a.h": "class CPool { public: int m_n; int Take(void) { return m_n++; } int Left(void) { return m_n; } int Size(void) { return 5; } };\n"
                       "struct CVector { float x, y; CVector(float a) { x = a; y = a; } };\nextern int gLast;\n",
            "src/a.cpp": "int gLast;\nint Next(void)\n{\n\tgLast = gLast + 1;\n\treturn gLast;\n}\nint Deep(void)\n{\n\treturn Next();\n}\n"
                         "void Fill(CVector &v)\n{\n\tv.x = 1.0f;\n}\nfloat Look(const CVector &v)\n{\n\treturn v.x;\n}\nint Local(int a)\n{\n\tint n = a;\n\tn++;\n\treturn n;\n}\n"
                         "static int Same(void)\n{\n\treturn 1;\n}\n",
            "src/b.cpp": "static int Same(void)\n{\n\tgLast = 0;\n\treturn 2;\n}\n"}

    def pairs(self, line, rel="src/a.cpp"):
        import callorder
        known = callorder.effects_of(self.GAME)
        return [(p.first, p.second) for e in callorder.find("void\nF(int a, CVector v)\n{\n\t%s\n}\n" % line, None, known, rel) for p in e.pairs]

    def test_which_pairs_matter(self):
        for line, found in (
                ("Use(Next(), Deep());", [("Next", "Deep")]),  # through what it calls
                ("Use(pool->Take(), pool->Left());", [("Take", "Left")]),  # one only reads
                ("Use(pool->Left(), pool->Size());", []),
                ("Use(pool->Left(), Next());", []),  # other variables
                ("Use(Local(1), Local(2));", []),  # only its own variables
                ("a = Next() ? Next() : Deep();", []), ("a = Next() && Deep();", []),  # C++ fixes these
                ("Use(gLast, Next());", [("Next", "=gLast")]),
                ("Use(Next(), a);", []),
                ("gLast = Next();", []),
                ("a = Look(v) + v.x;", []),
                ("Use(CVector(1.0f), CVector(2.0f));", []),
                ("Use(Outside(), Outside());", [("Outside", "Outside")])):  # nothing is known about it
            self.assertEqual(self.pairs(line), found, line)

    def test_a_static_function_of_this_file(self):
        self.assertEqual(self.pairs("Use(Same(), gLast);"), [])
        self.assertEqual(self.pairs("Use(Same(), gLast);", "src/b.cpp"), [("Same", "=gLast")])

    def test_a_macro_counts_where_it_is_defined(self):
        """X of the debug menu is not X of the controller page. Each planted fault has to be seen."""
        import callorder
        own = "#include \"a.h\"\n#define X(f) ((f)*scale + centerX)\n#define Y(f) ((f)*scale + centerY)\n"
        use = "void\nF(void)\n{\n\tPrint(X(1), Y(2));\n}\n"
        game = {"src/a.h": "extern int gLast;\n", "src/menu.cpp": "#define X(a) gLast = a;\n#define Y(a) gLast = a;\n",
                "src/next.cpp": "int gLast;\nint Next(void)\n{\n\treturn gLast++;\n}\n"}

        def seen(text, rel="src/page.cpp", later=None, **more):
            texts = dict(game, **{rel: text})
            texts.update({"src/%s.h" % k: v for k, v in more.items()})
            known = callorder.effects_of(texts)
            if later is not None:
                known.more([(rel, later)])
            return [(p.first, p.second) for e in callorder.find(use, None, known, rel) for p in e.pairs]
        self.assertEqual(seen(own + use), [])
        self.assertEqual(seen("#include \"b.h\"\n" + use, b=own), [])  # of a header that it includes
        self.assertEqual(seen("#include \"c.h\"\n" + use, b=own, c="#include \"b.h\"\n"), [])  # through another
        self.assertEqual(seen(own + use, later=own + "\n" + use), [])
        found = [("X", "Y")]
        sets = own.replace("((f)*scale + centerX)", "Next()").replace("((f)*scale + centerY)", "Next()")
        self.assertEqual(seen(sets + use), found)  # its own macro calls a function that changes something
        self.assertEqual(seen("#include \"b.h\"\n" + use, b=sets), found)
        self.assertEqual(seen(own + "#ifdef A\n#undef X\n#undef Y\n" + sets + "#endif\n" + use), found)  # one of two
        self.assertEqual(seen("#include \"b.h\"\n" + own + use, b=sets), found)
        for unsure in (use + own,  # used above the #define
                       own + "#undef X\n#undef Y\n" + use,  # no macro any more
                       "#include NAMES\n" + own + use,  # which header, is not to be seen
                       own.replace("X(f) ((f)*scale + centerX)", "X Z").replace("Y(f) ((f)*scale + centerY)", "Y Z") + use,
                       use):  # defined nowhere that it can see
            self.assertEqual(seen(unsure), found, unsure)
        self.assertEqual(seen(own + use, "src/page.h"), found)  # a header can be included behind other macros
        self.assertEqual(seen(own + use, later=sets + use), found)  # one of the two versions that a step has
        self.assertEqual(seen(own + use, later=use + own), found)

    def test_what_only_reads(self):
        """Shown by the function and all it calls, with no list kept by hand. Each planted fault has to be seen."""
        import callorder
        ped = "struct CPed { CPed *car; int in; bool Inside(void) { return in && car; } };\nCPed *gPed;\nint gN;\nint *gAt;\n"
        good = "CPed *Player(void)\n{\n\treturn gPed;\n}\nCPed *Car(void)\n{\n\tCPed *ped = Player();\n\tif(ped && ped->Inside()) return ped->car;\n\treturn 0;\n}\n"

        def why(text):
            return callorder.effects_of({"src/a.cpp": ped + text}).clash(("", "Car"), ("", "Car"), "src/a.cpp")
        self.assertEqual(why(good), "")
        first = "CPed *ped = Player();"
        for a, b in (("return gPed;", "gN++; return gPed;"),  # deep in what it calls
                     ("return in && car;", "in = 1; return in && car;"),
                     (first, first + " *gAt = 3;"), (first, first + " int *p = gAt; *p = 3;"), (first, first + " int *p = gAt; p[0] = 3;"),
                     (first, first + " int n = 1, *p = gAt; p[1] = 3;"), (first, first + " int &r = gN; r = 3;"), (first, first + " do *gAt = 3; while(0);"),
                     (first, first + " if(ped) *gAt = 3;"), (first, first + " ped->in = 0;"), (first, first + " *ped = *gPed;"), (first, first + " (*ped).in = 0;"),
                     (first, first + " static int n = 0; n++;"), (first, first + " rand();"), (first, first + " Outside();"), (first, first + " delete ped;"),
                     (first, first + " (*gCall)(1);"), (first, first + " (*ped->call)();")):
            self.assertEqual(good.count(a) + ped.count(a), 1)
            text = callorder.effects_of({"src/a.cpp": (ped + good).replace(a, b)})
            self.assertTrue(text.of("", "Car", "src/a.cpp")[0], b)
            if "rand" not in b:
                self.assertTrue(text.clash(("", "Car"), ("", "Car"), "src/a.cpp"), b)
        for b in (" int n = 1; n++;", " int a[2]; a[0] = 3;", " CPed *q = ped; q = gPed;", " float t = gN * (2 * gAt[0]);", " for(CPed *q = gPed; q; q = q->car) ;"):
            self.assertEqual(why(good.replace(first, first + b)), "", b)
        handed = "int Do(int (*fn)(int))\n{\n\treturn fn(1);\n}\n"
        self.assertTrue(callorder.effects_of({"src/a.cpp": handed}).of("", "Do", "src/a.cpp")[0])

    def test_a_vector_that_a_function_keeps(self):
        """FindPlayerSpeed() gives one with zeros while a replay runs. Reading it twice is harmless, writing it is not."""
        import callorder
        head = "struct CVector { float x, y; CVector(float a, float b) { x = a; y = b; } void Normalise(void) { x = 1.0f; } };\nCVector gSpeed;\nint gN;\nvoid Turn(CVector &v)\n{\n\tv.x = 2.0f;\n}\n"
        good = "const CVector &Speed(void)\n{\n\tstatic CVector none(0.0f, -1.0f);\n\tif(gN) return none;\n\treturn gSpeed;\n}\n"

        def why(text):
            return callorder.effects_of({"src/a.cpp": head + text}).clash(("", "Speed"), ("", "Speed"), "src/a.cpp")
        self.assertEqual(why(good), "")
        for a, b in (("if(gN)", "none.x = gN; if(gN)"), ("if(gN)", "none = gSpeed; if(gN)"), ("if(gN)", "none.Normalise(); if(gN)"), ("if(gN)", "Turn(none); if(gN)"),
                     ("if(gN)", "none.x += 1.0f; if(gN)"), ("if(gN)", "CVector *p = &none; p->x = 3.0f; if(gN)"), ("if(gN)", "none(1); if(gN)"),
                     ("none(0.0f, -1.0f)", "none(Next(), 0.0f)"), ("none(0.0f, -1.0f)", "none(gN++, 0.0f)"), ("static CVector none", "static CThing none")):
            self.assertEqual(good.count(a), 1)
            self.assertTrue(why(good.replace(a, b)), b)

    def judge(self, before, after, text=None, names=("F",), function="F"):
        import callorder as c
        line = "Use(Next(), Deep());"
        e = lambda t, f: c.Expression(f, 5, 5, t, [c.Pair("Next", "Deep", "both use gLast")])  # noqa: E731
        code = lambda calls: {"F": [(5, x) for x in calls]}  # noqa: E731
        return c.compare([("a.cpp", e(line, "F"))], [("b.cpp", e(text or line, function))], {"a.cpp": code(before)}, {"b.cpp": code(after)}, set(names))

    def test_verdict(self):
        ab, ba = ["Next", "Deep"], ["Deep", "Next"]
        self.assertEqual(self.judge(ab, ab), ([], []))
        for names in (("F",), ()):  # also in a function that the step leaves alone
            bad, notes = self.judge(ab, ba, names=names)
            self.assertIn("in another order after the step", bad[0])
            self.assertEqual(notes, [])
        bad, notes = self.judge(ab, ["Deep"])  # one of them was put into its caller
        self.assertEqual((bad, len(notes)), ([], 1))
        self.assertEqual(self.judge(ab, ["Deep"], names=()), ([], []))
        bad, notes = self.judge(ab, ba, text="Use(Next(), 1 + Deep());")
        self.assertEqual((bad, len(notes)), ([], 2))
        self.assertIn("in another order", self.judge(ab, ba, function="H")[0][0])  # it moved into a helper

    def test_random_numbers(self):
        import callorder as c
        ab, ba = (0, 1), (1, 0)

        def e(orders, function="F", why=""):
            x = drawn.Expression(function, 5, 5, "f(rand(), rand())", (1, 2), why)
            x.places = {"F": orders} if orders else {}
            return x
        go = lambda old, new, names=(): [len(x) for x in c.compare_drawn([("a.cpp", x) for x in old], [("b.cpp", x) for x in new], set(names))]  # noqa: E731
        self.assertEqual(go([e([ab])], [e([ab])]), [0, 0])
        self.assertEqual(go([e([ab])], [e([ba])]), [1, 0])
        self.assertEqual(go([e([ab])], [e([ab, ba])]), [1, 0])
        self.assertEqual(go([e([ab, ba])], [e([ab, ba, ba])]), [0, 1])
        self.assertEqual(go([e([ab])], [e([])]), [0, 0])
        self.assertEqual(go([e([ab])], [e([])], ("F",)), [0, 1])
        self.assertEqual([go([e([ab])], []), go([], [e([ab])])], [[0, 1]] * 2)  # written in another way

    def test_listing(self):
        import callorder
        text = ("?F@@YAXXZ\tPROC\n; File C:\\x\\src\\a.cpp\n; Line 5\n\tcall\t?Deep@@YAHXZ\t; Deep\n; File C:\\x\\src\\b.h\n; Line 5\n\tcall\t?Not@@YAHXZ\n"
                "; File C:\\x\\src\\a.cpp\n; Line 6\n\tjmp\t?Next@CPool@@YAHXZ\n\tjmp\tSHORT $LN5@F\n\tcall\tQWORD PTR __imp_sinf\n?F@@YAXXZ\tENDP\n")
        self.assertEqual(callorder.in_listing(text, "src/a.cpp"), {"?F@@YAXXZ": [(5, "Deep"), (6, "Next"), (6, "sinf")]})

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_the_split_that_swapped_two_random_numbers(self):
        import callorder
        if guard.git("cat-file", "-t", "30a11fb501") is None:
            self.skipTest("not in this clone")
        bad, _ = callorder.of_commit("30a11fb501")
        self.assertEqual(len(bad), 1)
        self.assertIn("CPed::ProcessControl", bad[0])


class Drawn(unittest.TestCase):
    """The order of the random calls of one expression, read from the machine code (drawn.py)."""
    HEAD = """typedef unsigned short uint16;
int myrand(void);
void Put(float, float, float); void Look(float *);
struct CGeneral
{
	static uint16 GetRandomNumber(void)
		{ return myrand() & 0xFFFF; }
	static float GetRandomNumberInRange(float low, float high)
		{ return low + (high - low)*(GetRandomNumber()/float(0xFFFF)); }
};
"""
    TWO = "Put(CGeneral::GetRandomNumberInRange(-a, a), CGeneral::GetRandomNumberInRange(-a, a), a);"  # the same arguments
    OLD = "void\nF(float a)\n{\n\tLook(&a);\n\t%s\n}\n" % TWO
    HELPER = "%s void\nH(float a)\n{\n\t%s\n}\n\nvoid\nF(float a)\n{\n\tLook(&a);\n\tH(a);\n}\n"

    def look(self, source):
        root = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, root)
        rel = "src/renderer/Sprite.cpp"
        os.makedirs(os.path.join(root, "src", "renderer"))
        with open(os.path.join(root, rel), "w") as f:
            f.write(source)
        text = '#line 1 "General.h"\n%s#line 1 "%s/%s"\n%s' % (self.HEAD, root.replace("\\", "/"), rel, source)
        with mock.patch.object(identical, "preprocess", lambda *a, **k: text.encode()):
            return drawn.look(compiler(), root, rel)

    def judge(self, old, new, runs=True, names=("F", "H")):
        return drawn.compare(self.look(old)[0], self.look(new)[0], set(names), lambda n: runs)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_reads_the_order_from_the_machine_code(self):
        (e,), _ = self.look(self.OLD)
        self.assertEqual((e.function, e.first, len(e.calls), e.why, sorted(e.orders())), ("F", 5, 2, "", [(1, 0)]))
        (e,), _ = self.look(self.OLD.replace(self.TWO, "a = CGeneral::GetRandomNumberInRange(0.0f, a)*CGeneral::GetRandomNumberInRange(1.0f, 2.0f);\n\tLook(&a);"))
        self.assertEqual(sorted(e.orders()), [(0, 1)])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_helper(self):
        for how in ("static", "__declspec(noinline) static"):  # filled in, and called
            new = self.HELPER % (how, self.TWO)
            self.assertEqual(self.judge(self.OLD, new), [], how)
            self.assertIn("no run is known to execute it", self.judge(self.OLD, new, runs=False)[0])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_file_that_knows_only_myrand(self):
        """It does not include General.h. If it calls one of those functions all the same, they have to be found."""
        two = "Put(myrand() * a, myrand() * a, a);"
        old, new = self.OLD.replace(self.TWO, two), self.HELPER % ("static", two)
        with mock.patch.object(Drawn, "HEAD", self.HEAD[:self.HEAD.index("struct CGeneral")]):
            (e,), _ = self.look(old)
            self.assertEqual((len(e.calls), e.why, len(e.orders())), (2, "", 1))
            self.assertEqual(self.judge(old, new), [])
            self.assertTrue(self.judge(old, old.replace(two, "float x = myrand() * a, y = myrand() * a;\n\tPut(x, y, a);")))
            with self.assertRaisesRegex(drawn.Unmatched, "are not found"):
                self.look("struct CGeneral { static float GetRandomNumberInRange(float, float); };\n" + self.OLD)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_untouched_needs_no_run(self):
        self.assertEqual(self.judge(self.OLD, self.OLD.replace("\tLook(&a);", "\tLook(&a);\n\tLook(&a);"), runs=False), [])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_split_over_two_variables(self):
        for names in ("xy", "yx"):
            new = self.OLD.replace(self.TWO, "".join("float %s = CGeneral::GetRandomNumberInRange(-a, a);\n\t" % n for n in names) + "Put(x, y, a);")
            self.assertIn("as many times as before", self.judge(self.OLD, new)[0])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_another_argument(self):
        self.assertIn("as many times as before", self.judge(self.OLD, self.HELPER % ("static", self.TWO.replace("-a, a), CG", "a, -a), CG")))[0])

    def test_another_order(self):
        def e(function, orders, text="f(rand(), rand())"):
            x = drawn.Expression(function, 5, 5, text, (1, 2))
            x.places = orders
            return x
        go = lambda old, new, names=("F", "H"): drawn.compare(old, new, set(names), lambda n: True)  # noqa: E731
        ab, ba = (0, 1), (1, 0)
        self.assertEqual(go([e("F", {"F": [ab]})], [e("H", {"F": [ab]})]), [])
        self.assertIn("another order", go([e("F", {"F": [ab]})], [e("H", {"F": [ba]})])[0], "the helper swaps them")
        self.assertIn("another order", go([e("F", {"F": [ab]})], [e("F", {"F": [ba]})])[0], "a change beside it swaps them")
        # filled in at one place, called at another: every copy counts
        self.assertEqual(go([e("F", {"F": [ab]})], [e("H", {"F": [ab], "H": [ab]})]), [])
        self.assertIn("another order", go([e("F", {"F": [ab]})], [e("H", {"F": [ab], "H": [ba]})])[0])
        # already different before: only the very same places are the same
        both = {"F": [ab], "G": [ba]}
        self.assertEqual(go([e("K", both)], [e("K", dict(both))]), [])
        self.assertIn("another order", go([e("K", both)], [e("K", {"F": [ba], "G": [ab]})])[0])
        # a function beside the changed one is looked at too
        self.assertIn("another order", go([e("K", {"K": [ab]})], [e("K", {"K": [ba]})])[0])
        self.assertIn("not found in the compiled code", go([e("F", {"F": [ab]})], [e("F", {})])[0])
        # two equal expressions with different orders: which became the helper is open
        self.assertIn("several orders", go([e("F", {"F": [ab]}), e("F", {"F": [ba]})], [e("H", {"H": [ab]}), e("H", {"H": [ba]})])[0])

    def test_equal_expressions_by_place(self):
        """Four equal cases with several orders; the place of the call says which one went into the helper."""
        def es(*rows):
            out = []
            for function, line, o in rows:
                x = drawn.Expression(function, line, line, "f(rand(), rand())", (1, 2))
                x.places = {function: [o]} if o else {}
                out.append(x)
            return out
        ab, ba = (0, 1), (1, 0)
        old = es(("F", 10, ab), ("F", 20, ba), ("F", 30, ab), ("F", 40, ba))
        go = lambda new, calls, runs=lambda n: True, old=old: drawn.compare(old, new, {"F", "H", "K"}, runs, calls)  # noqa: E731
        second = es(("H", 3, ba), ("F", 20, ab), ("F", 34, ab), ("F", 44, ba))
        self.assertEqual([], go(second, {"H": [("F", 24)]}))
        self.assertEqual([], go(es(("K", 7, ab), ("H", 3, ba), ("F", 34, ab), ("F", 44, ba)), {"H": [("F", 24)], "K": [("F", 14)]}), "two of them")
        self.assertEqual([], go(es(*(("H", 1 + k, e.places["F"][0]) for k, e in enumerate(old))), {"H": [("F", 12)]}), "all four in one helper")
        for what, new, calls in (("the helper has another order", es(("H", 3, ab), ("F", 20, ab), ("F", 34, ab), ("F", 44, ba)), {"H": [("F", 24)]}),
                                 ("one that stays has another order", es(("H", 3, ba), ("F", 20, ba), ("F", 34, ab), ("F", 44, ba)), {"H": [("F", 24)]}),
                                 ("called where the third one was", second, {"H": [("F", 38)]}),
                                 ("called twice", second, {"H": [("F", 24), ("F", 25)]}), ("by another function", second, {"H": [("G", 24)]}), ("its address is taken", second, {"H": [None]}),
                                 ("nobody calls it", second, {}), ("on the line of another one", second, {"H": [("F", 34)]})):
            self.assertTrue(go(new, calls), what)
        self.assertTrue(go(second, {"H": [("F", 24)]}, old=es(("F", 10, ab), ("F", 20, ba), ("G", 30, ab), ("F", 40, ba))), "not all in one function")
        self.assertIn("no run is known", go(second, {"H": [("F", 24)]}, lambda n: n != 20)[0])

    def test_who_calls(self):
        text = "static void\nH(int a)\n{\n\trand();\n}\n\nvoid\nF(void)\n{\n\tH(1); // H(2)\n\tif(a)\n\t\tC::G();\n}\n\nvoid\nC::G(void)\n{\n\tuse(&F);\n\tG();\n}\n"
        self.assertEqual({"H": [("F", 10)], "F": [None], "C::G": [("F", 12), ("C::G", 19)]}, drawn.called(text))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_the_real_faults(self):
        import replayed  # noqa: F401
        for commit, why in (("dac5aef8", "another number of random calls"), ("9dd344b4", "in another order"),
                            ("57c5b4969", "the compiler calls the random numbers of")):
            files = guard.git("diff", "--name-only", commit + "^", commit, "--", "src").split()
            self.assertIn(why, "\n".join(drawn.problems(files, commit + "^", commit)))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_copies_that_stay_calls(self):
        """Here the names alone make the compiler put the bodies in, and turn the order round: the copies have to stay calls, as in the played code"""
        rel, commit = "src/vehicles/CarRender.cpp", "39be78a61"
        cc = compiler()
        cc.learn([rel], commit)
        root = identical.snapshot(commit)
        with self.assertRaises(drawn.Unmatched):
            drawn.with_names(cc, root, rel)
        for found in (drawn.look(cc, root, rel)[0], drawn.look(cc, root, rel, strict=False)[0]):
            e, = [e for e in found if e.function == "CAutomobile::AddWheelDirtAndWater"]
            self.assertEqual({(0, 1)}, set(e.orders()))


class Order(unittest.TestCase):
    def test_commas_between_declarations_fix_the_order(self):
        call = order.re.compile(r"\b%s\s*\(" % order.randoms.CALL)
        for text, n in (("int a = rand(), b = rand();", 0), ("a = rand(), b = rand();", 0), ("int a = rand() + rand(), b = 1;", 2), ("V v = { rand(), rand() }", 2),
                        ("f(rand(), rand());", 2)):
            self.assertEqual(order.free(text, call), n, text)

    def test_change(self):
        b = "void\nf(void)\n{\n\tif(a && b)\n\t\tg(%s);\n}\nvoid\nh(void)\n{\n\tc();\n}\n"
        for call, there in (("myrand(), myrand()", True), ("myrand() && myrand()", False), ("myrand() ? myrand() : 1", False)):
            t = b % call
            self.assertEqual(bool(order.in_change(t, t.replace("a && b", "both(a, b)"))), there, call)
            self.assertFalse(order.in_change(t, t.replace("c()", "d()")))

    def test_what_the_language_fixes(self):
        call = order.re.compile(r"\b%s\s*\(" % order.randoms.CALL)
        for text, n in (("f(rand(), rand())", 2), ("rand() + x * rand()", 2), ("(a || rand() & 3) && rand() & 7", 0), ("rand() ? rand() : rand()", 0),
                        ("a && rand() + rand()", 2), ("f(a && rand(), rand())", 2), ("(a && rand()) + rand()", 2), ("rand() + (a && rand())", 2)):
            self.assertEqual(order.free(text, call), n, text)

    def test_same_order(self):
        old = ["mov rcx,1", "call ?myrand@@YAHXZ", "mov edi,eax", "call ?myrand@@YAHXZ", "mov dword ptr [rbp-60h],eax", "mov dword ptr [rbp-5Ch],edi", "call ?F@@YAXXZ"]
        moved = [l.replace("-60h", "-50h").replace("-5Ch", "-4Ch") for l in old[1:]] + ["ret"]
        swapped = [l.replace("-60h", "-0h").replace("-5Ch", "-60h").replace("-0h", "-5Ch") for l in old]
        self.assertTrue(order.same_order(old, moved, 1))
        self.assertFalse(order.same_order(old, swapped, 1))
        self.assertFalse(order.same_order(old, moved, 2), "a group that is not seen shows nothing")
        self.assertFalse(order.same_order(["call ?myrand@@YAHXZ", "call ?F@@YAXXZ"] * 2, ["call ?myrand@@YAHXZ", "call ?F@@YAXXZ"] * 2, 1))

    def test_follows_the_numbers(self):
        draw, end = "call ?myrand@@YAHXZ", "call ?F@@YAXXZ"
        old = [draw, "mov ebx,eax", draw, "and eax,7Fh", "movd xmm0,ebx", "movd xmm2,eax", "addss xmm0,dword ptr [rdi+38h]", "addss xmm2,dword ptr [rdi+3Ch]",
               "movss dword ptr [rbp-70h],xmm0", "movss dword ptr [rbp-6Ch],xmm2", end]
        other = [draw, "and eax,7Fh", "movd xmm7,eax", draw, "addss xmm7,dword ptr [rsi+38h]", "movss dword ptr [rbp-60h],xmm7", "movd xmm0,eax",
                 "addss xmm0,dword ptr [rsi+3Ch]", "movss dword ptr [rbp-5Ch],xmm0", end]
        swapped = [l.replace("38h", "?").replace("3Ch", "38h").replace("?", "3Ch").replace("-60h", "?").replace("-5Ch", "-60h").replace("?", "-5Ch") for l in other]
        self.assertTrue(order.same_order(old, other, 1))
        self.assertFalse(order.same_order(old, swapped, 1))
        self.assertFalse(order.same_order(old, other[:3] + ["pxor xmm7,xmm3"] + other[3:], 1), "an instruction it does not know")
        self.assertFalse(order.same_order(old, other[:3] + ["jne @9"] + other[3:], 1))
        self.assertTrue(order.same_order(old, other[:3] + ["jmp @5", "mov rax,1"] + other[3:], 1), "code of another path is skipped")

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_reads_past_the_labels_of_a_switch(self):
        cases = "".join("case %d: g(%d); break; " % (i, i * i) for i in range(9))
        text = "int g(int); int rand(); int f(int a) { switch(a) { %s} return g(rand() + g(rand())); }" % cases
        code = identical.compile_text(compiler(), "src/renderer/Sprite.cpp", text.encode(), lambda b: order.instructions(compiler(), b))
        f = next(v for k, v in code.items() if "?f@@" in k)
        self.assertEqual(sum(bool(order.RANDOM.match(l)) for l in f), 2)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_refused_only_if_nothing_plays_it(self):
        text = "void F()\n{\n\tG(rand(), rand());\n}\n"
        piece = identical.Piece("code", 1, False, False)
        see = iter([({"?F@@YAXXZ": piece}, {}), ({"?F@@YAXXZ": piece._replace(value=2)}, {})] * 2)
        with mock.patch.object(order.identical, "preprocess", lambda *a: b""), mock.patch.object(order.identical, "compile_text", lambda *a: next(see)):
            with mock.patch.object(order, "runs_at", lambda *a: 3):
                self.assertIn("left to the replays: F", order.check(None, "", "", "a.cpp", text, ["b.cpp"], "HEAD"))
            with mock.patch.object(order, "runs_at", lambda *a: 0), self.assertRaises(identical.Refused):
                order.check(None, "", "", "a.cpp", text, ["b.cpp"], "HEAD")


class Copied(unittest.TestCase):
    """Copies of a static helper that a split has made."""
    A = "static int\nTwice(int a, CPed *ped)\n{\n\treturn a * 2; // both\n}\n\nvoid\nCPed::F(void)\n{\n\tg(Twice(1, this));\n}\n"
    B = A.replace("CPed::F", "CPed::G")

    def drifting(self, new, old=None):
        import copied
        old = old or {"a.cpp": self.A, "b.cpp": self.B}
        with mock.patch.object(copied.guard, "git", lambda *a: old.get(a[1].split(":", 1)[1])), \
                mock.patch.object(copied.splits, "text_of", lambda f, tip=None: new.get(f, old[f])):
            return copied.drifting(sorted(new), among=[sorted(old)])

    def test_one_copy_changes(self):
        other = self.A.replace("a * 2", "a + a")
        self.assertEqual(self.drifting({"a.cpp": other}), [("Twice", "a.cpp", ["b.cpp"])])
        self.assertEqual(self.drifting({"a.cpp": other, "b.cpp": self.B.replace("a * 2", "a + a")}), [])
        self.assertEqual(len(self.drifting({"a.cpp": other, "b.cpp": self.B.replace("a * 2", "2 * a")})), 2)

    def test_what_is_no_drifting(self):
        self.assertEqual(self.drifting({"a.cpp": self.A.replace("g(Twice", "h(Twice")}), [], "another function changed")
        self.assertEqual(self.drifting({"a.cpp": self.A.replace("// both", "").replace("return a", "return  a")}), [], "comments and spaces")
        self.assertEqual(self.drifting({"a.cpp": self.A[self.A.index("void\nCPed"):]}), [], "no longer there")
        apart = {"a.cpp": self.A, "b.cpp": self.B.replace("a * 2", "a + a")}
        self.assertEqual(self.drifting({"a.cpp": self.A.replace("a * 2", "a + a")}, apart), [], "back to the same text")
        self.assertEqual(self.drifting({"a.cpp": self.A.replace("a * 2", "2 * a")}, apart), [], "they did not agree before")
        three = dict(apart, **{"c.cpp": self.B})
        self.assertEqual(self.drifting({"a.cpp": self.A.replace("a * 2", "a + a")}, three), [("Twice", "a.cpp", ["c.cpp"])], "one agreed")

    def test_which_functions_are_copies(self):
        import copied
        text = lambda f: {"a": self.A, "b": self.B}[f]  # noqa: E731
        self.assertEqual([k[0] for k in copied.copies(["a", "b"], text)], ["Twice"])
        for old, new in (("static int", "int"), ("static int", "static inline int"), ("int a,", "float a,"), ("Twice", "CPed::Twice")):
            self.assertFalse(copied.copies(["a", "b"], lambda f: text(f).replace(old, new) if f == "b" else text(f)), new)
        self.assertTrue(copied.copies(["a", "b"], lambda f: text(f).replace("int a,", "int n,") if f == "b" else text(f)), "another parameter name")
        self.assertEqual(copied.types(copied.cppscan.functions("static void\nF(CPed *p, float v[3], const CVector &a, void (*f)(int, int), int n = 3)\n{\n}\n")[0]),
                         ["CPed *", "float [3]", "const CVector &", "void (*f)(int, int)", "int"])


class Shared(unittest.TestCase):
    """Recipe H: one copy loses `static`, the others go, a header declares it."""
    COPY = "static int\nTwice(int a, CPed *ped)\n{\n\tif(ped)\n\t\treturn a * 2;\n\treturn 0;\n}\n\n"
    TOP = "#include \"common.h\"\n"
    F = "int\nF(CPed *p)\n{\n\treturn Twice(1, p);\n}\n"
    HEADER = "#pragma once\n\nint Twice(int a, CPed *ped);\n"

    def texts(self, **change):
        """(before, after, header) of a proper step; `change`: the same change in both sides of a file."""
        old = {"a.cpp": self.TOP + self.COPY + self.F, "b.cpp": self.TOP + self.COPY + self.F.replace("F(", "G(")}
        inc = self.TOP + "#include \"aShared.h\"\n"
        new = {"a.cpp": inc + self.COPY.replace("static ", "") + self.F, "b.cpp": inc + self.F.replace("F(", "G(")}
        return old, new, self.HEADER

    def problems(self, old, new, header, old_header=""):
        import shared
        found, there = shared.in_text(old, new, header, old_header)
        return "; ".join(found or shared.rest(old, new, there, "aShared.h"))

    def test_a_proper_step(self):
        self.assertEqual(self.problems(*self.texts()), "")

    def test_what_the_text_must_not_do(self):
        both = lambda side, a, b: {f: t.replace(a, b) for f, t in side.items()}  # noqa: E731
        old, new, header = self.texts()
        one = lambda side, f, a, b: dict(side, **{f: side[f].replace(a, b)})  # noqa: E731
        cases = [
            ("copies are not the same", one(old, "b.cpp", "a * 2", "a + a"), new, header),
            ("not the text of the copies", old, one(new, "a.cpp", "a * 2", "a + a"), header),
            ("static variable", both(old, "{\n\tif(ped)", "{\n\tstatic int n;\n\tif(ped)"), both(new, "{\n\tif(ped)", "{\n\tstatic int n;\n\tif(ped)"), header),
            ("default argument", both(old, "CPed *ped)", "CPed *ped = 0)"), both(new, "CPed *ped)", "CPed *ped = 0)"), header.replace("ped)", "ped = 0)")),
            ("under an #if", both(old, self.COPY, "#ifdef X\n" + self.COPY + "#endif\n"), both(new, self.COPY.replace("static ", ""), "#ifdef X\n" + self.COPY.replace("static ", "") + "#endif\n"), header),
            ("declares for itself: a", one(old, "b.cpp", self.TOP, self.TOP + "#define a 3\n"), one(new, "b.cpp", "#include \"aShared.h\"\n", "#include \"aShared.h\"\n#define a 3\n"), header),
            ("declare each shared helper once", old, new, header.replace("int a", "float a")),
            ("declare each shared helper once", old, new, header + "int Other(void);\n"),
            ("may hold only declarations", old, new, header + "#define A 1\n"),
            ("#pragma once", old, new, header.replace("#pragma once\n", "")),
            ("left without `static`", old, one(new, "b.cpp", self.F.replace("F(", "G("), self.COPY.replace("static ", "") + self.F.replace("F(", "G(")), header),
            ("something else changes", old, one(new, "b.cpp", "Twice(1", "Twice(2"), header),
            ("has to include aShared.h once", old, one(new, "b.cpp", "#include \"aShared.h\"\n", ""), header),
            ("after its other #includes", old, one(new, "b.cpp", self.TOP + "#include \"aShared.h\"\n", "#include \"aShared.h\"\n" + self.TOP), header),
            ("other #defines", one(old, "b.cpp", self.TOP, "#define W\n" + self.TOP), one(new, "b.cpp", self.TOP, "#define W\n" + self.TOP), header),
            ("a file without a copy", dict(old, **{"c.cpp": self.F}), dict(new, **{"c.cpp": self.F + self.F}), header),
            ("no helper is shared", old, old, header)]
        for why, a, b, h in cases:
            with self.subTest(why):
                self.assertIn(why, self.problems(a, b, h))

    def test_a_helper_that_calls_another(self):
        old, new, header = self.texts()
        more = "static int\nOnce(int a)\n{\n\treturn a;\n}\n\n"
        change = lambda side: {f: t.replace("return a * 2", "return Once(a) * 2") for f, t in side.items()}  # noqa: E731
        old = {f: t.replace("static int\nTwice", more + "static int\nTwice") for f, t in change(old).items()}
        kept = {f: t.replace("aShared.h\"\n", "aShared.h\"\n" + more) for f, t in change(new).items()}
        self.assertIn("declares for itself: Once", self.problems(old, kept, header))
        both = dict(change(new), **{"a.cpp": kept["a.cpp"].replace(more, more.replace("static ", ""))})
        self.assertEqual(self.problems(old, both, header + "int Once(int a);\n"), "")
        # one after the other works too, the header then grows
        first = {"a.cpp": old["a.cpp"].replace(self.TOP, self.TOP + "#include \"aShared.h\"\n").replace(more, more.replace("static ", "")),
                 "b.cpp": old["b.cpp"].replace(self.TOP, self.TOP + "#include \"aShared.h\"\n").replace(more, "")}
        h = "#pragma once\n\nint Once(int a);\n"
        self.assertEqual(self.problems(old, first, h), "")
        self.assertEqual(self.problems(first, both, h + header.split("\n\n")[1], h), "")
        self.assertIn("lost a declaration", self.problems(first, both, header, h))

    def test_the_name_elsewhere(self):
        import shared
        look = lambda text: shared.elsewhere({"Twice"}, {"a.cpp"}, lambda n: {"a.cpp": "int Twice;", "c.cpp": text})  # noqa: E731
        for text in ("static int Twice(float a);", "int Twice;", "#define Twice 2"):
            self.assertTrue(look(text), text)
        for text in ("int TwiceAsMuch;", "// Twice", "p->Twice();"):
            self.assertFalse(look(text), text)

    def test_every_line_and_call_is_executed(self):
        import replayed
        import shared
        old, new, header = self.texts()
        there = shared.in_text(old, new, header)[1]
        ran = lambda lines: {n: replayed.Known(frozenset({"r1"}), True, frozenset({"r1"})) for n in lines}  # noqa: E731
        def go(a, b):
            out, count, without = shared.executed(old, there, lambda f: ran(a if f == "a.cpp" else b))
            return [x[:2] for x in out], without
        with mock.patch.object(replayed, "compiled_text", lambda t, rel: t):
            everything = range(1, 20)
            self.assertEqual(go(everything, everything), ([], 0))
            self.assertEqual(go(set(everything) - {6}, everything), ([], 0), "the other copy runs this line")
            self.assertEqual(go(set(everything) - {6}, set(everything) - {6}), ([], 1), "the compiled code stands for it")
            self.assertEqual(go(everything, set(everything) - {13}), ([], 1), "a call")
            self.assertEqual(go(everything, {13})[0], [("b.cpp", 2)], "never through b.cpp")
            self.assertEqual(go({13}, {13})[0], [("a.cpp", 2), ("b.cpp", 2)])
            idle = {f: t.replace("return Twice(1, p)", "return 1") if f == "b.cpp" else t for f, t in old.items()}
            self.assertEqual(shared.executed(idle, there, lambda f: ran(everything if f == "a.cpp" else ()))[0], [], "b.cpp never calls it")

    def test_a_helper_under_its_caller(self):
        """LiesInReach: no run executes it, and only CheckForPedsOnGroundToAttack calls it, which is shared, too."""
        import replayed
        import shared
        low = "static int\nLow(int a)\n{\n\treturn a;\n}\n\n"
        old, new, header = self.texts()
        change = lambda t: t.replace("return a * 2", "return Low(a) * 2")  # noqa: E731
        old = {f: change(t).replace(self.TOP, self.TOP + low) for f, t in old.items()}
        new = {f: change(t).replace("aShared.h\"\n", "aShared.h\"\n" + (low.replace("static ", "") if f == "a.cpp" else "")) for f, t in new.items()}
        header += "int Low(int a);\n"
        self.assertEqual(self.problems(old, new, header), "")
        line = lambda f, s: old[f][:old[f].index(s)].count("\n") + 1  # noqa: E731

        def go(old, *runs):
            there = shared.in_text(old, new, header)[1]
            self.assertEqual(len(there), 2)
            ran = {f: {n: replayed.Known(frozenset({"r1"}), True, frozenset({"r1"})) for g, n in runs if g == f} for f in old}
            return [(f, why) for f, _, why in shared.executed(old, there, ran.get)[0]]
        with mock.patch.object(replayed, "compiled_text", lambda t, rel: t):
            a, b = [(f, line(f, "if(ped)")) for f in ("a.cpp", "b.cpp")]
            self.assertEqual(go(old, a, b), [], "Twice runs through both, Low through none")
            self.assertEqual(go(old, a), [("b.cpp", "no run executes Low through this file"), ("b.cpp", "no run executes Twice through this file")])
            more = dict(old, **{"b.cpp": old["b.cpp"] + "int\nH(void)\n{\n\treturn Low(3);\n}\n"})
            self.assertEqual(go(more, a, b), [("b.cpp", "no run executes Low through this file")], "one more caller")
            off = dict(old, **{"b.cpp": old["b.cpp"] + "#ifdef X\nint\nH(void)\n{\n\treturn Low(3);\n}\n#endif\n"})
            self.assertEqual(go(off, a, b), [("b.cpp", "no run executes Low through this file")], "also under an #if")
        self.assertIn("copies are not the same", self.problems(dict(old, **{"b.cpp": old["b.cpp"].replace("return a;", "return +a;")}), new, header))
        find = lambda n: {"c.cpp": "int H(void) { return Low(3); }"} if n == "Low" else {}  # noqa: E731
        self.assertTrue(shared.elsewhere({"Low", "Twice"}, set(old), find), "a caller in another file")

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_the_compiled_copies(self):
        import shared
        cc = compiler()
        see = lambda t: identical.compile_text(cc, "src/peds/Ped.cpp", ("struct CPed { int m; };\n" + re.sub(r"#.*", "", t)).encode(), identical.pieces, " /Od")  # noqa: E731
        declared = lambda t: "int Twice(int a, CPed *ped);\n" + t  # noqa: E731
        old, new, header = self.texts()
        there = shared.in_text(old, new, header)[1]
        a, b = {f: see(t) for f, t in old.items()}, {f: see(declared(t)) for f, t in new.items()}
        self.assertEqual(shared.compiled(a, b, there), [])
        # the same words, but another type behind them in one file
        other = dict(a, **{"b.cpp": see("typedef float R;\n" + old["b.cpp"].replace("static int", "static R"))})
        self.assertTrue(shared.compiled(other, b, there))
        self.assertIn("F differs in a.cpp", " ".join(shared.compiled(a, dict(b, **{"a.cpp": see(declared(new["a.cpp"].replace("Twice(1", "Twice(3")))}), there)))
        self.assertIn("not one shared function", " ".join(shared.compiled(a, a, there)))


class Members(unittest.TestCase):
    """Recipe E, point 2: a new helper may be a member function."""
    HEAD = "class CBase\n{\npublic:\n\tvirtual void Update(void);\n};\n\nclass CMenu : public CBase\n{\npublic:\n\tint m_nRow;\n\tvoid Draw();\n\tint Fade(int a);\n\tfloat StretchX(float x);\n};\n"
    BODY = "\tif (m_nRow)\n\t\tPrint(MENU_X(3.0f));\n"
    TOP = "#ifdef WIDE\n#define MENU_X(x) (x)\n#else\n#define MENU_X(x) StretchX(x)\n#endif\n"
    OLD = TOP + "void\nCMenu::Draw()\n{\n" + BODY + "\tGo();\n}\n"
    HELPER = "void\nCMenu::DrawRow()\n{\n" + BODY + "}\n\n"
    NEW = TOP + HELPER + "void\nCMenu::Draw()\n{\n\tDrawRow();\n\tGo();\n}\n"
    LINE = "\tvoid Draw();\n"

    def look(self, head=None, new=None, others=None, old=None, was=None, vendor=()):
        was = self.HEAD if was is None else was
        head = was.replace(self.LINE, self.LINE + "\tvoid DrawRow();\n") if head is None else head
        texts = {"src/v/Menu.h": (was, head), "src/v/Menu.cpp": (old or self.OLD, new or self.NEW)}
        world = dict({f: a for f, (_, a) in texts.items()}, **(others or {}))
        try:
            return [(m.cls, m.name, m.line) for m in members.look(texts, lambda w, tip=None: {f: t for f, t in world.items() if w.lower() in t.lower()},
                                                                 lambda names: {n: "vendor/x.h" for n in names if n in vendor})]
        except members.Refused as e:
            return str(e)

    def test_a_member_function_as_helper(self):
        self.assertEqual(self.look(), [("CMenu", "DrawRow", 12)])
        add = lambda line, at=self.LINE: self.HEAD.replace(at, at + line)  # noqa: E731
        # the header has not changed, or by something else: no matter of this rule
        self.assertEqual(self.look(head=self.HEAD), [])
        self.assertEqual(self.look(head=add("\tint m_nMore;\n")), [])
        for why, kw in (
                ("may not be virtual", dict(head=add("\tvirtual void DrawRow();\n"))),
                ("nothing else", dict(head=add("\tvoid DrawRow();\n\tint m_nMore;\n"))),
                ("nothing else", dict(head=add("\tvoid DrawRow();\n").replace("int m_nRow", "long m_nRow"))),
                ("nothing else", dict(head=add("\tvoid DrawRow();\n\tvoid DrawAll();\n"))),
                ("next to the function", dict(head=add("\tvoid DrawRow();\n", "\tint Fade(int a);\n"))),
                ("under other #if", dict(was=self.HEAD.replace("\tint Fade(int a);\n", "#ifdef Y\n\tint Fade(int a);\n#endif\n"),
                                         head=self.HEAD.replace("\tint Fade(int a);\n", "#ifdef Y\n\tvoid DrawRow();\n\tint Fade(int a);\n#endif\n"))),
                # the name is new in the whole program
                ("occurs in src/v/Bus.cpp", dict(others={"src/v/Bus.cpp": "static void DrawRow(void);\n"})),
                ("occurs in src/v/Bus.h", dict(others={"src/v/Bus.h": "#ifdef Z\nclass CSub : public CMenu { void DrawRow(); };\n#endif\n"})),
                ("occurs in vendor/x.h", dict(vendor=("DrawRow",))),
                ("was there before the step", dict(old=self.OLD.replace("Go()", "DrawRow()"))),
                # defined and called in the one file
                ("has to be defined once", dict(new=self.NEW.replace("CMenu::DrawRow", "CMenu::DrawRows"))),
                ("has to be defined once", dict(new=self.NEW + self.HELPER)),
                ("has to be called by a function", dict(new=self.NEW.replace("\tDrawRow();\n", "\t;\n"))),
                ("its address is not to be taken", dict(new=self.NEW.replace("\tGo();", "\tGo(&CMenu::DrawRow);"))),
                ("same #if conditions", dict(new=self.NEW.replace(self.HELPER, "#ifdef Y\n" + self.HELPER + "#endif\n"))),
                ("not called by a member function", dict(new=self.NEW.replace("CMenu::Draw()", "Show()"), old=self.OLD.replace("CMenu::Draw()", "Show()"))),
                ("make it a static function", dict(new=self.NEW.replace("MENU_X(3.0f)", "3.0f")))):
            found = self.look(**kw)
            self.assertIn(why, found if isinstance(found, str) else "accepted %s" % found, kw)

    def test_a_value_of_a_private_enum(self):
        """cParticleSystemMgr::LoadParticleLine: only the `case` labels are private."""
        def ask(enum, use, access="", head=self.HEAD):
            was = head.replace("class CMenu : public CBase\n{\n", "class CMenu : public CBase\n{\n" + access + enum)
            swap = lambda t: t.replace("MENU_X(3.0f)", use)  # noqa: E731
            return self.look(was=was, old=swap(self.OLD), new=swap(self.NEW))
        plain = "\tenum\n\t{\n\t\tROW_FIRST = 0,\n#ifdef WIDE\n\t\tROW_WIDE,\n#endif\n\t\tROW_MAX\n\t};\n\n"
        for enum, use in ((plain, "ROW_FIRST"), (plain, "ROW_WIDE"), (plain, "ROW_MAX"), ("\tenum { ROW_FIRST = 0, ROW_MAX };\n", "ROW_MAX"),
                          (plain.replace("enum", "enum eRow"), "(eRow)3"), (plain.replace("enum", "enum class eRow"), "eRow::ROW_MAX")):
            self.assertIsInstance(ask(enum, use), list, (enum, use))
            self.assertIn("make it a static function", ask(enum, use, "public:\n"), use)
            self.assertIn("make it a static function", ask(enum, "ROW_OTHER"))
        self.assertIn("make it a static function", ask(plain.replace("ROW_FIRST = 0", "ROW_FIRST = START"), "START"), "what the value is made of is no member")
        outside = "enum\n{\n\tROW_FIRST\n};\n\n" + self.HEAD
        self.assertIn("make it a static function", ask("", "ROW_FIRST", head=outside))

    def test_a_helper_whose_code_stood_under_an_if(self):
        """Declaration, definition and every call under exactly the same #if."""
        old = self.OLD.replace(self.BODY, "#ifdef PADS\n" + self.BODY + "#endif\n")
        new = self.NEW.replace(self.HELPER, "#ifdef PADS\n" + self.HELPER + "#endif\n").replace("\tDrawRow();\n", "#ifdef PADS\n\tDrawRow();\n#endif\n")
        put = lambda first, last="#endif\n", more="", was=self.HEAD: was.replace(self.LINE, self.LINE + first + "\tvoid DrawRow();\n" + more + last)  # noqa: E731
        good, ok = put("#ifdef PADS\n"), [("CMenu", "DrawRow", 13)]
        self.assertEqual(self.look(head=good, old=old, new=new), ok)
        self.assertEqual(self.look(head=put("#if defined(PADS)\n"), old=old, new=new), ok, "the same in other words")
        for why, kw in (
                ("give it exactly the same", dict(head=put("#ifdef OTHER\n"))),
                ("give it exactly the same", dict(head=put("", ""))),
                ("give it exactly the same", dict(head=put("#ifndef PADS\n"))),
                ("give it exactly the same", dict(head=put("#if defined(PADS) || defined(MORE)\n"))),
                ("nothing else", dict(head=put("#ifdef PADS\n#ifdef MORE\n", "#endif\n#endif\n"))),
                # the definition
                ("exactly those of all its calls", dict(new=new.replace("#ifdef PADS\n" + self.HELPER, "#ifdef OTHER\n" + self.HELPER))),
                ("exactly those of all its calls", dict(new=new.replace("#ifdef PADS\n" + self.HELPER, "#ifndef PADS\n" + self.HELPER))),
                ("under other #if conditions", dict(new=new.replace("#ifdef PADS\n" + self.HELPER + "#endif\n", self.HELPER))),
                # the calls
                ("exactly those of all its calls", dict(new=new.replace("#ifdef PADS\n\tDrawRow();\n#endif\n", "\tDrawRow();\n"))),
                ("exactly those of all its calls", dict(new=new.replace("#ifdef PADS\n\tDrawRow", "#ifndef PADS\n\tDrawRow"))),
                ("exactly those of all its calls", dict(new=new.replace("#ifdef PADS\n\tDrawRow();\n", "#ifdef PADS\n\tDrawRow();\n#else\n\tDrawRow();\n"))),
                ("exactly those of all its calls", dict(new=new.replace("\tGo();", "\tDrawRow();\n\tGo();"))),
                # the header changes by nothing else
                ("nothing else", dict(head=put("#ifdef PADS\n", more="\tint m_nMore;\n"))),
                ("nothing else", dict(head=put("#ifdef PADS\n", more="\tvoid DrawAll();\n"))),
                ("nothing else", dict(head=put("#ifdef PADS\n", "#else\n\tint m_nMore;\n#endif\n"))),
                ("nothing else", dict(head=good.replace("int m_nRow", "long m_nRow"))),
                ("may not be virtual", dict(head=good.replace("\tvoid DrawRow", "\tvirtual void DrawRow"))),
                ("next to the function", dict(head=self.HEAD.replace("\tint Fade(int a);\n", "\tint Fade(int a);\n#ifdef PADS\n\tvoid DrawRow();\n#endif\n")))):
            found = self.look(**dict(dict(head=good, old=old, new=new), **kw))
            self.assertIn(why, found if isinstance(found, str) else "accepted %s" % found, kw)
        # code under no #if gets no #if in the header
        self.assertIn("under other #if", self.look(head=good))
        # a block that is there already
        was = self.HEAD.replace(self.LINE, self.LINE + "#ifdef PADS\n\tvoid First();\n#endif\n")
        inside = was.replace("\tvoid First();\n", "\tvoid First();\n\tvoid DrawRow();\n")
        ends = was.replace("\tvoid First();\n#endif\n", "\tvoid First();\n#endif\n#ifdef PADS\n\tvoid DrawRow();\n#endif\n")
        for head in (inside, ends):
            self.assertIn("next to the function", self.look(was=was, head=head, old=old, new=new), "nobody says that First() is a helper")
            got = self.in_another_lane(head, was, new=new, old=old)
            self.assertEqual((got["C"], got["E"]), (None, None), head)
        got = self.in_another_lane(good, new=new, old=old)
        self.assertEqual((got["C"], got["E"]), (None, None))
        self.assertIn("is win's", got["D"])
        for head in (put("#ifdef PADS\n", was=was), put("#ifdef OTHER\n"), put("", ""), put("#ifndef PADS\n"), was.replace("\tvoid First();\n", "\tvoid DrawRow();\n\tvoid First();\n")):
            self.assertIn("is win's", self.in_another_lane(head, was if "First" in head else None, new=new, old=old)["E"] or "accepted", head)

    def test_private_where_the_class_has_private_functions(self):
        was = self.HEAD.replace("\tint Fade(int a);\n", "private:\n\tint m_nSecret;\n\tint Fade(int a);\npublic:\n")
        self.assertIn("so the helper is private", self.look(was=was))
        self.assertEqual(self.look(was=was, head=was.replace("\tint Fade", "\tvoid DrawRow();\n\tint Fade")), [("CMenu", "DrawRow", 14)])
        # a private member is reason enough
        secret = self.NEW.replace("MENU_X(3.0f)", "m_nSecret")
        self.assertEqual(self.look(was=was, new=secret, head=was.replace("\tint Fade", "\tvoid DrawRow();\n\tint Fade")), [("CMenu", "DrawRow", 14)])

    def test_a_protected_member_of_a_base_class(self):
        """As m_type of CEntity in a function of CPhysical: no other function could read it."""
        new = self.NEW.replace("MENU_X(3.0f)", "m_type")
        top = "class CTop\n{\npublic:\n\tint m_open;\nprotected:\n\tint m_type : 3;\nprivate:\n\tint m_own;\npublic:\n\tint m_flag;\n};\n"
        mid = "class CMiddle : public CTop\n{\npublic:\n\tint m_x;\n};\n"
        child = self.HEAD.replace("public CBase", "public %s")
        ok = [("CMenu", "DrawRow", 12)]
        self.assertEqual(ok, self.look(new=new, was=child % "CTop", others={"src/v/Top.h": top}))
        self.assertEqual(ok, self.look(new=new, was=child % "CBase, public CMiddle", others={"src/v/Top.h": top, "src/v/Middle.h": mid}), "further up")
        for what, name, more in (("no base class of it", "CBase", {"src/v/Top.h": top}), ("private there", "CTop", {"src/v/Top.h": top.replace("protected:", "private:")}),
                                 ("public there", "CTop", {"src/v/Top.h": top.replace("protected:", "public:")}), ("only declared", "CTop", {"src/v/Top.h": "class CTop;\n"}),
                                 ("two classes of that name", "CTop", {"src/v/Top.h": top, "src/v/Other.h": top}), ("in no header", "CTop", {"src/v/Top.cpp": top})):
            self.assertIn("make it a static function", self.look(new=new, was=child % name, others=more), what)
        for word in ("m_open", "m_flag", "m_own"):
            self.assertIn("make it a static function", self.look(new=new.replace("m_type", word), was=child % "CTop", others={"src/v/Top.h": top}), word)

    def in_another_lane(self, head, was=None, function="CMenu::Draw", new=None, old=None):
        """step.py's scope, with the header another lane's."""
        import step
        was = was or self.HEAD
        texts = {"src/v/Menu.cpp": (old or self.OLD, new or self.NEW), "src/v/Menu.h": (was, head)}
        members.SEEN.clear()
        with mock.patch.object(step, "owners", lambda: {"src/v/Menu.cpp": "lap1", "src/v/Menu.h": "win"}), mock.patch.object(machine, "LANE", "lap1"), \
                mock.patch.object(guard, "before_after", lambda f, base="HEAD": texts[f]), mock.patch.object(splits, "text_of", lambda f, tip=None: texts[f][1]), \
                mock.patch.object(splits, "nearest", lambda f, own, tip=None: f), \
                mock.patch.object(members, "look", lambda t, tip=None, source=None, look=members.look: look(t, lambda w, tip=None: {f: a for f, (_, a) in texts.items() if w in a}, lambda names: {}, source=source)), \
                mock.patch.object(guard, "git", lambda *a: texts[a[1].split(":", 1)[1]][0] if a[1].startswith("HEAD:") else self.HEAD):
            return {r: step.check_scope(r, function, sorted(texts)) for r in "CEDP"}

    def test_the_header_of_another_lane(self):
        add = lambda line, at=self.LINE, was=self.HEAD: was.replace(at, at + line)  # noqa: E731
        got = self.in_another_lane(add("\tvoid DrawRow();\n"))
        self.assertEqual((got["C"], got["E"]), (None, None))
        self.assertIn("is win's", got["D"])
        self.assertIn("is win's", got["P"])
        # one that the campaign has added stands there already
        was = add("\tvoid DrawFirst();\n")
        self.assertIsNone(self.in_another_lane(add("\tvoid DrawRow();\n", "\tvoid DrawFirst();\n", was), was)["C"])
        self.assertIn("directly after", self.in_another_lane(add("\tvoid DrawRow();\n", was=was), was)["C"])
        for head in (add("\tvoid DrawRow();\n\tvoid DrawAll();\n"), add("\tvoid DrawRow(); // a row\n"), add("\t// a row\n\tvoid DrawRow();\n"),
                     add("\tvoid DrawRow();\n").replace("int m_nRow", "long m_nRow"), add("\tvoid DrawRow();\n", "\tint Fade(int a);\n"),
                     add("\tint m_nMore;\n"), add("\tvirtual void DrawRow();\n"), self.HEAD.replace(self.LINE, "\tvoid DrawRow();\n" + self.LINE),
                     add("\tvoid DrawRow();\n", "\tvirtual void Update(void);\n"),
                     add("\tvoid DrawRow();\n").replace("\tint m_nRow;\n", "").replace("\tint Fade(", "\tint m_nRow;\n\tint Fade(")):
            for r, why in self.in_another_lane(head).items():
                self.assertIn("is win's", why or "accepted", (r, head))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_the_code_of_a_new_member_is_no_difference(self):
        see = lambda t: identical.compile_text(compiler(), "src/renderer/Sprite.cpp", t.encode())  # noqa: E731
        old = "struct C { int x; int F(int); }; int C::F(int a) { return a * 3 + x; }"
        new = "struct C { int x; int F(int); int H(int); }; int C::H(int a) { return a * %s; } int C::F(int a) { return H(a) + x; }"
        m = [members.Member("a.h", 1, "C", "H")]
        a, b, c = see(old), see(new % "3"), see(new % "5")
        self.assertTrue(identical.differences(a, b))
        self.assertEqual(identical.differences(a, identical.without_members(b, m)), [])
        self.assertTrue(identical.differences(a, identical.without_members(c, m)))
        self.assertTrue(identical.differences(a, identical.without_members(b, [])))


class Splits(unittest.TestCase):
    A = "static void\nf(void)\n{\n\ta = 1;\n}\n"
    B = "void\ng(void)\n{\n\tf();\n}\n"
    OLD = '#include "x.h"\nstatic int a;\n#ifdef X\n' + A + "#endif\n" + B

    def test_pure_move(self):
        rest = '#include "x.h"\n' + self.B
        good = '#include "x.h"\nstatic int a;\n#ifdef X\n' + self.A + "#endif\n"
        self.assertIsNone(splits.pure_move(self.OLD, [rest, good]))
        for bad, why in ((good.replace("a = 1", "a = 2"), "not moved unchanged"),
                         (good.replace("static void", "void"), "not moved unchanged"),
                         (good.replace("#ifdef X\n", "").replace("#endif\n", ""), "other #if"),
                         (good.replace("static int a;\n", ""), "a static"),
                         (good.replace("static int a", "int a"), "a static"),
                         (good + "int b;\n", "new"), (good + self.B, "2 times")):
            self.assertIn(why, splits.pure_move(self.OLD, [rest, bad]) or "", bad)
        self.assertIsNone(splits.pure_move(self.OLD, [rest + "#ifdef X\n" + self.A + "#endif\n", good]))  # a copied helper
        old, macro = "#define N 3\n#define ADD(a, b) \\\n\t((a) + \\\n\t (b))\n" + self.OLD, "#define ADD(a, b) \\\n\t((a) + \\\n\t (b))\n"
        self.assertIsNone(splits.pure_move(old, ["#define N 3\n" + macro + rest, "#define N 3\n" + macro + good]))
        self.assertIn("only as it is", splits.pure_move(old, ["#define N 3\n" + macro + rest, "#define N 4\n" + good]))
        self.assertIn("only as it is", splits.pure_move(old, ["#define N 3\n" + macro + rest, macro.replace("+", "-") + good]))
        self.assertIsNone(splits.pure_move(self.OLD, [rest, "extern float b;\n" + good]))
        self.assertIn("twice", splits.pure_move(self.OLD, ["static int a;\n" + rest, good]))

    RGB = " public: struct { int r, g; }; C(void) { } C(int r, int g) : r(r), g(g) { } bool operator ==(const C &o) { return r == o.r; } "
    CONSTANTS = "const C ONE(1, 0x20);\nconst C TWO = ONE;\n#ifdef X\nconst C THREE(TWO.r, TWO.g);\n#else\nconst C THREE = C(5, 6);\n#endif\n#define SHOW(x) Use(x, THREE.r)\n"

    HEAD = '#include "x.h"\n'
    KINDS = "enum\n{\n\tOLD_DOOR, // the first\n\tNEW_DOOR = 4,\n#ifdef X\n\tBUS_DOOR,\n#endif\n};\n"
    DATA = "struct tData {\n\tint door;\n\tfloat size[NEW_DOOR];\n};\n"
    ROAD = "inline bool IsRoad(int e) { return e == OLD_DOOR; }\n"
    ONE, TWO = "void\none(tData *d)\n{\n\tIsRoad(d->door);\n}\n", "void\ntwo(tData *d)\n{\n\tIsRoad(BUS_DOOR);\n}\n"
    OWN = "static int count;\nvoid\nthree(void)\n{\n\tcount++;\n}\n"

    def shared(self, header, old=None, one=None, two=None, others=None, files=()):
        """What speaks against a split into Car.cpp and CarTwo.cpp with this CarShared.h, or None."""
        old = self.HEAD + self.KINDS + self.DATA + self.ROAD + self.OWN + self.ONE + self.TWO if old is None else old
        use = self.HEAD + '#include "CarShared.h"\n'
        texts = {"src/v/Car.cpp": use + self.OWN + self.ONE if one is None else one, "src/v/CarTwo.cpp": use + self.TWO if two is None else two}
        world = dict(texts, **{"src/v/CarShared.h": header}, **(others or {}))
        find = lambda word, tip=None: {f: t for f, t in world.items() if word.lower() in t.lower()}  # noqa: E731
        real, taken = splits.elsewhere, splits.name_is_taken
        with mock.patch.object(splits, "elsewhere", lambda p, t, family, tip: real(p, t, family, tip, find, list(world) + list(files))), \
                mock.patch.object(splits, "name_is_taken", lambda names, family, tip: taken(names, family, tip, find, lambda names: {"rwBusy": "vendor/rw.h"})), \
                mock.patch.object(splits, "used_elsewhere", lambda names, family, tip, real=splits.used_elsewhere: real(names, family, tip, find, lambda names: {"rwGo": "vendor/rw.h"})):
            return splits.split_problem("src/v/Car.cpp", old, texts["src/v/Car.cpp"], {f: t for f, t in world.items() if f in ("src/v/CarTwo.cpp", "src/v/CarShared.h")})

    def refused(self, why, *args, **more):
        self.assertIn(why, self.shared(*args, **more) or "accepted")

    VARIABLES = "static int count = 3, *last;\nint free;\n#ifdef X\nstatic char name[16] = \"a, b\";\n#endif\nstatic eMode mode = MODE_ONE;\n"
    EXTERN = "#pragma once\nextern int count, *last;\n#ifdef X\nextern char name[16];\n#endif\n"
    USES = "void\ntwo(int step)\n{\n\tcount += step;\n\tlast = &count;\n}\n"
    KEEPS = "void\none(void)\n{\n\tcount++;\n}\n"

    def opened(self, header=None, variables=None, two=None, old=None, **more):
        """A split where Car.cpp and CarTwo.cpp share variables that were static."""
        now = "int count = 3, *last;\nint free;\n#ifdef X\nchar name[16] = \"a, b\";\n#endif\nstatic eMode mode = MODE_ONE;\n" if variables is None else variables
        use = self.HEAD + '#include "CarShared.h"\n'
        two = self.USES if two is None else two
        return self.shared(self.EXTERN if header is None else header, self.HEAD + (old or self.VARIABLES) + self.KEEPS + two, use + now + self.KEEPS, use + two, **more)

    def test_variables_that_lose_static(self):
        """Recipe S: both files need them, the header declares them `extern`."""
        self.assertIsNone(self.opened())
        self.assertEqual(splits.SHARED, ["count", "last", "name"])
        self.assertIsNone(self.opened(two=self.USES.replace("\tcount +=", "#ifdef Y\n\tcount = 1;\n#endif\n\tcount +=")))
        self.assertIsNone(self.opened(others={"src/v/Bus.cpp": "static int count;\nvoid\ngo(int name)\n{\n\tcount = name;\n}\n"}), "their own business")
        now = "int count = 3, *last;\nint free;\n#ifdef X\nchar name[16] = \"a, b\";\n#endif\nstatic eMode mode = MODE_ONE;\n"
        for why, kw in (
                # the definition stays as it was, at its place
                ("keep the definition as it was", dict(variables=now.replace("= 3", "= 4"))),
                ("keep the definition as it was", dict(variables=now.replace("int count = 3, *last;\n", ""))),
                ("keep the definition as it was", dict(variables=now.replace("#ifdef X\n", "").replace("#endif\n", ""))),
                ("does not stand at its place", dict(variables="int free;\n" + now.replace("int free;\n", ""))),
                ("another type or #if", dict(header=self.EXTERN.replace("int count", "unsigned int count"))),
                ("another type or #if", dict(header=self.EXTERN.replace("name[16]", "name[8]"))),
                ("another type or #if", dict(header=self.EXTERN.replace("#ifdef X\n", "").replace("#endif\n", ""))),
                ("has to declare it, too", dict(header=self.EXTERN.replace(", *last", ""))),
                ("without a value", dict(header=self.EXTERN.replace("count,", "count = 3,"))),
                ("is no static variable of the original", dict(header=self.EXTERN + "extern int other;\n")),
                ("no plain static variable of the original", dict(header=self.EXTERN + "extern int free;\n")),
                ("without a value", dict(header=self.EXTERN + "extern const int LIMIT;\n", old=self.VARIABLES + "static const int LIMIT = 3;\n", variables=now + "const int LIMIT = 3;\n")),
                # lost, and not declared
                ("a static", dict(variables=now.replace("static eMode", "eMode"))),
                # declared a second time in a file that includes the header
                ("is also declared in two", dict(two=self.USES.replace("\tcount +=", "\tint count = 0;\n\tcount +="))),
                ("is also declared in two", dict(two=self.USES.replace("int step", "int step, float count"))),
                # the name is taken somewhere in the program
                ("is declared in src/v/Bus.cpp, too", dict(others={"src/v/Bus.cpp": "float count;\n"})),
                ("is declared in src/v/Bus.cpp, too", dict(others={"src/v/Bus.cpp": "#ifdef Y\nvoid\ncount(void)\n{\n\tgo();\n}\n#endif\n"})),
                ("is declared in src/v/Bus.cpp, too", dict(others={"src/v/Bus.cpp": "#define count 5\n"})),
                ("is declared in src/v/Bus.cpp, too", dict(others={"src/v/Bus.cpp": "void\ngo(void)\n{\n\textern int count;\n}\n"})),
                ("is declared in src/v/Bus.h, too", dict(others={"src/v/Bus.h": "static int count;\n"})),
                ("is declared in src/v/Bus.h, too", dict(others={"src/v/Bus.h": "struct count {\n\tint n;\n};\n"}))):
            self.assertIn(why, self.opened(**kw) or "accepted", kw)

    def test_old_warnings_are_counted_on_the_mac(self):
        """The original gives one warning twice: with both in the parts, it is old there too."""
        calls = []

        def run(cmd, **k):
            calls.append(cmd)
            here = os.path.join(k["cwd"], "..", "src", "v", "before_split_Car.cpp")
            said = 'echo Car.cpp\nclang++ -MD -MP -DX="a b" -Wall -o "obj/Car.o" -MF "obj/Car.d" -c "../src/v/Car.cpp"\nclang++ -o "obj/Bus.o" -c "../src/v/Bus.cpp"\n'
            if cmd[0] != "make":
                with open(here) as f:
                    self.assertEqual(f.read(), "old text")
                said = "".join("../src/v/before_split_Car.cpp:%d:5: warning: %s [-Wformat]\n" % x for x in ((3, "format"), (9, "format"), (9, "format"), (12, "other")))
            return mock.Mock(stdout=said, returncode=0)
        with tempfile.TemporaryDirectory() as d:
            os.makedirs(os.path.join(d, "src", "v"))
            os.makedirs(os.path.join(d, "build"))
            real = splits.make_says
            with mock.patch.object(splits.machine, "REPO", d), mock.patch.object(splits.machine, "WINDOWS", False), mock.patch.object(splits, "text_of", lambda f, c: "old text"), \
                    mock.patch.object(splits, "make_says", lambda t, f: real(t, f, run)):
                self.assertEqual(splits.warnings_before("c", "src/v/Car.cpp", "format [-Wformat]"), 2)
                self.assertEqual(splits.warnings_before("c", "src/v/Car.cpp", "other [-Wformat]"), 1)
                self.assertEqual(splits.warnings_before("c", "src/v/Car.cpp", "new [-Wformat]"), 1)
                self.assertEqual(splits.warnings_before("c", "src/v/Van.cpp", "format [-Wformat]"), 1)  # make does not know it
            self.assertEqual(os.listdir(os.path.join(d, "src", "v")), [])
        self.assertEqual(calls[1], ["clang++", "-DX=a b", "-Wall", "-c", "-fsyntax-only", "../src/v/before_split_Car.cpp"])

    TABLE = "static const float aSpeed[] = {\n\t1.0f, -2.5f, // slow\n\tMAX_SPEED\n};\n"
    READS = "void\ntwo(int n)\n{\n\tGo(aSpeed[n] + *aSpeed);\n}\n"

    def table(self, header="extern const float aSpeed[];\n", old=None, now=None, two=None, **more):
        old = self.TABLE if old is None else old
        return self.opened(header="#pragma once\n" + header, old=old, variables=old.replace("static ", "", 1) if now is None else now, two=two or self.READS, **more)

    def test_a_shared_table(self):
        """A `static const` table of plain numbers may lose its `static`, too."""
        self.assertIsNone(self.table())
        self.assertEqual(splits.SHARED, ["aSpeed"])
        self.assertIsNone(self.table("extern const uint8 aSpeed[2][3];\n", "static const uint8 aSpeed[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };\n"))
        self.assertIsNone(self.table(two=self.READS.replace("Go(", "if(n && aSpeed[1] > 0.0f)\n\t\tn = n * aSpeed[2];\n\tGo(")))
        for why, kw in (
                ("another type or #if", dict(header="extern const double aSpeed[];\n")),
                ("another type or #if", dict(header="extern const float aSpeed[4];\n")),
                ("another type or #if", dict(header="extern float aSpeed[];\n")),
                ("without a value", dict(header="extern const float aSpeed;\n")),
                ("without a value", dict(header="extern const float aSpeed[] = { 1.0f };\n")),
                ("without a value", dict(header="extern const float *aSpeed[];\n", old="static const float *aSpeed[] = { nil };\n")),
                ("without a value", dict(header="extern const char *const aSpeed[];\n", old="static const char *const aSpeed[] = { \"a\" };\n")),
                ("without a value", dict(header="extern const CVector aSpeed[];\n", old="static const CVector aSpeed[] = { 1 };\n")),
                ("no constant", dict(old=self.TABLE.replace("MAX_SPEED", "Fastest()"))),
                ("no constant", dict(old=self.TABLE.replace("MAX_SPEED", "gFastest"))),
                ("keep the definition as it was", dict(now=self.TABLE.replace("static ", "").replace("-2.5f", "2.5f"))),
                ("keep the definition as it was", dict(now="")),
                ("no plain static variable", dict(old="float aSpeed[] = { 1.0f };\n", now="float aSpeed[] = { 1.0f };\n", header="extern const float aSpeed[];\n")),
                ("no plain static variable", dict(two="const float aSpeed[] = { 1.0f };\n" + self.READS)),
                ("is also declared in two", dict(two=self.READS.replace("int n", "int n, float *aSpeed"))),
                ("is also declared in two", dict(two=self.READS.replace("Go(", "const float aSpeed[2] = { 0.0f };\n\tGo("))),
                ("is also declared in two", dict(two=self.READS.replace("Go(", "for(float *aSpeed = Get(); n;)\n\tGo("))),
                ("is also declared in two", dict(two=self.READS.replace("Go(", "int k, aSpeed[2];\n\tGo("))),
                ("is declared in src/v/Bus.cpp, too", dict(others={"src/v/Bus.cpp": "float aSpeed[3];\n"})),
                ("address of the table", dict(two=self.READS.replace("Go(", "if(gTable == aSpeed)\n\t\tGo("))),
                ("address of the table", dict(two=self.READS.replace("Go(", "if(aSpeed != gTable)\n\t\tGo("))),
                ("address of the table", dict(two=self.READS.replace("Go(", "Keep(&aSpeed);\n\tGo(")))):
            self.assertIn(why, self.table(**kw) or "accepted", kw)
        name = "extern const float rwBusy[];\n"
        self.assertIn("rwBusy is a name in vendor/rw.h", self.table(name, self.TABLE.replace("aSpeed", "rwBusy"), two=self.READS.replace("aSpeed", "rwBusy")))

    CARS = "Const static tCar aCars[MAX_CARS] = {\n\t{ SFX_ONE, 5, { 1, 2 } }, // the first\n\t{ SFX_TWO, -6, { 3, 4 } }\n};\n"
    CAR = "struct tCar {\n\teSfx sound;\n\tint32 pitch;\n\tuint8 doors[2];\n};\n"
    SFX = "enum eSfx\n{\n\tSFX_ONE,\n\tSFX_TWO\n};\n"

    def test_a_shared_table_of_structs(self):
        """Also a table of structs of numbers, whose type moves to the header with it, and `Const static`."""
        extern, use = "extern Const tCar aCars[MAX_CARS];\n", "void\ntwo(int n)\n{\n\tGo(aCars[n].pitch);\n}\n"

        def go(car=self.CAR, cars=self.CARS, now=None, extern=extern, two=use, headers={"src/v/Sounds.h": self.SFX}):  # noqa: B006
            find = lambda n, tip=None: {f: t for f, t in headers.items() if n in t}  # noqa: E731
            with mock.patch.object(splits, "grep", find):
                return self.opened(header="#pragma once\n" + car + extern, old=car + cars, variables=splits.FIRST.sub(r"\1", cars) if now is None else now, two=two)
        self.assertIsNone(go())
        self.assertEqual(splits.SHARED, ["aCars"])
        self.assertIsNone(go(cars=self.CARS.replace("Const static", "static const"), extern=extern.replace("Const", "const")))
        for why, kw in (
                ("keep the definition as it was", dict(now=self.CARS.replace(" static", "").replace("-6", "6"))),
                ("keep the definition as it was", dict(now=self.CARS.replace("Const static ", ""))),
                ("another type or #if", dict(cars=self.CARS.replace("Const ", ""))),
                ("no plain static variable", dict(cars=self.CARS.replace(" static", ""))),
                ("another type or #if", dict(extern=extern.replace("MAX_CARS", ""))),
                ("no constant", dict(cars=self.CARS.replace("-6", "Pitch()"))),
                ("no constant", dict(cars=self.CARS.replace("-6", "gPitch"))),
                ("without a value", dict(car=self.CAR.replace("int32 pitch", "int32 *pitch"))),
                ("without a value", dict(car=self.CAR.replace("int32 pitch", "const char *pitch"))),
                ("without a value", dict(car=self.CAR.replace("int32 pitch", "CVector pitch"))),
                ("without a value", dict(car=self.CAR.replace("int32 pitch;", "int32 pitch;\n\ttCar() {}"))),
                ("without a value", dict(car=self.CAR.replace("int32 pitch;", "int32 pitch;\n\t~tCar();"))),
                ("without a value", dict(car=self.CAR.replace("struct tCar", "struct tCar : tThing"))),
                ("without a value", dict(car=self.CAR.replace("int32 pitch;", "#ifdef X\n\tint32 pitch;\n#endif"))),
                ("without a value", dict(headers={})),
                ("without a value", dict(headers={"src/v/Sounds.h": self.SFX.replace("enum", "struct")})),
                ("without a value", dict(headers={"src/v/Sounds.h": self.SFX, "src/v/Other.h": self.SFX})),
                ("address of the table", dict(two=use.replace("Go(", "Keep(&aCars);\n\tGo("))),
                ("address of the table", dict(two=use.replace("Go(", "Keep(&aCars[n]);\n\tGo("))),
                ("address of the table", dict(two=use.replace("Go(", "if(gCars == aCars)\n\t\tGo("))),
                ("is also declared in two", dict(two=use.replace("int n", "int n, tCar *aCars")))):
            self.assertIn(why, go(**kw) or "accepted", kw)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_tables_from_a_header(self):
        """`static char names[][9]` in a header: both parts have one, which is fine if nobody writes to it."""
        see = lambda t: identical.compile_text(compiler(), "src/renderer/Sprite.cpp", t, identical.pieces, " /Od")  # noqa: E731
        head = 'bool Open(const char *f, int n); bool Open(int k); void Fill(char *f); int Say(const char *f, ...); void Pick(char *f); int Pick(const char *f); static char names[][9] = { "one", "two" }; '

        def go(two, table=head, changed=()):
            one = "bool F(int i) { return Open(names[i], 3); } "
            before, texts = see((table + one + two).encode()), {"a.cpp": one, "b.cpp": two}
            units = {f: ((table + t).encode(), see) for f, t in texts.items()}
            parts = {f: see(t) for f, (t, _) in units.items()}
            tables = identical.header_tables(before, parts, units, texts, changed)
            said = identical.split_differences(before, parts, {"F", "G"}, (), tables)
            self.assertEqual(len(tables), 0 if said else 1, (two, said))
            return "; ".join(said)
        self.assertEqual(go("bool G(int i) { return Open(names[i], 3); }"), "")
        self.assertEqual(go("int G(int i) { return Say(\"%s\", names[i]); }"), "")
        self.assertEqual(go("struct M { int n[3]; }; extern M m; bool G(int i) { return Open(names[m.n[1] % 2], 3); }"), "")
        n = "extern int n[]; "
        for two in (n + "bool G(int i) { return Open(names[n[names[0][0] = 0]], 3); }", n + "bool G(int i) { return Open(names[n[i] = 1], 3); }", n + "bool G(int i) { return Open(names[n[i]++], 3); }",
                    n + "bool G(int i) { return Open(names[n[i] += 1], 3); }", n + "bool G(int i) { return Open(names[n[i] >>= 1], 3); }", n + "bool G(int i) { return Open(names[n[--i]], 3); }",
                    n + "bool G(int i) { return Open(names[n[*names[0]]], 3); }", n + "bool G(int i) { return Open(names[n[n[i]]], 3); }",
                    "bool G(int i) { names[i][0] = 'x'; return Open(names[i], 3); }", "void G(int i) { Fill(names[i]); }", "void G(int i) { Fill((char*)names[i]); }",
                    "void G(int i) { Fill((char*)(names[i])); }", "void G(int i) { Pick(names[i]); }", "char *G(int i) { return names[i]; }", "bool G(char *s) { return s == names[1]; }",
                    "void *G() { return &names; }", "void *G() { return names; }", "int G(int i) { char *p = names[i]; *p = 'x'; return Say(names[i]); }", "int G(int i) { return Say(names[i] + 1); }"):
            self.assertIn("names is there 2 times", go(two), two)
        self.assertIn("names is there 2 times", go("bool G(int i) { return Open(names[i], 3); }", changed=["static char names[][9];"]))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_shared_table_in_the_compiled_code(self):
        see = lambda t: identical.compile_text(compiler(), "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        use = " extern const float v[]; float F(int n) { return v[n] * 2.0f; } "
        old = see("static const float v[] = { 1.0f, 2.5f };" + use.replace("extern const float v[];", ""))
        whole, part = see(use.split("float F")[0] + "const float v[] = { 1.0f, 2.5f };" + " int G() { return 1; }"), see(use)
        self.assertIsNone(identical.wrongly_opened(old, {"a.cpp": whole, "b.cpp": part}, ["v"]))
        differ = lambda a, b: identical.split_differences(old, {"a.cpp": a, "b.cpp": b}, {"F", "G"})  # noqa: E731
        self.assertEqual([d for d in differ(whole, part) if "G" not in d], [])
        wrong = see(use.split("float F")[0] + "const float v[] = { 1.0f, 2.0f };" + " int G() { return 1; }")
        self.assertNotEqual([d for d in differ(wrong, part) if "G" not in d], [])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_shared_table_of_structs_in_the_compiled_code(self):
        """Every byte of the table is compared, and each function that reads it."""
        see = lambda t: identical.compile_text(compiler(), "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        kind, use = "enum E { A, B }; struct S { E e; int n; unsigned char c[2]; }; ", " int F(int i) { return v[i].n + v[i].c[1]; } "
        value = "S v[2] = { { A, 5, { 1, 2 } }, { B, -6, { 3, 4 } } };"
        old = see(kind + "const static " + value + use + " int G(int i) { return v[i].e; }")
        part = see(kind + "extern const S v[2];" + use)

        def go(v):
            whole = see(kind + "extern const S v[2]; const " + v + " int G(int i) { return v[i].e; }")
            return identical.wrongly_opened(old, {"a.cpp": whole, "b.cpp": part}, ["v"]) or identical.split_differences(old, {"a.cpp": whole, "b.cpp": part}, {"F"})
        self.assertEqual(go(value), [])
        for a, b in (("-6", "6"), ("{ B", "{ A"), ("3, 4", "3, 5")):
            self.assertTrue(go(value.replace(a, b)), a)

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_shared_variables_in_the_compiled_code(self):
        """The same names and values with and without `static`; no constructor, no destructor, no computed value."""
        see = lambda t: identical.compile_text(compiler(), "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        use = " int n; int get(); struct S { int x; }; struct C { int x; C() : x(get()) {} }; struct D { int x; ~D() { n = x; } }; %s int F() { return v%s; }"
        for kind, member, fine in (("int v = 3;", "", True), ("int v;", "", True), ("S v = { 4 };", ".x", True), ("C v;", ".x", False), ("D v;", ".x", False), ("int v = get();", "", False)):
            old, new = see(use % ("static " + kind, member)), see(use % (kind, member))
            why = identical.wrongly_opened(old, {"a.cpp": new}, ["v"])
            self.assertEqual(why is None, fine, (kind, why))
            if fine:
                self.assertEqual(identical.split_differences(old, {"a.cpp": new}, {"F"}), [], kind)
                self.assertIn("does not declare it", identical.wrongly_opened(old, {"a.cpp": new}, []))

    def test_a_shared_variable_defined_in_both_branches(self):
        """`defaultFullscreenRes` in win.cpp: another value on each side of one #if."""
        old = "#ifndef X\nstatic int full = 1;\n#else\nstatic int full = 0;\n#endif\n"
        two = "void\ntwo(void)\n{\n\tfull++;\n}\n"
        head = "#pragma once\nextern int full;\n"
        go = lambda o, h=head, v=None: self.opened(header=h, old=o, variables=v or o.replace("static ", ""), two=two)  # noqa: E731
        self.assertIsNone(go(old))
        self.assertIn("keep the definition", go(old, v=old.replace("static ", "", 1)))
        self.assertIn("another type or #if", go(old, "#pragma once\n#ifndef X\nextern int full;\n#endif\n"))
        self.assertIn("another type or #if", go(old.replace("int full = 0", "bool full = 0")))
        self.assertIn("another type or #if", go(old.replace("#else", "#endif\n#ifdef Y")))
        self.assertIsNone(go(old.replace("#ifndef X", "#if defined(X) && Y")))
        self.assertTrue(go("#ifdef Z\nint z;\n#elif X\n" + old.split("\n", 1)[1]), "the first branch has none")

    def test_shared_variables_have_constant_values(self):
        for value, fine in (("0", True), ("-1.5f", True), ("{ 1, 2, { 3 } }", True), ('RWSTRING("Grand theft auto 3")', True), ("MAX_SIZE*2", False), ("FIRST | SECOND", True),
                            ("FindIt()", False), ("&other", False), ("other", False), ("nil", True), ("NULL", True), ('"it\'s"', True)):
            head = "#pragma once\nextern int rate;\n"
            why = self.opened(header=head, old="static int rate = %s;\n" % value, variables="int rate = %s;\n" % value, two="void\ntwo(void)\n{\n\trate++;\n}\n")
            self.assertEqual(why is None or "no constant" not in why, fine, (value, why))
        self.assertIn("rwBusy is a name in vendor/rw.h", self.opened(header="#pragma once\nextern int rwBusy;\n", old="static int rwBusy;\n", variables="int rwBusy;\n"))

    HELPERS = "static bool\nIsNear(tCar *car, float far)\n{\n\treturn car->x < far;\n}\n#ifdef X\nstatic void\nHonk(void)\n{\n\tn++;\n}\n#endif\n"
    CALLS = "void\nBig(tCar *car)\n{\n\tif(IsNear(car, 2.0f))\n\t\tHonk();\n}\n"
    CALLED = "#pragma once\nbool IsNear(tCar *car, float far);\n#ifdef X\nvoid Honk(void);\n#endif\n"

    def called(self, header=None, helpers=None, big=None, old=None, **more):
        """A split that moves the static helpers of one big function to CarTwo.cpp."""
        use = self.HEAD + '#include "CarShared.h"\n'
        return self.shared(self.CALLED if header is None else header, self.HEAD + "int n;\n" + (old or self.HELPERS) + self.CALLS, use + "int n;\n" + (big or self.CALLS),
                           use + "extern int n;\n" + (helpers or self.HELPERS.replace("static ", "")), **more)

    def test_functions_that_lose_static(self):
        """Recipe S: the big function stays, its helpers move, and the header declares them."""
        self.assertIsNone(self.called())
        self.assertEqual((splits.CALLED, splits.SHARED), (["Honk", "IsNear"], []))
        moved, one = self.HELPERS.replace("static ", ""), "bool IsNear(tCar *car, float far);\n"
        for why, kw in (
                ("unchanged but for `static`", dict(helpers=moved.replace("< far", "<= far"))),
                ("unchanged but for `static`", dict(helpers=self.HELPERS)),
                ("unchanged but for `static`", dict(helpers=moved.replace("#ifdef X\n", "").replace("#endif\n", ""))),
                ("unchanged but for `static`", dict(big=moved + self.CALLS)),  # there twice
                ("other #if conditions", dict(header=self.CALLED.replace("#ifdef X\n", "").replace("#endif\n", ""))),
                ("another type than in the original", dict(header=self.CALLED.replace("float far", "int far"))),
                ("another type than in the original", dict(header=self.CALLED.replace("bool IsNear", "int IsNear"))),
                ("may hold types", dict(header=self.CALLED.replace("float far", "float far = 1.0f"))),
                ("there twice", dict(header=self.CALLED + one)),
                ("not the one static function", dict(header=self.CALLED + "void Big(tCar *car);\n")),
                ("not the one static function", dict(header=self.CALLED + "void Other(void);\n")),
                ("not the one static function", dict(old=self.HELPERS + "static bool\nIsNear(int x)\n{\n\treturn x;\n}\n")),
                ("not moved unchanged", dict(header=self.CALLED.replace(one, ""))),  # lost `static`, and is not declared
                ("declared a second time", dict(old="static bool IsNear(tCar *car, float far);\n" + self.HELPERS)),
                ("keeps its `static`", dict(header=self.CALLED + "bool Alone(void);\n", old=self.HELPERS + "static bool\nAlone(void)\n{\n\treturn 1;\n}\n", helpers=moved + "bool\nAlone(void)\n{\n\treturn 1;\n}\n")),
                # the name stands anywhere else, be it static there, a member or a call
                ("needs one of its own", dict(others={"src/v/Bus.cpp": "static bool\nIsNear(int a)\n{\n\treturn a;\n}\n"})),
                ("needs one of its own", dict(others={"src/v/Bus.h": "class CBus\n{\n\tvoid Honk(int);\n};\n"})),
                ("needs one of its own", dict(others={"src/v/Bus.cpp": "void\ngo(void)\n{\n\tHonk();\n}\n"}))):
            with self.subTest(why, **kw):
                self.assertIn(why, self.called(**kw) or "accepted")
        both = self.HEAD + '#include "CarShared.h"\n'
        self.refused("does not include it", self.CALLED, self.HEAD + "int n;\n" + self.HELPERS + self.CALLS, both + "int n;\n" + self.CALLS, self.HEAD + "extern int n;\n" + moved)
        self.assertIn("rwGo is a name in vendor/rw.h", self.called(header="#pragma once\nvoid rwGo(void);\n", old="static void\nrwGo(void)\n{\n}\n", helpers="void\nrwGo(void)\n{\n}\n", big="void\nBig(tCar *car)\n{\n\trwGo();\n}\n"))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_functions_that_lose_static_in_the_compiled_code(self):
        see = lambda t: identical.compile_text(compiler(), "src/renderer/Sprite.cpp", t.encode(), identical.pieces, " /Od")  # noqa: E731
        old = see("int n; static int Go(int a) { return a + n; } int Big() { return Go(2); }")
        big, go = see("extern int n; int Go(int a); int Big() { return Go(2); }"), "int n; int Go(int a) { return a + n; }"
        parts = {"a.cpp": big, "b.cpp": see(go)}
        self.assertIsNone(identical.wrongly_opened(old, parts, [], ["Go"]))
        self.assertIn("Go lost `static`", identical.wrongly_opened(old, parts, []))
        self.assertEqual(identical.split_differences(old, parts, {"Go", "Big"}), [])
        # with a frame of its own it has unwind data, which names a static function in another way
        frame = "struct S { int a[9]; }; S Get(int); %s"
        framed = see(frame % "static int Go(int a) { S s = Get(a); return s.a[2]; } int Big() { return Go(2); }")
        ends = [see(frame % t) for t in ("int Go(int a); int Big() { return Go(2); }", "int Go(int a) { S s = Get(a); return s.a[2]; }", "int Go(int a) { S s = Get(a); return s.a[3]; }")]
        self.assertTrue(any(".pdata" in repr(p.value) for n, p in framed.items() if "Go" in n))
        self.assertEqual(identical.split_differences(framed, {"a.cpp": ends[0], "b.cpp": ends[1]}, {"Go", "Big"}), [])
        self.assertTrue(identical.split_differences(framed, {"a.cpp": ends[0], "b.cpp": ends[2]}, {"Go", "Big"}))
        for a, b in (("a + n", "a - n"), ("return a", "n = 0; return a")):
            self.assertTrue(identical.split_differences(old, {"a.cpp": big, "b.cpp": see(go.replace(a, b))}, {"Go", "Big"}))
        self.assertTrue(identical.split_differences(old, {"a.cpp": see("int Go(int a); int Big() { return Go(3); }"), "b.cpp": see(go)}, {"Go", "Big"}))

    def test_at_most_ten_shared_variables(self):
        for n, fine in ((10, True), (11, False)):
            each = lambda word: "".join("%s int v%d;\n" % (word, k) for k in range(n))  # noqa: E731
            why = self.opened(header="#pragma once\n" + each("extern"), old=each("static"), variables=each("").replace("\n ", "\n").strip(" "))
            self.assertEqual(why, None if fine else "CarShared.h: 11 variables would lose `static`, at most 10 may")

    def test_shared_header(self):
        """Recipe S may move declarations that both files need to one new header."""
        all_of_it = self.KINDS + self.DATA + self.ROAD
        self.assertIsNone(self.shared("#pragma once\n" + all_of_it))
        self.assertIsNone(self.shared('#pragma once\n#include "y.h"\n' + all_of_it))
        self.assertIsNone(self.shared("#ifndef CAR_SHARED_H\n#define CAR_SHARED_H\n" + all_of_it + "#endif\n"))
        self.refused("#pragma once, or an include guard", all_of_it)
        self.refused("#pragma once, or an include guard", "#ifndef CAR_SHARED_H\n#define CAR_SHARED_H\n" + all_of_it + "#else\n#endif\n")
        for a, b, why in (("NEW_DOOR = 4", "NEW_DOOR = 5", "not word for word"), ("OLD_DOOR, //", "NEW_DOOR, //", "not word for word"),
                          ("\tint door;\n\tfloat size[NEW_DOOR];", "\tfloat size[NEW_DOOR];\n\tint door;", "not word for word"),
                          ("#ifdef X", "#ifndef X", "not word for word"), ("e == OLD", "e != OLD", "not word for word")):
            self.assertIn(a, all_of_it)
            self.refused(why, "#pragma once\n" + all_of_it.replace(a, b))
        self.refused("not in the order", "#pragma once\n" + self.ROAD + self.KINDS + self.DATA)
        self.refused("other #if conditions", "#pragma once\n" + self.KINDS + "#ifdef Y\n" + self.DATA + "#endif\n" + self.ROAD)
        self.refused("a line outside the functions is gone", "#pragma once\n" + self.KINDS + self.ROAD)
        self.refused("has to keep the definition as it was", "#pragma once\n" + all_of_it + "extern int count;\n")

    def test_shared_header_in_a_file_that_is_one_if(self):
        """sampman_oal.cpp stands inside #ifdef AUDIO_OAL as a whole."""
        def wrap(text, a="#ifdef AL\n", b="#endif\n"):
            return "// a comment\n\n" + a + text + b
        body, use = self.KINDS + self.DATA + self.ROAD, self.HEAD + '#include "CarShared.h"\n'
        old, one, two = wrap(self.HEAD + body + self.OWN + self.ONE + self.TWO), wrap(use + self.OWN + self.ONE), wrap(use + self.TWO)
        good = "#pragma once\n#ifdef AL\n" + body + "#endif\n"
        self.assertIsNone(self.shared(good, old, one, two))
        self.assertIsNone(self.shared("#ifndef CAR_SHARED_H\n#define CAR_SHARED_H\n#ifdef AL\n" + body + "#endif\n#endif\n", old, one, two))
        self.refused("under other #if conditions", "#pragma once\n" + body, old, one, two)  # the header says it, too
        # the #include outside the condition, under one more, or not the last one
        self.refused("under no #if but the one around", good, old, one, wrap(self.HEAD + '#ifdef X\n#include "CarShared.h"\n#endif\n' + self.TWO))
        self.refused("under no #if", good, old, one, '#include "CarShared.h"\n' + wrap(self.HEAD + self.TWO))
        self.refused("under no #if but the one around", good, old, one, wrap('#include "CarShared.h"\n' + self.HEAD + self.TWO))
        # one function outside, another condition in one half, an #else, two blocks of the same condition
        out = wrap(self.HEAD + body + self.ONE + self.TWO) + self.OWN
        self.refused("under no #if", good, out, wrap(use + self.ONE) + self.OWN, two)
        self.assertIsNotNone(self.shared(good, old, one, wrap(use + self.TWO, "#ifndef AL\n")))
        for end in ("#else\n#endif\n", "#else\n" + self.OWN.replace("three", "four") + "#endif\n", "#endif\n#ifdef AL\n#endif\n"):
            self.assertEqual(splits.enclosing(wrap(self.TWO, b=end)), ())
        self.assertIsNotNone(self.shared(good, wrap(self.HEAD + body + self.OWN + self.ONE + self.TWO, b="#else\n#endif\n"),
                                         wrap(use + self.OWN + self.ONE, b="#else\n#endif\n"), two))
        self.assertEqual(splits.enclosing(old), ("ifdef AL",))
        # sampman_miles.cpp: the same lines before the condition in every file
        top = "#define WINDOWS\n#include \"common.h\"\n// why\n#pragma warning(1)\n"
        self.assertIsNone(self.shared(good, top + old, top + one, "// other words\n" + top.replace("#include \"common.h\"", "#include  \"common.h\" // too") + two))
        for other in ("", top.replace("WINDOWS", "WINDOW"), top + "#undef B\n", "#include \"common.h\"\n#define WINDOWS\n#pragma warning(1)\n"):
            self.assertIsNotNone(self.shared(good, top + old, top + one, other + two), other)
        for more in ("extern int nCount;\n", "struct Early;\n", "#ifdef X\n#endif\n"):
            self.assertIsNotNone(self.shared(good, top + more + old, top + more + one, top + more + two), more)
        self.assertIsNotNone(self.shared(good, top + old + "#undef WINDOWS\n", top + one + "#undef WINDOWS\n", top + two + "#undef WINDOWS\n"))

    def test_shared_header_is_used_by_the_split_only(self):
        good, use = "#pragma once\n" + self.KINDS + self.DATA + self.ROAD, self.HEAD + '#include "CarShared.h"\n'
        for text in ("struct tData { int other; };\n", "class tData\n{\npublic:\n\tint a;\n};\n", "typedef int tData;\n",
                     "typedef struct {\n\tint a;\n} tData;\n", "inline bool IsRoad(int e) { return false; }\n",
                     "bool\nIsRoad(int e)\n{\n\treturn false;\n}\n"):
            self.refused("is declared in src/w/Other.cpp, too", good, others={"src/w/Other.cpp": text})
        for text in ("struct tData;\nvoid f(tData *d);\n", "// tData IsRoad\n", "int x = IsRoad(3);\n"):
            self.assertIsNone(self.shared(good, others={"src/w/Other.cpp": text}))
        self.refused("not a file of this split", good, others={"src/w/Other.cpp": '#include "../v/carshared.h"\n'})
        self.refused("another file of that name", good, files=["src/w/carshared.h"])
        self.refused("include guard GUARD", "#ifndef GUARD\n#define GUARD\n" + good[13:] + "#endif\n", others={"src/w/Other.cpp": "#define GUARD\n"})
        self.refused("once, after the other #includes", good, two='#include "CarShared.h"\n' + self.HEAD + self.TWO)
        self.refused("once, after the other #includes", good, one=use.replace('#include "Car', '#ifdef X\n#include "Car') + "#endif\n" + self.OWN + self.ONE)
        self.refused("once, after the other #includes", good, one=self.HEAD + self.OWN + '#include "CarShared.h"\n' + self.ONE)
        self.refused("included by 1 file", good, two=self.HEAD + self.TWO)
        self.refused("still in Car.cpp", good, one=use + self.DATA + self.OWN + self.ONE)

    def test_what_a_shared_header_may_not_hold(self):
        use, tail = self.HEAD + '#include "CarShared.h"\n', self.OWN + self.ONE + self.TWO
        for text, why in (("inline int\nnext(void)\n{\n\tstatic int n;\n\treturn n++;\n}\n", "static data"),
                          ("inline int next(void) { static int n; return n++; }\n", "static data"),
                          ("inline int next(void) { return count++; }\n", "names that the original declares itself: count"),
                          ("static int next(void) { return 1; }\n", "only an inline function"),
                          ("struct S { static int n; };\n", "may hold types"), ("struct S { int n; } s;\n", "may hold types"),
                          ("struct S s = { 1 };\n", "may hold types"), ("static const int N = 3;\n", "may hold types"),
                          ("#define N 3\n", "nothing in the header uses"), ("#define NEXT (count + 1)\nstruct S { int n[NEXT]; };\n", "itself: count"),
                          ("#undef N\n", "may hold types")):
            self.refused(why, "#pragma once\n" + text, old=self.HEAD + text + tail)
        for text in ("typedef void (*tCall)(int);\n", "typedef struct {\n\tint a;\n} tPair;\n", "union U { int a; float b; };\n",
                     "static inline int next(void) { return 1; }\n", "#define N 3\nstruct S { int n[N]; };\n"):
            self.assertIsNone(self.shared("#pragma once\n" + text, old=self.HEAD + text + tail, one=use + self.OWN + self.ONE), text)
        size = "#define N 3\n", "struct S { int n[N]; };\n"
        # an unnamed struct with a variable declares no keyword; its other words stay on the strict side
        array, entry = "struct\n{\n\tconst char *id;\n\tint sources;\n}list[4];\n", "struct S { char file[8]; int %s; };\n"
        self.assertIsNone(self.shared("#pragma once\n" + entry % "length", old=self.HEAD + entry % "length" + array + tail, one=use + array + self.OWN + self.ONE))
        self.refused("itself: sources", "#pragma once\n" + entry % "sources", old=self.HEAD + entry % "sources" + array + tail, one=use + array + self.OWN + self.ONE)
        odd = "#define char short\n"  # a keyword that a macro replaces is another matter
        self.refused("itself: char", "#pragma once\n" + entry % "length", old=self.HEAD + entry % "length" + odd + tail, one=use + odd + self.OWN + self.ONE)
        self.refused("itself: N", "#pragma once\n" + size[1], old=self.HEAD + size[0] + size[1] + tail, one=use + size[0] + self.OWN + self.ONE)
        self.refused("before it was declared", "#pragma once\n" + size[0] + size[1], old=self.HEAD + "#ifdef N\n#endif\n" + size[0] + size[1] + tail)
        self.refused("before an #include", "#pragma once\n" + size[0] + size[1], old=size[0] + size[1] + self.HEAD + tail)
        late = self.HEAD + size[1].replace("N", "3") + self.OWN + '#include "late.h"\n' + self.ONE + self.TWO  # an #include between functions
        self.assertIsNone(self.shared("#pragma once\n" + size[1].replace("N", "3"), old=late, one=use + self.OWN + '#include "late.h"\n' + self.ONE))
        self.refused("a second time", "#pragma once\n" + size[0] + size[1], old=self.HEAD + size[0] + size[1] + "#undef N\n" + tail)

    def test_a_variable_between_the_includes(self):
        """glfw.cpp defines one between its #include lines: the header stands after the last of them."""
        good, amid = "#pragma once\n" + self.KINDS + self.DATA + self.ROAD, '#include "first.h"\nunsigned nVersion;\n'
        body, use = self.KINDS + self.DATA + self.ROAD, '#include "CarShared.h"\n'
        old, two = amid + self.HEAD + body + self.OWN + self.ONE + self.TWO, '#include "first.h"\n' + self.HEAD + use + self.TWO
        self.assertIsNone(self.shared(good, old, amid + self.HEAD + use + self.OWN + self.ONE, two))
        once = "once, after the other #includes"
        self.refused(once, good, old, amid + use + self.HEAD + self.OWN + self.ONE, two)
        self.refused(once, good, old, amid + self.HEAD + self.OWN + use + self.ONE, two)
        self.refused(once, good, self.HEAD + "unsigned nVersion;\n" + body + self.OWN + self.ONE + self.TWO, self.HEAD + "unsigned nVersion;\n" + use + self.OWN + self.ONE, self.HEAD + use + self.TWO)
        self.assertIsNotNone(self.shared(good, old, amid.replace("unsigned", "signed") + self.HEAD + use + self.OWN + self.ONE, two))

    def test_a_value_is_no_declaration(self):
        for text, names in (("static RwBool ForegroundApp = TRUE;", {"ForegroundApp"}), ("static int a = B, *c = D, e;", {"a", "c", "e"}), ("int a[N] = { B, C };", {"a"}),
                            ("static CVector v(A, 1);", {"v"}), ("bool operator==(const X &a);", {"operator"}), ("int a = G(B) + C;", {"a"})):
            self.assertEqual(names, splits.declares(text)[1], text)
        self.assertIn("x", splits.declares("struct { int x = y; } s[3], t")[1])

    def test_guard_accepts_a_shared_header(self):
        old, new = self.HEAD + self.KINDS + self.ONE + self.TWO, "#ifndef H_H\n#define H_H\n" + self.KINDS + "#endif\n"
        texts = {"a.cpp": (old, self.HEAD + self.ONE), "b.cpp": ("", self.HEAD + self.TWO), "h.h": ("", new)}
        with mock.patch.object(guard, "before_after", lambda f, base="HEAD": texts[f]):
            self.assertTrue(guard.check(sorted(texts), together=True)[0])
            texts["h.h"] = ("", new.replace("4", "5"))
            self.assertFalse(guard.check(sorted(texts), together=True)[0])

    def test_constants_in_two_files(self):
        """A constant whose constructor only stores plain values may be in both files, others not."""
        classes = lambda name: {"C": (self.RGB,), "D": (" D(int a) { n = a; count++; } ",)}.get(name, ())  # noqa: E731
        f, g = "void\nf(void)\n{\n\tUse(ONE);\n}\n", "void\ng(void)\n{\n\tUse(THREE);\n}\n"

        def go(change=lambda t: t, second=lambda t: t, one=f, two=g):
            c = change(self.CONSTANTS)
            return splits.pure_move(c + one + two, [c + one, second(c) + two], classes)
        self.assertIsNone(go())
        self.assertIsNone(go(lambda t: t.replace("const C", "static const C")))
        for change, why in ((lambda t: t.replace("const C ONE", "C ONE"), "twice"),  # not constant
                            (lambda t: t.replace("(1, 0x20)", "(1, Count())"), "computed"), (lambda t: t.replace("(1, 0x20)", "(1, n)"), "not a constant"),
                            (lambda t: t.replace("const C ONE(1, 0x20)", "const D ONE(1)"), "does more than store"),
                            (lambda t: "const D FOUR(1);\n" + t, "does more than store"),
                            (lambda t: t + "C *where = Find(ONE);\n", "twice"),
                            (lambda t: t + "#define ADDRESS &ONE\n", "address"), (lambda t: t + "#define ALSO ONE\n", "outside the functions"),
                            (lambda t: t + "static const char *names;\n", "pointer is not constant")):
            self.assertIn(why, go(change) or "", change("|" + self.CONSTANTS))
        self.assertIn("new", go(second=lambda t: t.replace("(1, 0x20)", "(1, 0x21)")))  # another value
        self.assertIsNone(go(second=lambda t: t.replace("const C ONE(1, 0x20);", "#ifdef Y\nconst C ONE(1, 0x20);\n#endif")))  # one more #if
        self.assertIn("another value, type or #if", go(second=lambda t: t.replace("#ifdef X\n", "").replace("#else\nconst C THREE = C(5, 6);\n#endif\n", "")))
        for bad, why in (("Keep(&ONE);", "address"), ("Keep(&(ONE));", "address"), ("Change((C&)ONE);", "cast to a reference"),
                         ("const_cast<C&>(ONE).r = 1;", "const_cast"), ("const C &c = ONE;", "reference")):
            self.assertIn(why, go(one=f.replace("Use(ONE);", bad)) or "", bad)
        self.assertIsNone(go(one=f.replace("Use(ONE);", "if(a && ONE.r > 2) Use(ONE);")))
        one, two = "const C ONE(1, 0x20);\n", "const C TWO = ONE;\n"  # copied in another order it would read zeros
        self.assertIn("sets up later", go(second=lambda t: t.replace(one + two, two + one)) or "")
        self.assertIsNone(splits.pure_move(self.CONSTANTS + f + f.replace("f(", "h("), [self.CONSTANTS + f, one + f.replace("f(", "h(")], classes))
        names = splits.copied_constants(self.CONSTANTS, [self.CONSTANTS, one], classes)[0]
        self.assertEqual((names, splits.kept_constants(self.CONSTANTS, self.CONSTANTS, names, classes)), (["ONE"], ["THREE", "TWO"]))
        self.assertEqual(splits.kept_constants(self.CONSTANTS, self.CONSTANTS.replace("TWO = ONE", "TWO(1, 2)"), names, classes), ["THREE"])

    def test_what_only_stores(self):
        self.assertTrue(splits.only_stores("C", (self.RGB,)))
        for bad in (self.RGB.replace("g(g) { }", "g(g) { n++; }"), self.RGB.replace("g(g)", "g(r)"), self.RGB.replace("g(g)", "g(g + 1)"), self.RGB + "~C();",
                    self.RGB + "C(const C &o);", self.RGB.replace("int g)", "int &g)"), ": B" + self.RGB, self.RGB + "virtual void f();", " C(void) { } "):
            self.assertFalse(splits.only_stores("C", (bad,)), bad)
        self.assertFalse(splits.only_stores("C", (self.RGB, self.RGB)))

    def test_mapping(self):
        source = "int z;\n" + self.A + self.B + "void\nh(void)\n{\n\tone();\n\ttwo();\n}\n"
        moved = "void\nh(void)\n{\n\tnew1();\n\ttwo();\n}\n" + self.A
        m = splits.mapping("n.cpp", moved, source)
        self.assertEqual((m[5], m.get(4), m[10]), (16, None, 5))
        with self.assertRaises(splits.Unmatched):
            splits.mapping("n.cpp", "int\nh(int a)\n{ // x\n\tthree();\n} //\n", source)


GCC = r"C:\msys64\mingw64\bin\gcc.exe"


class MovedWarnings(unittest.TestCase):
    """A warning that moved with its line into a split-off file is not new."""
    def fresh(self, said, new="int f()\n{\n\tint n = strlen(s);\n\tint m = strlen(t);\n}\n", known=("src/a.cpp C4267: 'x'",), rows=None, had=1):
        old = "int g();\nint f()\n{\n\tint n = strlen(s);\n\tint k = strlen(u);\n}\n"
        rows = rows or {"src/b.cpp": {"new_file": "src/b.cpp", "original": "src/a.cpp", "before": "abc"}}
        with mock.patch.multiple(splits, load=lambda tip=None: rows, text_of=lambda f, tip=None: new), \
                mock.patch.object(splits.guard, "git", lambda *a: old if a == ("show", "abc:src/a.cpp") else None):
            return splits.new_warnings(sorted({w for w, _ in said if w not in known}), said, set(known), count=lambda *a: had)

    def test_moved(self):
        key = "src/b.cpp C4267: 'x'"
        self.assertEqual(self.fresh([(key, 3)]), [])
        self.assertEqual(self.fresh([(key, 4)]), [key])             # another line, which the original did not have
        self.assertEqual(self.fresh([(key, 3), (key, 4)]), [key])   # a second one of the same number
        self.assertEqual(self.fresh([(key, 3), ("src/a.cpp C4267: 'x'", 9)]), [key])  # one more than before in both files
        self.assertEqual(self.fresh([(key, 3), ("src/a.cpp C4267: 'x'", 9)], had=2), [])  # the original had both
        two = "int f()\n{\n\tint n = strlen(s);\n\tint k = strlen(u);\n}\n"
        self.assertEqual(self.fresh([(key, 3), (key, 4)], new=two, had=2), [])
        self.assertEqual(self.fresh([(key, 3), (key, 4), ("src/a.cpp C4267: 'x'", 9)], new=two, had=2), [key])
        self.assertEqual(self.fresh([(key, 3), (key, 4)], had=2), [key])  # as many, but one on a line it did not have
        self.assertEqual(self.fresh([(key, 3)], known=("src/a.cpp C4244: 'x'",)), [key])
        self.assertEqual(self.fresh([(key, 3)], rows={"src/c.cpp": {"original": "src/a.cpp", "before": "abc"}}), [key])
        self.assertEqual(self.fresh([(key, 3)], new="int f()\n{\n\tint n = 1 + strlen(s);\n}\n"), [key])
        self.assertEqual(self.fresh([]), [])

    def test_the_line_of_a_warning(self):
        said = "  F:\\x\\src\\core\\re3.cpp(12,3): warning C4267: 'x' [F:\\x\\build\\re3.vcxproj]\n"
        with mock.patch.object(machine, "said_by", lambda cmd, cwd: (0, (said * 2).splitlines())), mock.patch.object(machine.os.path, "exists", lambda p: True), \
                mock.patch.object(machine, "mixed_harness", lambda tree: ""):
            self.assertEqual(machine.build("x")[2], ["src/core/re3.cpp C4267: 'x'"])
        self.assertEqual(machine.SAID, [("src/core/re3.cpp C4267: 'x'", 12)])


class Names(unittest.TestCase):
    def test_static_functions_are_in_the_map(self):
        import covmap
        for raw, name in (("RpAnimBlend.cpp:?MatchesMask@@YA_NPEAVCAnimBlendAssociation@@I@Z", "MatchesMask"), ("a.c:plain", "plain"),
                          ("?Wait@CPed@@QEAAXXZ", "CPed::Wait"), ("??0CPed@@QEAA@I@Z", "CPed::CPed"), ("x.cpp;?F@@YAXXZ", "F")):
            self.assertEqual(covmap.short_name(raw), name)


class Frozen(unittest.TestCase):
    """Which branches a round plays by themselves."""
    def test_frozen(self):
        import rounds
        new = ("lap2-01", "lap2-02", "mac-01", "mac-02", "lap1-01", "win-01", "win-02")

        def git(*a):
            if a[0] == "for-each-ref":
                return "\n".join("origin/campaign/" + b for b in new)
            if a[0] == "ls-remote":
                return "origin/campaign/mac-02\trefs/pull/7/head\n"
            if a[0] == "rev-parse":
                return a[1] + "\n"
            return "" if "origin/campaign/mac-01" in a else None  # merge-base: that one is in master
        with mock.patch.object(rounds.guard, "git", git):
            self.assertEqual([b.split("/")[-1] for b in rounds.frozen()], ["lap2-01", "mac-02"])


class Early(unittest.TestCase):
    """An argument is read once, at the call; the old text read it at each use."""
    F = "void F(CObj *a, const CVector &p, CVector &out, int n)\n{\n%s}\n"
    USE = "static void\nUse(%s)\n{\n%s}\n"

    def differ(self, old, new, helper):
        import logic
        return logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (self.F % old, helper + "\n" + self.F % new)})

    def refused(self, *a):
        found = self.differ(*a)
        self.assertTrue(any("at its call, before" in f for f in found), found)

    def accepted(self, *a):
        self.assertEqual(self.differ(*a), [])

    def test_read_where_it_was_skipped(self):
        """A value that is given to a helper is read even where the helper does not use it."""
        use = self.USE % ("CObj *a, int v, int n", "\tif(%s)\n\t\tShow(v);\n\tDone();\n")
        for before, test, given, bad in (("", "n > 1", "a->b", "may be nil"), ("", "a", "a->b", "may be nil"), ("", "a && n > 1", "a->b->c", "may be nil"),
                                         ("\tn += a->d;\n", "n > 1", "a->b", ""), ("\tif(!a)\n\t\treturn;\n", "n > 1", "a->b", ""), ("\tif(a == nil)\n\t\treturn;\n", "n > 1", "a->b", ""),
                                         ("\tif(a)\n\t\treturn;\n", "n > 1", "a->b", "may be nil"), ("\tif(n && a->d)\n\t\tn++;\n", "n > 1", "a->b", "may be nil"),
                                         ("\tn += a->d;\n\ta = Next(n);\n", "n > 1", "a->b", "may be nil"), ("", "a->d", "a->b", ""), ("", "n > 1", "*q", "may be nil"),
                                         ("", "n > 0", "10 / n", "may be 0"), ("", "n > 0", "10 / 2", ""), ("", "n > 1", "aList[n]", "may be no index"), ("", "n > 1", "aList[2]", ""),
                                         ("", "n > 1", "Random()", "is called"), ("", "n > 1", "p.x", ""), ("", "n > 1", "Abs(n)", "")):
            before = "\tint *q = Get();\n" * ("q" in given) + before
            old = before + "\tif(%s)\n\t\tShow(%s);\n\tDone();\n" % (test, given)
            helper = use.replace("int v", "float v") if given == "p.x" else use  # a number keeps its type on the way (numbertypes.py)
            found = self.differ(old, before + "\tUse(a, %s, n);\n" % given, helper % test)
            self.assertEqual(bool(found), bool(bad), (before, test, given, found))
            if bad:
                self.assertIn(bad, found[0])

    def test_the_name_of_an_array(self):
        """SetRadius in TempColModels.cpp: the address of an array never changes, only its elements do."""
        helper = self.USE % ("CSphere *s, float r", "\tOther();\n\tShow(s);\n\tSet(r);\n")
        for declared, fine in (("static CSphere aBall[9];\n", 1), ("CSphere aBall[9];\nextern CSphere aBall[9];\n", 1), ("static CSphere *aBall;\n", 0), ("static CSphere *aBall[9];\n", 1),
                               ("static CSphere aBall[9];\nstruct S { CSphere *aBall; };\n", 0), ("static CSphere aBall[9];\nvoid G(CSphere aBall[]);\n", 0),
                               ("static CSphere aBall[9];\n#define aBall Ball()\n", 0), ("#define aBall gBalls.p\n", 0), ("#define aBall (gBalls.p)\n", 0), ("", 0)):
            with self.subTest(declared):
                import logic
                f = declared + "\n%s" + self.F
                found = logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % ("", "\tOther();\n\tShow(aBall);\n\tSet(1.0f);\n"), f % (helper, "\tUse(aBall, 1.0f);\n"))})
                self.assertEqual(not found, bool(fine), found)
        # an element does change
        f = "static int aNumber[9];\n\n%s" + self.F
        helper = self.USE % ("int s", "\tOther();\n\tShow(s);\n")
        self.assertTrue(logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % ("", "\tOther();\n\tShow(aNumber[2]);\n"), f % (helper, "\tUse(aNumber[2]);\n"))}))

    def test_a_new_variable_read_where_it_was_skipped(self):
        self.assertTrue(self.differ("\tif(n > 1)\n\t\tShow(a->b);\n\tDone();\n", "\tint v = a->b;\n\tif(n > 1)\n\t\tShow(v);\n\tDone();\n", ""))

    def test_the_old_helper_was_given_the_same(self):
        import logic
        helper = "static void\nUse(CObj *a, int v, int n)\n{\n\tif(n > 1)\n\t\tShow(v);\n\tDone();%s\n}\n"
        body = self.F % "\tUse(a, a->b, n);\n%s"
        both = "static void\nEnd(int n)\n{\n\tone(n);\n\ttwo(n);\n}\n"
        self.assertEqual(logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (helper % "\n\tone(n);\n\ttwo(n);" + body % "", both + helper % "\n\tEnd(n);" + body % "")}), [])

    def test_an_object_built_once_for_all_rounds(self):
        old = "\tfor(int i = 0; i < n; i++)\n\t\tScan(i, CColLine(p, a->to), out);\n\tDone();\n"
        self.refused(old, "\tUse(n, CColLine(p, a->to), out);\n\tDone();\n",
                     self.USE % ("int n, const CColLine &line, CVector &out", "\tfor(int i = 0; i < n; i++)\n\t\tScan(i, line, out);\n"))
        self.accepted(old, "\tUse(n, p, a, out);\n\tDone();\n",
                      self.USE % ("int n, const CVector &p, CObj *a, CVector &out", "\tfor(int i = 0; i < n; i++)\n\t\tScan(i, CColLine(p, a->to), out);\n"))

    def test_the_patch_of_2026_12_24(self):
        """Two walks over a column of sectors: Sector() writes to `point`, of which `point1` may be a part."""
        import logic
        path = "src/core/WorldLineOfSight.cpp"
        old = "void CWorld::Look(const CVector &point1, const CVector &point2, CColPoint &point, float &dist, int x, int y1, int y2)\n{\n#define LOSARGS CColLine(point1, point2), point, dist\n%s\tDone();\n}\n"
        loops = "\tif(y1 < y2)\n\t\tfor(int y = y1; y <= y2; y++) Sector(*GetSector(x, y), LOSARGS);\n\telse\n\t\tfor(int y = y1; y >= y2; y--) Sector(*GetSector(x, y), LOSARGS);\n"
        for given, kind, fine in (("line", "const CColLine &line", 0), ("CColLine(point1, point2)", "const CVector &point1, const CVector &point2", 1)):
            helper = "static void\nScanColumn(int x, int y1, int y2, %s, CColPoint &point, float &dist)\n{\n%s}\n" % (kind, loops.replace("LOSARGS", given + ", point, dist"))
            call = "\tScanColumn(x, y1, y2, %s, point, dist);\n" % ("CColLine(point1, point2)" if not fine else "point1, point2")
            found = logic.check([path], texts_of={path: (old % loops, helper + old % call)})
            if fine:
                self.assertEqual(found, [])
            else:
                self.assertIn("ScanColumn gets `CColLine ( point1 , point2 )` at its call", found[0])

    def test_a_member_and_what_stands_between(self):
        for between, fine in (("\tif(a->c == n)\n\t\treturn;\n", 1), ("\tif(Abs(a->c) > 2)\n\t\treturn;\n", 1), ("\tOther();\n", 0), ("\ta->c = 1;\n", 0),
                              ("\tms_count++;\n", 0), ("\tout.x = 0.0f;\n", 0), ("\t*a->q = 2;\n", 0), ("\tif(Find(a))\n\t\treturn;\n", 0)):
            with self.subTest(between):
                (self.accepted if fine else self.refused)(between + "\tShow(a->b);\n", "\tUse(a, n, out, a->b);\n",
                                                          self.USE % ("CObj *a, int n, CVector &out, int b", between + "\tShow(b);\n"))

    def test_a_function_that_only_reads(self):
        """IsDebugOn() of ShowMarkerForDebugging: its definition says that it changes nothing."""
        old, new = "\tif(IsOn())\n\t\tShow(a->Get());\n", "\tUse(a->Get());\n"
        helper = self.USE % ("const CVector &v", "\tif(IsOn())\n\t\tShow(v);\n")
        for define, fine in (("static bool IsOn() { return bOn; }\n", 1), ("static bool IsOn() { return bOn; }\nstatic bool IsOn(int n) { return n == 1; }\n", 1), ("", 0),
                             ("bool IsOn();\n", 0), ("static bool IsOn() { nAsked++; return bOn; }\n", 0), ("static bool IsOn() { return Ask(); }\n", 0),
                             ("struct S { virtual bool IsOn() { return bOn; } };\n", 0), ("static bool IsOn() { return bOn; }\nstatic bool IsOn(int n) { bOn = n; return n; }\n", 0),
                             ("#ifdef A\nstatic bool IsOn() { return bOn; }\n#else\nstatic bool IsOn() { return bOn = true; }\n#endif\n", 0),
                             ("static bool IsOn(int n) { return aOn[n]; }\n", 1), ("#define IsOn() (bOn)\n", 1), ("#define IsOn() Ask()\n", 1), ("#ifdef A\n#define IsOn() Ask()\n#endif\nstatic bool IsOn() { return bOn; }\n", 0)):
            import logic
            f = define + "\n%s" + self.F
            found = logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % ("", "\ta->c;\n\tn = a->d;\n" + old), f % (helper, "\ta->c;\n\tn = a->d;\n" + new))})
            self.assertEqual(any("before IsOn()" in x for x in found), not fine, (define, found))

    def test_a_store_to_another_name(self):
        """CopyUsedIndices: EntityIndicesUsed++ cannot change TempEntityIndicesUsed. A store through a pointer or a
        reference may, and so may one to anything whose type is not known to be a plain number."""
        import logic
        for declared, store, given, fine in (("int nQTemp;\nint nQUsed;\n", "nQUsed++;", "nQTemp", 1), ("int nQTemp, nQUsed;\n", "nQUsed = 1;", "nQTemp", 1), ("int nQTemp;\n", "nQUsed++;", "nQTemp", 0),
                                             ("int nQTemp;\nint nQUsed;\n", "nQTemp++;", "nQTemp", 0), ("int nQTemp;\nint *nQUsed;\n", "*nQUsed = 1;", "nQTemp", 0),
                                             ("int nQTemp;\nint *nQUsed;\n", "nQUsed[1] = 1;", "nQTemp", 0), ("int nQTemp;\nint nQUsed[9];\n", "nQUsed[n] = 1;", "nQTemp", 1),
                                             ("int nQTemp;\nint &nQUsed;\n", "nQUsed = 1;", "nQTemp", 0), ("int nQTemp;\nCObj nQUsed;\n", "nQUsed = 1;", "nQTemp", 0),
                                             ("int nQTemp;\nint nQUsed;\n", "nQUsed = Next();", "nQTemp", 0), ("int *nQTemp;\nint nQUsed;\n", "nQUsed = 1;", "*nQTemp", 0),
                                             ("int nQTemp;\nunion { int nQUsed; int nQOther; };\n", "nQUsed = 1;", "nQTemp", 0), ("int nQTemp;\nint nQUsed;\n", "out.x = 1;", "nQTemp", 0),
                                             ("int nQTemp[9];\nint nQUsed;\n", "nQUsed = 1;", "nQTemp[2]", 1), ("int *nQTemp;\nint nQUsed;\n", "nQUsed = 1;", "nQTemp", 1),
                                             ("int *nQTemp;\nint nQUsed;\n", "nQUsed = 1;", "nQTemp[2]", 0), ("int nQTemp;\nint *nQUsed;\n", "nQUsed = nil;", "nQTemp", 0), ("int nQTemp[9];\nint nQUsed;\n", "nQTemp[n] = 1;", "nQTemp[2]", 0),
                                             ("struct S { int nQTemp; };\nstruct T { int nQUsed; };\n", "nQUsed = 1;", "a->nQTemp", 1)):
            f = declared + "\n%s" + self.F
            body = "\t%s\n\tShow(%%s);\n" % store
            found = logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % ("", "\tn = a->d;\n" + body % given), f % (self.USE % ("CObj *a, CVector &out, int n, int t", body % "t"), "\tn = a->d;\n\tUse(a, out, n, %s);\n" % given))})
            self.assertEqual(not found, bool(fine), (declared, store, given, found))

    def test_a_value_that_is_handed_on_in_time(self):
        """MarkNeighbour(from, to) calls TestLine(CVector, CVector), which copies them, as it did before."""
        import logic
        for kind, given, by, before, fine in (("int v", "a->b + 1", "const int &w", "", 1), ("int v", "a->b + 1", "const int &w", "\tOther();\n", 0),
                                              ("const int &v", "a->b + 1", "const int &w", "", 1), ("const int &v", "a->b", "const int &w", "", 1),
                                              ("const int &v", "a->b", "int w", "", 0), ("int v", "a->b", "int w", "", 1)):
            f = "static bool\nLine(%s, int n)\n{\n\tif(n > 1)\n\t\tOther();\n\treturn v > n;\n}\n\n" % kind + "%s" + self.F
            start, use = "\tn = a->d;\n", before + "\tif(Line(%s, n))\n\t\tDone();\n"
            new = f.replace("return v > n", "return (v) > n") % (self.USE % (by + ", int n", use % "w"), start + "\tUse(%s, n);\n" % given)
            found = logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % ("", start + use % given), new)})
            self.assertEqual(any("Use gets" in x and "before" in x for x in found), not fine, (kind, given, by, before, found))
            self.assertTrue(found or fine)

    def test_a_macro_of_the_file(self):
        """MarkIfReached: MEM(x, y, z) is an element of an array, and it is written after the last use of the vector."""
        import logic
        for macro, fine in (("#define MEM(x) pMem[(x) + 1]\n", 1), ("", 0), ("#define MEM(x) Next(x)\n", 0), ("#ifdef A\n#define MEM(x) pMem[(x) + 1]\n#endif\n", 0)):
            f = macro + "\n%s" + self.F
            body = "\tif(!(MEM(n) & 1) && !Test(%s))\n\t\tMEM(n) |= 1;\n"
            old = "".join(body % v for v in ("nStep + 1", "nStep + 2"))
            for before, good in (("", fine), ("\tMEM(n) = 1;\n", 0)):
                found = logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % ("", before + body % "nStep + 1"), f % (self.USE % ("int n, int s", before + body % "s"), "\tUse(n, nStep + 1);\n"))})
                self.assertEqual(not found, bool(good), (macro, before, found))
            found = logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % ("", old), f % (self.USE % ("int n, int s", body % "s"), "\tUse(n, nStep + 1);\n\tUse(n, nStep + 2);\n"))})
            self.assertEqual(not found, bool(fine), (macro, found))

    def test_the_first_use_and_a_later_one(self):
        self.accepted("\tShow(a->b);\n", "\tUse(a->b);\n", self.USE % ("int b", "\tShow(b);\n"))
        self.refused("\tShow(a->b);\n\tShow(a->b);\n", "\tUse(a->b);\n", self.USE % ("int b", "\tShow(b);\n\tShow(b);\n"))

    def test_a_reference_to_a_place(self):
        helper = self.USE % ("const int &b", "\tOther();\n\tShow(b);\n")
        self.accepted("\tOther();\n\tShow(a->b);\n", "\tUse(a->b);\n", helper)  # read at each use, as before
        self.refused("\tOther();\n\tShow(a->b + 1);\n", "\tUse(a->b + 1);\n", helper)  # a value of its own
        self.refused("\tOther();\n\tShow(m_p->b);\n", "\tUse(m_p->b);\n", helper)  # which object it is, is read at the call

    def test_a_reference_of_the_caller(self):
        helper = self.USE % ("float x", "\tOther();\n\tShow(x);\n")
        self.refused("\tOther();\n\tShow(p.x);\n", "\tUse(p.x);\n", helper)
        self.accepted("\tCVector v = p;\n\tOther();\n\tShow(v.x);\n", "\tCVector v = p;\n\tUse(v.x);\n", helper)

    def test_a_local_variable_that_the_helper_sets(self):
        self.refused("\tint k = 1;\n\tk++;\n\tShow(k + 1);\n\tShow(k);\n", "\tint k = 1;\n\tUse(k, k + 1);\n\tShow(k);\n",
                     self.USE % ("int &k, int m", "\tk++;\n\tShow(m);\n"))

    def test_a_copy_handed_on(self):
        self.refused("\tOther();\n\tShow(a->b);\n", "\tUse(a->b);\n",
                     "static void\nInner(int c)\n{\n\tOther();\n\tShow(c);\n}\n" + self.USE % ("int b", "\tInner(b);\n"))

    def test_a_helper_that_only_returns(self):
        helper = "static bool\nIsSo(%s)\n{\n\treturn %s && b == 1;\n}\n"
        old, new = "\tif(n && a->b == 1)\n\t\tOther();\n", "\tif(IsSo(n, a->b))\n\t\tOther();\n"
        self.accepted("\tShow(a->c);\n" + old, "\tShow(a->c);\n" + new, helper % ("int n, int b", "n"))
        self.assertIn("may be nil", self.differ(old, new, helper % ("int n, int b", "n"))[0])
        self.refused("\tif(Find() && a->b == 1)\n\t\tOther();\n", "\tif(IsSo(a->b))\n\t\tOther();\n", helper % ("int b", "Find()"))

    def test_a_call_beside_it(self):
        """Which argument is read first is open."""
        self.refused("\tShow(Find(), a->b);\n", "\tUse(a->b);\n", self.USE % ("int b", "\tShow(Find(), b);\n"))

    def test_both_versions(self):
        import logic
        helper, body = self.USE % ("int b", "\tOther();\n\tShow(b);\n"), "void F(CObj *a)\n{\n%s}\n"
        ways = "\tif(%sa->c)\n\t\tUse(a->b);\n\telse\n\t\tUse(a->b);\n"
        check = lambda a, b: logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (a, b)})  # noqa: E731
        self.assertEqual(check(helper + body % ("\tUse(a->b);\n" + ways % ""), helper + body % ("\tUse(a->b);\n" + ways % "")), [])
        self.assertIn("got", check(helper + body % "\tUse(a->b);\n", body % "\tOther();\n\tShow(a->b);\n")[0])


class Trials(unittest.TestCase):
    """Drafts on campaign/<lane>-try: one line each, under a heading of their own."""
    TEXT = "# mac\n\n## Rounds, newest first\n\n- PASSED: a\n- FAILED: b\n\n| commit | what | by | result |\n|---|---|---|---|\n| `%s` | x | y | passed |\n" % ("a" * 40)

    def test_lines_and_heading(self):
        import trials
        with tempfile.TemporaryDirectory() as d:
            name = os.path.join(d, "mac-results.md")
            with open(name, "w") as f:
                f.write(self.TEXT)
            with mock.patch.object(trials, "path", lambda lane: name), mock.patch.object(gate, "one_line", lambda c: c[:9] + " a step"):
                trials.write("mac", "b" * 40, "")
                trials.write("mac", "c" * 40, "not the same\n code | in F")
            text = open(name).read()
            before, lines, after = trials.section(text)
            self.assertEqual([re.search("(NOT )?IDENTICAL `(.)", l).group(0) for l in lines.splitlines()], ["NOT IDENTICAL `c", "IDENTICAL `b"])
            self.assertIn("a step: not the same code | in F\n", lines)
            self.assertEqual(before.replace(trials.HEADING, "") + after.lstrip("\n"), self.TEXT)
            with mock.patch.object(gate.machine, "REPO", d), mock.patch.object(gate, "RESULTS", "%s-results.md"):
                self.assertEqual(gate.known("mac"), {"a" * 40: "passed"})  # a trial is no result of the lane's step

    def test_which_commits(self):
        import trials
        asked = []

        def git(*a):
            if a[0] == "for-each-ref":
                return "origin/campaign/mac-05\norigin/campaign/mac-try\norigin/campaign/mac-try-2\norigin/campaign/lap1-06\n"
            asked.append(a)
            return "b" * 40 + "\n" + "d" * 40 + "\n"
        with tempfile.TemporaryDirectory() as d:
            name = os.path.join(d, "r.md")
            with open(name, "w") as f:
                f.write(trials.HEADING + "- x IDENTICAL `%s` a\n" % ("b" * 40))
            with mock.patch.object(trials, "path", lambda lane: name), mock.patch.object(trials.guard, "git", git):
                self.assertEqual(trials.waiting(), {"mac": ["d" * 40]})
        self.assertIn("^origin/campaign/mac-05", asked[0])
        self.assertIn("origin/campaign/mac-try-2", asked[0])
        self.assertNotIn("^origin/campaign/mac-try", asked[0])

    def test_every_result_is_published_at_once(self):
        import trials
        done = []
        with mock.patch.object(trials, "waiting", lambda: {"mac": ["a", "b"]}), mock.patch.object(trials.identical, "Compiler", lambda build: done.append(build)), \
                mock.patch.object(trials, "compared", lambda cc, c: ""), mock.patch.object(trials, "write", lambda lane, c, why: done.append(c)):
            self.assertEqual(trials.compare_all("X", lambda: done.append("push")), 2)
        self.assertEqual(done, ["X", "a", "push", "b", "push"])

    def test_the_watcher_goes_on(self):
        import rounds
        import trials
        seen = []

        def run(cmd, cwd=None):
            seen.append((cwd, cmd[-1]))
            raise OSError("once")
        with mock.patch.object(rounds, "git"), mock.patch.object(gate, "copy_vendor"), mock.patch.object(rounds, "follow", lambda tree: None), \
                mock.patch.object(rounds, "say"), mock.patch.object(trials.subprocess, "run", run), mock.patch.object(trials.time, "sleep"):
            trials.watch(5, turns=3)
        self.assertEqual(seen, [(machine.REPO + "-trials", machine.REPO)] * 3)

    def test_an_error_is_an_answer(self):
        import trials
        with mock.patch.object(trials.identical, "check_commits", side_effect=RuntimeError("no build")):
            self.assertIn("no build", trials.compared(None, "c"))
        with mock.patch.object(trials.identical, "check_commits", return_value=[]), mock.patch.object(trials.wrapped, "in_commit", return_value="other settings"):
            self.assertEqual(trials.compared(None, "c"), "other settings")

    def test_a_trial_branch_hides_no_lane_and_is_not_played(self):
        import rounds

        def git(*a):
            if a[0] == "for-each-ref":
                return "origin/campaign/mac-05\norigin/campaign/mac-try-6"
            return "x\n" if a[0] == "merge-base" and gate.MAIN not in a else None
        with mock.patch.object(rounds.guard, "git", git), mock.patch.object(gate, "pending", lambda b: ["c"]), mock.patch.object(gate, "known", lambda lane: {}):
            self.assertEqual(rounds.branches(), (["origin/campaign/mac-05"], {}))


class Wrapped(unittest.TestCase):
    """A helper taken out of an #if block stands inside an #if of its own."""
    G = "void G(int a)\n{\n#ifdef PORT\n%s#endif\n\tB(a);\n}\n"
    BLOCK = "\tif(a > 1)\n\t\tA(a);\n"
    HELP = "static void Help(int a)\n{\n\tif(a > 1)\n\t\tA(a);\n}\n"

    def test_what_may_stand_in_it(self):
        import wrapped
        old, call = self.G % self.BLOCK, self.G % "\tHelp(a);\n"
        new = "#ifdef PORT\n" + self.HELP + "#endif\n\n" + call
        self.assertEqual(wrapped.lines(old, new), {1, 7})
        self.assertEqual(wrapped.without(old, new), "\n" + self.HELP + "\n\n" + call)
        self.assertIsNone(identical.first_change(identical.outside(old), identical.outside(wrapped.without(old, new))))
        for text in ("#ifndef PORT\n" + self.HELP + "#endif\n\n" + call, "#ifdef OTHER\n#ifdef PORT\n" + self.HELP + "#endif\n#endif\n" + call,
                     new.replace("\tB(a);", "\tHelp(a);"), "#ifdef PORT\n" + self.HELP + "#endif\n" + old):
            self.assertRaises(wrapped.Refused, wrapped.without, old, text)
        for text in (new.replace("static void Help", "void Help"), new.replace("#endif\n\nvoid", "#else\n#endif\n\nvoid"),
                     new.replace("#ifdef PORT\nstatic", "#ifdef PORT\n#define N 3\nstatic"), new.replace("#ifdef PORT\nstatic", "#ifdef PORT\nint x;\nstatic")):
            self.assertEqual(wrapped.without(old, text), text)  # left as it is: the usual checks refuse the new lines
        there = self.HELP.replace("Help", "Old")
        self.assertEqual(wrapped.lines(there + old, "#ifdef PORT\n" + there + self.HELP + "#endif\n" + call), set())
        both = "#ifdef OTHER\n" + old + "#endif\n"  # the conditions further out count, too
        self.assertEqual(wrapped.lines(both, "#ifdef OTHER\n" + new + "#endif\n"), {2, 8})
        self.assertRaises(wrapped.Refused, wrapped.lines, both, new.replace("\n\nvoid", "\n\n#ifdef OTHER\nvoid") + "#endif\n")

    def test_a_new_method(self):
        """CMenuManager::SetLayoutOfPage under `#ifdef CUSTOM_FRONTEND_OPTIONS`: members.py looks at the header"""
        import wrapped
        g = self.G.replace("void G(", "void CMenu::G(")
        old, call, help_ = g % self.BLOCK, g % "\tHelp(a);\n", self.HELP.replace("static void Help(int a)", "void\nCMenu::Help(int a)")
        new = "#ifdef PORT\n" + help_ + "#endif\n\n" + call
        self.assertEqual(wrapped.lines(old, new), {1, 8})
        self.assertIsNone(identical.first_change(identical.outside(old), identical.outside(wrapped.without(old, new))))
        self.assertEqual(wrapped.lines(old, new.replace("Help(int a)", "Help(int a) const")), {1, 8})
        for text in ("#ifndef PORT\n" + help_ + "#endif\n\n" + call, "#ifdef OTHER\n#ifdef PORT\n" + help_ + "#endif\n#endif\n" + call, new.replace("\tB(a);", "\tHelp(a);"),
                     new.replace("\tB(a);", "\tthis->Help(a);"), new.replace("\tB(a);", "\tCMenu::Help(a);"), "#ifdef PORT\n" + help_ + "#endif\n" + old,
                     new + "void CMenu::Z(void)\n{\n\tHelp(1);\n}\n"):
            self.assertRaises(wrapped.Refused, wrapped.without, old, text)
        for text in (new.replace("#endif\n\nvoid", "#else\n#endif\n\nvoid"), new.replace("#ifdef PORT\nvoid", "#ifdef PORT\nint x;\nvoid"), new.replace("#ifdef PORT\nvoid", "#ifdef PORT\n#define N 3\nvoid"),
                     new.replace("void\nCMenu::Help", "CMenu::Help"), new.replace("void\nCMenu::Help(int a)", "CMenu::CMenu(int a)"), new.replace("void\nCMenu::Help(int a)", "template<class T> void\nCMenu::Help(T a)"),
                     new.replace("void\nCMenu::Help(int a)", "bool\nCMenu::operator==(int a)"), new.replace("void\nCMenu::Help(int a)", "static void\nCMenu::Help(int a)")):
            self.assertNotEqual(text, new)
            self.assertEqual(wrapped.without(old, text), text)
        for before in (help_ + old, old + "void CMenu::Z(void)\n{\n\tpOther->Help(1);\n}\n", old + "void COther::Help(int a)\n{\n}\n"):  # the name is there already
            self.assertEqual(wrapped.lines(before, new), set())

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_other_settings(self):
        """`played`: does the normal build compile the helper?"""
        import wrapped

        def go(old, new, switch):
            cc, rel = compiler(), "src/x/a.cpp"
            old, new = [(Settings.HEAD + t).replace("PORT", switch) for t in (old, new)]
            os.makedirs(identical.WORK, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=identical.WORK) as d:
                for name, text in (("old", old), ("new", new)):
                    for f, content in (("src/core/config.h", Settings.CONFIG), (rel, text)):
                        os.makedirs(os.path.dirname(os.path.join(d, name, f)), exist_ok=True)
                        identical.write(os.path.join(d, name, f), content)
                return wrapped.compare(cc, os.path.join(d, "old"), os.path.join(d, "new"), rel, (old, new))
        old, new = self.G % self.BLOCK, "#ifdef PORT\n" + self.HELP + "#endif\n\n" + self.G % "\tHelp(a);\n"
        for switch in ("PORT", "FIX"):  # off and on in the normal build
            self.assertEqual(go(old, new, switch), "")
            self.assertIn("not the same code", go(old, new.replace("\tB(a);", "\tB(a + 1);"), switch))  # shows where the helper is off
        # an older function between two #ifs right above: its #endif is not taken for the new one
        above = "void F(int a)\n{\n#ifdef PORT\n\tC(a);\n#else\n\tC(a + 1);\n#endif\n}\n"
        for switch in ("PORT", "FIX"):
            self.assertEqual(go(above + old, above + new, switch), "")
            below = "".join(above.replace("F(", "F%d(" % n).replace("C(a)", "C(%d)" % n) for n in range(3))
            self.assertEqual(go(above + old + below, above + new + below, switch), "")
        self.assertIn("not the same code", go(old, new.replace("a > 1", "a > 2"), "PORT"))  # no run plays it: the same code everywhere
        self.assertEqual(go(old, new.replace("a > 1", "a > 2"), "FIX"), "")  # that is for the proof of the normal build
        # a switch that is not set in config.h can be turned on, but not off: only a helper that the normal build compiles can do without
        self.assertEqual(go(old, new, "__OTHER__"), "")
        self.assertIn("not the same code", go(old, new.replace("a > 1", "a > 2"), "__OTHER__"))
        self.assertEqual(go(old, new, "_MSC_VER"), "")
        self.assertNotEqual(go(old, new.replace("#endif\n\n", "#endif\n#ifdef __OTHER__\nint x;\n#endif\n"), "_MSC_VER"), "")


class Logic(unittest.TestCase):
    """Old and new say the same at the same place, with the helpers filled in."""
    SEP = "static bool\nIsSep(char c)\n{\n\treturn c == ' ' || c == ',';\n}\n\n"
    LOOPS = "void\nRead(char *line)\n{\n\twhile(%s)\n\t\tline++;\n\tUse(line);\n}\n"
    F = "void\nf(P *p, int a)\n{\n\tint n = a;\n\tif(p && a > 1){\n\t\tone(p);\n\t\ttwo(n);\n\t}else\n\t\tthree(p);\n\tfour(n);\n}\n"

    def differs(self, old, new):
        import logic
        import replayed
        with mock.patch.object(replayed, "show", lambda commit, f: {"old": old, "new": new}[commit]):
            return logic.check(["a.cpp"], "old", "new")

    def test_a_lost_operand(self):
        """An existing helper that lacks one of the operands: runs execute the line all the same."""
        old = self.SEP + "bool\nAny(char *s)\n{\n\treturn IsSep(*s);\n}\n\n" + self.LOOPS % "!(*line == ' ' || *line == ',' || *line == '\\n')"
        for now, bad in (("!IsSep(*line)", True), ("!IsSep(*line) && !(*line == '\\n')", False), ("!(IsSep(*line) || *line == '\\n')", False),
                         ("!IsSep(*line) && *line != '\\n'", False), ("!IsSep(*line) || !(*line == '\\n')", True), ("IsSep(*line) && !(*line == '\\n')", True)):
            new = old.replace("!(*line == ' ' || *line == ',' || *line == '\\n')", now)
            self.assertEqual(bool(self.differs(old, new)), bad, (now, self.differs(old, new)))

    def test_the_same_in_other_words(self):
        both = "static void\nBoth(P *q, int k)\n{\n\tone(q);\n\ttwo(k);\n}\n\n"
        is_ = "static bool\nIs(P *q, int k)\n{\n\tif(!q)\n\t\treturn false;\n\treturn k > 1;\n}\n\n"
        for a, b in (("if(p && a > 1){", "if(!(!p || !(a > 1))){"),
                     ("\tif(p && a > 1){\n\t\tone(p);\n\t\ttwo(n);\n\t}else\n\t\tthree(p);\n", "\tif(!p || !(a > 1))\n\t\tthree(p);\n\telse{\n\t\tone(p);\n\t\ttwo(n);\n\t}\n"),
                     ("\t\tone(p);\n\t\ttwo(n);\n", "\t\tBoth(p, n);\n"), ("int n = a;", "int m = a;"), ("if(p && a > 1){", "if(Is(p, a)){")):
            self.assertIn(a, self.F)
            new = self.F.replace(a, b)
            if "int m" in b:
                new = new.replace("(n)", "(m)")
            new = (both if "Both" in b else is_ if "Is" in b else "") + new
            self.assertEqual(self.differs(self.F, new), [], b)

    def test_a_case_inside_an_if(self):
        """The door cases of ProcessControl: `if(IsVan()) ... else { case DOOR: ... }`"""
        old = "void\ng(int a, P *p)\n{\n\tswitch(a){\n\tcase 1:\n\t\tif(p){\n\t\t\tone(p);\n\t\t\tbreak;\n\tcase 2:\n\t\t\ttwo(p);\n\t\t\tthree(a);\n\t\t}\n\t\tfour(a);\n\t\tbreak;\n\tdefault:\n\t\tfive(a);\n\t}\n}\n"
        helper = "static void\nBoth(P *q, int k)\n{\n\ttwo(q);\n\tthree(k);\n}\n\n"
        new = old.replace("\t\t\ttwo(p);\n\t\t\tthree(a);\n", "\t\t\tBoth(p, a);\n")
        self.assertEqual(self.differs(old, helper + new), [])
        self.assertTrue(self.differs(old, helper.replace("three(k)", "three(1)") + new))
        self.assertTrue(self.differs(old, helper + new.replace("case 2:\n\t\t\tBoth(p, a);\n", "\t\t\tBoth(p, a);\n\tcase 2:\n")))
        self.assertTrue(self.differs(old, helper + new.replace("case 2", "case 3")))

    def test_a_switch_without_braces(self):
        old = "int\nPick(int a)\n{\n\tswitch(a)\n\tcase 1:\n\tcase 2:\n\t\treturn 1;\n\ttwo(a);\n\tthree(a);\n\treturn 0;\n}\n"
        helper = "static void\nBoth(int k)\n{\n\ttwo(k);\n\tthree(k);\n}\n\n"
        new = helper + old.replace("\ttwo(a);\n\tthree(a);\n", "\tBoth(a);\n")
        self.assertEqual(self.differs(old, new), [])
        for a, b in (("case 2", "case 3"), ("\tcase 2:\n", ""), ("return 1", "return 0"), ("\tcase 2:\n\t\treturn 1;\n", "\t\treturn 1;\n\tcase 2:\n")):
            self.assertTrue(self.differs(old, new.replace(a, b)), b)

    def test_not_the_same(self):
        for a, b in (("p && a > 1", "a > 1 && p"), ("p && a > 1", "p"), ("p && a > 1", "p || a > 1"), ("a > 1", "a > 2"), ("a > 1", "a >= 1"),
                     ("\t\tone(p);\n\t\ttwo(n);\n", "\t\ttwo(n);\n\t\tone(p);\n"), ("\t\tone(p);\n", ""), ("two(n)", "two(a + 1)"),
                     ("\t}else\n\t\tthree(p);\n", "\t}\n\tthree(p);\n"), ("three(p)", "three(p), one(p)")):
            self.assertIn(a, self.F)
            self.assertTrue(self.differs(self.F, self.F.replace(a, b)), b)
        # a helper that changes its own copy, where the caller's variable changed before
        old = "void\ng(int a)\n{\n\ta++;\n\tone(a);\n\ttwo(a);\n}\n"
        for sign, bad in (("int k", True), ("int &k", False)):
            new = "static void\nAdd(%s)\n{\n\tk++;\n\tone(k);\n}\n\nvoid\ng(int a)\n{\n\tAdd(a);\n\ttwo(a);\n}\n" % sign
            self.assertEqual(bool(self.differs(old, new)), bad, sign)
        # a variable without a value may find its partner at its first use, one that held something may not
        old = "void\ng(void)\n{\n\tint v;\n\tGet(v);\n\tone(v);\n\t%s\n}\n"
        self.assertEqual(self.differs(old % "", (old % "").replace("v)", "w)").replace("int v", "int w")), [])
        self.assertTrue(self.differs(old % "two(v);", (old % "two(w);").replace("int v;", "int v;\n\tint w;")))
        self.assertTrue(self.differs(self.F, self.F.replace("one(p);", "one(p;")))  # what cannot be read is not the same

    def test_an_enum_that_moves_out(self):
        """`FindSection`: the enum goes to file level, the helper sets the caller's variable."""
        enum, helper = "enum { NONE, OBJS };\n", "static void\nFind(char *s, int &section)\n{\n\tif(IsObjs(s)) section = OBJS;\n}\n\n"
        old = "void\nLoad(char *s)\n{\n\t" + enum + "\tint section = NONE;\n\tif(IsObjs(s)) section = OBJS;\n\tUse(section);\n}\n"
        body = old.replace("\t" + enum, "").replace("if(IsObjs(s)) section = OBJS;", "Find(s, section);")
        self.assertEqual(self.differs(old, enum + "\n" + helper + body), [])
        self.assertTrue(self.differs(old, enum.replace("NONE, OBJS", "OBJS, NONE") + "\n" + helper + body))
        self.assertTrue(self.differs(old, helper + body))
        self.assertTrue(self.differs(old, enum + "\n" + helper.replace("int &section", "int section") + body))

    def test_steps_that_were_read(self):
        import logic
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "read.csv")
            with open(path, "w") as f:
                f.write("commit,file\nabc1,a.cpp\n")
            with mock.patch.object(logic.guard, "git", lambda *a: {"abc": "abc1\n"}.get(a[-1])):
                self.assertTrue(logic.was_read("abc", path))
                self.assertFalse(logic.was_read("def", path))
                self.assertFalse(logic.was_read(None, path))

    def test_a_count_behind_a_pointer(self):
        """WorldFind.cpp: `++*count` changes what count points to, `*count++` moves count itself."""
        import logic
        f = "void F(CObj *a, int *num, int max)\n{\n%s\tif(*num > 2)\n\t\ttwo(*num);\n}\n"
        h = "static void\nCount(CObj *a, int i, int *n)\n{\n\tif(a->Hit(i)){\n\t\tone(i);\n\t\t%s\n\t}\n}\n\n"
        old = f % "\tfor(int i = 0; i < max; i++){\n\t\tif(a->Hit(i)){\n\t\t\tone(i);\n\t\t\t%s\n\t\t}\n\t}\n"
        new = f % "\tfor(int i = 0; i < max; i++)\n\t\tCount(a, i, num);\n"
        differ = lambda x, y: logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (x, y)})  # noqa: E731
        for s in ("++*%s;", "--*%s;", "(*%s)++;", "*%s += 2;", "*%s = 3;"):
            self.assertEqual(differ(old % (s % "num"), h % (s % "n") + new), [], s)
        for s in ("*%s++;", "%s++;", "++%s;", "%s = Next();", "*%s++ = 3;", "Get(&%s);"):  # the caller's pointer stays where it was
            self.assertTrue(differ(old % (s % "num"), h % (s % "n") + new), s)
        for a, b in (("++*num;", "*num++;"), ("--*num;", "*num--;"), ("++*num;", "--*num;"), ("++*num;", "++num;")):
            self.assertTrue(differ(old % a, old % b), (a, b))
        self.assertEqual(differ(old % "++*num;", old % "(*num)++;"), [])

    def test_an_element_behind_a_pointer(self):
        """WorldFind.cpp, AddFoundEntity: `aEntities[n] = x` in a loop leaves aEntities where it was."""
        import logic
        h = "static void\nAdd(CObj **es, int *count, CObj *e)\n{\n\tif(es) es[*count] = e;\n\t++*count;\n}\n\n"
        f = h + "void\nF(CObj **all, int *n, CObj *a)\n{\n\tfor(int i = 0; i < 3; i++){\n\t\t%s\n\t}\n}\n"
        differ = lambda x, y: logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (f % x, f % y)})  # noqa: E731
        old = "if(all) all[*n] = a; ++*n;"
        self.assertEqual(differ(old, "Add(all, n, a);"), [])
        for new in ("Add(all + 1, n, a);", "Add(all, n, a); all++;", "Add(all, n, a); all = nil;", "Add(all, n, all[0]);"):
            self.assertTrue(differ(old, new), new)
        self.assertTrue(differ(old + " all++;", "Add(all, n, a);"))

    def test_replayed_asks_for_it(self):
        """Runs execute every line, and still the step is refused; one on the list is not."""
        import logic
        import replayed
        line = replayed.Line("a.cpp", 5, "f", frozenset(["r1"]), "", "if(p)")
        for found, read, bad in ((["x"], False, 1), ([], False, 0), (["x"], True, 0)):
            with mock.patch.object(replayed, "show", lambda c, f: self.F), mock.patch.object(replayed.splits, "text_of", lambda f, t: self.F), \
                    mock.patch.object(replayed, "state", lambda f, b: {}), mock.patch.object(replayed, "folders", lambda b, t: lambda: None), \
                    mock.patch.object(replayed.unset, "has_rule", lambda t: False), mock.patch.object(replayed, "reads_unset", lambda *a, **k: []), \
                    mock.patch.object(replayed, "carry", lambda *a: ([], [line])), mock.patch.object(replayed, "cannot_run", lambda *a: []), \
                    mock.patch.object(logic, "check", lambda *a: found), mock.patch.object(logic, "was_read", lambda t: read):
                self.assertEqual(len(replayed.check(["a.cpp"], "HEAD", "HEAD")[0]), bad)


class SamePlace(unittest.TestCase):
    """Which runs execute a new line, from the old statement at its place in the logic."""
    WALK = "\tif(a < b)\n\t\tfor(y = a; y <= b; y++) Look(%s, y);\n\telse\n\t\tfor(y = a; y >= b; y--) Look(%s, y);\n"

    def runs(self, old, new, state):
        """{text: runs} of the lines of `new`. `state`: {line of `old`: runs that execute all of it}"""
        import replayed
        known = {n: replayed.Known(frozenset(r.split()), True, frozenset(r.split())) for n, r in state.items()}
        found = replayed.same_place("a.cpp", old, new, known)
        rows = new.split("\n")
        return {rows[n - 1].strip(): " ".join(sorted(r)) for n, r in found.items()}

    def packed(self, old, new, state=None, beside=None):
        """[(is it known, the line)] of the lines of `new` that write a struct"""
        import replayed
        known = {n: replayed.Known(frozenset(["r1"]), True, frozenset(["r1"])) for n in range(1, old.count("\n") + 2) if state is None or n in state}
        why = []
        found = replayed.same_place("a.cpp", old, new, known, why, [], beside)
        return [n in found and found[n] == {"r1"} for n, l in enumerate(new.split("\n"), 1) if re.search(r"\(\{|, \{", l)], why

    def test_a_call_that_writes_a_struct(self):
        """KeepOneWayRoad in PathLinks.cpp: the call is filled in and begins with an `if`, so no statement stands for its line."""
        kind = "struct Road\n{\n\tint n, j;\n};\n\n"
        old = "static void\nKeep(Node *nodes, int n, int j)\n{\n\tif(Has(nodes[n]) &&\n\t   One(j))\n\t\tnodes[n].left = j;\n}\n\nvoid\nGo(int n, int j)\n{\n\tif(type == 2)\n\t\tKeep(nodes, n, j);\n\tMore();\n}\n"
        new = kind + old.replace("int n, int j)\n{\n\tif(Has", "const Road &road)\n{\n\tif(Has").replace("nodes[n]", "nodes[road.n]").replace("One(j)", "One(road.j)").replace("left = j", "left = road.j").replace("Keep(nodes, n, j)", "Keep(nodes, { n, j })")
        call = old[:old.index("\t\tKeep(")].count("\n") + 1
        everything = set(range(1, 20))
        self.assertEqual(([True], []), self.packed(old, new))
        self.assertEqual([False], self.packed(old, new, everything - {call})[0])  # no run executed the old call
        found, why = self.packed(old, new.replace("{ n, j }", "{ j, n }"))
        self.assertTrue(why and found == [False])

    def test_a_struct_in_a_header(self):
        """Train.cpp: two calls alike, and the struct stands in Train.h."""
        old = "void\nRead(Const char *name, Node **nodes, int num)\n{\n\tif(*nodes == nil)\n\t\t*nodes = Make(name, num);\n}\n\n" \
              "void\nInit(void)\n{\n\tif(pA == nil)\n\t\tRead(\"a.dat\", &pA, 3);\n\tif(pB == nil)\n\t\tRead(\"b.dat\", &pB, 4);\n}\n"
        new = old.replace("Const char *name, Node **nodes, int num", "const Track &track").replace("*nodes", "*track.nodes").replace("Make(name, num)", "Make(track.name, track.num)") \
            .replace('"a.dat", &pA, 3', '{ "a.dat", &pA, 3 }').replace('"b.dat", &pB, 4', '{ "b.dat", &pB, 4 }')
        header = {"a.h": ("class CTrain;\n", "struct Track\n{\n\tConst char *name;\n\tNode **nodes;\n\tint num;\n};\nclass CTrain;\n")}
        self.assertEqual([False, False], self.packed(old, new)[0])
        self.assertEqual(([True, True], []), self.packed(old, new, None, header))
        for a, b in (('"b.dat", &pB', '"b.dat", &pA'), ('"b.dat"', '"a.dat"'), ("&pB, 4", "&pB, 3")):
            self.assertIn(a, new)
            self.assertNotEqual([], self.packed(old, new.replace(a, b), None, header)[1], b)
        other = {"a.h": (header["a.h"][0], header["a.h"][1].replace("\tConst char *name;\n", "").replace("int num;", "int num;\n\tConst char *name;"))}
        self.assertNotEqual([], self.packed(old, new, None, other)[1])

    def test_a_head_over_two_lines(self):
        """Train.h, ReadAndInterpretTrackFile: its arguments change, and it is still a plain declaration."""
        import replayed
        old = "class CTrain\n{\n\tint n;\n\tstatic void Read(Const char *name, Node **nodes,\n\t\tfloat *length, bool right);\n\tstatic void Go(void);\n};\n"
        for a, b, fine in (("Const char *name, Node **nodes,", "const Track &track,", True), ("Const char *name, Node **nodes,\n\t\tfloat", "const Track &track, float", True), ("bool right);", "bool right = true);", False),
                           ("\tint n;", "\tint n;\n\tint m;", False), ("bool right);\n", "bool right);\n\tint m;\n", False), ("bool right);", "bool right) { n = 2; }", False)):
            self.assertIn(a, old)
            self.assertEqual(fine, replayed.outside(old, old.replace(a, b)) is None, b)

    def test_loops_that_become_one_helper(self):
        old = "void\nf(int a, int b, int c)\n{\n\tint y;\n" + self.WALK % ("c", "c") + "\tif(c)\n\t\treturn;\n" + self.WALK % ("a", "a") + "}\n"
        new = "static void\nWalk(int x, int a, int b)\n{\n\tint y;\n" + self.WALK % ("x", "x") + "}\n\n" \
              "void\nf(int a, int b, int c)\n{\n\tWalk(c, a, b);\n\tif(c)\n\t\treturn;\n\tWalk(a, a, b);\n}\n"
        state = {5: "r1 r2 r3", 6: "r1", 8: "r2", 9: "r1 r2 r3", 10: "r1 r2", 11: "r3", 12: "r3", 14: "r3"}
        self.assertEqual(self.runs(old, new, state), {"if(a < b)": "r1 r2 r3", "for(y = a; y <= b; y++) Look(x, y);": "r1 r3",
                                                      "for(y = a; y >= b; y--) Look(x, y);": "r2 r3", "if(c)": "r1 r2 r3",
                                                      "Walk(c, a, b);": "r1 r2 r3", "Walk(a, a, b);": "r3"})
        self.assertEqual(self.runs(old, new.replace("y >= b", "y > b"), state), {})  # another logic says nothing
        found = self.runs(old, new, {**state, 12: ""})  # one of the two loops was never walked upwards
        self.assertEqual((found.get("for(y = a; y <= b; y++) Look(x, y);"), found["for(y = a; y >= b; y--) Look(x, y);"]), (None, "r2 r3"))

    def test_macros_inside_a_function(self):
        define = "#define ALL \\\n\ta, \\\n\tb\n"
        old = "void\nf(int a, int b)\n{\n" + define + "\tif(a)\n\t\tUse(ALL);\n\tUse(ALL);\n#undef ALL\n}\n"
        new = "static void\nBoth(int k, int n)\n{\n\tUse(k, n);\n}\n\n" + old.replace("Use(ALL)", "Both(ALL)")
        state = {7: "r1 r2", 8: "r1", 9: "r1 r2"}
        self.assertEqual(self.runs(old, new, state).get("Use(k, n);"), "r1 r2")
        self.assertEqual(self.runs(old, new.replace("\ta, \\", "\tb, \\"), state), {})  # the macro changed

    def test_what_says_nothing(self):
        f = "void\nf(int a, int b)\n{\n%s\tend(a);\n}\n"
        two = {n: "r1 r2" for n in range(1, 12)}
        # a jump behind a condition in the same line leaves no trace
        self.assertNotIn("if(a) return;", self.runs(f % "\tif(a)\n\t\treturn;\n", f % "\tif(a) return;\n", {**two, 5: ""}))
        # one old statement, two places now: which one the run took is not known
        found = self.runs(f % "\tif(a)\n\t\tone(a);\n\ttwo(a);\n", f % "\tif(a){\n\t\tone(a);\n\t\ttwo(a);\n\t}else{\n\t\ttwo( a);\n\t}\n", {**two, 5: ""})
        self.assertEqual((found.get("two(a);"), found.get("two( a);"), found.get("if(a){")), (None, None, "r1 r2"))
        # the third part of a `for` runs only after the body: r2 reached the line, but not all of it
        found = self.runs(f % "\tfor(; a < b; a++)\n\t\tone(a);\n", f % "\twhile(a < b){\n\t\tone(a);\n\t\ta++;\n\t}\n", {**two, 4: "r1", 5: "r1"})
        self.assertEqual((found.get("one(a);"), found.get("a++;"), found.get("while(a < b){")), ("r1", "r1", "r1"))
        found = self.runs(f % "\twhile(a < b){\n\t\tone(a);\n\t\ta++;\n\t}\n", f % "\tfor(; a < b; a++)\n\t\tone(a);\n", {**two, 5: "r1", 6: "r1"})
        self.assertEqual((found.get("for(; a < b; a++)"), found.get("one(a);")), ("r1", "r1"))
        # `x = a && b;` sets one of two values
        found = self.runs(f % "\tm_x = a && b;\n", f % "\tif(a && b)\n\t\tm_x = true;\n\telse\n\t\tm_x = false;\n", two)
        self.assertEqual((found.get("if(a && b)"), found.get("m_x = true;"), found.get("m_x = false;")), ("r1 r2", None, None))
        # an operand that no run evaluated
        found = self.runs(f % "\tif(a ||\n\t   b)\n\t\tone(a);\n", f % "\tif(!(a || b))\n\t\tend(a);\n\telse{\n\t\tone(a);\n\t\tend(a);\n\t}\n".replace("\tend(a);\n\t}", "\t}"), {**two, 5: ""})
        self.assertNotIn("if(!(a || b))", found)
        # an old helper has other callers: that a run executes it says nothing about this call
        old = "static void\nOne(int k)\n{\n\tone(k);\n}\n\n" + f % "\tif(a)\n\t\tOne(a);\n"
        found = self.runs(old, f % "\tif(a)\n\t\tone(a);\n", {n: "" if n == 11 else "r1" for n in range(1, 16)})
        self.assertNotIn("one(a);", found)

    def test_a_line_that_is_only_partly_executed(self):
        """What was measured of `for(...; i++)` and `if(a) one();` stays with the line while other lines change."""
        import replayed
        old = "void\nf(int a)\n{\n\tfor(int i = 0; i < a; i++)\n\t\tif(g(i)) break;\n\tif(a > 1) one(a);\n\ttwo(a);\n\tthree(a);\n}\n"
        new = "static void\nLast(int k)\n{\n\ttwo(k);\n\tthree(k);\n}\n\n" + old.replace("\ttwo(a);\n\tthree(a);", "\tLast(a);")
        all_, some = frozenset({"r1", "r2"}), frozenset({"r1"})
        state = {n: replayed.Known(all_, True, some if n in (4, 5, 6) else all_) for n in range(1, 10)}
        after = replayed.carry("a.cpp", old, new, state)[0]
        rows = new.split("\n")
        for l, k in after.items():
            if rows[l - 1].strip().startswith(("for", "if(a")):
                self.assertEqual((k.runs, k.every), (all_, some), rows[l - 1])

    def test_copies_on_the_way(self):
        """`y = a` in a `for` is a copy, which the comparison passes by: it is executed if what follows only it is."""
        old = "void\nf(int a, int b)\n{\n\tif(b)\n\t\tone(a);\n\tend(a);\n}\n"
        new = "void\nf(int a, int b)\n{\n\tif(b){\n\t\tint k = a;\n\t\tone(k);\n\t}\n\tend(a);\n}\n"
        self.assertEqual(self.runs(old, new, {4: "r1 r2", 5: "r1", 6: "r1 r2"}).get("int k = a;"), "r1")
        self.assertIsNone(self.runs(old, new, {4: "r1 r2", 5: "", 6: "r1 r2"}).get("int k = a;"))

    CLEAR = "static bool\nClear(int x, int y)\n{\n\tif(Hit(x, y))\n\t\treturn false;\n\treturn true;\n}\n\n"
    UP = "\tfor(y = %s; y <= %s; y++)\n\t\tif(!Clear(%s, y)) return false;\n"

    def test_calls_and_returns_of_a_helper(self):
        """IsColumnClear in WorldLineOfSightClear.cpp: Clear() is called less often after the step, so it is filled in
        on both sides, and the lines that hold nothing but its call and a `return` had no runs."""
        old = self.CLEAR + "bool\nf(int a, int b, int c)\n{\n\tint y;\n" + self.UP % ("a", "b", "c") + "\tone(a);\n" + self.UP % ("b", "c", "a") + "\treturn true;\n}\n"
        new = self.CLEAR + "static bool\nColumn(int x, int from, int to)\n{\n\tint y;\n" + self.UP.replace("%s", "{}").format("from", "to", "x") + "\treturn true;\n}\n\n" \
            "bool\nf(int a, int b, int c)\n{\n\tif(!Column(c, a, b))\n\t\treturn false;\n\tone(a);\n\tif(!Column(a, b, c)) return false;\n\treturn true;\n}\n"
        rows = old.split("\n")
        at = [n for n, l in enumerate(rows, 1) if "!Clear" in l]
        self.assertEqual(len(at), 2)
        helper, calls = "if(!Clear(x, y)) return false;", ("if(!Column(c, a, b))", "if(!Column(a, b, c)) return false;")
        every = {n: "r1" for n in range(1, len(rows))}
        found = self.runs(old, new, every)
        for l in (helper, "for(y = from; y <= to; y++)", "one(a);") + calls:
            self.assertEqual(found.get(l), "r1", l)
        for lost, gone, stays in ((at[0], "return false;", calls[1]), (at[1], calls[1], calls[0])):
            found = self.runs(old, new, {**every, lost: ""})  # one of the two walks was never made, or never to its end
            self.assertNotIn(helper, found)
            self.assertNotIn(gone, [l for l in found if l == gone and "Column" in l] if gone in calls else [])
            self.assertEqual(found.get(stays), "r1")
        # what runs execute inside Clear() says nothing about who called it
        found = self.runs(old, new, {n: "r1" for n in range(1, 8)})
        self.assertNotIn(helper, found)
        self.assertNotIn(calls[0], found)

    def test_a_jump_without_a_mark(self):
        """`return;` and `break;` leave no mark: a line that holds one behind a condition is not claimed."""
        old = self.CLEAR + "void\nf(int a, int b)\n{\n\tif(Clear(a, b))\n\t\treturn;\n\tone(a);\n}\n"
        found = self.runs(old, old.replace("))\n\t\treturn;", ")) return;").replace("one(a);", "one(a );"), {n: "r1" for n in range(1, 20)})
        self.assertNotIn("if(Clear(a, b)) return;", found)

    def test_an_assigned_result(self):
        old = "void\nC::f(int a)\n{\n\tif(Look(a))\n\t\tm_x = a + 1;\n\telse\n\t\tm_x = 5;\n}\n"
        new = "static int\nFind(int k)\n{\n\tif(Look(k))\n\t\treturn k + 1;\n\treturn 5;\n}\n\nvoid\nC::f(int a)\n{\n\tm_x = Find(a);\n}\n"
        found = self.runs(old, new, {4: "r1 r2", 5: "r1", 7: "r2"})
        self.assertEqual((found.get("return k + 1;"), found.get("return 5;")), ("r1", "r2"))


class Replayed(unittest.TestCase):
    """What follows about the lines of a step from what runs executed before it."""
    OLD = "void\nf(int a)\n{\n\tone(a);\n\tif(a > 1){\n\t\ttwo(a);\n\t\tthree(a);\n\t}\n\tfour(a);\n}\n"

    def go(self, new, state=None, old=None):
        """{text: runs} of the added lines. By default run r1 executes all of f, r2 not the branch."""
        import replayed
        old = old or self.OLD
        state = state or {n: "r1" if n in (6, 7) else "r1 r2" for n in range(1, 11)}
        known = {n: replayed.Known(frozenset(r.split()), True) for n, r in state.items()}
        return {l.text: " ".join(sorted(l.runs)) for l in replayed.carry("a.cpp", old, new, known)[1]}

    TWO = "void\nC::Go(int a)\n{\n\tone(a);\n}\n\nvoid\nC::Go(int a, CVector *to = nil)\n{\n\ttwo(a);\n\tthree(a);\n\tfour(a);\n}\n"

    # a case with every kind of jump; the number of each line is behind it
    ORDER = """void
C::Order(void)
{
	switch(m_o){
	case STOP:
		Stop();
		break;
	case WAIT:
		if(m_a){
			if(m_d)
				break;
		}
		if(m_b){
			if(m_e)
				return;
		}else{
			while(m_c){
				if(Three())
					break;
				Four();
			}
		}
		// at the end
		break;
	}
	End();
}
"""

    def order(self, state=None, change=lambda new: new):
        """{line in the helper's body: runs} for the whole case as a member function. r1 leaves by the first `break;`, r2 by
        the `return;`, r3 at the end."""
        body = self.ORDER[self.ORDER.index("\t\tif(m_a)"):self.ORDER.index("\t}\n\tEnd")]
        helper = "bool\nC::Wait(void)\n{\n" + body.replace("break;\n\t\t}\n\t\tif", "return true;\n\t\t}\n\t\tif").replace("return;", "return false;").replace("end\n\t\tbreak;", "end\n\t\treturn true;") + "}\n\n"
        new = change(helper) + self.ORDER.replace(body, "\t\tif(!Wait())\n\t\t\treturn;\n\t\tbreak;\n")
        runs = {n: "r1 r2 r3" for n in range(1, 27)}
        runs.update({6: "", 7: "", 11: "r1", 10: "r1 r2 r3", 13: "r2 r3", 14: "r2 r3", 15: "r2", 16: "r3", 17: "r3", 18: "r3", 19: "r3", 20: "r3", 24: "r3", 26: "r1 r3"})
        runs.update(state or {})
        import replayed
        known = {n: replayed.Known(frozenset(r.split()), False) for n, r in runs.items()}
        out = replayed.carry("a.cpp", self.ORDER, new, known)[0]
        return {n - 3: " ".join(sorted(k.runs)) for n, k in out.items() if 4 <= n <= 20}

    def test_the_jumps_of_a_whole_case(self):
        """`return true;` is the `break;` it stands for, `return false;` the `return;`."""
        found = self.order()
        self.assertEqual(("r1", "r2", "r3"), (found[3], found[7], found[16]))
        # each by itself: one that no run reaches, or of which nothing is certain, stays without a run
        for old, new in ((11, 3), (15, 7), (24, 16)):
            found = self.order({old: ""})
            self.assertEqual({3: "r1", 7: "r2", 16: "r3", new: ""}, {n: found[n] for n in (3, 7, 16)}, old)

    def test_the_break_of_a_loop_in_a_whole_case(self):
        """It stays a `break;`, and is never the evidence for a `return true;`."""
        import cases
        import replayed
        found = self.order({19: "r9", 24: ""})
        self.assertEqual("", found[16])
        self.assertNotIn("r9", " ".join(found[n] for n in (3, 7, 16)))
        self.assertEqual("", self.order({19: "", 18: ""})[11])
        text = self.ORDER.replace("while(m_c){", "switch(m_c){\n\t\t\tcase 1:")
        body = text[text.index("\t\tif(m_a)"):text.index("\t}\n\tEnd")]
        lines = body.replace("return;", "return false;").split("\n")
        lines[2] = lines[2].replace("break", "return true")
        lines[-2] = lines[-2].replace("break", "return true")
        new = "bool\nC::Wait(void)\n{\n" + "\n".join(lines) + "}\n\n" + text.replace(body, "\t\tif(!Wait())\n\t\t\treturn;\n\t\tbreak;\n")
        self.assertEqual({6: {11}, 10: {15}, 20: {25}}, {n: k for n, k in cases.lines_from(text, new, "C::Wait").items() if n in (6, 10, 20)})
        self.assertFalse(replayed.JUMP_ALONE.fullmatch("if(a) break;"))
        self.assertFalse(replayed.JUMP_ALONE.fullmatch("else break;"))
        self.assertFalse(replayed.JUMP_ALONE.fullmatch("return Next();"))

    HUNT = "static bool\nStandsUp(CPed *ped)\n{\n\tif(ped->Duck()){\n\t\tped->Rise();\n\t\treturn true;\n\t}\n\tped->bDuck = false;\n\treturn false;\n}\n\n" \
        "bool\nCPed::Hunt(void)\n{\n\tif(m_a){\n\t\tOne();\n\t\treturn true;\n\t}\n\tif(m_b){\n\t\tif(StandsUp(this))\n\t\t\treturn true;\n\t}else\n\t\tTwo();\n\treturn true;\n}\n"

    def hunt(self, new, runs):
        import replayed
        trees = {f.name: replayed.Parser(f.text, f.start).body() for f in replayed.splits.functions(new)}
        return replayed.answered(new, trees, {n: replayed.Known(frozenset(r.split()), False) for n, r in runs.items()})

    def test_the_jump_behind_a_question(self):
        """`return true;` stands several times in KillOnFoot, but only one of them is behind `if(StandsUpFromDucking(this))`."""
        rows = self.HUNT.split("\n")
        at = rows.index("\t\t\treturn true;") + 1
        runs = {6: "r1 r2", 9: "r3", 17: "r4", at - 1: "r1 r2 r3"}
        self.assertEqual({at: {"r1", "r2"}}, self.hunt(self.HUNT, runs))
        self.assertEqual({at: {"r3"}}, self.hunt(self.HUNT.replace("if(StandsUp(this))", "if(!StandsUp( this ))"), runs))
        self.assertEqual({at: {"r1", "r2"}}, self.hunt(self.HUNT.replace("\t\t\treturn true;", "\t\t\treturn;"), runs))
        self.assertEqual({}, self.hunt(self.HUNT, {n: r for n, r in runs.items() if n != 6}))  # no run is known to give this answer
        for was, now in (("static bool", "bool"), ("static bool", "static int"), ("if(StandsUp(this))", "if(StandsUp(this) && m_c)"), ("if(StandsUp(this))", "if(m_c || StandsUp(this))"),
                         ("if(StandsUp(this))", "if(StandsUp(this) == m_c)"), ("Two();", "StandsUp(this);"), ("Two();", "Call(StandsUp);"), ("\t\t\treturn true;", "\t\t\treturn Three();"),
                         ("\t\t\treturn true;", "\t\t\tThree();"), ("if(StandsUp(this))\n\t\t\treturn true;", "if(StandsUp(this)) return true;"), ("\t\treturn true;\n\t}\n\tped", "\t\treturn m_c;\n\t}\n\tped"),
                         ("if(StandsUp(this))", "while(StandsUp(this))")):
            self.assertIn(was, self.HUNT)
            self.assertEqual({}, self.hunt(self.HUNT.replace(was, now, 1), runs), (was, now))

    def test_the_jump_behind_a_question_in_a_step(self):
        import replayed
        old = self.HUNT[self.HUNT.index("bool\nCPed"):].replace("if(StandsUp(this))\n\t\t\treturn true;", "if(Duck()){\n\t\t\tRise();\n\t\t\treturn true;\n\t\t}\n\t\tbDuck = false;")
        rows = old.split("\n")
        rise = rows.index("\t\t\tRise();") + 1
        for there in ("r1", ""):
            state = {n: replayed.Known(frozenset(["r1", "r2"]), False, frozenset(["r1", "r2"])) for n in range(1, len(rows))}
            state.update({n: replayed.Known(frozenset(there.split()), False, frozenset(there.split())) for n in (rise, rise + 1)})
            found = replayed.carry("a.cpp", old, self.HUNT, state)[0]
            at = self.HUNT.split("\n").index("\t\t\treturn true;") + 1
            self.assertEqual(frozenset(there.split()), found[at].runs)

    def test_lines_that_no_step_may_rest_on(self):
        """weak-lines.csv: found by the text and the function, also in a new helper and in a file that was split off."""
        import replayed
        rows = "file,function,line,run,shown_by,commit,reason\na.cpp,C::F,m_pCar->bShot = true;,r1,,c,why\na.cpp,C::F,m_x = 1;,r1,r2,c,shown\na.cpp,C::F,\"} else if (m_a > 2) {\",r1,,c,test\n"
        texts = {"a.cpp": "void\nC::F(void)\n{\n\tm_pCar->bShot = true;\n}\n", "b.cpp": "void\nG(void)\n{\n\tp->bShot = true;\n}\n"}
        made = {"b.cpp": {"original": "a.cpp"}, "n.cpp": {"original": "b.cpp"}}
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, "weak.csv"), "w") as f:
                f.write(rows)
            for cached in (replayed.weak_lines, replayed.family):
                cached.cache_clear()
            try:
                with mock.patch.multiple(replayed, WEAK=os.path.join(d, "weak.csv"), show=lambda c, g: texts.get(g, "")), \
                        mock.patch.object(replayed.splits, "load", lambda tip: {k: v for k, v in made.items() if k != "n.cpp" or tip != "c"}):
                    on = lambda f, g, t: replayed.on_the_list(f, g, t, "tip")  # noqa: E731
                    for f, g, t in (("a.cpp", "C::F", "\tm_pCar->bShot  =  true; // so"), ("a.cpp", "Helper", "\tself->m_pCar->bShot = true;"), ("n.cpp", "Helper", "\tcar->bShot = true;"),
                                    ("n.cpp", "C::F", replayed.OFF + "m_pCar->bShot = true;"), ("a.cpp", "C::F", "}else if(m_a > 2){")):
                        self.assertIn("did not notice", on(f, g, t), (f, g, t))
                    for f, g, t in (("b.cpp", "G", "\tp->bShot = true;"), ("a.cpp", "C::F", "\tm_pCar->bShot = false;"), ("a.cpp", "C::F", "\tm_x = 1;"),
                                    ("z.cpp", "Helper", "\tm_pCar->bShot = true;"), ("a.cpp", "C::F", "\t}"), ("a.cpp", "C::F", "")):
                        self.assertEqual("", on(f, g, t), (f, g, t))
            finally:
                for cached in (replayed.weak_lines, replayed.family):
                    cached.cache_clear()

    def test_an_else_is_the_opposite_switch(self):
        """One way of writing in all tools: the #else of `#ifdef X` is `#ifndef X`, also around others and with defined()."""
        import cppscan
        import enums
        import replayed
        import splits
        import wrapped
        old = "void\nF(int a)\n{\n#ifdef X\n\tone(a);\n\ttwo(a);\n#else\n\tthree(a);\n#endif\n}\n"
        new = "#ifdef X\nstatic void\nOn(int a)\n{\n\tone(a);\n\ttwo(a);\n}\n#endif\n\n#ifndef X\nstatic void\nOff(int a)\n{\n\tthree(a);\n}\n#endif\n\nvoid\nF(int a)\n{\n#ifdef X\n\tOn(a);\n#else\n\tOff(a);\n#endif\n}\n"
        inside = lambda t: "#ifdef Y\n" + t + "#endif\n"  # noqa: E731
        turned = new.replace("#ifdef X\n\tOn(a);\n#else\n\tOff(a);", "#ifndef X\n\tOff(a);\n#else\n\tOn(a);")
        for a, b in ((old, new), (inside(old), inside(new)), (old, turned), (old, new.replace("#ifndef X", "#if !defined(X)")), (old, new.replace("#ifndef X", "#if ! defined X")),
                     (old.replace("#ifdef X", "#if defined (X)"), new)):
            self.assertEqual("", replayed.other_ifs(a, b), b)
            self.assertEqual(["Off", "On"], sorted(f.name for g in wrapped.found(a, b) for f in g[2]), b)
        moved = new.replace("\ttwo(a);\n", "").replace("\tthree(a);\n", "\tthree(a);\n\ttwo(a);\n")
        self.assertEqual("two(a);", replayed.other_ifs(old, moved))
        self.assertEqual("two(a);", replayed.other_ifs(inside(old), inside(moved)))
        for wrong in (new.replace("#ifndef X", "#ifdef X"), new.replace("#ifndef X", "#ifndef Z"), new.replace("#ifndef X", "#if !defined(X) && Z"), new.replace("#ifdef X\nstatic", "#if X\nstatic")):
            self.assertTrue(replayed.other_ifs(old, wrong), wrong)
            self.assertRaises(wrapped.Refused, wrapped.found, old, wrong)
        both = "#if defined(X) && Y\nint a;\n#else\nint b;\n#endif\n#ifdef X\nint c;\n#elif Y\nint d;\n#else\nint e;\n#endif\n#ifndef X\nint f;\n#else\nint g;\n#endif\n"
        at = splits.around(both)
        self.assertEqual([("if defined(X) && Y",), ("if defined(X) && Y / else",), ("ifdef X",), ("ifdef X / elif Y",), ("ifdef X / elif Y / else",), ("ifndef X",), ("ifdef X",)],
                         [at[n] for n in (2, 4, 7, 9, 11, 14, 16)])
        self.assertEqual([list(at[n]) for n in (2, 4, 7, 9, 11, 14, 16)], [enums.around(both, n) for n in (2, 4, 7, 9, 11, 14, 16)])
        self.assertEqual("ifndef X", cppscan.branch(["ifdef X", "else"]))

    def test_the_number_of_a_lamp(self):
        """`(uintptr)this + 1` is `(uintptr)car + 1` in a helper; the lamp + 14 is another one."""
        import replayed
        row = {"file": "a.cpp", "function": "C::F", "line": "Lamps::Add((uintptr)this + 1, 0, 0,", "reason": "why", "commit": "c", "which": ""}
        with mock.patch.multiple(replayed, weak_lines=lambda: ((row, "a.cpp", frozenset(["C::F"])),), family=lambda f, tip: "a.cpp"):
            for text, weak in (("\tLamps::Add((uintptr)this + 1, 0, 0,", True), ("\tLamps::Add((uintptr)car + 1, 0, 0,", True), ("\tif(a) Lamps::Add((uintptr) car+1, 0, 0,", True),
                               ("\tLamps::Add((uintptr)car + 14, 0, 0,", False), ("\tLamps::Add((uintptr)car, 0, 0,", False), ("\tLamps::Add((uintptr)car + 1, 0, 9,", False)):
                self.assertEqual(weak, bool(replayed.on_the_list("a.cpp", "Helper", text, "t")), text)

    def test_which_of_several_equal_lines(self):
        """The others are free only with the words and the conditions around them that they had."""
        import replayed
        old = ("void\nC::F(C *A, C *B)\n{\n\tif(A->m_a){\n\t\tif(Rub(A)){\n\t\t\tA->m_b = true;\n\t\t\tB->m_b = true;\n\t\t}\n\t}else if(B->m_a){\n"
               "\t\tif(Rub(A)){\n\t\t\tA->m_b = true;\n\t\t\tB->m_b = true;\n\t\t}\n\t}else{\n\t\tB->m_b = true;\n\t}\n}\n")
        row = {"file": "a.cpp", "function": "C::F", "line": "B->m_b = true;", "reason": "why", "commit": "c", "which": "1"}

        def free(source, function="C::F", f="a.cpp", **more):
            replayed.look_alikes.cache_clear()
            with mock.patch.multiple(replayed, weak_lines=lambda: ((dict(row, **more), "a.cpp", frozenset(["C::F"])),), family=lambda f, tip: "a.cpp", show=lambda c, g: old):
                rows = source.split("\n")
                return [n for n, l in enumerate(rows, 1) if "m_b = " in l and not replayed.on_the_list(f, function, l, "t", (source, n))]
        self.assertEqual([6, 11, 12, 15], free(old))
        self.assertEqual([6, 7, 11, 15], free(old, which="2"))
        self.assertEqual([7, 12, 13, 16], free(old.replace("{\n\tif(A->m_a", "{\nagain:\n\tif(A->m_a")), "a label changes no condition")
        self.assertEqual([17], free(old.replace("\t\tif(Rub(A)){", "\t\tswitch(A->m_c){\n\t\tcase 1:")), "within a switch nothing is said")
        self.assertEqual([7, 12, 13, 16], free(old.replace("{\n\tif(A->m_a", "{\n\tInit();\n\tif(A->m_a")), "lines have moved")
        for what, more in (("no number", {"which": ""}), ("a number too high", {"which": "4"}), ("another file", {"file": "b.cpp"})):
            self.assertEqual([], free(old, **more), what)
        self.assertEqual([], free(old, function="Helper"), "a helper that got the line")
        self.assertEqual([], free(old.replace("Rub(A)", "Rubs(A, B)").replace("}else{", "}else if(A){")), "other conditions")
        self.assertEqual([], free(old.replace("if(A->m_a)", "if(!A->m_a)")), "the sides may have changed places")
        self.assertEqual([6, 11, 15], free(old.replace("\t\t\tB->m_b = true;\n\t\t}\n\t}else{", "\t\t\tif(A) B->m_b = true;\n\t\t}\n\t}else{")), "one more condition on the line")
        self.assertEqual([6, 11, 16], free(old.replace("\t\t\tB->m_b = true;\n\t\t}\n\t}else{", "\t\t\tif(A)\n\t\t\t\tB->m_b = true;\n\t\t}\n\t}else{")), "one more condition above it")
        self.assertEqual([], free(old.replace("\t\t\tA->m_b = true;", "\t\t\tif(f(a, (b))) A->m_b = true;").replace("\t\tB->m_b = true;\n\t}\n}", "\t\telse B->m_b = true;\n\t}\n}").replace("\t\t\tB->m_b", "\t\t\tif(A->m_c) B->m_b")), "all of them")

    def test_a_proof_of_its_own_for_a_line(self):
        """weak-proofs.csv: for one step and one line, not for others."""
        import replayed
        step, line = "5" * 40, "\tm_pCar->bShot = true;"
        row = {"file": "a.cpp", "function": "C::F", "line": "m_pCar->bShot = true;", "reason": "why"}
        other = dict(row, line="m_x = 1;")
        with tempfile.TemporaryDirectory() as d, mock.patch.object(replayed, "family", lambda f, tip: f), \
                mock.patch.object(replayed, "weak_lines", lambda: ((row, "a.cpp", frozenset()), (other, "a.cpp", frozenset()))):
            for proof, tip, text, fine in (("equal", step, line, True), ("", step, line, False), ("equal", "6" * 40, line, False), ("equal", None, line, False), ("equal", step, "\tm_x = 1;", False)):
                with open(os.path.join(d, "p.csv"), "w") as f:
                    f.write("step,line,proof\n%s,m_pCar->bShot = true;,%s\n" % (step, proof))
                replayed.proofs.cache_clear()
                with mock.patch.object(replayed, "PROVEN", os.path.join(d, "p.csv")):
                    self.assertEqual(fine, not replayed.on_the_list("a.cpp", "C::F", text, tip), (proof, tip, text))
            replayed.proofs.cache_clear()

    def test_the_list_is_of_lines_that_exist(self):
        import replayed
        rows = replayed.weak_lines()
        self.assertGreater(len(rows), 30)
        for r, _, _ in rows:
            f = [g for g in replayed.splits.functions(replayed.show(r["commit"], r["file"])) if g.name == r["function"]]
            self.assertEqual(1, len(f), r)
            self.assertIn(r["line"], [" ".join(l.split("//")[0].split()) for l in f[0].text.split("\n")])
            self.assertTrue(replayed.on_the_list(r["file"], r["function"], r["line"], r["commit"]), r)

    def test_every_statement_keeps_its_ifs(self):
        """This build may compile the same with a statement on the other side of an #endif. Another one does not."""
        import replayed
        old = "void\nf(int a)\n{\n\tone(a);\n#ifdef X\n\ttwo(a);\n\tthree(a);\n#else\n\tfour(a);\n#endif\n\tfive(a);\n}\n"
        block = old[old.index("#ifdef"):old.index("\tfive")]
        helper = "static void\nGo(int a)\n{\n%s}\n\n"
        good = [helper % block + old.replace(block, "\tGo(a);\n"), helper % "\ttwo(a);\n\tthree(a);\n" + old.replace("\ttwo(a);\n\tthree(a);\n", "\tGo(a);\n"),
                "#ifdef X\n" + helper % "\ttwo(a);\n\tthree(a);\n" + "#endif\n" + old.replace("\ttwo(a);\n\tthree(a);\n", "\tGo(a);\n"), old.replace("one(a)", "one(a + 1)")]
        for new in good:
            self.assertEqual("", replayed.other_ifs(old, new), new)
        for a, b in (("\tthree(a);\n#else", "#else\n\tthree(a);"), ("#endif\n\tfive(a);\n", "\tfive(a);\n#endif\n"), ("\tone(a);\n#ifdef X", "#ifdef X\n\tone(a);"), ("#ifdef X\n\ttwo(a);", "\ttwo(a);\n#ifdef X"),
                     ("#ifdef X", "#ifndef X"), ("#ifdef X", "#ifdef Y"), ("#else\n", "")):
            for whole in (old, good[0].replace("}\n\nvoid", "\tfive(a);\n}\n\nvoid").replace("\tGo(a);\n\tfive(a);\n", "\tone(a);\n\tGo(a);\n") if a.startswith("#endif") else good[0]):
                if a in whole:
                    self.assertNotEqual("", replayed.other_ifs(old, whole.replace(a, b)), (a, b, whole))
        # called once under the #if and once without it: it is not under it
        self.assertIn("two(a)", replayed.other_ifs(old, good[1].replace("\tfive(a);", "\tGo(a);\n\tfive(a);")))

    def test_an_ifdef_that_moves(self):
        import replayed
        text = "void\nf(int a)\n{\n\tone(a);\n#ifdef X\n\ttwo(a);\n#endif\n\tthree(a);\n}\n"
        state = {4: {"r1", "r2"}, 6: {"r1", "r3"}, 8: {"r2"}}
        see = lambda n, **k: replayed.around(text, lambda l: state.get(l, set()) if l not in k.get("off", ()) else set(), n)  # noqa: E731
        self.assertEqual({"r1"}, see(5))
        self.assertEqual(set(), see(7))        # no run executes both sides
        self.assertEqual(set(), see(5, off=(6,)))  # the branch is not in this build
        self.assertEqual(set(), replayed.around(text, lambda l: {"r1"}, 40))

    def test_the_other_lines_of_a_whole_case(self):
        """A line with the same text is executed by the same runs, but of a condition only by those that evaluated all of it."""
        import replayed
        old = self.ORDER.replace("if(m_d)", "if(m_d && m_e)").replace("\t\t\t\tFour();", "\t\t\t\tif(m_f) Four();")
        with mock.patch.object(self, "ORDER", old):
            found = self.order({10: "r5"})
            self.assertEqual(("r1", "r3"), (found[2], found[11]))  # r5 gets there, but nothing says how far
            state = {n: replayed.Known(frozenset(["r1", "r2"]), False, frozenset(["r2"])) for n in range(1, 27)}
            body = old[old.index("\t\tif(m_a)"):old.index("\t}\n\tEnd")]
            new = "bool\nC::Wait(void)\n{\n" + body.replace("break;\n\t\t}\n\t\tif", "return true;\n\t\t}\n\t\tif").replace("return;", "return false;").replace("end\n\t\tbreak;", "end\n\t\treturn true;") + "}\n\n" + \
                old.replace(body, "\t\tif(!Wait())\n\t\t\treturn;\n\t\tbreak;\n")
            helper = [g for g in replayed.splits.functions(new) if g.name == "C::Wait"]
            got = {n - 3: runs for n, runs in replayed.whole_case(old, new, helper, {}, state).items()}
            both, all_of_it = frozenset(["r1", "r2"]), frozenset(["r2"])
            self.assertEqual((both, all_of_it, both, both), (got[1], got[2], got[3], got[16]))
            self.assertEqual(all_of_it, got[12])  # `if(m_f) Four();`: reached is not enough
            state = {n: replayed.Known(k.runs, False) for n, k in state.items()}  # no run is certain to evaluate it
            self.assertNotIn(2, {n - 3 for n in replayed.whole_case(old, new, helper, {}, state)})
        # a statement that stands in two lines now has no single line that it was
        self.assertNotIn(11, {n - 3 for n in replayed.whole_case(self.ORDER, new, helper, {}, state)})

    def test_a_whole_case_that_is_not_word_by_word_has_no_pairs(self):
        """Two jumps or two statements that changed places, and a jump that became the other one."""
        import cases
        for change in (lambda t: t.replace("return true;", "return false;", 1), lambda t: t.replace("return false;", "return true;"),
                       lambda t: t.replace("return true;", "X", 1).replace("return false;", "return true;").replace("X", "return false;"),
                       lambda t: t.replace("m_d", "X").replace("m_e", "m_d").replace("X", "m_e"), lambda t: t.replace("Four();", ""),
                       lambda t: t.replace("\t\t\t\t\tbreak;\n", "\t\t\t\t\treturn true;\n")):
            with mock.patch.object(cases, "lines_from", side_effect=cases.lines_from) as asked:
                found = self.order(change=change)
            self.assertTrue(asked.called)
            self.assertEqual("", found[16])
        with mock.patch.object(cases, "lines_from", side_effect=cases.Refused("no")):
            self.assertEqual("", self.order()[16])

    def test_overloads_are_told_apart_by_their_parameters(self):
        state = {n: "r1" if n < 6 else "r2" for n in range(1, 14)}
        new = self.TWO.replace("\ttwo(a);\n\tthree(a);", "\tBoth(a);").replace("void\nC::Go(int a)", "static void\nBoth(int a)\n{\n\ttwo(a);\n\tthree(a);\n}\n\nvoid\nC::Go(int a)")
        found = self.go(new, state, self.TWO)
        self.assertEqual("r2", found["Both(a);"])
        self.assertEqual({"r2"}, set(found.values()))
        # both change: each keeps its own runs
        found = self.go(self.TWO.replace("\tone(a);", "\tone(a);\n\tfive(a);").replace("\tfour(a);", "\tfour(a);\n\tsix(a);"), state, self.TWO)
        self.assertEqual(("r1", "r2"), (found["five(a);"], found["six(a);"]))

    def test_a_condition_moves_out_of_one_overload(self):
        """This stopped with a KeyError: the other overload has the same name."""
        old = self.TWO.replace("\ttwo(a);", "\tif(a == 1 || a == 2)\n\t\ttwo(a);")
        new = "static bool\nIsLow(int n)\n{\n\treturn n == 1 || n == 2;\n}\n\n" + old.replace("a == 1 || a == 2", "IsLow(a)")
        found = self.go(new, {n: "r1" if n < 6 else "r2" for n in range(1, 15)}, old)
        self.assertEqual("r2", found["if(IsLow(a))"])

    def test_functions_that_cannot_be_told_apart_are_refused(self):
        import replayed
        old = "#ifdef X\nvoid\nf(int a)\n{\n\tone(a);\n}\n#else\nvoid\nf(int b)\n{\n\ttwo(b);\n}\n#endif\n"
        known = {n: replayed.Known(frozenset(["r1"]), True) for n in range(1, 14)}
        lines = replayed.carry("a.cpp", old, old.replace("two(b);", "two(b);\n\tthree(b);"), known)[1]
        self.assertTrue(lines)
        self.assertEqual({(frozenset(), replayed.UNCLEAR, "f")}, {(l.runs, l.why, l.function) for l in lines})

    def history(self, tip, contains):
        """The state of a.cpp at `tip`: the first map says r1 for every line, the newer one r2."""
        import replayed
        first, new, gone = "int\nf()\n{\n\tone();\n}\n", "int\nf()\n{\n\tone();\n\ttwo();\n}\n", "int x;\n"
        texts = {replayed.tested.SOURCE: first, "gone": gone, "new": new, "tip": new.replace("one", "three")}

        def git(*a):
            if a[0] == "merge-base":
                return "" if contains else None
            return {replayed.tested.SOURCE: "gone\nnew\ntip\n", "new": "tip\n"}[a[-3].split("..")[0]] if a[0] == "log" else None
        maps = {name: ({"a.cpp": {"f@3": {"regions": 1, "runs": {run: "1"}}}}, {"a.cpp": {"f@3": [[[3, 1, 9, 2]], []]}})
                for name, run in (("first", "r1"), ("newer", "r2"))}
        for f in (replayed.state, replayed.start_of, replayed.history):
            f.cache_clear()
        try:
            with mock.patch.multiple(replayed, show=lambda c, rel: texts[c], newer=lambda paths=None: ("new",) + maps["newer"] if paths is None else ("", {}, {}), coverage=lambda: maps["first"]), \
                    mock.patch.object(replayed.guard, "git", git), mock.patch.object(replayed.splits, "load", lambda tip: {}):
                return {n: "".join(k.runs) for n, k in replayed.state("a.cpp", tip).items()}
        finally:
            for f in (replayed.state, replayed.start_of, replayed.history):
                f.cache_clear()

    def test_a_split_that_was_reverted_and_made_again(self):
        """CameraControl.cpp and WorldLineOfSight.cpp: the trace began at the first split and lost every line."""
        import replayed
        f, g = "int\nf()\n{\n\tone();\n}\n", "int\ng()\n{\n\ttwo();\n}\n"
        texts = {replayed.tested.SOURCE: (f + g, None), "split": (f, g), "back": (f + g, None), "again": (f, g), "tip": (f, g.replace("two();", "two();\n\tthree();"))}
        order = [replayed.tested.SOURCE, "split", "back", "again", "tip"]

        def git(*a):
            if a[0] == "log":
                return "\n".join(order[1:order.index(a[-3].split("..")[1]) + 1])
            if a[0] == "rev-parse":
                return order[order.index(a[-1][:-1]) - 1]
        maps = ({"a.cpp": {"f@3": {"regions": 1, "runs": {"r1": "1"}}, "g@8": {"regions": 1, "runs": {"r2": "1"}}}},
                {"a.cpp": {"f@3": [[[3, 1, 5, 2]], []], "g@8": [[[8, 1, 10, 2]], []]}})
        for x in (replayed.state, replayed.start_of, replayed.history):
            x.cache_clear()
        try:
            with mock.patch.multiple(replayed, show=lambda c, rel: texts[c][rel == "b.cpp"], coverage=lambda: maps, start_of=lambda tip: replayed.tested.SOURCE), \
                    mock.patch.object(replayed.guard, "git", git), \
                    mock.patch.object(replayed.splits, "load", lambda tip: {"b.cpp": {"original": "a.cpp"}} if tip in ("split", "again", "tip") else {}):
                known = replayed.state("b.cpp", "tip")
                self.assertEqual(["r2", "r2"], ["".join(known[n].runs) for n in (4, 5)])
                self.assertEqual("r1", "".join(replayed.state("a.cpp", "tip")[4].runs))
        finally:
            replayed.state.cache_clear()
            replayed.history.cache_clear()

    KEYS = ("bool\nf(int k)\n{\n\tone(k);\n\tswitch (k)\n\t{\n\tcase A:\n\t\tif (two(k))\n\t\t\treturn true;\n\t\tbreak;\n"
            "\tcase B:\n\t\tif (three(k))\n\t\t\treturn true;\n\t\tbreak;\n\t}\n\treturn false;\n}\n")

    def test_case_labels(self):
        """`return E;` in a case is executed as often as the case was entered, if nothing falls into it."""
        state = {n: "r1" if n in (7, 8, 10) else "r2" if n in (11, 12, 14) else "" if n in (9, 13) else "r1 r2" for n in range(1, 18)}
        first = "\t\tif (two(k))\n\t\t\treturn true;\n\t\tbreak;\n"
        second = "\t\tif (three(k))\n\t\t\treturn true;\n\t\tbreak;\n"
        a, b = "return two(k);", "return three(k);"
        both = self.KEYS.replace(first, "\t\t%s\n" % a).replace(second, "\t\t%s\n" % b)
        self.assertEqual(self.go(both, state, self.KEYS), {a: "r1", b: "r2"})
        # a case that nobody entered stays unknown
        self.assertEqual(self.go(both, {n: "" if n == 11 else r for n, r in state.items()}, self.KEYS)[b], "")
        # falling through before the step, or after it
        falls = self.KEYS.replace(first, first.replace("\t\tbreak;\n", "\t\tfour(k);\n"))
        self.assertEqual(self.go(falls.replace(second, "\t\t%s\n" % b).replace("two(k))\n\t\t\treturn true", "six(k))\n\t\t\tseven(k)"), state, falls)[b], "")
        self.assertEqual(self.go(falls.replace(second, "\t\t%s\n" % b), state, self.KEYS)[b], "")
        # another switch expression, the same label in two switches, a second label in front of it
        self.assertEqual(self.go(both.replace("switch (k)", "switch (k + 1)"), state, self.KEYS)[b], "")
        twice = lambda t: t.replace("\treturn false;", "\tswitch (k) {\n\tcase B:\n\t\tbreak;\n\t}\n\treturn false;")  # noqa: E731
        self.assertEqual(self.go(twice(both), state, twice(self.KEYS))[b], "")
        two = lambda t: t.replace("\tcase B:", "\tcase C:\n\tcase B:")  # noqa: E731
        self.assertEqual(self.go(two(both), state, two(self.KEYS))[b], "")
        # nothing known to reach the switch any more
        self.assertEqual(self.go(both.replace("\tone(k);\n", "\tif (five(k))\n\t\treturn false;\n"), state, self.KEYS)[b], "")

    def test_newer_map(self):
        """A version that contains the commit of the newer map is followed from there. Others are
        followed from the first one, where a function that was gone for a while is unknown."""
        self.assertEqual({n: r for n, r in self.history("tip", True).items() if n in (4, 5)}, {4: "r2", 5: "r2"})
        self.assertEqual("".join(self.history("tip", False).get(n, "") for n in (4, 5)), "")

    def test_preprocessor(self):
        """An #if between `if` and `else` is read as the build does; where it is not known what the
        build compiles, the function stays unreadable. A branch it leaves out proves nothing."""
        import replayed
        source = "int\nf()\n{\n#ifdef A\n\tif(one())\n#else\n\tif(two())\n#endif\n\t\tthree();\n\telse\n\t\tfour();\n\tfive();\n}\n"
        regions = {"f@3": [[[3, 1, 13, 2]], [[6, 1, 8, 7]]]}
        known = replayed.used("a.cpp", source, regions)
        self.assertEqual(known, {"ifdef A": True, "else , after ifdef A": False})
        with mock.patch.object(replayed, "switches", lambda: ({"a.cpp": known}, {})):
            text = replayed.compiled_text(source, "a.cpp")
            self.assertEqual(text.count("\n"), source.count("\n"))
            self.assertIn("one()", text)
            self.assertNotIn("two()", text)
            replayed.Parser(text, 1).body()
            for new, line in ((source.replace("three", "do_three"), "do_three();"), (source.replace("two()", "too()"), "if(too())"), (source.replace("one()", "won()"), "if(won())")):
                state = {n: "r1" for n in (1, 2, 3, 4, 5, 6, 8, 9, 12, 13)}
                self.assertEqual(self.go(new, state, source).get("\x01" + line, self.go(new, state, source).get(line)), "" if "too" in line else "r1")
        with mock.patch.object(replayed, "switches", lambda: ({}, {})):
            self.assertRaises(replayed.Unreadable, replayed.Parser(replayed.compiled_text(source, "a.cpp"), 1).body)
        nested = source.replace("\tif(two())\n", "#ifdef B\n\tif(two())\n#endif\n")
        self.assertNotIn("ifdef B", replayed.used("a.cpp", nested, {"f@3": [[[3, 1, 15, 2]], [[6, 1, 10, 7]]]}))

    def test_a_branch_with_an_if_within_it(self):
        """CHud::Draw, `#ifdef PS2_HUD ... #else ... #ifdef FIX_BUGS ... #else ... #endif #endif`: the lines of the
        inner #if that are left out say nothing about the outer branch."""
        import replayed
        source = "int\nf()\n{\n#ifdef P\n\tone();\n#else\n\ttwo();\n#ifdef B\n\tthree();\n#else\n\tfour();\n#endif\n#endif\n\tfive();\n}\n"
        regions = lambda *off: {"f@3": [[[3, 1, 15, 2]], [[a, 1, b, 9] for a, b in off]]}  # noqa: E731
        self.assertEqual(replayed.used("a.cpp", source, regions((5, 5), (11, 11))),
                         {"ifdef P": False, "else , after ifdef P": True, "ifdef B": True, "else , after ifdef B": False})
        self.assertEqual(replayed.used("a.cpp", source, regions((7, 12)))["else , after ifdef P"], False)
        bare = source.replace("\ttwo();\n", "\n")  # the outer branch holds nothing of its own
        self.assertIs(replayed.used("a.cpp", bare, regions((5, 5), (11, 11)))["else , after ifdef P"], True)  # three() is
        self.assertIsNone(replayed.used("a.cpp", bare, regions((5, 5), (9, 11))).get("else , after ifdef P"))

    def test_a_line_that_is_certainly_compiled(self):
        """HasCrossHair(WeaponType) within #ifdef GTA_PC: such a line is one like any other. Where it is not known
        what the build compiles, or known that it leaves the line out, nothing follows."""
        import replayed
        old = "void\nf(int a)\n{\n\tone(a);\n#ifdef PC\n\tif(a == 1 || a == 2)\n\t\ttwo(a);\n#endif\n\tthree(a);\n}\n"
        new = "static bool\nIsLow(int a)\n{\n\treturn a == 1 || a == 2;\n}\n\n" + old.replace("a == 1 || a == 2", "IsLow(a)", 1)
        more = old.replace("\t\ttwo(a);", "\t\tBoth(a);")
        state = {n: replayed.Known(frozenset({"r1"}), True, frozenset({"r1"})) for n in range(1, 11)}
        for on, runs in ((True, "r1"), (False, ""), (None, "")):
            here = {} if on is None else {"ifdef PC": on}
            known = {n: (replayed.NOTHING if on is False and n in (6, 7) else k) for n, k in state.items()}
            with mock.patch.object(replayed, "switches", lambda: ({"a.cpp": here}, {})):
                got = {l.text.lstrip("\x01"): " ".join(l.runs) for x in (new, more) for l in replayed.carry("a.cpp", old, x, known)[1]}
            self.assertEqual((got["if(IsLow(a))"], got["return a == 1 || a == 2;"]), (runs, runs), on)
            self.assertEqual(got["Both(a);"], runs, on)

    def test_the_reason_is_the_one_of_the_logic(self):
        """`it is not certain` alone does not say what to change."""
        import replayed
        old = "void\nf(P *p, int a)\n{\n\tone(a);\n\tif(a > 1)\n\t\ttwo(p->b, a);\n\tif(a > 2)\n\t\ttwo(p->c, a);\n}\n"
        new = "static void\nTwo(int v, int a, int least)\n{\n\tif(a > least)\n\t\ttwo(v, a);\n}\n\n" + old.replace("\tif(a > 1)\n\t\ttwo(p->b, a);\n\tif(a > 2)\n\t\ttwo(p->c, a);\n", "\tTwo(p->b, a, 1);\n\tTwo(p->c, a, 2);\n")
        state = {n: replayed.Known(frozenset({"r1"} if n < 6 or n == 9 else ()), True, frozenset({"r1"} if n < 6 or n == 9 else ())) for n in range(1, 10)}
        why = {l.why for l in replayed.carry("a.cpp", old, new, state)[1] if not l.runs}
        self.assertTrue(any(w.startswith(replayed.UNCERTAIN + "; logic.py: f: ") and "`p` may be nil" in w for w in why), why)

    def test_the_kept_table_of_switches(self):
        """Without a map nothing is kept: an empty table under the key of the real one made replayed.py refuse good steps."""
        import replayed
        self.assertNotEqual(os.path.abspath(replayed.KEPT), os.path.abspath(os.path.join(guard.REPO, "build")))
        try:
            for commit, regions, table, files in (("", {}, ({}, {}), 0), ("c", {"a.cpp": {}}, ({"a.cpp": {}}, {}), 1)):
                with tempfile.TemporaryDirectory() as d, mock.patch.multiple(replayed, KEPT=d, newer=lambda: (commit, {}, regions), show=lambda c, rel: ""):
                    replayed.switches.cache_clear()
                    self.assertEqual(replayed.switches(), table)
                    self.assertEqual(len(os.listdir(d)), files)
        finally:
            replayed.switches.cache_clear()

    def test_condition_beside_an_endif(self):
        """Conditions of a function whose `else` stands apart from two #if branches with its `if` are found as this build
        compiles it; with an unknown switch it stays unreadable, and other branches prove nothing."""
        import replayed
        old = "int\nf(int a, int b)\n{\n#ifdef A\n\tif(one())\n#else\n\tif(two())\n#endif\n\t\tthree();\n\telse\n\t\tzero();\n\tif(a > 1 && b > 2)\n\t\tfour();\n" \
              "#ifdef B\n\tif(a > 3 && b > 4)\n\t\tfive();\n#endif\n\tif(a > 5\n#ifdef B\n\t\t&& b > 6\n#endif\n\t\t)\n\t\tsix();\n\treturn 0;\n}\n"
        lines = old.split("\n")
        off = {n for n, l in enumerate(lines, 1) if any(x in l for x in ("two()", "a > 3", "five", "b > 6"))}
        state = {n: replayed.Known(frozenset() if n in off else frozenset({"r1"}), True, frozenset() if n in off else frozenset({"r1"})) for n in range(1, len(lines))}
        on = {"ifdef A": True, "else , after ifdef A": False, "ifdef B": False}
        everywhere = {"a.cpp": on}
        helper = "static bool\nBoth(int a, int b)\n{\n\treturn a > 1 && b > 2;\n}\n\n"
        new = helper + old.replace("if(a > 1 && b > 2)", "if(Both(a, b))")
        other = helper.replace("(int a, int b)", "(int x, int y)").replace("a > 1 && b > 2", "x > 1 && y > 2") + old.replace("if(a > 1 && b > 2)", "if(Both(a, b))")

        def runs(after, each=everywhere, **more):
            with mock.patch.object(replayed, "switches", lambda: (each, {})):
                return {l.text.lstrip("\x01"): " ".join(l.runs) for l in replayed.carry("a.cpp", old, after, state, **more)[1]}
        self.assertEqual(runs(new)["return a > 1 && b > 2;"], "r1")
        self.assertEqual(runs(other)["return x > 1 && y > 2;"], "r1")
        for each in ({}, {"a.cpp": {"ifdef B": False}}):  # not known what the build compiles
            self.assertEqual(runs(new, each)["return a > 1 && b > 2;"], "")
            self.assertEqual(runs(other, each)["return x > 1 && y > 2;"], "")
        # split off: the switches are those of the file that the old function is in
        both = {"b.cpp": on, "a.cpp": on}
        self.assertEqual(runs(new, both, source="b.cpp")["return a > 1 && b > 2;"], "r1")
        self.assertEqual(runs(new, {"a.cpp": on}, source="b.cpp")["return a > 1 && b > 2;"], "")
        # a change in the branch that is switched off is no executed line, and goes to the #if comparison
        self.assertEqual(runs(old.replace("a > 3 && b > 4", "a > 3 && b > 5"))["if(a > 3 && b > 5)"], "")
        self.assertEqual(runs(helper.replace("a > 1 && b > 2", "a > 3 && b > 4") + old.replace("if(a > 3 && b > 4)", "if(Both(a, b))"))["return a > 3 && b > 4;"], "")
        # a condition with a directive in the middle counts for nothing, whatever the build makes of it
        with mock.patch.object(replayed, "switches", lambda: (everywhere, {})):
            f = replayed.splits.functions(old)[0]
            found = [c for c, _ in replayed.conditions([f], state, "a.cpp")] + list(replayed.exact_conditions(f, state, "a.cpp"))
        self.assertTrue(any("1" in c and "2" in c for c in found))
        self.assertFalse(any("5" in c or "3" in c for c in found))

    def test_local_types(self):
        import replayed
        for body, fine in (("enum { A, B };\n\tone();", True), ("struct { int a; } x;\n\tone();", True), ("INITSAVEBUF\n\tone();", True),
                           ("struct S { int f() { return 1; } };\n\tone();", False), ("MAYBE(HIGH)\n\tone()\n", False)):
            p = replayed.Parser("void\nf()\n{\n\t%s\n}\n" % body, 1)
            if fine:
                p.body()
            else:
                self.assertRaises(replayed.Unreadable, p.body)

    def test_handed_over(self):
        """Handing a variable that may be unset to a new helper is refused, unless every run read it before."""
        import unset
        head = "int g(int);\nint f(int a)\n{\n\tint d;\n\tif(a > 1)\n\t\td = a;\n"
        old = head + "\treturn a > 1 && g(d);\n}\n"
        helper = "static bool\nh(int a, int%s d)\n{\n\treturn a > 1 && g(d);\n}\n"
        new = head.replace("int f", helper % "" + "int f") + "\treturn h(a, d);\n}\n"
        always = head + "\tif(g(d) && a)\n\t\treturn 1;\n\treturn a > 1 && g(d);\n}\n"

        def go(before, after):
            texts = {"old": before, "new": after}
            with mock.patch.object(unset, "warned", lambda cc, root, rel: {"f": ["d"], "k": ["d"]}), \
                    mock.patch.object(unset.identical, "read", lambda root, rel: texts[root]):
                return unset.handed_over(mock.Mock(compiles=lambda rel: True), "old", "new", "a.cpp")
        self.assertEqual(len(go(old, new)), 1)
        self.assertEqual(go(old, new.replace("int d)", "int &d)")), [])  # by reference
        self.assertEqual(go(always, always.replace("int f", helper % "" + "int f").replace("return a > 1 && g(d);\n}\n", "return h(a, d);\n}\n").replace("h(a, d);\n}\nint f", "a > 1 && g(d);\n}\nint f")), [])
        self.assertEqual(go(old, old.replace("a > 1 && g(d)", "a >= 2 && g(d)")), [])  # hands it to nobody new
        inside = head + "\tif(%s){\n\t\tg(a);\n\t\t%s\n\t}\n\treturn 0;\n}\n"
        self.assertEqual(go(inside % ("d > 2", "g(d + 1);"), inside % ("d > 2", "p(d);")), [])  # read just before
        self.assertEqual(len(go(inside % ("a && d > 2", "g(d + 1);"), inside % ("a && d > 2", "p(d);"))), 1)
        # an earlier step hands it over already: that is no read (LineUpPedWithCar)
        chain = "static bool\nh(int a, int d)\n{\n\treturn a > 1 && g(d);\n}\n" + head + "\tif(h(a, d)){\n\t\tg(a);\n\t}else if(%s){\n\t\tg(1);\n\t}\n\treturn 0;\n}\n"
        second = "static bool\ni(int a, int d)\n{\n\treturn a > 5 && d > 2;\n}\n"
        self.assertEqual(len(go(chain % "a > 5 && d > 2", second + chain % "i(a, d)")), 1)
        self.assertEqual(go(chain.replace("h(a, d)", "d > 7") % "a > 5 && d > 2", second + chain.replace("h(a, d)", "d > 7") % "i(a, d)"), [])
        back = "static int\nk(int a)\n{\n\tint d;\n\tif(a > 1)\n\t\td = a;\n\treturn d;\n}\n"
        self.assertEqual(len(go(old, "int g(int);\n" + back + "int f(int a)\n{\n\tint d = k(a);\n\treturn a > 1 && g(d);\n}\n")), 1)

    def test_handed_over_with_both_ways_of_an_if(self):
        """ConvertBufferToObject, 24 December: both ways of an #if open a block that is closed once, so the reader took it that the function
        ended there, and did not see the call after it."""
        import replayed
        import unset
        old = "int\nf(int a)\n{\n\tint d;\n\tif(a > 1){\n\t\td = a;\n#ifdef FIX_BUGS\n\t\tif(g(d)){\n#else\n\t\tif(d){\n#endif\n\t\t\treturn 1;\n\t\t}\n\t\tg(d);\n\t\tif(d > 5)\n\t\t\tone();\n\t}\n\ttwo();\n" \
              "\tif(a > 1)\n\t\tg(d);\n\telse\n\t\ttwo();\n\treturn 0;\n}\n"
        new = "static void\nh(int a, int d)\n{\n\tif(a > 1)\n\t\tg(d);\n\telse\n\t\ttwo();\n}\n" + old.replace("\tif(a > 1)\n\t\tg(d);\n\telse\n\t\ttwo();\n", "\th(a, d);\n")
        self.assertRaises(replayed.Unreadable, replayed.Parser(old, 1).body)

        def go(before, after):
            with mock.patch.object(unset, "warned", lambda cc, root, rel: {"f": ["d"]}), mock.patch.object(unset.identical, "read", lambda root, rel: {"old": before, "new": after}[root]):
                return unset.handed_over(mock.Mock(compiles=lambda rel: True), "old", "new", "a.cpp")
        self.assertEqual(1, len(go(old, new)))
        # a call that only one way has
        plain = "int\nf(int a)\n{\n\tint d;\n\tif(a > 1)\n\t\td = a;\n#ifdef PORTS\n\ttwo();\n#endif\n\treturn 0;\n}\n"
        self.assertEqual(1, len(go(plain, "static void\nh(int d)\n{\n\tif(g_a)\n\t\tg(d);\n}\n" + plain.replace("\ttwo();", "\th(d);"))))

    def test_guards_in_one_line(self):
        """No run executes all of `if(b) return 2;`: that says nothing about the guard before it."""
        old = "int\nf(int a)\n{\n\tone(a);\n\tif(a) return 1;\n\tif(b) return 2;\n\tfour(a);\n\treturn 3;\n}\n"
        runs = {n: "" if n in (5, 6) else "r1" for n in range(1, 10)}
        got = self.go(old.replace("a) return 1", "c) return 1"), runs, old)
        self.assertEqual(got["if(c) return 1;"], "")

    def test_statements_become_a_call(self):
        """A helper that two branches call: each call is executed when the lines it replaces were."""
        two = "\tif(a > %d){\n\t\ttwo(a, %d);\n\t\tif(a)\n\t\t\tsix(%d);\n\t\ttwo(a, %d);\n\t}\n"
        old = "void\nf(int a)\n{\n\tone(a);\n" + two % (1, 1, 1, 3) + two % (2, 2, 2, 4) + "\tfour(a);\n}\n"
        helper = "static void\nh(int a, int x, int y)\n{\n\ttwo(a, x);\n\tif(a)\n\t\tsix(x);\n\ttwo(a, y);\n}\n\n"
        call = "\tif(a > %d){\n\t\th(a, %d, %d);\n\t}\n"
        new = helper + "void\nf(int a)\n{\n\tone(a);\n" + call % (1, 1, 3) + call % (2, 2, 4) + "\tfour(a);\n}\n"
        runs = {n: "r1 r2" for n in range(1, 20)}
        runs.update({n: "r1" for n in range(6, 10)})
        runs.update({n: "r2" for n in range(12, 16)})
        got = self.go(new, runs, old)
        self.assertEqual((got["h(a, 1, 3);"], got["h(a, 2, 4);"], got["two(a, x);"]), ("r1", "r2", "r1 r2"))
        never = self.go(new, {**runs, **{n: "" for n in range(12, 16)}}, old)
        self.assertEqual((never["h(a, 1, 3);"], never["h(a, 2, 4);"]), ("r1", ""))  # one branch without a run
        # the line before it stands twice, or changed: then it is not certain where the call stands
        self.assertEqual(self.go(new.replace("a > 2", "a > 1"), runs, old.replace("a > 2", "a > 1"))["h(a, 2, 4);"], "")
        self.assertEqual(self.go(new.replace("a > 2", "a > 9"), runs, old)["h(a, 2, 4);"], "")
        # one of the statements leaves
        self.assertEqual(self.go(new, runs, old.replace("six(2);", "return;"))["h(a, 2, 4);"], "")

    def test_runs_that_only_draw_otherwise(self):
        """They count for the logic of the game, not for what draws."""
        import replayed
        files = {f: {k: {"regions": 1, "runs": {"s1_seed1": "1", "s2_seed1": "1", "s3_seed1": "1"}}} for f, k in (
            ("src/peds/PedDamage.cpp", "CPed::InflictDamage@1"), ("src/vehicles/Automobile.cpp", "CAutomobile::PreRender@1"), ("src/peds/PedDraw.cpp", "CPed::Go@1"),
            ("src/renderer/Hud.cpp", "CHud::Go@1"), ("src/core/World.cpp", "CWorld::Go@1"))}
        left = replayed.without(files, {"s1_seed1"}, ["s2_seed1"])
        self.assertEqual({f: sorted(e["runs"]) for f, fs in left.items() for e in fs.values()},
                         {f: ["s2_seed1", "s3_seed1"] if "Damage" in f else ["s3_seed1"] for f in files})

    def test_the_same_game_with_other_draws(self):
        sys.path.insert(0, os.path.join(machine.REPO, "tools", "replay_harness"))
        import measure
        a = [["frame", "rng", "draw2d", "n_draw2d"], ["1", "5", "aa", "3"], ["2", "6", "ab", "3"]]
        put = lambda n, k, v: [r[:k] + [v] + r[k + 1:] if i == n else r for i, r in enumerate(a)]  # noqa: E731
        for b, play, game in ((a, True, True), (put(1, 2, "ff"), True, True), (put(2, 3, "4"), False, True), (put(2, 1, "7"), False, False), (a[:2], False, False)):
            self.assertEqual((measure.same_play(a, b), measure.same_game(a, b)), (play, game))

    def test_new_plain_struct(self):
        """A new struct that only stores is no obstacle; everything else about types still is."""
        import replayed
        old = "int table[] = { 1, 2 };\n\nvoid\nf()\n{\n\tone();\n}\n"
        plain = "struct Args\n{\n\tconst CVector &from;\n\tCEntity *&entity;\n\tbool check, x;\n};\n\n".replace("check, x", "check")

        def left(struct, elsewhere=False, before=old):
            new = struct + old
            return replayed.outside(before, replayed.without_plain_structs(before, new, lambda name: elsewhere))
        self.assertIsNone(left(plain))
        self.assertIsNotNone(left(plain, elsewhere=True))
        self.assertIsNotNone(left(plain, before=old.replace("one", "Args")))
        for bad in ("\tbool check = true;", "\tbool Is();", "\tArgs() {}", "\tstatic int n;", "\tvirtual void f();", "\tCMatrix mat;", "\tint a : 3;", "public:\n\tint a;"):
            self.assertIsNotNone(left(plain.replace("\tbool check;", bad)), bad)
        self.assertIsNotNone(left(plain.replace("struct Args", "struct Args : Base")))
        self.assertIsNotNone(left(plain + "static int count = 3;\n"))  # what stands beside it counts
        # declarations that make no code, and data, which does
        self.assertIsNone(left("extern int count;\nclass CPed;\nstatic void g(int a);\n"))
        self.assertIsNotNone(left("static int count;\n"))
        # a struct that was there and changed
        self.assertIsNotNone(replayed.outside(plain + old, replayed.without_plain_structs(plain + old, plain.replace("bool", "int") + old, lambda n: False)))
        for body, fine in (("float x, y;", True), ("float x, y; Box(float a, float b) : x(a), y(b) { }", True), ("float x, y; Box(float a, float b) : x(a), y(-b) { }", False),
                           ("float x, y; Box(float a, float b) : x(a), y(b) { Go(); }", False), ("float x, y; ~Box() { }", False), ("CPed p, q;", False), ("bool8 lost; float x;", True), ("bool9 lost;", False), ("RwRGBA color; uint32 lifetime;", True), ("CRGBA color;", False)):
            said = replayed.outside(old, replayed.without_plain_structs(old, "struct Box\n{\n\t%s\n};\n" % body + old, lambda n: False))
            self.assertEqual(said is None, fine, (body, said))

    def test_a_struct_that_other_files_fill_in(self):
        """`struct CollisionNoise` in AudioCollision.h: PhysicalSectorList.cpp writes it in its calls."""
        import replayed
        header = "struct Noise\n{\n\tCEntity *a;\n\tfloat power;\n};\n\nclass cAudio\n{\npublic:\n\tvoid Report(const Noise &noise, int n);\n};\n"
        texts = {"a.h": header, "a.cpp": "void\ncAudio::Report(const Noise &noise, int n)\n{\n\tif(noise.power > 1.0f)\n\t\tQueue(noise.a, n);\n\tNext.Pass(noise, n);\n}\n",
                 "b.cpp": "void\nHit(CEntity *a)\n{\n\tAudio.Report({ a, 1.0f }, 2);\n\tAudio.Report(Noise{ a, 1.0f }, 2);\n}\n"}
        def go(f=None, a="", b="", before=(), library=""):  # noqa: E306
            now = dict(texts)
            if f:
                self.assertEqual(now.get(f, a).count(a), 1, a)
                now[f] = now.get(f, a).replace(a, b)
            def git(*args):  # noqa: E306
                return "\n".join(before) if "base" in args else "\n".join("tip:" + n for n in now if re.search(r"\bNoise\b", now[n]))
            with mock.patch.object(replayed.guard, "git", git), mock.patch.object(replayed, "show", lambda tip, n: now[n]), mock.patch.object(replayed, "library_words", lambda: library):
                return not replayed.used_elsewhere("Noise", "a.h", "tip", "base")
        self.assertTrue(go())
        self.assertTrue(go("c.h", "", "struct Noise;\nvoid Hear(const Noise &);\n"))
        maker = go("a.h", "\tfloat power;\n", "\tfloat power;\n\tNoise(CEntity *e, float p) : a(e), power(p) { }\n")
        self.assertTrue(maker)
        self.assertFalse(go(before=["base:src/x.cpp"]), "the name is there already")
        self.assertFalse(go(library="Matrix Noise V3d"), "a library has it")
        for why, f, a, b in (("defined twice", "c.cpp", "", "struct Noise\n{\n\tint n;\n};\n"), ("a class of this name", "c.cpp", "", "class Noise\n{\n};\n"), ("a macro", "c.h", "", "#define Noise 3\n"), ("a macro with it", "c.h", "", "#define NOISY(x) Noise{ x, 1.0f }\n"),
                             ("its size", "b.cpp", "2);\n}", "sizeof(Noise));\n}"), ("a parameter's size", "a.cpp", "Next.Pass(noise, n)", "Next.Pass(sizeof(noise), n)"), ("copied as memory", "a.cpp", "Next.Pass(noise, n)", "memcpy(gBuf, noise, n)"),
                             ("its address", "a.cpp", "Next.Pass(noise, n)", "Next.Pass(&noise, n)"), ("a variable", "b.cpp", "{\n\tAudio.Report({", "{\n\tNoise loud;\n\tAudio.Report({"), ("a global variable", "c.cpp", "", "static Noise gNoise;\n"),
                             ("a cast", "b.cpp", "2);\n}", "Get((Noise *)a));\n}"), ("may be changed", "a.h", "const Noise &noise", "Noise &noise"), ("a pointer", "a.h", "const Noise &noise", "const Noise *noise"), ("returned", "c.h", "", "Noise Make(int n);\n"),
                             ("a base", "c.h", "", "struct Loud : Noise\n{\n};\n"), ("another name", "c.h", "", "typedef Noise Loud;\n"), ("copied", "a.cpp", "\tNext.Pass(noise, n)", "\tauto x = noise")):
            self.assertFalse(go(f, a, b), why)

    def test_long_block_moves_out(self):
        """The block is longer than what stays above it: only its lines count as changed. A line that
        changed next to it does too, and so does one of two equal lines that went."""
        import reach
        above, block, below = "\tone();\n\ttwo();\n", "".join("\tstep%d();\n" % i for i in range(9)), "\tlast();\n\tlast();\n"
        old = "void\nf()\n{\n%s%s%s}\n" % (above, block, below)
        new = "static void\nh()\n{\n%s}\n\nvoid\nf()\n{\n%s\th();\n%s}\n" % (block, above, below)
        self.assertEqual([t for _, _, t in reach.changed_in_functions(old, new)], ["step%d();" % i for i in range(9)])
        for a, b, gone in (("two();", "too();", ["two();"]), ("\tlast();\n\tlast();", "\tlast();", ["last();"]), ("\n\tone();\n\ttwo();", "\n\ttwo();\n\tone();", ["two();"])):
            found = [t for _, _, t in reach.changed_in_functions(old, new.replace(a, b)) if not t.startswith("step")]
            self.assertIn(found, (gone, ["one();"]) if "one" in b else (gone,))
        # a line that went from its function, and stands in another one now, has changed
        self.assertEqual([t for _, _, t in reach.changed_in_functions("void\nf()\n{\n\tone();\n\ttwo();\n}\n\nvoid\ng()\n{\n\tsix();\n}\n",
                                                                       "void\nf()\n{\n\ttwo();\n}\n\nvoid\ng()\n{\n\tone();\n\tsix();\n}\n")], ["one();"])

    def test_helper(self):
        new = "static void\nh(int a)\n{\n\ttwo(a);\n\tthree(a);\n}\n\n" + self.OLD.replace("\t\ttwo(a);\n\t\tthree(a);\n", "\t\th(a);\n")
        self.assertEqual(self.go(new), {"static void": "r1", "h(int a)": "r1", "two(a);": "r1", "three(a);": "r1", "h(a);": "r1"})
        got = self.go(new, {n: "" if n in (6, 7) else "r1" for n in range(1, 11)})
        self.assertEqual(set(got.values()), {""})
        # one line of the helper that nothing is known about
        got = self.go(new.replace("\ttwo(a);\n", "\ttwo(a);\n\tif(a > 5)\n\t\tnever(a);\n"))
        self.assertEqual((got["if(a > 5)"], got["never(a);"], got["three(a);"]), ("r1", "", "r1"))

    def test_guard_clause(self):
        new = "void\nf(int a)\n{\n\tone(a);\n\tif(a <= 1)\n\t\treturn;\n\ttwo(a);\n\tthree(a);\n}\n"
        old = self.OLD.replace("\tfour(a);\n", "")
        state = {n: "r1" if n in (6, 7) else "r1 r2" for n in range(1, 10)}
        self.assertEqual(self.go(new, state, old), {"if(a <= 1)": "r1 r2", "return;": "r2"})
        # every run enters the branch: whether one also takes the new exit is not known
        self.assertEqual(self.go(new, {n: "r1 r2" for n in range(1, 10)}, old)["return;"], "")

    def test_nothing_from_a_copy(self):
        """The same line in two branches: no run is certain to execute both."""
        new = self.OLD.replace("\tone(a);\n\tif(a > 1){\n", "\tif(a > 1){\n\t\tone(a);\n").replace("\t}\n", "\t}else{\n\t\tone(a);\n\t}\n")
        self.assertEqual(self.go(new, {n: "" if n in (6, 7) else "r1" for n in range(1, 11)}).get("one(a);", ""), "")

    def cannot_run(self, new, old=None, missed=(), code=False):
        """The added lines that are fine without a run. All lines of `old` are executed, those of
        `new` too, except the ones in `missed`; `code`: the compiler makes code for declarations."""
        import replayed
        import unset
        old = old or self.OLD
        rows, was = new.split("\n"), old.split("\n")
        some = replayed.Known(frozenset(["r1"]), True)
        now = {n: some for n in range(1, len(was) + 1)}
        then = {n: some for n, l in enumerate(rows, 1) if l.strip() not in missed and l.strip() not in was
                and not replayed.ELSE.match(l.strip()) and not unset.variables(l.strip())}
        then.update({n: some for n, l in enumerate(rows, 1) if l in was and l.strip() not in missed and not unset.variables(l.strip())})
        lines = [replayed.Line("a.cpp", n, "", then[n].runs if n in then else frozenset(), "", l.strip())
                 for n, l in enumerate(rows, 1) if l.strip() not in ("", "{", "}") and (l not in was or n not in then)]
        with mock.patch.object(unset, "idle", lambda *a: not code):
            return {l.text for l in replayed.cannot_run("a.cpp", old, new, now, then, [], lines, lambda: (None, "", ""))}

    def test_else_needs_both_ways(self):
        new = self.OLD.replace("\t}\n\tfour(a);\n", "\t} else {\n\t\tfour(a);\n\t}\n")
        self.assertEqual(self.cannot_run(new), {"} else {"})
        self.assertEqual(self.cannot_run(new, missed=("four(a);",)), set())
        self.assertEqual(self.cannot_run(new, missed=("three(a);",)), set())
        self.assertEqual(self.cannot_run(new.replace("else {", "else if(a){")), set())

    def test_declaration_without_a_value(self):
        new = self.OLD.replace("\tone(a);\n", "\tint b;\n\tb = one(a);\n\tsix(b);\n")
        self.assertEqual(self.cannot_run(new), {"int b;"})
        self.assertEqual(self.cannot_run(new, code=True), set())  # a constructor
        self.assertEqual(self.cannot_run(new, missed=("six(b);",)), set())
        self.assertEqual(self.cannot_run(new.replace("b = one(a)", "one(b)")), set())  # reads it, for all we know
        self.assertEqual(self.cannot_run(new.replace("int b;", "int b = 0;")), set())
        self.assertEqual(self.cannot_run(new.replace("\tfour(a);", "\t{ int b = 1; four(b); }")), set())

    def test_declaration_that_hides_another_variable(self):
        old = self.OLD.replace("one(a)", "b = one(a)")
        self.assertEqual(self.cannot_run(old.replace("\tb = ", "\tint b;\n\tb = "), old), set())

    def test_declaration_moves(self):
        old = "void\nf(int a)\n{\n\tint b;\n\twhile(a--){\n\t\tif(a > 3)\n\t\t\tb = a;\n\t\tone(b);\n\t}\n}\n"
        self.assertEqual(self.cannot_run(old.replace("\tint b;\n", "").replace("(a--){\n", "(a--){\n\t\tint b;\n"), old), set())  # it kept its value
        always = old.replace("\t\tif(a > 3)\n\t", "")
        self.assertEqual(self.cannot_run(always.replace("\tint b;\n", "").replace("(a--){\n", "(a--){\n\t\tint b;\n"), always), {"int b;"})
        self.assertEqual(self.cannot_run(old.replace("\tint b;\n", "\tone(a);\n\tint b;\n"), old), {"int b;"})
        helper = "static void\nh(int a)\n{\n\tint b;\n\tif(a > 3)\n\t\tb = a;\n\tone(b);\n}\n\nvoid\nf(int a)\n{\n\twhile(a--)\n\t\th(a);\n}\n"
        self.assertEqual(self.cannot_run(helper, old), set())
        self.assertEqual(self.cannot_run(helper.replace("\tif(a > 3)\n\t", ""), always), {"int b;"})

    def test_variables(self):
        from unset import variables
        self.assertEqual(variables("CVector source, target;"), ["source", "target"])
        self.assertEqual(variables("char *a[3], b[N];"), ["a", "b"])
        for line in ("static int a;", "return a;", "default: break;", "delete a;", "a = b;", "f(a);", "int a = 1;", "goto end;", "case A::B: x y;"):
            self.assertEqual(variables(line), [], line)
        self.assertEqual(variables("A::B c;"), ["c"])

    def test_code_that_does_nothing(self):
        import unset
        code = {"??0A": [(0, "mov qword ptr [rsp+8],rcx"), (5, "mov rax,qword ptr [rsp+8]"), (10, "ret")],
                "??0B": [(0, "lea rcx,[x]"), (5, "call ??0A"), (10, "ret")],
                "??0C": [(0, "mov rax,qword ptr [rsp+8]"), (5, "mov dword ptr [rax],0"), (10, "ret")], "f": [(0, "ret")]}
        self.assertEqual([unset.empty(code, n) for n in ("??0A", "??0B", "??0C", "f", "??0D")], [True, True, False, False, False])

    def test_function_that_reads_unset(self):
        import replayed
        import unset
        new = self.OLD.replace("one(a)", "six(a)")
        with mock.patch.object(unset, "functions", lambda cc, root, f: {"f": "`x` may be read before it is set", "g": "other"}):
            for code, bad in (({"old": 1, "new": 2}, 1), ({"old": 1, "new": 1}, 0)):
                with mock.patch.object(unset, "code_of", lambda cc, root, f: {"f": [code[root]]}):
                    self.assertEqual(len(replayed.reads_unset("a.cpp", self.OLD, new, lambda: (None, "old", "new"))), bad)
        self.assertEqual(replayed.reads_unset("a.cpp", self.OLD, new, lambda: None), [])

    COND = "void\nf(CCar *c)\n{\n\tone(c);\n\tif(c->a > 1 || c->b){\n\t\ttwo(c);\n\t}\n}\n"
    NAMED = ("static bool\nh(CCar *c)\n{\n\treturn c->a > 1 || c->b;\n}\n\n" + COND).replace("if(c->a > 1 || c->b)", "if(h(c))")

    def named(self, every, new=None, old=None, lines=None):
        import replayed
        old = old or self.COND
        reached = {n: "r1 r2" for n in range(1, old.count("\n") + 1)}
        reached.update(lines or {})
        known = {n: replayed.Known(frozenset(r.split()), True, frozenset(every.get(n, r).split())) for n, r in reached.items()}
        out, new = replayed.carry("a.cpp", old, new or self.NAMED, known)
        self.out = {n: k for n, k in out.items()}
        return {l.text: " ".join(sorted(l.runs)) for l in new}

    BLOCK = "\tdo{\n\t\tcont = false;\n\t\tfor(i = 0; i < 3; i++){\n\t\t\tif(i == m_n)\n\t\t\t\tcontinue;\n\t\t\ttwo(i);\n\t\t}\n\t}while(cont);\n"

    def moved(self, body=None, call="\tHelp(this);\n", old=None, rest="\tfour(a);\n", state=None):
        old = "void\nC::f(int a)\n{\n\tint i;\n\tone(a);\n%s\tfour(a);\n}\n" % (old or self.BLOCK)
        body = body or self.BLOCK.replace("m_n", "c->m_n")
        new = "static void\nHelp(C *c)\n{\n\tint i;\n\tbool cont;\n%s}\n\nvoid\nC::f(int a)\n{\n\tone(a);\n%s%s}\n" % (body, call, rest)
        return self.go(new, state or {n: "r1 r2" if n < 6 or n > 13 else "r1" for n in range(1, 40)}, old)

    def test_block_moved_whole(self):
        found = self.moved()
        self.assertEqual((found["continue;"], found["}while(cont);"], found["two(i);"], found["Help(this);"]), ("r1",) * 4)

    def test_block_moved_out_of_a_long_function(self):
        """The rest of the function is longer than the block: compared as one text, a `continue;`
        in the helper can be matched with nothing (PathLinks.cpp)."""
        block = "\tfor(i = 0; i < 3; i++){\n\t\tif(i == m_n)\n\t\t\tcontinue;\n\t\ttwo(i);\n\t}\n"
        rest = "".join("\tthing%d(a);\n\tif(a == %d)\n\t\tother%d();\n" % (i, i, i) for i in range(9)) + "\tfor(;;){\n\t\tif(a)\n\t\t\tcontinue;\n\t\tten(a);\n\t}\n"
        state = {n: "r1" for n in range(1, 90)}
        args = dict(body=block.replace("m_n", "c->m_n"), old=block + rest, rest=rest + "\tfour(a);\n", state=state)
        self.assertEqual(self.moved(**args)["continue;"], "r1")

    def test_block_moved_but_not_whole(self):
        import replayed
        real = replayed.moved_blocks
        same = self.BLOCK.replace("m_n", "c->m_n")
        for case in (dict(body=same.replace("two(i);", "two(i + 1);")),       # a line changed
                     dict(body=same.replace("\t\t\ttwo(i);\n", "")),          # one is missing
                     dict(old=self.BLOCK * 2, rest="\tfour(a);\n"),           # stood there twice
                     dict(rest=self.BLOCK + "\tfour(a);\n"),                  # still there
                     dict(call="\tif(a)\n\t\tHelp(this);\n"),               # under a new condition
                     dict(call="\tHelp(this);\n\tHelp(this);\n")):
            with mock.patch.object(replayed, "moved_blocks") as rule:
                found = []
                rule.side_effect = lambda *a: found.append(real(*a)) or found[-1]
                self.moved(**case)
            self.assertEqual(found, [{}], case)
        never = {n: "r1" if n != 10 else "" for n in range(1, 40)}
        self.assertEqual(self.moved(state=never)["continue;"], "")

    def test_block_moved_with_a_start_value(self):
        """A constant start value that goes along, as starts.py allows it, stands in the way no more than a declaration without one."""
        import logic
        block = "\tdo{\n\t\tcont = false;\n\t\tfor(i = 0; i < 3; i++){\n\t\t\tif(i == m_n)\n\t\t\t\tcontinue;\n\t\t\tk += two(i);\n\t\t}\n\t}while(cont && k < 9);\n"
        old = "void\nC::f(int a)\n{\n\tint i;\n\tone(a);\n\tint k = 0;\n%s\tfour(a);\n}\n" % block

        def go(value="\tint k = 0;\n", old=old, stays="", body=block.replace("m_n", "c->m_n")):
            new = "static void\nHelp(C *c)\n{\n\tint i;\n\tbool cont;\n%s%s}\n\nvoid\nC::f(int a)\n{\n\tone(a);\n%s\tHelp(this);\n\tfour(a);\n}\n" % (value, body, stays)
            import replayed
            fs, gs = replayed.splits.functions(old), replayed.splits.functions(new)
            with mock.patch.object(logic, "takes_a_value", lambda name, k, tip: True):
                bare = replayed.without_starts("a.cpp", old, new, fs, gs)
                found = self.go(new, {n: "r1 r2" if n < 6 or n > 14 else "r1" for n in range(1, 40)}, old)
            if not bare:
                return None, found
            state = {n: replayed.Known(frozenset(["r1"]), True) for n in range(1, 40)}
            members = {id(g): g if g.name == "C::f" else g._replace(text=replayed.as_member(g, [x.text for x in bare[1]])) for g in bare[1]}
            return replayed.moved_blocks(bare[0], bare[1], members, state), found
        moved, found = go()
        self.assertEqual(len(moved), 9)  # the eight lines and the call
        self.assertEqual((found["continue;"], found["k += two(i);"], found["Help(this);"]), ("r1",) * 3)
        self.assertIsNone(go(value="\tint k = 1;\n")[0])  # another value
        self.assertIsNone(go(value="\tint k = Next();\n", old=old.replace("k = 0;", "k = Next();"))[0])  # no constant
        self.assertIsNone(go(old=old.replace("four(a);", "four(k);"))[0])  # it is read behind the block, too
        self.assertEqual(go(body=block.replace("m_n", "c->m_n").replace("two(i)", "two(i + 1)"))[0], {})  # the block is another one

    def test_block_with_a_jump_out_of_it(self):
        for jump in ("return;", "break;", "continue;"):
            block = "\t\tif(a){\n\t\t\ttwo(a);\n\t\t\t%s\n\t\t}\n" % jump
            old = "void\nC::f(int a)\n{\n\twhile(one(a)){\n%s\t\tthree(a);\n\t}\n\tfour(a);\n}\n" % block
            new = "static void\nHelp(C *c, int a)\n{\n%s}\n\n" % block + old.replace(block, "\t\tHelp(this, a);\n")
            import replayed
            fs, gs = replayed.splits.functions(old), replayed.splits.functions(new)
            state = {n: replayed.Known(frozenset(["r1"]), True) for n in range(1, 40)}
            self.assertEqual(replayed.moved_blocks(fs, gs, {id(g): g for g in gs}, state), {}, jump)

    def test_named_condition(self):
        """A helper that only returns a condition: executed where the runs evaluated every operand."""
        self.assertEqual(self.named({5: "r1"})["return c->a > 1 || c->b;"], "r1")
        self.assertEqual(self.named({5: "r1"})["if(h(c)){"], "r1 r2")
        # the first operand does not stand for the second, which no run evaluates
        self.assertEqual(self.named({5: ""})["return c->a > 1 || c->b;"], "")
        # nor does a condition that no run reaches
        self.assertEqual(self.named({}, lines={n: "" for n in range(1, 9)})["return c->a > 1 || c->b;"], "")
        # another condition than before
        self.assertEqual(self.named({}, self.NAMED.replace("return c->a > 1 || c->b;", "return c->a > 1 || c->x;"))["return c->a > 1 || c->x;"], "")
        # the next step knows it too
        self.named({5: "r1"})
        self.assertEqual(self.out[4].every, {"r1"})

    def test_named_condition_of_several_lines(self):
        old = self.COND.replace(" || c->b){", " ||\n\t   c->b){")
        new = self.NAMED.replace(" || c->b;", " ||\n\t       c->b;")
        got = self.named({}, new, old, {6: "", 7: "r1"})  # no run gets to the second line
        self.assertEqual((got["return c->a > 1 ||"], got["c->b;"]), ("r1 r2", ""))
        got = self.named({}, new, old, {6: "r2", 7: "r1"})
        self.assertEqual((got["return c->a > 1 ||"], got["c->b;"]), ("r1 r2", "r2"))
        self.assertEqual(self.named({}, None, old, {6: "", 7: "r1"})["return c->a > 1 || c->b;"], "")  # joined into one line

    def renamed(self, call="In(%s, b.lo.%s, b.hi.%s)", body="f > lo && f < hi", every=None, edit=lambda t: t, line=None):
        """The runs of the helper's line, which has names of its own for what it compares."""
        import replayed
        old = "int\nf(Box &b, float x, float y)\n{\n\tif(x > b.lo.x && x < b.hi.x)\n\t\tone();\n\tif(y > b.lo.y && y < b.hi.y)\n\t\ttwo();\n\treturn 0;\n}\n"
        new = old.replace("x > b.lo.x && x < b.hi.x", call.replace("%s", "x")).replace("y > b.lo.y && y < b.hi.y", call.replace("%s", "y"))
        helper = "static bool\nIn(float f, float lo, float hi)\n{\n\treturn %s;\n}\n\n" % body
        every = {**{4: "r1", 6: "r2"}, **(every or {})}
        state = {n: replayed.Known(frozenset({"r1", "r2"}), True, frozenset(every.get(n, "r1 r2").split())) for n in range(1, 10)}
        lines = replayed.carry("a.cpp", old, helper + edit(new), state)[1]
        return {l.text: " ".join(sorted(l.runs)) for l in lines}[line or "return %s;" % body]

    def test_condition_with_other_names(self):
        self.assertEqual(self.renamed(), "r1 r2")
        # one of the two conditions was evaluated by no run, or not to its end
        self.assertEqual(self.renamed(every={6: ""}), "")
        # another order, another comparison, the two ends mixed up: the last looks the same without the objects
        self.assertEqual(self.renamed(body="f < hi && f > lo"), "")
        self.assertEqual(self.renamed(body="f >= lo && f < hi"), "")
        self.assertEqual(self.renamed("In(%s, b.hi.%s, b.lo.%s)"), "")
        # a caller that had no such condition, one more call than there were conditions, a call in a loop
        g = lambda t: t + "\nint\ng(Box &b, float x)\n{\n\treturn In(x, b.lo.x, b.hi.x);\n}\n"  # noqa: E731
        self.assertEqual(self.renamed(edit=g), "r1 r2")  # the first function still calls it
        self.assertEqual(self.renamed(edit=g, line="return In(x, b.lo.x, b.hi.x);"), "")
        self.assertEqual(self.renamed(edit=lambda t: t.replace("\treturn 0;", "\tif(In(x, b.lo.x, b.hi.x))\n\t\tthree();\n\treturn 0;")), "")
        self.assertEqual(self.renamed(edit=lambda t: t.replace("\treturn 0;", "\twhile(In(x, b.lo.x, b.hi.x))\n\t\tthree();\n\treturn 0;")), "")
        # an argument that is a call, or is read now before the condition in front of it
        import replayed
        helper = replayed.splits.functions("static bool\nIs(P *p, int n)\n{\n\treturn p && n > 1;\n}\n")[0]
        tree = replayed.Parser(helper.text, 1).body()
        self.assertIsNone(replayed.with_arguments(helper, tree, "if(Is(p, p->n))"))
        self.assertIsNone(replayed.with_arguments(helper, tree, "if(Is(p, next()))"))
        self.assertEqual(replayed.with_arguments(helper, tree, "if(Is(q, n))"), "if((q && n > 1))")

    def test_part_of_a_condition(self):
        from replayed import condition, part_of
        self.assertEqual(condition("return (veh->a  > 1 ||\n\t this->b );"), condition("if( a > 1 || b )"))
        self.assertEqual(condition("x = y;") + condition("return a ? b || c : d;") + condition("for(;a && b;)"), "")
        for part, whole, yes in (("b||c", "a&&(b||c)", 1), ("b||c", "a&&b||c", 0), ("b&&c", "a||b&&c", 1), ("b||c", "a||b||c", 1),
                                 ("a||b", "!(a||b)", 1), ("a||b", "f(a||b)", 0), ("a||b", "xa||b", 0), ("a||b", "a||b&&c", 0), ("a||b", "a||b.c", 0)):
            self.assertEqual(bool(part_of(part, whole)), bool(yes), (part, whole))

    def test_end_of_a_long_condition(self):
        """The helper holds the end of it: its own lines count, not the first one's."""
        old = self.COND.replace("if(c->a > 1 || c->b){", "if(c->x &&\n\t   (c->a > 1 || c->b) &&\n\t   c->y){")
        new = self.NAMED.replace("if(h(c))", "if(c->x &&\n\t   h(c) &&\n\t   c->y)")
        got = self.named({}, new, old, {6: "r1", 7: "", 8: ""})
        self.assertEqual((got["return c->a > 1 || c->b;"], got["h(c) &&"]), ("r1", "r1"))
        got = self.named({}, new, old, {6: "", 7: "", 8: ""})  # no run gets past the first line
        self.assertEqual((got["return c->a > 1 || c->b;"], got["h(c) &&"], got["static bool"]), ("", "", ""))
        # not the condition it was: nothing follows for the helper
        got = self.named({}, new.replace("c->x &&", "c->z &&"), old, {6: "r1", 7: "", 8: ""})
        self.assertEqual(got["return c->a > 1 || c->b;"], "")

    def test_this_becomes_a_parameter(self):
        old = "void\nCCar::f(CPed *p)\n{\n\tone();\n\tif(p->car == this || m_health < 1 && IsMine(this)){\n\t\ttwo();\n\t}\n}\n"
        new = ("static bool\nh(CCar *car, CPed *p)\n{\n\treturn p->car == car || car->m_health < 1 && IsMine(car);\n}\n\n" + old).replace(
            "if(p->car == this || m_health < 1 && IsMine(this))", "if(h(this, p))")
        line = "return p->car == car || car->m_health < 1 && IsMine(car);"
        self.assertEqual(self.named({5: "r1"}, new, old)[line], "r1")
        self.assertEqual(self.named({5: ""}, new, old)[line], "")
        # another object is no `this`, nor is a parameter that is changed or hidden
        self.assertEqual(self.named({5: "r1"}, new.replace("h(this, p)", "h(p->car, p)"), old)[line], "")
        self.assertEqual(self.named({5: "r1"}, new.replace("\treturn", "\tcar = other();\n\treturn"), old)[line], "")
        self.assertEqual(self.named({5: "r1"}, new.replace("\treturn", "\tCCar *car = other();\n\treturn"), old)[line], "")
        # one of two calls gives something else
        self.assertEqual(self.named({5: "r1"}, new.replace("two();", "two(h(other, p));"), old)[line], "")

    def test_brackets_that_matter(self):
        from replayed import canon
        self.assertEqual(canon("((a||(b||c))&&(d==1))"), "(a||b||c)&&d==1")
        self.assertEqual(canon("(a&&b)||c"), "a&&b||c")
        self.assertEqual(canon("!((a)||(b&&(c)))"), "!(a||b&&c)")

    def test_switched_off_and_unreadable_code(self):
        new = self.OLD.replace("\t\ttwo(a);\n", "#ifdef X\n\t\ttwo(a, 1);\n#endif\n")
        self.assertEqual(self.go(new)["two(a, 1);"], "")

    def test_parser(self):
        import replayed
        tree = replayed.Parser("void\nf(void)\n{\n\tdo x(); while(a);\n\tswitch(b){\n\tcase A::B: y(); break;\n\tdefault: z();\n\t}\n"
                               "\tfor(;;) if(c) continue; else return;\n\tint t[] = { 1, 2 };\n}", 1).body()
        self.assertEqual([p.kind for p in tree.parts], ["loop", "switch", "loop", "simple"])
        self.assertEqual([p.leaves() for p in tree.parts], [False, False, True, False])
        with self.assertRaises(replayed.Unreadable):
            replayed.Parser("void\nf(void)\n{\n\tif x;\n}", 1).body()


class NewDeclaration(unittest.TestCase):
    """A split may add a line that only declares a function of the original."""
    HEAD, VARS = '#include "x.h"\n\n', "int nLast = 0;\nstatic CVector vecAt(1.0f, 0.0f, 0.0f);\n\n"
    LOAD = "RwTexture *\nLoad(const char *name, int n)\n{\n\treturn Read(name, n);\n}\n\n"
    EARLY, USER = "void\nEarly(void)\n{\n\tnLast = 2;\n}\n\n", "void\nCMap::Start(void)\n{\n\tLoad(\"a\", 1);\n}\n"
    OLD = HEAD + VARS + EARLY + "#ifdef X\n" + LOAD + "#endif\n" + USER
    LINE = "#ifdef X\nRwTexture *Load(const char *name, int n);\n#endif\n"
    STAYS, MOVED = HEAD + VARS + EARLY + "#ifdef X\n" + LOAD + "#endif\n", HEAD + LINE + "\n" + USER

    def setUp(self):
        on = mock.patch.object(splits, "NEW_LINES", True)
        on.start()
        self.addCleanup(on.stop)

    def test_it_can_be_off(self):
        with mock.patch.object(splits, "NEW_LINES", False):
            self.assertIn("a line outside the functions is new", self.ask())

    def test_a_line_under_another_if(self):
        """A variable, a type or a declaration keeps its #if conditions, also in the file it stays in."""
        for line in ("int nLast = 0;", "static CVector vecAt(1.0f, 0.0f, 0.0f);"):
            self.assertIn(line, self.STAYS)
            self.assertIn("is inside other #if conditions: ifdef FIX_BUGS, was none", self.ask(stays=self.STAYS.replace(line, "#ifdef FIX_BUGS\n%s\n#endif" % line)))
        old = self.OLD.replace("int nLast = 0;", "#ifdef Y\nint nLast = 0;\n#endif")
        self.assertIn("is inside other #if conditions: none, was ifdef Y", self.ask(old=old))

    def ask(self, stays=STAYS, moved=MOVED, old=OLD, elsewhere=None):
        with mock.patch.object(splits, "grep", lambda *a: elsewhere or {}), mock.patch.object(splits, "vendor_words", lambda n: {}), \
                mock.patch.object(splits.name_is_taken, "__defaults__", (None, lambda *a: elsewhere or {}, lambda n: {})):
            return splits.split_problem("src/core/Map.cpp", old, stays, {"src/core/MapStart.cpp": moved})

    def test_a_right_one(self):
        self.assertIsNone(self.ask())
        self.assertEqual(["Load"], splits.DECLARED)
        back = self.HEAD + self.VARS + self.LINE + self.EARLY + self.USER  # the caller stays, the function moves
        self.assertIsNone(self.ask(back, self.HEAD + "#ifdef X\n" + self.LOAD + "#endif\n"))
        self.assertIsNone(self.ask(self.STAYS.replace(self.EARLY, "") + self.USER, self.HEAD + "extern int nLast;\n" + self.EARLY))
        self.assertEqual([], splits.DECLARED)  # an ordinary split

    def test_planted_faults_in_the_line(self):
        for name, wrong in (("a wrong type of an argument", self.LINE.replace("int n", "short n")), ("another result", self.LINE.replace("RwTexture *", "void *")),
                            ("no const", self.LINE.replace("const ", "")), ("a reference", self.LINE.replace("int n", "int &n")),
                            ("one argument less", self.LINE.replace(", int n", "")), ("a default argument", self.LINE.replace("int n", "int n = 1")),
                            ("under no #if", "RwTexture *Load(const char *name, int n);\n"), ("under another #if", self.LINE.replace("ifdef X", "ifndef X")),
                            ("twice", self.LINE + self.LINE), ("static", self.LINE.replace("RwTexture", "static RwTexture")),
                            ("of no function", self.LINE.replace("Load", "Lode")), ("a variable", "int nNew;\n"), ("another overload", self.LINE + "void Load(float f);\n")):
            self.assertTrue(self.ask(moved=self.MOVED.replace(self.LINE, wrong)), name)

    def test_planted_faults_around_it(self):
        whole = "#ifdef X\n" + self.LOAD + "#endif\n"
        for name, given in (("a second definition", dict(moved=self.MOVED + whole)), ("no definition", dict(stays=self.STAYS.replace(whole, ""))),
                            ("another definition", dict(stays=self.STAYS.replace("Read(name, n)", "Read(name, 0)"))),
                            ("nothing uses it", dict(stays=self.STAYS + self.USER, moved=self.HEAD + self.LINE)),
                            ("declared below its use", dict(moved=self.HEAD + self.USER + self.LINE)),
                            ("a variable moves", dict(stays=self.STAYS.replace("int nLast = 0;\n", ""), moved=self.MOVED.replace(self.LINE, "int nLast = 0;\n" + self.LINE))),
                            ("a variable is set up in another file", dict(stays=self.STAYS.replace("static CVector vecAt(1.0f, 0.0f, 0.0f);\n", ""),
                                                                         moved=self.MOVED.replace(self.LINE, "static CVector vecAt(1.0f, 0.0f, 0.0f);\n" + self.LINE))),
                            ("another function has the name", dict(elsewhere={"src/core/Pad.cpp": "void\nLoad(float f)\n{\n}\n"})),
                            ("a header declares it", dict(elsewhere={"src/core/Pad.h": "void Load(float f);\n"}))):
            self.assertTrue(self.ask(**given), name)
        static = lambda t: t.replace("RwTexture *\nLoad", "static RwTexture *\nLoad")  # noqa: E731
        self.assertTrue(self.ask(static(self.STAYS), old=static(self.OLD)), "a static function")
        above = self.OLD.replace(self.USER, "").replace(self.EARLY, self.EARLY + self.USER)  # there, Load was the one of a header
        self.assertIn("stands above Load", self.ask(old=above) or "")

    def test_its_code_is_always_compared(self):
        import step
        with mock.patch.object(splits, "DECLARED", ["Load"]), mock.patch.object(step.guard, "git", return_value=None):
            self.assertIn("Load is declared", step.splits_untested(["src/core/MapStart.cpp"]))
        for names in (["Load"], []):
            with mock.patch.object(splits, "DECLARED", names), mock.patch.object(splits, "recheck", return_value=None), \
                    mock.patch.object(splits.guard, "git", return_value="src/core/MapStart.cpp\n"):
                self.assertEqual(bool(names), bool(splits.new_header("x")))


class UnplayedSplits(unittest.TestCase):
    """A split counts as played when a tip that passed, or the main branch, contains its commit."""
    LOG = "date,lane,base,tip,commits,runs,result\nd,win,b,good,1,157,PASS\nd,win,b,bad,1,157,FAIL; first bad x\nd,win,b,elsewhere,1,157,PASS\n"

    def go(self, inside, files=("src/b.cpp",), made="split"):
        """`inside`: the tips that contain the commit of each new file."""
        import gate

        def git(*a):
            if a[0] == "show":
                return self.LOG
            if a[0] == "rev-parse":
                return None if "elsewhere" in a[-1] else "x"
            if a[0] == "log":
                return made and "%s-%s\n" % (made, a[-1])
            return "" if a[3] in inside.get(a[2].split("-", 1)[1], ()) else None
        rows = {"src/b.cpp": {"original": "src/a.cpp"}, "src/c.cpp": {"original": "src/b.cpp"}}
        here = lambda names: [n for n in names if "elsewhere" not in n]  # noqa: E731
        with mock.patch.object(gate.guard, "git", git), mock.patch.object(gate, "here", here), mock.patch.object(splits, "load", lambda *a: rows), \
                mock.patch.object(gate.machine, "REPO", "no such folder"):
            return [p.split(":")[0] for p in gate.unplayed_splits(files)]

    def test_unplayed_splits(self):
        import gate
        self.assertEqual(self.go({}), ["src/b.cpp"])
        for tip in ("good", gate.MAIN):
            self.assertEqual(self.go({"src/b.cpp": [tip]}), [])
        for tip in ("bad", "elsewhere"):  # planted: a round that failed, a commit that is not here
            self.assertEqual(self.go({"src/b.cpp": [tip]}), ["src/b.cpp"])
        self.assertEqual(self.go({}, ("src/a.cpp",)), [])  # never split
        self.assertEqual(self.go({"src/c.cpp": ["good"]}, ("src/c.cpp",)), ["src/b.cpp"])  # the split it came from counts too
        self.assertEqual(self.go({"src/b.cpp": ["good"]}, ("src/c.cpp",)), ["src/c.cpp"])
        self.assertEqual(self.go({"src/b.cpp": ["good"]}, made=""), ["src/b.cpp"])  # not committed yet


class Step(unittest.TestCase):
    """step.py from outside, with every tool it calls replaced."""
    def setUp(self):  # these cases ask for proof, whatever the switch says; NotProven turns it on where it wants to
        import unproven
        off = mock.patch.object(unproven, "SWITCH", False)
        off.start()
        self.addCleanup(off.stop)

    def go(self, verdict, reason="", recipe="G", windows=True, here=True, random=(), args=(), untested=None, lines=("a line",), few="", unready=(), lost=0, texts=("x", "y"), other=(), unplayed=(), switched=((), 2, ()), calls=((), ())):
        import step
        f = "src/a.cpp"
        same = mock.MagicMock(side_effect=step.identical.Refused(reason) if reason else None, return_value="")
        with mock.patch.multiple(step, check_scope=lambda *a: None, Scorer=mock.MagicMock(), fmt=str, callorder=mock.Mock(problems=lambda *a: calls)), \
                mock.patch.multiple(step.guard, changed_files=lambda: [f], check=lambda *a, **k: (True, []),
                                    before_after=lambda *a: texts, git=lambda *a: ""), \
                mock.patch.multiple(step.ready, blocked=lambda f: [], unready=lambda f: list(unready)), \
                mock.patch.multiple(step.machine, WINDOWS=windows, REPLAYS_HERE=windows and here, build=lambda **k: (True, [], [])), \
                mock.patch.object(step.series, "problem", lambda *a, **k: None), \
                mock.patch.object(step.replayed, "check", lambda f: (list(lines), [], [step.replayed.Line(f, 1, "A::B", {"s1_seed1"}, "", "x")])), \
                mock.patch.object(step.replayed, "few_noticed", lambda *a: few), \
                mock.patch.object(step.splits, "check_split", lambda f: (None, "moved")), \
                mock.patch.object(step, "splits_untested", lambda f: untested), \
                mock.patch.multiple(step.reach, lines=lambda f: [], limits=lambda f: []), \
                mock.patch.object(step.order, "in_change", lambda *a: list(random)), mock.patch.object(step.drawn, "problems", lambda *a: list(other)), \
                mock.patch.object(step.copies, "in_files", lambda f: [(f[0], step.copies.Lost("A::B", 3, "Step", "n", "n"))] * lost), \
                mock.patch.object(step.tested, "check", lambda f: (verdict, 0, 3, [(f, 1, 0, 3)])), \
                mock.patch.multiple(step.identical, Compiler=mock.MagicMock(), log=mock.MagicMock(), prune=lambda: None,
                                    check=same), \
                mock.patch.object(step.gate, "unplayed_splits", lambda f: list(unplayed)), \
                mock.patch.object(step.everyswitch, "of_step", mock.MagicMock(side_effect=switched if isinstance(switched, Exception) else None, return_value=switched)), \
                mock.patch.object(step.gate, "step", return_value=("PASS", "PASS", [])) as replay, \
                mock.patch.object(sys, "argv", ["step.py", "--recipe", recipe, "--function", "A::B"] + list(args)):
            step.Scorer.return_value.before_after.return_value = (5.0, 6.0)
            with mock.patch("builtins.print") as out:
                code = step.main()
            self.said = " ".join(str(c[0][0]) for c in out.call_args_list if c[0])
            return code, same.called, replay.called

    def test_order_of_calls(self):
        """Another order in the played build: no commit, unless the compiled code is the same."""
        swapped, read = (["a.cpp F, line 3"], []), ([], ["a.cpp F, line 3"])
        for recipe in ("G", "S"):
            self.assertEqual(self.go("ok", "it differs", recipe=recipe, calls=swapped)[0], 1)
            self.assertIn("another order than before", self.said)
            self.assertEqual(self.go("ok", "it differs", recipe=recipe, calls=read)[0], 0)
            self.assertIn("READ IT YOURSELF: a.cpp F, line 3", self.said)
        self.assertEqual(self.go("ok", calls=swapped)[0], 0, "identical code")
        self.assertEqual(self.go("ok", "it differs", windows=False, calls=swapped)[0], 0, "gate.py asks later")

    def test_random_numbers_the_games_are_no_judge_of(self):
        """Several random numbers in one expression: the compiled code shows the old order, or there is no commit."""
        two = dict(random=[("x", 1, 2, "x")])
        for recipe in ("E", "D", "G", "A"):
            for kw in ({}, dict(args=["--defer-replay"]), dict(here=False)):
                self.assertEqual(self.go("ok", "it differs", recipe=recipe, other=["another order"], **two, **kw)[0], 1)
                self.assertIn("does not show the old order", self.said)
                self.assertIn("another order", self.said)
                self.assertEqual(self.go("ok", "it differs", recipe=recipe, **two, **kw)[0], 0)
        self.assertEqual(self.go("ok", other=["another order"], **two)[0], 0, "identical code")
        self.assertEqual(self.go("ok", "it differs", recipe="S", other=["another order"], **two)[0], 0, "callorder.py compares a split")
        self.assertEqual(self.go("ok", "it differs", windows=False, **two)[0], 1)
        self.assertIn("only a Windows computer sees their order", self.said)

    def test_other_switches(self):
        """A file that no longer compiles with a switch turned over: no commit, not even with identical code."""
        import step
        odd = lambda before: ([("OFF_FIX_BUGS", "src/a.cpp", before, [(7, "C2065: 'itsLow'")])], 2, [])  # noqa: E731
        self.assertEqual(self.go("ok", switched=odd(True)), (1, False, False))
        self.assertIn("line 7: C2065: 'itsLow'", self.said)
        self.go("ok", switched=odd(False))
        self.assertIn("READ IT YOURSELF: a.cpp did not compile", self.said)
        self.go("ok", switched=([], 1, ["ODD"]))
        self.assertIn("NOT turned over, config.h does not decide them: ODD", self.said)
        for e in (step.identical.Refused("config.h changed"), RuntimeError("config.h does not compile as it is")):
            self.assertEqual(self.go("ok", switched=e), (1, False, False))
        self.assertNotIn("each switch", (self.go("ok", windows=False, switched=RuntimeError("not on a Mac")), self.said)[1])

    def test_surviving_mutants_need_identical_code(self):
        self.assertEqual(self.go("FAIL"), (0, True, False))
        self.assertEqual(self.go("FAIL", "A::B differs"), (1, True, False))

    def test_replayed_lines(self):
        import replayed
        why = [("src/a.cpp", "A::B", "not in ready-functions.csv")]
        for kw in (dict(verdict="no mutants", unready=why), dict(verdict="FAIL")):
            verdict = kw.pop("verdict")
            # identical code is tried first; then runs have to execute every line
            self.assertEqual(self.go(verdict, "it differs", **kw), (1, True, False))
            self.assertEqual(self.go(verdict, "it differs", lines=(), **kw), (0, True, True))
            self.assertIn("all executed by some of 1 runs", self.said)
            self.assertEqual(self.go(verdict, lines=(), **kw), (0, True, False))
            self.assertEqual(self.go(verdict, "it differs", lines=(), here=False, **kw), (0, True, False))
            self.assertIn("pending, sensitive (replayed lines)", self.said)
            # a file whose split has not been played: only identical code will do
            self.assertEqual(self.go(verdict, "it differs", lines=(), unplayed=["src/a.cpp: split off"], **kw), (1, True, False))
            self.assertIn("split off", self.said)
            self.assertEqual(self.go(verdict, lines=(), unplayed=["src/a.cpp: split off"], **kw), (0, True, False))
            # several random calls in one expression: the machine code has to show the same order
            two = dict(lines=(), random=[("x", 1, 2, "x")])
            self.assertEqual(self.go(verdict, "it differs", other=["another order"], **two, **kw), (1, True, False))
            self.assertIn("another order", self.said)
            self.assertEqual(self.go(verdict, "it differs", **two, **kw), (0, True, True))
            self.assertEqual(self.go(verdict, "it differs", lines=("a line",), random=two["random"], **kw), (1, True, False))
            self.assertEqual(self.go(verdict, lines=(), windows=False, **kw), (0, False, False))  # a Mac needs no compiler for it
            self.assertIn("pending, sensitive (replayed lines)", self.said)
            self.go(verdict, "it differs", lines=(), few="4 of 24 faults noticed in A::B", here=False, **kw)
            self.assertIn("WARNING: 4 of 24", self.said)
            self.assertIn("sensitive (replayed lines, 4 of 24 faults noticed in A::B)", self.said)
            with mock.patch.object(replayed, "SWITCH", False):
                self.assertEqual(self.go(verdict, "it differs", lines=(), **kw), (1, True, False))
        self.assertEqual(self.go("no mutants", recipe="A", unready=[("src/a.cpp", "C::D", "x")], lines=()), (0, False, True))
        self.assertEqual(self.go("no mutants", recipe="A", unready=[("src/a.cpp", "C::D", "x")]), (1, False, False))

    def test_a_whole_case(self):
        """Recipe C: identical code, replayed lines, or the same code with the function put back. Then a replay."""
        import step
        refused = step.identical.Refused
        kw = dict(recipe="C", verdict="ok", here=False)

        def go(case="ok", back="F put back, with /Ob1", others="no not the same code", **more):
            answer = lambda what: mock.MagicMock(side_effect=refused(what[3:]) if what.startswith("no ") else None, return_value=what)  # noqa: E731
            with mock.patch.object(step.cases, "check", mock.MagicMock(side_effect=step.cases.Refused("other words") if not case else None, return_value=case)), \
                    mock.patch.object(step.putback, "of_working_tree", lambda f: "copy"), mock.patch.object(step.putback, "without_names", answer(others)), \
                    mock.patch.object(step.putback, "on_both_sides", answer(others)), mock.patch.object(step.putback, "check", answer(back)) as asked:
                return self.go(**dict(kw, **more))[0], asked.called
        self.assertEqual(go(case=""), (1, False))
        self.assertEqual(go(), (0, False))  # identical code
        self.assertEqual(go(reason="it differs", lines=()), (0, False))  # replayed lines, also in a function that is ready
        self.assertIn("pending, sensitive (replayed lines)", self.said)
        self.assertEqual(go(reason="it differs"), (0, True))
        self.assertIn("pending, sensitive (recipe C)", self.said)
        self.assertEqual(go(reason="it differs", back="no not the same code"), (1, True))
        self.assertEqual(go(reason="it differs", random=[("x", 1, 2, "x")], other=["another order"]), (1, False))
        # Recipe E only where neither a run nor a test vouches for the step, and with its other rules
        kw = dict(recipe="E", verdict="ok", here=False, reason="it differs", unready=[("src/a.cpp", "A::B", "x")])
        with mock.patch.object(step.putback, "problems", lambda f, recipe: []):
            self.assertEqual(go(), (0, True))
            self.assertIn("pending, sensitive (put back)", self.said)
            self.assertEqual(go(lines=()), (0, False))
            self.assertEqual(go(unready=()), (0, False))
            self.assertEqual(go(back="no not the same code"), (1, True))
            self.assertEqual(go(random=[("x", 1, 2, "x")], other=["another order"]), (1, False))
            self.assertEqual(go(recipe="P"), (0, True))
            for recipe in "GMAD":
                self.assertEqual(go(recipe=recipe), (1, False), recipe)
            # the two last questions: an assert's text, and the helpers put back on both sides
            for recipe, code in (("D", 0), ("E", 0), ("G", 1), ("M", 1), ("A", 1)):
                self.assertEqual(go(recipe=recipe, back="no not the same code", others="all put back")[0], code, recipe)
            self.assertEqual(go(recipe="D", others="all put back", random=[("x", 1, 2, "x")], other=["another order"])[0], 1)
        with mock.patch.object(step.putback, "problems", lambda f, recipe: ["reads an unset variable"]):
            self.assertEqual(go(), (1, False))
        with mock.patch.object(step.putback, "problems", lambda f, recipe: ["stands at 2 places"] if recipe == "P" else []):
            self.assertEqual(go(recipe="P"), (1, False))
            self.assertEqual(go(), (0, True))

    def test_commit_of_replayed_lines_on_a_mac(self):
        """No compiler, so no log of a comparison to commit with it."""
        import step
        why = [("src/a.cpp", "A::B", "not in ready-functions.csv")]
        with mock.patch.object(step.subprocess, "run") as run, mock.patch.object(step.gate, "pending", lambda *a: []):
            self.assertEqual(self.go("no mutants", unready=why, lines=(), windows=False, args=["--commit"]), (0, False, False))
            (add, commit) = [c[0][0] for c in run.call_args_list if c[0][0][0] == "git"]
            self.assertEqual(add[:4], ["git", "add", "--", "src/a.cpp"])
            self.assertNotIn(None, add)
            self.assertIn("Evidence: replayed lines", commit[-1])
            self.assertIn("Replay: pending, sensitive (replayed lines)", commit[-1])

    def test_pending_without_the_compiler(self):
        self.assertEqual(self.go("FAIL", windows=False), (0, False, False))
        self.assertEqual(self.go("FAIL", windows=False, lost=1), (1, False, False))
        self.assertEqual(self.go("ok", "it differs", lost=1), (1, True, False))
        self.assertEqual(self.go("ok", windows=False, lost=1), (1, False, False))
        self.assertEqual(self.go("FAIL", lost=1), (0, True, False))  # identical code: it is not read
        # the order of random numbers changed in a step that waited for the comparison, and others built on it
        self.assertEqual(self.go("FAIL", windows=False, random=[("x", 1, 3, "x")]), (1, False, False))

    def test_killed_mutants_need_a_replay(self):
        self.assertEqual(self.go("ok", "it differs"), (0, True, True))
        self.assertEqual(self.go("ok", "it differs", here=False), (0, True, False))
        self.assertIn("pending", self.said)

    def test_identical_code_of_a_ready_function_needs_none(self):
        import step
        for here in (True, False):
            self.assertEqual(self.go("ok", here=here), (0, True, False))
            self.assertIn("with the batch, identical code", self.said)
            self.assertNotIn("pending", self.said)
        self.assertEqual(self.go("ok", windows=False), (0, False, False))
        self.assertIn("pending", self.said)
        with mock.patch.object(step.subprocess, "run") as run:
            self.go("ok", here=False, args=["--commit"])
            commit = [c[0][0] for c in run.call_args_list if c[0][0][:2] == ["git", "commit"]][0]
            self.assertIn("Replay: with the batch, identical code", commit[-1])
            self.assertIn("Evidence: ", commit[-1])

    def test_sensitive_steps_wait_where_no_replay_runs(self):
        for kw, why in ((dict(recipe="S"), "split"), (dict(recipe="A"), "recipe A"), (dict(recipe="M"), "recipe M"),
                        (dict(random=[("x", 1, 2, "x")]), "random numbers")):
            compared = why == "random numbers"
            self.assertEqual(self.go("ok", "it differs", here=False, **kw), (0, compared, False))
            self.assertIn("pending, sensitive (%s)" % why, self.said)
            # the computer that replays does it at once, whatever the options say
            self.assertEqual(self.go("ok", "it differs", args=["--defer-replay"], **kw), (0, compared, True))
        self.assertEqual(self.go("ok", "it differs", here=False), (0, True, False))
        self.assertNotIn("sensitive", self.said)

    def test_untested_split_needs_the_compiler_too(self):
        self.assertEqual(self.go("ok", recipe="S", untested="no score"), (0, True, True))
        self.assertEqual(self.go("ok", "f is gone", recipe="S", untested="no score"), (1, True, False))
        self.assertEqual(self.go("ok", recipe="S", untested="no score", windows=False), (0, False, False))
        self.assertIn("pending: a Windows computer", self.said)

    def test_never_compiled_code_needs_identical_code(self):
        import step
        block = step.dead.APPROVED[0]
        with mock.patch.object(step.dead, "check", mock.MagicMock(side_effect=step.dead.Refused("not on the list"))):
            self.assertEqual(self.go("no mutants", recipe="N"), (1, False, False))
        with mock.patch.object(step.dead, "check", lambda *a, **k: block):
            self.assertEqual(self.go("no mutants", recipe="N"), (0, True, False))
            self.assertEqual(self.go("no mutants", "it differs", recipe="N", lines=()), (1, True, False))  # no replay instead
            self.assertEqual(self.go("no mutants", recipe="N", windows=False, lines=()), (0, False, False))
            self.assertIn("pending: a Windows computer", self.said)
            with mock.patch.object(step.subprocess, "run") as run:
                self.go("no mutants", recipe="N", args=["--commit"])
                commit = [c[0][0] for c in run.call_args_list if c[0][0][:2] == ["git", "commit"]][0]
                self.assertIn("Approval: the owner, " + block.approved, commit[-1])

    def test_a_file_the_played_build_leaves_empty(self):
        import replayed
        with mock.patch.object(replayed, "show", lambda c, f: "int a;\n"), mock.patch.object(splits, "text_of", lambda f, tip=None: "int b;\n"):
            self.assertEqual(replayed.check(["src/audio/sampman_miles.cpp"])[0], ["src/audio/sampman_miles.cpp is empty in the played build: only identical code counts"])

    def test_a_goto_that_becomes_a_return(self):
        """It needs identical code, however good the tests of the function are."""
        import replayed
        old = "void\nf(int a)\n{\n\tif(a){\n\t\tif(a > 1) goto done;\n\t\tone();\n\t}\ndone:\n\ttwo();\n}\n"
        new = "static void\ng(int a)\n{\n\tif(a > 1) return;\n\tone();\n}\n\nvoid\nf(int a)\n{\n\tif(a)\n\t\tg(a);\n\ttwo();\n}\n"
        self.assertEqual(replayed.fewer_gotos(old, new), "goto done")
        self.assertEqual(replayed.fewer_gotos(old, old.replace("one", "three") + "// goto x\n"), "")
        self.assertEqual(replayed.fewer_gotos(old + "// goto x\n", old), "")
        self.assertEqual(self.go("ok", "it differs", texts=(old, old)), (0, True, True))
        self.assertEqual(self.go("ok", "it differs", texts=(old, new)), (1, True, False))
        self.assertEqual(self.go("ok", texts=(old, new)), (0, True, False))
        self.assertEqual(self.go("ok", texts=(old, new), windows=False), (0, False, False))
        self.assertIn("pending: a Windows computer", self.said)
        with mock.patch.object(replayed, "show", lambda c, f: old), mock.patch.object(replayed.splits, "text_of", lambda f, c: new), \
                mock.patch.object(replayed, "state", lambda f, c: {n: replayed.Known(frozenset({"r1"}), True, frozenset({"r1"})) for n in range(1, 11)}), \
                mock.patch.object(replayed, "folders", lambda *a: lambda: None), mock.patch.object(replayed, "used_elsewhere", lambda *a: False):
            self.assertIn("src/a.cpp: `goto done` became something else, so it needs identical code", replayed.check(["src/a.cpp"])[0])

    def test_split_stays_refused(self):
        self.assertEqual(self.go("FAIL", recipe="S"), (1, False, False))


class Dead(unittest.TestCase):
    """Recipe N: only approved lines that no build setting compiles may go."""
    TEXT = ("#ifndef PS2\n#define TIDY // f\nvoid\ng()\n{\n#ifndef TIDY\n\tzero();\n#endif\n}\n\nvoid\nf(int a)\n{\n#ifndef TIDY\n\tone(a);\n"
            "#else\n\ttwo(a);\n#endif\n#ifdef PC\n\tthree(a);\n#endif\n}\n#if 0 // old\nvoid\nh()\n{\n\tfour();\n}\n#endif\n#endif\n")

    def go(self, old, new, macro="TIDY", text=None, count=1, before=None):
        import dead
        self.assertEqual((before or self.TEXT).count(old), count)
        try:
            dead.compare(before or self.TEXT, (before or self.TEXT).replace(old, new), dead.Block("f" if macro else "h", "a.cpp", macro, text, "x"))
        except dead.Refused as e:
            return str(e)
        return ""

    IF = "#ifndef TIDY\n\tone(a);\n#else\n\ttwo(a);\n#endif\n"
    OLD = "#if 0 // old\nvoid\nh()\n{\n\tfour();\n}\n#endif\n"

    def test_dead_lines(self):
        self.assertEqual(self.go(self.IF, "\ttwo(a);\n"), "")
        self.assertEqual(self.go(self.IF, "#ifdef TIDY\n\ttwo(a);\n#endif\n"), "")
        self.assertEqual(self.go(self.OLD, "", None, "h()"), "")
        import dead
        lines = dead.reader(dead.Block("f", "a.cpp", "TIDY", None, "x"))("a.cpp", self.TEXT).split("\n")
        self.assertEqual((len(lines), lines[14], lines[16]), (self.TEXT.count("\n") + 1, "", "\ttwo(a);"))

    def test_everything_else(self):
        self.assertIn("line 17 is compiled", self.go(self.IF, ""))  # the compiled half too
        self.assertIn("is compiled", self.go("#ifdef PC\n\tthree(a);\n#endif\n", ""))  # another setting compiles it
        self.assertIn("outside f", self.go("#ifndef TIDY\n\tzero();\n#endif\n", ""))
        self.assertIn("a new line", self.go("\tone(a);\n", "\tfive(a);\n"))
        self.assertIn("nothing is deleted", self.go("a", "a", count=self.TEXT.count("a")))
        self.assertTrue(self.go(self.OLD, "", None, "k()"))  # another #if 0 than the approved one
        self.assertTrue(self.go("#define TIDY // f\n", ""))  # still used
        self.assertIn("may not be defined", self.go(self.IF, "\ttwo(a);\n", before="#ifdef X\n#define TIDY\n#endif\n" + self.TEXT.replace("#define TIDY // f\n", "")))
        self.assertIn("more than a test", self.go("three", "x", before=self.TEXT.replace("#ifdef PC", "#if defined(PC) || defined(TIDY)")))

    def test_list(self):
        import dead
        texts = {"HEAD": self.TEXT, "tip": self.TEXT.replace(self.IF, "\ttwo(a);\n")}
        found = {}

        def git(*a):
            return texts[a[1].split(":")[0]] if a[0] == "show" else found.get(a[-3] if "include" not in " ".join(a) else "include", None)
        with mock.patch.object(dead.guard, "git", git), mock.patch.object(dead.splits, "root", lambda f, tip=None: "old.cpp"):
            with self.assertRaisesRegex(dead.Refused, "on the list"):
                dead.check(["a.cpp"], tip="tip")
            with mock.patch.object(dead, "APPROVED", (dead.Block("f", "old.cpp", "TIDY", None, "x"),)):
                self.assertEqual(dead.check(["a.cpp"], tip="tip").function, "f")
                with self.assertRaisesRegex(dead.Refused, "one file"):
                    dead.check(["a.cpp", "b.cpp"], tip="tip")
                with mock.patch.object(dead, "elsewhere", mock.MagicMock(side_effect=dead.Refused("TIDY is also in b.h"))):
                    with self.assertRaisesRegex(dead.Refused, "also in b.h"):
                        dead.check(["a.cpp"], tip="tip")


class Calls(unittest.TestCase):
    def test_faults(self):
        sys.path.insert(0, os.path.join(machine.REPO, "tools", "mutation"))
        import calls
        kinds = [calls.kind(p) for p in ("float x", "float y", "uint8 r", "int16 i", "const CVector &v", "bool b = false", "float &t", "float z")]
        self.assertEqual(kinds, ["float", "float", "integer", "integer", "CVector", "bool", "reference to float", "float"])
        make, skip = calls.faults(kinds, ["a", "a", "r", "g", "v", "c", "t", "0.0f"])
        self.assertEqual(make, [("swap", 2, 3), ("not", 5, 5)])
        self.assertEqual([i for i, _ in skip], [0, 4, 6, 7])
        text = "f(a, g(b, c),\n\td)"
        self.assertEqual([text[a:b] for a, b in calls.spans(text, 2)], ["a", "g(b, c)", "d"])

    def test_list_fits_the_source(self):
        import zipfile
        with zipfile.ZipFile(os.path.join(machine.REPO, "tools", "mutation", "plans", "2026-12-23", "calls.zip")) as z:
            for n in [n for n in z.namelist() if n.startswith("mutants_")]:
                for m in json.loads(z.read(n).decode()):
                    data = guard.git("show", tested.SOURCE + ":" + m["file"]).replace("\r\n", "\n").replace("\n", "\r\n").encode()
                    self.assertEqual(data[m["offset"]:m["offset"] + m["length"]].decode(), m["original"])

    def test_a_call_needs_every_fault_noticed(self):
        import callcheck
        line = lambda n, at: reach.Line("src/x.cpp", n, "C::Go", {"r"}, "", "", at)  # noqa: E731
        row = lambda i, s: dict(id=i, status=s, op=i)  # noqa: E731
        res = {("C::F", "src/x.cpp", 10, 12): [row("a", "killed"), row("b", "killed")],
               ("C::F", "src/x.cpp", 20, 20): [row("c", "killed"), row("d", "survived")]}
        ask = lambda found, fine={}: callcheck.allowed("C::F", "src/x.cpp", "C::Go", found, res, fine)  # noqa: E731
        self.assertIsNone(ask([line(1, 10), line(2, 12)]))
        self.assertIn("1 of 2 faults", ask([line(1, 10), line(9, 20)]))
        self.assertIsNone(ask([line(9, 20)], {"d": "both are always 1"}))
        for found in ([line(3, 13)], [line(3, None)], []):
            self.assertTrue(ask(found))


class Lanes(unittest.TestCase):
    """gate.py pending and combine on a small repository of its own, without the game."""
    def setUp(self):
        self.dir = tempfile.mkdtemp(prefix="gta3lanes_")
        self.old = machine.REPO, gate.LOG
        self.git("init", "-q")
        self.git("config", "user.email", "t@example.com")
        self.git("config", "user.name", "t")
        self.write("src/a.cpp", "one\n\n\n\n\ntwo\n")
        self.write("docs/x.md", "x\n")
        self.commit("base")
        self.git("branch", "-M", "shared")

    def tearDown(self):
        machine.REPO, gate.LOG = self.old
        import unset
        unset.compiler.cache_clear()  # it may hold the stand-in of combine(), and the next class gets that one
        shutil.rmtree(self.dir, ignore_errors=True)

    def git(self, *a):
        return subprocess.run(["git"] + list(a), cwd=self.dir, check=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                              universal_newlines=True).stdout.strip()

    def write(self, name, text):
        os.makedirs(os.path.dirname(os.path.join(self.dir, name)), exist_ok=True)
        with open(os.path.join(self.dir, name), "w", newline="\n") as f:
            f.write(text)

    def commit(self, text):
        self.git("add", "-A")
        self.git("commit", "-q", "-m", text)
        return self.git("rev-parse", "HEAD")

    def test_a_step_undone_by_hand(self):
        """A revert that names the commit in short counts if it is the exact reverse, blank lines aside."""
        self.write("src/a.cpp", "one\n\nnew\n\n\ntwo\n")
        step = self.commit("a step")
        old, guard.REPO = guard.REPO, self.dir
        try:
            self.write("src/a.cpp", "one\n\n\n\ntwo\n")
            self.commit("Revert\n\nThis reverts commit %s, except for a blank line." % step[:8])
            self.assertEqual(guard.reverted("shared"), {step})
            self.git("reset", "-q", "--hard", step)
            self.write("src/a.cpp", "one\n\nother\n\n\ntwo\n")
            self.commit("Revert\n\nThis reverts commit %s, nearly." % step[:8])
            self.assertEqual(guard.reverted("shared"), set())
            self.git("commit", "-q", "--allow-empty", "-m", "Revert\n\nThis reverts commit %s." % step)
            self.assertEqual(guard.reverted("shared"), {step})
        finally:
            guard.REPO = old

    def test_a_revert_that_names_the_commit_from_before_a_rebase(self):
        gone = "4a971b975b4728a676cb22a59bea4dc5bfa02476"
        self.write("src/a.cpp", "one\nnew\ntwo\n")
        step = self.commit("refactor(a): simplify f")
        self.write("src/b.cpp", "b\n")
        other = self.commit("refactor(b): simplify g")
        old, guard.REPO = guard.REPO, self.dir
        try:
            for text, title, found in (("one\ntwo\n", "refactor(a): simplify f", {gone, step}), ("one\nthree\ntwo\n", "refactor(a): simplify f", {gone}),
                                       ("one\ntwo\n", "refactor(a): simplify h", {gone})):
                self.git("reset", "-q", "--hard", other)
                self.write("src/a.cpp", text)
                self.commit('Revert "%s"\n\nThis reverts commit %s.' % (title, gone))
                self.assertEqual(guard.reverted("shared"), found, (text, title))
            # done once more after that: the new one stands
            self.git("reset", "-q", "--hard", other)
            self.write("src/a.cpp", "one\ntwo\n")
            self.commit('Revert "refactor(a): simplify f"\n\nThis reverts commit %s.' % gone)
            self.write("src/a.cpp", "one\nnew\ntwo\n")
            again = self.commit("refactor(a): simplify f")
            self.assertEqual(guard.reverted("shared"), {gone, step})
            self.assertNotEqual(again, step)
        finally:
            guard.REPO = old

    def lane(self, name, *versions):
        self.git("checkout", "-q", "-B", name, "shared")
        out = []
        for text in versions:
            self.write("src/a.cpp", text)
            self.write("docs/x.md", name + "\n")
            out.append(self.commit("refactor(a): %s\n\nReplay: pending" % name))
        return out

    def combine(self, *branches, **kw):
        same = mock.MagicMock(return_value=kw.get("differ", []))
        self.compared = same
        tree = os.path.join(self.dir, "wt")
        orders = lambda tip: kw.get("orders", {}).get("master" if tip == gate.MAIN else "merged", [])  # noqa: E731
        self.git("checkout", "-q", "shared")
        played = []

        def run_all(exe, runs, cov, tag, changes):
            text = open(os.path.join(tree, "src", "a.cpp")).read()
            words = os.path.join(tree, "src", "extras", "harness.cpp")
            if kw.get("words") and not (os.path.exists(words) and "new word" in open(words).read()):
                text = "BAD"  # the game does not know a word of these runs
            played.append(list(runs))
            return [(r, "FAIL" if "BAD" in text or "L1" in text and "L2" in text and kw.get("together") else "ok", "") for r in runs]

        def prepare(where, commit):
            if not os.path.exists(where):
                self.git("worktree", "add", "-q", "--detach", where, commit)
            subprocess.run(["git", "checkout", "-q", "--detach", "--force", commit], cwd=where, check=True)
        machine.REPO, gate.LOG = self.dir, os.path.join(self.dir, "docs", "refactoring", "replay-log", "win.csv")
        with mock.patch.multiple(gate, need_replay=lambda: None, without_state=lambda runs: kw.get("without", []), run_all=run_all, by_lines=lambda c, warned=True: kw.get("lines"), without_names=lambda c: None, on_both_sides=lambda c: None, prepare_worktree=prepare), \
                mock.patch.object(gate.covmap, "load", lambda: {"runs": {"s1_seed1": "x", "s2_seed1": "x"}}), \
                mock.patch.object(gate.guard, "git", self.quiet), \
                mock.patch.multiple(gate.callorder, of_commits=lambda cs: [], against_original=lambda tip: (orders(tip), [])), \
                mock.patch.multiple(gate.identical, Compiler=mock.MagicMock(), check_commits=same), \
                mock.patch.object(gate.identical, "message", lambda c: self.git("log", "-1", "--format=%B", c)), \
                mock.patch.object(machine, "build", lambda *a, **k: (True, [], [])), mock.patch("builtins.print"):
            code = gate.combine(list(branches), tree, "shared")
            left = {b: len(gate.pending(b, "shared")) for b in branches}
        return code, left, len(played)

    def quiet(self, *a):
        try:
            return self.git(*a)
        except subprocess.CalledProcessError:
            return None

    def results(self, lane):
        with open(os.path.join(self.dir, "docs", "refactoring", lane + "-results.md")) as f:
            return f.read()

    def test_all_pass_in_one_round(self):
        self.lane("campaign/lap1-01", "L1\n\n\n\n\ntwo\n")
        self.lane("campaign/lap2-01", "one\n\n\n\n\nL2\n")
        self.assertEqual(self.combine("campaign/lap1-01", "campaign/lap2-01"),
                         (0, {"campaign/lap1-01": 0, "campaign/lap2-01": 0}, 1))  # docs conflict, src does not
        self.assertIn("passed", self.results("lap1"))
        tip = self.git("rev-parse", "campaign/lap1-01")
        self.assertRegex(self.results("lap1"), r"newest first\n\n- [-\d: ]+ PASSED: campaign/lap1-01 at %s and campaign/lap2-01 at \w+, merged together .*the merged src/ is tree [0-9a-f]{40}\n" % tip[:10])
        self.assertNotIn(", merged with master", self.results("lap1"))  # that is for a branch played by itself
        self.combine("campaign/lap1-01")
        self.assertRegex(self.results("lap1"), r"newest first\n\n- [-\d: ]+ PASSED: campaign/lap1-01 at %s, merged with master .*, 2 of 2, the merged src/ is tree [0-9a-f]{40}\n" % tip)
        self.assertIn(" and campaign/lap2-01 at ", self.results("lap1"))

    def test_a_round_needs_the_third_files(self):
        self.lane("campaign/lap1-01", "zero\none\ntwo\n")
        with self.assertRaises(RuntimeError) as e:
            self.combine("campaign/lap1-01", without=["s1_seed1"])
        self.assertIn("no state file of the original for 1 runs", str(e.exception))

    def test_calls_in_another_order_than_in_the_original_game(self):
        self.lane("campaign/lap1-01", "one\n")
        code, _, played = self.combine("campaign/lap1-01", orders={"merged": ["a.cpp F, line 3"]})
        self.assertEqual((code, played), (1, 0))
        self.assertIn("NOT READY: campaign/lap1-01", self.results("lap1"))
        same = {"merged": ["a.cpp F, line 3"], "master": ["a.cpp F, line 3"]}  # not the lane's fault
        self.assertEqual(self.combine("campaign/lap1-01", orders=same)[::2], (0, 1))

    def test_a_branch_that_the_shared_one_took_back(self):
        self.git("update-ref", "refs/remotes/origin/master", self.git("rev-parse", "shared"))
        self.lane("campaign/lap1-01", "one\n\n\n\n\nBAD\n")
        self.git("checkout", "-q", "shared")
        self.git("merge", "-q", "--no-ff", "--no-edit", "campaign/lap1-01")
        self.git("revert", "--no-edit", "-m", "1", "HEAD")
        code, _, played = self.combine("campaign/lap1-01")
        self.assertEqual((code, played > 0), (1, True))  # it is played, and the fault in it is seen

    def test_the_merged_code_is_remembered(self):
        self.lane("campaign/lap1-01", "L1\n\n\n\n\ntwo\n")
        self.lane("campaign/lap2-01", "one\n\n\n\n\nL2\n")
        self.combine("campaign/lap1-01", "campaign/lap2-01")
        self.git("checkout", "-q", "--detach", "campaign/lap1-01")
        self.git("merge", "-q", "--no-edit", "-s", "ort", "-X", "ours", "campaign/lap2-01")
        self.assertTrue(gate.tree_passed(self.git("rev-parse", "HEAD:src")))
        self.assertFalse(gate.tree_passed(self.git("rev-parse", "campaign/lap1-01:src")))

    def test_bad_commit_is_found_in_its_lane(self):
        self.lane("campaign/lap1-01", "L1\n\n\n\n\ntwo\n")
        bad = self.lane("campaign/lap2-01", "one\n\n\n\n\nfine\n", "one\n\n\n\n\nBAD\n", "one\n\n\n\n\nBAD 2\n")[1]
        code, left, _ = self.combine("campaign/lap1-01", "campaign/lap2-01")
        self.assertEqual((code, left), (1, {"campaign/lap1-01": 0, "campaign/lap2-01": 2}))  # the one before it passed
        self.assertIn("`%s` | (a): campaign/lap2-01 | replay | failed" % bad, self.results("lap2").replace("refactor", ""))
        self.assertIn(" FAILED: undo %s, 2 runs differ" % bad, self.results("lap2"))
        self.assertIn(" PASSED: campaign/lap2-01 at %s, " % self.git("rev-parse", bad + "^"), self.results("lap2"))
        self.assertNotIn(self.git("rev-parse", "campaign/lap2-01"), self.results("lap2"))
        self.assertIn("PASSED", self.results("lap1"))

    def test_search_with_runs_newer_than_the_lane(self):
        """The commits of the lane do not know the new scenario words: they get them for the search."""
        bad = self.lane("campaign/lap2-01", "one\n\n\n\n\nfine\n", "one\n\n\n\n\nfine too\n", "one\n\n\n\n\nBAD\n", "one\n\n\n\n\nBAD 2\n")[2]
        self.git("checkout", "-q", "shared")
        self.write("src/extras/harness.cpp", "new word\n")
        self.commit("a new word")
        self.assertEqual(self.combine("campaign/lap2-01", words=True)[0], 1)
        self.assertIn(" FAILED: undo %s, " % bad, self.results("lap2"))
        good = self.git("rev-parse", bad + "^").strip()
        self.assertIn("PASSED: campaign/lap2-01 at %s" % good, self.results("lap2"))  # what came before it, in the same folder

    def driver(self, *names):
        """The driver's files of what is checked out: these and no others"""
        folder = os.path.join(self.dir, "src", "extras")
        for n in os.listdir(folder) if os.path.isdir(folder) else []:
            os.remove(os.path.join(folder, n))
        for n in names:
            self.write("src/extras/" + n, '#include "HarnessShared.h"\nnew word\n' if n == "harness.cpp" and len(names) > 1 else "new word\n")
        self.git("add", "-A", "src")

    def test_the_whole_driver_of_the_shared_branch(self):
        """Old and new files of the driver never stand side by side, whichever side has the new ones."""
        new, old = ("HarnessBoats.cpp", "HarnessShared.h", "harness.cpp"), ("harness.cpp",)
        for lane, shared in ((new, old), (old, new)):
            self.git("checkout", "-q", "-B", "campaign/lap1-01", "shared")
            self.driver(*lane)
            self.write("src/a.cpp", "L1\n\n\n\n\ntwo\n")
            self.commit("refactor(a): x\n\nReplay: pending")
            self.git("checkout", "-q", "shared")
            self.driver(*shared)
            self.commit("the driver, %d files" % len(shared))
            self.assertEqual((0, 1), self.combine("campaign/lap1-01", words=True)[::2])
            tree = os.path.join(self.dir, "wt")
            self.assertEqual((sorted(shared), ""), (sorted(os.listdir(os.path.join(tree, "src", "extras"))), machine.mixed_harness(tree)))

    def test_a_mixed_driver_is_not_built(self):
        self.driver("harness.cpp")
        self.assertEqual("", machine.mixed_harness(self.dir))
        self.write("src/extras/HarnessBoats.cpp", "x\n")
        ok, errors, _ = machine.build(self.dir)
        self.assertEqual((False, True), (ok, "a mix of the old and the new" in errors[0]))
        self.driver("harness.cpp", "HarnessShared.h")
        self.assertEqual("", machine.mixed_harness(self.dir))
        os.remove(os.path.join(self.dir, "src", "extras", "HarnessShared.h"))
        self.assertIn("a mix", machine.mixed_harness(self.dir))

    def test_lanes_that_only_fail_together(self):
        self.lane("campaign/lap1-01", "L1\n\n\n\n\ntwo\n")
        self.lane("campaign/lap2-01", "one\n\n\n\n\nL2\n")
        self.assertEqual(self.combine("campaign/lap1-01", "campaign/lap2-01", together=True)[::2], (1, 3))

    def test_compiled_code_is_compared_once(self):
        self.git("checkout", "-q", "-B", "campaign/mac-01", "shared")
        made = []
        for text in ("L1\n\n\n\n\ntwo\n", "L1\n\n\n\n\nL3\n"):
            self.write("src/a.cpp", text)
            made.append(self.commit("refactor(a): x\n\nReplay: with the batch\nEvidence: identical code, pending"))
        self.git("branch", "campaign/mac-split-01", made[0])  # part of the other: checked with it
        both = "campaign/mac-01", "campaign/mac-split-01"
        code, _, played = self.combine(*both, differ=[(made[1], "f differs")])
        self.assertEqual((code, played, self.compared.call_args[0][1]), (1, 1, made))
        self.assertIn("`%s` | refactor(a): x | identical code | passed" % made[0], self.results("mac"))
        self.assertIn("refused: f differs", self.results("mac"))
        self.assertIn(" FAILED: undo %s, f differs" % made[1], self.results("mac"))
        self.assertNotIn("PASSED", self.results("mac"))  # the runs pass, but a pull request must wait
        self.assertEqual(self.combine(*both)[0], 1)  # still refused, without comparing again
        self.assertFalse(self.compared.called)

    def test_a_step_of_another_lane(self):
        """It passed, or was refused, in the results of the lane that made it: it is not compared again."""
        self.git("checkout", "-q", "-B", "campaign/mac-01", "shared")
        self.write("src/a.cpp", "L1\n\n\n\n\ntwo\n")
        c = self.commit("refactor(a): x\n\nReplay: with the batch\nEvidence: identical code, pending")
        self.assertEqual(self.combine("campaign/mac-01")[0], 0)
        self.git("checkout", "-q", "-B", "campaign/lap2-01", "campaign/mac-01")
        self.assertEqual(self.combine("campaign/lap2-01", differ=[(c, "f differs")])[0], 0)
        self.assertFalse(self.compared.called)
        with mock.patch.object(machine, "REPO", self.dir):
            self.assertEqual(gate.known("lap2")[c], "passed")
            gate.note("mac", c, "x", "replay", "failed")
            self.assertEqual(gate.known("lap2")[c], "failed")
            gate.note("lap2", c, "x", "replay", "passed")
            self.assertEqual(gate.known("lap2")[c], "passed")

    def test_not_identical_but_every_line_replayed(self):
        self.git("checkout", "-q", "-B", "campaign/mac-01", "shared")
        self.write("src/a.cpp", "L1\n\n\n\n\ntwo\n")
        c = self.commit("refactor(a): x\n\nReplay: with the batch\nEvidence: identical code, pending")
        self.assertEqual(self.combine("campaign/mac-01", differ=[(c, "f differs")], lines="runs execute all its 3 lines")[0], 0)
        self.assertIn("not identical, but runs execute all its 3 lines | passed", self.results("mac"))
        self.assertIn(" PASSED: campaign/mac-01", self.results("mac"))

    def test_replayed_lines_are_checked_again(self):
        """With the tools of this round, not those the lane had; and nothing says PASSED then."""
        self.lane("campaign/lap2-01", "one\n\n\n\n\nL2\n")
        self.git("checkout", "-q", "-B", "campaign/lap1-01", "shared")
        self.write("src/a.cpp", "L1\n\n\n\n\ntwo\n")
        c = self.commit("refactor(a): x\n\nReplay: pending\nEvidence: replayed lines, 3 changed or added lines, x")
        self.assertEqual(self.combine("campaign/lap1-01", lines="runs execute all its 3 lines")[0], 0)
        self.assertFalse(self.compared.called)
        self.assertIn(" PASSED: campaign/lap1-01", self.results("lap1"))
        # its range has passed, and a step in it is refused later: the next round knows
        gate.note("lap1", c, "refactor(a): x", "replayed lines, checked again", "refused: no run")
        before = self.results("lap1").count(" PASSED: ")
        self.assertEqual(self.combine("campaign/lap1-01", "campaign/lap2-01")[0], 1)
        self.assertEqual(self.results("lap1").count(" PASSED: "), before)
        self.assertIn(" PLAYED, BUT NOT READY: campaign/lap1-01", self.results("lap1"))
        self.assertIn(" NOT READY: campaign/lap1-01", self.results("lap1"))
        self.assertIn(" PASSED: ", self.results("lap2"))

    def test_replayed_lines_that_no_longer_hold(self):
        self.git("checkout", "-q", "-B", "campaign/lap1-01", "shared")
        self.write("src/a.cpp", "L1\n\n\n\n\ntwo\n")
        c = self.commit("refactor(a): x\n\nReplay: pending\nEvidence: replayed lines, 3 changed or added lines, x")
        self.assertEqual(self.combine("campaign/lap1-01", differ=[(c, "f differs")])[0], 1)
        self.assertNotIn("PASSED", self.results("lap1"))
        self.assertIn("it is not certain that runs execute all its lines", self.results("lap1"))

    def test_split_lists_of_two_lanes_merge(self):
        self.write("docs/refactoring/splits.csv", "new_file,original,before\nsrc/old.cpp,src/a.cpp,1\n")
        self.commit("an old list")
        with mock.patch.object(guard, "REPO", self.dir), mock.patch.object(guard, "git", self.quiet), \
                mock.patch.object(splits, "PENDING", {}):
            for lane in ("lap1", "lap2"):
                self.git("checkout", "-q", "-B", lane, "shared")
                splits.PENDING.clear()
                splits.PENDING["src/%s.cpp" % lane] = dict(new_file="src/%s.cpp" % lane, original="src/a.cpp", before="1")
                with mock.patch.object(machine, "LANE", lane):
                    splits.save()
                splits.PENDING.clear()
                self.commit(lane)
            self.git("merge", "-q", "--no-edit", "lap1")  # fails on a conflict
            every = ["src/lap1.cpp", "src/lap2.cpp", "src/old.cpp"]
            self.assertEqual(sorted(splits.load()), every)
            self.git("checkout", "-q", "shared")
            self.assertEqual(sorted(splits.load("lap2")), every)
            with mock.patch.object(guard, "git", wraps=self.quiet) as asked:  # it must not read a commit's table once per file
                splits.AT.clear()
                rows = splits.load("lap2")
                first = asked.call_count
                self.assertEqual({splits.root(f, "lap2", rows) for f in rows}, {"src/a.cpp"})
                self.assertEqual(asked.call_count, first)
                self.assertEqual({splits.root(f, "lap2") for f in rows}, {"src/a.cpp"})
                self.assertFalse([c for c in asked.call_args_list[first:] if c[0][0] == "show"])
                tip = self.git("rev-parse", "lap1").strip()
                self.assertEqual(sorted(splits.load("lap1")), ["src/lap1.cpp", "src/old.cpp"])  # another commit, another table
                self.assertEqual(sorted(splits.load(tip)), ["src/lap1.cpp", "src/old.cpp"])

    def test_conflict_is_replayed_alone(self):
        self.lane("campaign/lap1-01", "L1\n\n\n\n\ntwo\n")
        self.lane("campaign/lap2-01", "L2\n\n\n\n\ntwo\n")
        self.assertEqual(self.combine("campaign/lap1-01", "campaign/lap2-01"),
                         (0, {"campaign/lap1-01": 0, "campaign/lap2-01": 0}, 2))


class Reach(unittest.TestCase):
    SRC = ("void\nC::Draw(int a, int b, int c, int d, int e)\n{\n\tif(a)\n\t\tone(b);\n\telse\n\t\ttwo(c);\n#ifdef X\n\tthree(d);\n#endif\n}\n"
           "void\nC::Call(void)\n{\n\tDraw(1, 2, 3, 4, 5);\n}\n")
    REGIONS = {"C::Draw@3": [[[3, 1, 11, 2], [5, 3, 5, 10], [7, 3, 7, 10]], [[8, 1, 10, 7]]], "C::Call@14": [[[14, 1, 16, 2]], []]}
    ENTRIES = {"C::Draw@3": {"regions": 3, "runs": {"r1": "3", "r2": "1"}}, "C::Call@14": {"regions": 1, "runs": {"r2": "1"}}}

    def look(self, *changes, **kw):
        after = self.SRC
        for a, b in changes:
            self.assertIn(a, after)
            after = after.replace(a, b)
        return reach.look("a.cpp", kw.get("before", self.SRC), after, self.SRC, self.ENTRIES, self.REGIONS)

    def test_lines(self):
        def runs(*c):
            return [(l.line, sorted(l.runs)) for l in self.look(*c)]
        self.assertEqual(runs(("one(b)", "one(s.b)")), [(5, ["r1"])])
        self.assertEqual(runs(("two(c)", "two(s.c)")), [(7, [])])  # never executed
        self.assertEqual(runs(("three(d)", "three(s.d)")), [(9, [])])  # switched off, although its function runs
        self.assertEqual(runs(("int a, int b", "S &s")), [(2, ["r1", "r2"])])  # the header
        self.assertEqual(runs(("Draw(1, 2, 3, 4, 5)", "Draw(s)")), [(15, ["r2"])])

    def test_earlier_step(self):
        before = self.SRC.replace("one(b);", "b++;\n\t\tuno(b);")
        after = before.replace("uno(b)", "uno(s.b)")
        line, = reach.look("a.cpp", before, after, self.SRC, self.ENTRIES, self.REGIONS)
        self.assertEqual((line.runs, line.why), (set(), "changed by an earlier step"))

        # one statement for one in straight code: executed as before
        before = self.SRC.replace("Draw(1, 2, 3, 4, 5)", "Draw(1, 2, 3, 4, 6)")
        line, = reach.look("a.cpp", before, before.replace("4, 6", "4, 7"), self.SRC, self.ENTRIES, self.REGIONS)
        self.assertEqual(line.runs, {"r2"})
        self.assertEqual(reach.in_place("a = 1;\nb;\n", "if(x) a = 1;\nb;\n"), {})
        self.assertEqual(reach.in_place("a;\nb;\n", "c;\nd;\nb;\n"), {})

    def through_steps(self, texts, after, newer=None):
        """reach.lines() for a step after the versions `texts`, the first of which was measured. `newer`:
        (number of the version, entries) of a second map."""
        import replayed
        names = [reach.tested.SOURCE] + ["v%d" % i for i in range(1, len(texts))]

        def git(*a):
            if a[0] == "rev-parse":
                return names[-1] + "\n"
            if a[0] == "log":
                return "\n".join(names[names.index(a[-3].split("..")[0]) + 1:])
            return texts[0] if a[0] == "show" else "" if a[0] == "merge-base" and newer else None
        second = (names[newer[0]], {"a.cpp": newer[1]}, {"a.cpp": self.REGIONS}) if newer else ("", {}, {})
        caches = (replayed.state, replayed.start_of, replayed.history, replayed.switches)
        for f in caches:
            f.cache_clear()
        try:
            with mock.patch.multiple(replayed, show=lambda c, rel: texts[names.index(c)], newer=lambda paths=None: second if paths is None else ("", {}, {}),
                                     coverage=lambda: ({"a.cpp": self.ENTRIES}, {"a.cpp": self.REGIONS})), \
                    mock.patch.multiple(guard, git=git, before_after=lambda f, base: (texts[-1], after)), \
                    mock.patch.multiple(splits, load=lambda tip=None: {}, root=lambda f, tip=None: f):
                return [(l.text, sorted(l.runs)) for l in reach.lines(["a.cpp"])]
        finally:
            for f in caches:
                f.cache_clear()

    def test_follows_earlier_steps(self):
        call = "\tDraw(1, 2, 3, 4, 5);\n"
        first = self.SRC.replace(call, "\tint n = 1;\n\tDraw(n, 2, 3, 4, 5);\n").replace("two(c)", "duo(c)")
        second = first.replace("Draw(n, 2,", "Draw(n, 2 * n,")
        self.assertEqual(self.through_steps([self.SRC, first, second], second.replace("Draw(n, 2 * n, 3, 4, 5)", "Draw(s)")),
                         [("Draw(n, 2 * n, 3, 4, 5);", ["r2"])])
        # what no run executed stays so, also when a step has rewritten it
        self.assertEqual(self.through_steps([self.SRC, first], first.replace("duo(c)", "duo(s.c)")), [("duo(c);", [])])
        # a caller that no run executes: refused, whoever wrote its line
        entries = dict(self.ENTRIES, **{"C::Call@14": {"regions": 1, "runs": {}}})
        with mock.patch.object(Reach, "ENTRIES", entries):
            for texts in ([self.SRC], [self.SRC, first]):
                line = "Draw(1, 2, 3, 4, 5)" if len(texts) == 1 else "Draw(n, 2, 3, 4, 5)"
                self.assertEqual(self.through_steps(texts, texts[-1].replace(line, "Draw(s)")), [(line + ";", [])])

    def test_reads_the_newer_map(self):
        """A later run executes two(c), and none the caller: the newer map decides where it is part of the branch."""
        newer = {"C::Draw@3": {"regions": 3, "runs": {"r3": "5"}}, "C::Call@14": {"regions": 1, "runs": {}}}
        texts, after = [self.SRC, self.SRC], self.SRC.replace("two(c)", "two(s.c)").replace("Draw(1, 2, 3, 4, 5)", "Draw(s)")
        self.assertEqual(self.through_steps(texts, after), [("two(c);", []), ("Draw(1, 2, 3, 4, 5);", ["r2"])])
        self.assertEqual(self.through_steps(texts, after, (1, newer)), [("two(c);", ["r3"]), ("Draw(1, 2, 3, 4, 5);", [])])

    def test_enough(self):
        found = self.look(("one(b)", "one(s.b)"), ("Draw(1, 2, 3, 4, 5)", "Draw(s)"))
        self.assertEqual(sorted(reach.enough([], found)), ["r1", "r2"])
        self.assertEqual(reach.enough(["r9", "r1", "r2"], found), ["r9", "r1", "r2"])

    def limits(self, *changes):
        after = self.SRC
        for a, b in changes:
            after = after.replace(a, b)
        return reach.limits([], texts={"a.cpp": (self.SRC, after)})

    def test_limits(self):
        head, call, five = "int a, int b, int c, int d, int e", "Draw(1, 2, 3, 4, 5)", "struct S { int a, b, c, d, e; };\n"
        self.assertEqual(self.limits((head, "const S &s"), (call, "Draw(s)"), ("void\nC::Draw", five + "void\nC::Draw")), [])
        for change, why in ((((head, "S s, int b, int c, int d, int e"), (call, "Draw(s, 2, 3, 4, 5)")), "still has 5"),
                            (((head, "S s"),), "still called with 5"),
                            (((head, "S s, int e"), (call, "Draw(s, i++)")), "changes a variable"),
                            (((head, "S s, int e"), (call, "Draw(S(myrand()), myrand())")), "several random"),
                            (((head, "S s"), (call, "Draw(s)"), ("void\nC::Draw", "struct S { S(int a, int b, int c, int d, int e) {} };\nvoid\nC::Draw")), "constructor"),
                            (((head, "S s"), (call, "Draw(s)"), ("void\nC::Draw", "struct S { int a; void f() { if(a) a = 1; } };\nvoid\nC::Draw")), "only store")):
            self.assertIn(why, " ".join(self.limits(*change)), change)

    def test_limits_of_another_function_with_the_name(self):
        """CWeaponEffects::MarkTarget, and the static MarkTarget(CPlayerPed *) of PlayerWeapon.cpp"""
        five = "int a, int b, int c, int d, int e"
        old = "struct S { int a, b, c, d, e; };\nvoid\nC::Mark(%s)\n{\n\tone(a);\n}\n\nstatic void\nMark(CPed *ped)\n{\n\tC::Mark(1, 2, 3, 4, 5);\n}\n\nvoid\nCPed::Aim(void)\n{\n\tMark(this);\n}\n" % five
        go = lambda t: reach.limits([], texts={"a.cpp": (old, t)})  # noqa: E731
        new = old.replace(five, "const S &s").replace("one(a)", "one(s.a)").replace("C::Mark(1, 2, 3, 4, 5)", "C::Mark({ 1, 2, 3, 4, 5 })")
        self.assertEqual(go(new), [])
        self.assertIn("still called with 5", " ".join(go(new.replace("C::Mark({ 1, 2, 3, 4, 5 })", "C::Mark(1, 2, 3, 4, 5)"))))
        self.assertIn("still called with 2", " ".join(go(new.replace("Mark(this)", "Mark(this, 1)"))))

    def test_a_default_in_the_definition(self):
        """SelectClosestNodeForSeek(..., int runCount = 3): the type stands in the line above, and calls may leave the last value out"""
        old = "static void\nPick(int a, int b, int c, int d, int e, int runs = 3)\n{\n\tone(a, runs);\n}\n\nvoid\nC::Go(void)\n{\n\tPick(1, 2, 3, 4, 5);\n\tPick(1, 2, 3, 4, 5, 2);\n}\n"
        new = "struct S { int a, b, c, d; };\n" + old.replace("int a, int b, int c, int d, int e", "const S &s, int e").replace("one(a", "one(s.a").replace("1, 2, 3, 4,", "{ 1, 2, 3, 4 },")
        go = lambda t: " ".join(reach.limits([], texts={"a.cpp": (old, t)}))  # noqa: E731
        self.assertEqual(go(new), "")
        self.assertIn("still called with 2", go(new.replace("int runs = 3", "int runs")))
        self.assertIn("still called with 1", go(new.replace("Pick({ 1, 2, 3, 4 }, 5);", "Pick({ 1, 2, 3, 4 });")))
        self.assertIn("still called with 5", go(new.replace("Pick({ 1, 2, 3, 4 }, 5);", "Pick(1, 2, 3, 4, 5);")))
        self.assertIn("still called with 4", go(new.replace("Pick({ 1, 2, 3, 4 }, 5, 2);", "Pick({ 1, 2, 3, 4 }, 5, 2, 3);")))

    def test_a_static_function_of_another_file(self):
        """IsOutsideArea stands in CarCtrlWeave.cpp, CarCtrlPeds.cpp and CarCtrlTraffic.cpp"""
        old = "static bool\nIsOut(CVector p, float a, float b, float c, float d)\n{\n\treturn p.x < a;\n}\n\nvoid\nC::Walk(void)\n{\n\tif(IsOut(p, 1, 2, 3, 4))\n\t\treturn;\n}\n"
        new = "struct Area { float a, b, c, d; };\n" + old.replace("float a, float b, float c, float d", "const Area &area").replace("p.x < a", "p.x < area.a").replace("IsOut(p, 1, 2, 3, 4)", "IsOut(p, { 1, 2, 3, 4 })")
        go = lambda more, new=new, **also: reach.limits([], texts=dict({"a.cpp": (old, new)}, **also), more=more)  # noqa: E731
        self.assertEqual(go({"b.cpp": old}), [])
        # its own calls still count, with and without a twin
        for more in ({}, {"b.cpp": old}):
            self.assertIn("a.cpp:11: IsOut is still called with 5", " ".join(go(more, new.replace("IsOut(p, { 1, 2, 3, 4 })", "IsOut(p, 1, 2, 3, 4)").replace("struct Area { float a, b, c, d; };\n", "struct Area { float a, b, c, d; };\n"))))
        # a file without a function of its own calls the one that changed, and so does one that knows it by a declaration only
        call = "void\nD::Run(void)\n{\n\tIsOut(p, 1, 2, 3, 4);\n}\n"
        self.assertIn("b.cpp:4", " ".join(go({"b.cpp": call})))
        self.assertIn("b.cpp:5", " ".join(go({"b.cpp": "bool IsOut(CVector, float, float, float, float);\n" + call})))
        # not static: all files share the one that changes, whatever else stands there
        plain = old.replace("static bool", "bool"), new.replace("static bool", "bool")
        self.assertIn("b.cpp:10", " ".join(reach.limits([], texts={"a.cpp": plain}, more={"b.cpp": old})))
        # a member of a class is no twin
        self.assertIn("b.cpp:4", " ".join(go({"b.cpp": call + old.replace("static bool\nIsOut", "bool\nD::IsOut")})))
        # a twin that changes something else in the same step does not say how many arguments are right
        both = {"b.cpp": (old, old.replace("return;", "return ;"))}
        self.assertEqual(go({}, **both), [])
        self.assertIn("a.cpp:11: IsOut is still called with 5", " ".join(go({}, new.replace("IsOut(p, { 1, 2, 3, 4 })", "IsOut(p, 1, 2, 3, 4)"), **both)))

    def test_a_twin_that_games_reach(self):
        """No game reaches Draw of a.cpp: its twin in another file, which they reach, is no help"""
        import replayed
        state = {"a.cpp": {}, "b.cpp": {5: replayed.NOTHING._replace(runs=frozenset(["r1"]))}}
        texts = {f: (self.SRC, self.SRC.replace("one(b)", "one(s.b)")) for f in state}
        with mock.patch.object(replayed, "state", lambda f, c: state[f]), mock.patch.object(guard, "before_after", lambda f, b: texts[f]), \
                mock.patch.object(guard, "git", lambda *a: self.SRC), mock.patch.object(reach.splits, "root", lambda f: f):
            found = {l.file: l for l in reach.lines(["a.cpp", "b.cpp"])}
        self.assertEqual(found["a.cpp"].why, "no run is known to execute it")
        self.assertEqual((sorted(found["b.cpp"].runs), found["b.cpp"].why), (["r1"], ""))


class Enums(unittest.TestCase):
    OLD = "#include \"a.h\"\nvoid\nf(int s)\n{\n\tenum { NONE, OBJS = 4, LAST = OBJS };\n\tif(s == NONE)\n\t\tone(OBJS);\n}\n\nvoid\ng(void)\n{\n\ttwo();\n}\n"
    ENUM = "enum { NONE, OBJS = 4, LAST = OBJS };\n"

    def go(self, new, old=None, header="int two();"):
        import enums
        return enums.hoisted(old or self.OLD, new, lambda text: header + text)

    def moved(self, enum=None, old=None):
        return (old or self.OLD).replace("\tenum { NONE, OBJS = 4, LAST = OBJS };\n", "").replace("void\nf(int s)", (enum or self.ENUM) + "\nvoid\nf(int s)")

    def test_a_moved_enum_is_no_change(self):
        self.assertNotIn("enum", self.go(self.moved()))
        self.assertEqual(len(self.moved()), len(self.go(self.moved())))
        # a new enum that comes from no function is for the other checks
        self.assertIn("MORE", self.go(self.OLD.replace("void\ng", "enum { MORE };\nvoid\ng")))

    def refused(self, why, *a, **k):
        import enums
        with self.assertRaisesRegex(enums.Refused, why):
            self.go(*a, **k)

    def test_another_value_or_order(self):
        self.refused("not the same", self.moved(self.ENUM.replace("4", "5")))
        self.refused("not the same", self.moved("enum { OBJS = 4, NONE, LAST = OBJS };\n"))
        old = self.OLD.replace("= 4", "= FOUR")
        self.refused("depends on FOUR", self.moved(self.ENUM.replace("= 4", "= FOUR"), old).replace("\tenum { NONE, OBJS = FOUR, LAST = OBJS };\n", ""), old)

    def test_a_name_that_exists_elsewhere(self):
        self.refused("OBJS exists elsewhere", self.moved(), header="struct S { int OBJS; };")
        old = self.OLD.replace("two();", "two(NONE);")
        self.refused("NONE exists elsewhere", self.moved(old=old), old)
        self.assertNotIn("enum", self.go(self.moved(), header='char *s = "NONE";'))

    def test_two_functions_with_the_same_enum(self):
        old = self.OLD.replace("\ttwo();", "\tenum { NONE, OBJS = 4, LAST = OBJS };\n\ttwo(NONE);")
        both = self.moved(old=old)
        self.assertNotIn("enum", self.go(both, old))
        one = both.replace("\ttwo(NONE);", "\tenum { NONE, OBJS = 4, LAST = OBJS };\n\ttwo(NONE);")
        self.assertEqual(1, self.go(one, old).count("enum"))
        self.refused("still in the function", self.ENUM + self.OLD)

    def test_conditions(self):
        self.refused("other #if conditions", self.moved("#ifdef X\n" + self.ENUM + "#endif\n"))


class EverySwitch(unittest.TestCase):
    def test_a_folder_for_each_run(self):
        import everyswitch
        self.assertEqual(os.path.basename(everyswitch.WORK), str(os.getpid()))
        with tempfile.TemporaryDirectory() as d:
            for name, age in (("old", 25), ("new", 1)):
                os.makedirs(os.path.join(d, name, "src"))
                os.utime(os.path.join(d, name), (time.time() - age * 3600,) * 2)
            everyswitch.left_behind(d)
            self.assertEqual(os.listdir(d), ["new"])

    CONFIG = "#define GTA3_PC_10 1\n#define GTA3_PC_11 2\n#define GTA_VERSION GTA3_PC_11\n#define FIX_BUGS // yes\n#ifndef VANILLA_DEFINES\n#endif // VANILLA_DEFINES\n"

    def test_a_version_that_config_h_refuses(self):
        import everyswitch
        more = "#if defined(MIRRORS) && GTA_VERSION < GTA3_PC_10\n#error MIRRORS can't be\n#endif\n"
        self.assertIn("#if defined(MIRRORS) && GTA_VERSION < GTA3_PC_10\n#undef MIRRORS\n#endif", everyswitch.hooked(self.CONFIG + more, [], ["GTA3_PC_10"]))
        self.assertIn("#error MIRRORS", everyswitch.hooked(self.CONFIG + more, [], []))  # without other versions it stays as it is

    def defined(self, *flags):
        """What a small preprocessor (#if of names only) leaves of config.h with these flags."""
        import everyswitch
        on, out, taken = {f: "" for f in flags}, [True], [True]
        for l in everyswitch.hooked(self.CONFIG, ["FIX_BUGS", "RW_D3D9", "OTHER"], ["GTA3_PC_10", "GTA3_PC_11"]).split("\n"):
            w = l.split()
            if l.startswith(("#if", "#elif")):
                names = w[1:] if w[0] == "#ifdef" else ["!" + w[1]] if w[0] == "#ifndef" else re.findall(r"defined\((!?\w+)\)", l.replace("!defined(", "defined(!"))
                yes = all((n.lstrip("!") in on) != n.startswith("!") for n in names)
                if w[0] != "#elif":
                    out.append(False)
                    taken.append(False)
                out[-1] = yes and not taken[-1]
                taken[-1] = taken[-1] or yes
            elif l.startswith("#else"):
                out[-1] = not taken[-1]
            elif l.startswith("#endif"):
                out.pop()
                taken.pop()
            elif all(out) and w and w[0] == "#define":
                on[w[1]] = " ".join(w[2:])
            elif all(out) and w and w[0] == "#undef":
                on.pop(w[1], None)
        return on

    def test_hooks(self):
        self.assertEqual("GTA3_PC_11", self.defined()["GTA_VERSION"])
        self.assertIn("FIX_BUGS", self.defined())
        self.assertNotIn("FIX_BUGS", self.defined("OFF_FIX_BUGS"))
        self.assertNotIn("OTHER", self.defined())
        self.assertIn("OTHER", self.defined("ON_OTHER"))
        self.assertNotIn("RW_D3D9", self.defined("RW_D3D9", "OFF_RW_D3D9"))
        self.assertEqual("GTA3_PC_10", self.defined("VERSION_GTA3_PC_10")["GTA_VERSION"])

    def test_names_and_errors(self):
        import everyswitch
        text = "#ifdef A\n#elif defined(B) && GTA_VERSION >= GTA3_PC_11\n#endif\n// #ifdef C\n#if 0\n#endif\n"
        self.assertEqual({"A", "B", "GTA_VERSION", "GTA3_PC_11"}, everyswitch.mentioned(text))
        self.assertEqual([(9, "C2 y")], everyswitch.new_errors([(4, "C1 x"), (9, "C2 y")], [(70, "C1 x")]))

    def test_the_guard_of_an_outside_header(self):
        """Set by us, __DINPUT_INCLUDED__ makes the compiler skip dinput.h: no error says anything then. Every other switch is turned over."""
        import everyswitch
        names = ["FIX_BUGS", "MY_INCLUDED", "__DINPUT_INCLUDED__", "__SWITCH__"]

        def found(on):
            turn = lambda cc, tree, names, flag=None: set(on) ^ {flag.partition("_")[2]} if flag else set(on)  # noqa: E731
            with mock.patch.object(everyswitch, "defined", turn):
                return everyswitch.flags(None, None, names, ["V1", "V2"], "V1")
        self.assertEqual(({"OFF_FIX_BUGS": "FIX_BUGS", "ON_MY_INCLUDED": "MY_INCLUDED", "ON___SWITCH__": "__SWITCH__", "VERSION_V2": "GTA_VERSION"}, ["__DINPUT_INCLUDED__"]), found(["FIX_BUGS"]))
        self.assertIn("OFF___DINPUT_INCLUDED__", found(["__DINPUT_INCLUDED__"])[0])  # where the header is there, off says something

    def test_a_new_file_of_the_driver(self):
        """2026-12-28: HarnessDraws.cpp was called broken with LIBRW off, which harness.cpp had been all along."""
        import everyswitch
        old, draws = "src/extras/harness.cpp", "src/extras/HarnessDraws.cpp"
        parent = lambda f, *there: everyswitch.parent(f, dict.fromkeys(there, ""), {})  # noqa: E731
        self.assertEqual(old, parent(draws, old))
        self.assertEqual(draws, parent(draws, old, draws))  # once it is in the older version it is compared with itself
        self.assertEqual("src/core/Harness.cpp", parent("src/core/Harness.cpp", old))
        self.assertEqual("src/extras/ini.cpp", parent("src/extras/ini.cpp", old))

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_one_step(self):
        """2026-12-26: a call outside any #if handed over `itsLow`, which is declared with FIX_BUGS only."""
        import everyswitch
        import putback
        base, f = "c0b269c925bfa2fd5ec6da3e9cc58f638b1b82f9", "src/peds/PedAlignToCar.cpp"
        old, at = putback.text_of(base, f), "\tFindEnterDoor(ped, enterDoor, itsVan);\n"
        self.assertEqual(1, old.count(at))
        use = "\tif (itsLow) itsVan = false;\n"
        for what, more, broken in (("outside the #if", use, ["OFF_FIX_BUGS"]), ("within it", "#ifdef FIX_BUGS\n%s#endif\n" % use, []),
                                   ("in the #else", "#ifdef FIX_BUGS\n#else\n%s#endif\n" % use, ["OFF_FIX_BUGS"]), ("in a port", "#ifdef VC_PED_PORTS\n\tNobodyKnows();\n#endif\n", ["ON_VC_PED_PORTS"])):
            found, count, left = everyswitch.of_step([f], base, putback.commit_with(base, {f: old.replace(at, at + more)}))
            self.assertEqual(broken, [o[0] for o in found if o[2]], what)
            self.assertEqual((2, []), (count, left), what)
        new = "src/peds/PedAlignMore.cpp"  # a new file is compared with the one it was split off
        part = '#include "common.h"\n#include "Ped.h"\n#ifdef FIX_BUGS\nint gLow;\n#endif\nint Low(void) { return gLow; }\n'
        found, _, _ = everyswitch.of_step([f, new], base, putback.commit_with(base, {f: old + "\n", new: part}))
        self.assertEqual([("OFF_FIX_BUGS", new)], [o[:2] for o in found if o[2]])

    @unittest.skipUnless(compiler(), "no Windows build here")
    def test_a_header_that_only_a_left_out_file_includes(self):
        """2026-12-30: FormatCardWhenPossible() named TriggerSaveZone_FormatCard() above its declaration, in FrontendTriggers.h. No build of ours sees it."""
        import everyswitch
        import putback
        base, f, user = "28017f83e5bba403abee0a985856062f5634a7bc", "src/core/FrontendTriggers.h", "src/core/Frontend_PS2.cpp"
        old, at = putback.text_of(base, f), "static void\nFormatCardNow(void)\n"
        self.assertEqual(1, old.count(at))
        for call, broken in (("TriggerSaveZone_FormatCard(nil)", True), ("ShowFormatError()", False)):
            found, count, _ = everyswitch.of_step([f], base, putback.commit_with(base, {f: old.replace(at, "static void\nAsk(void)\n{\n\t%s;\n}\n\n" % call + at)}))
            self.assertGreater(count, 0)
            self.assertEqual(broken, ("ON_PS2_MENU", user) in [o[:2] for o in found if o[2]], call)


class ReadMany(unittest.TestCase):
    def test_the_same_as_git_show(self):
        places = ["HEAD:src/core/World.h", "HEAD:src/no such file.h", "HEAD:src/core", "HEAD:src/peds/Ped.cpp", "HEAD:README.md"]
        found = guard.show_many(places)
        self.assertEqual({p for p in places if p in found}, {places[0], places[3], places[4]})
        for p, text in found.items():
            self.assertEqual(text, guard.git("show", p), p)
        self.assertEqual({}, guard.show_many([]))


class Space(unittest.TestCase):
    def setUp(self):
        self.base = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.base, ignore_errors=True)
        self.code = "import sys,os,tempfile;sys.path.insert(0,%r);import machine;" % os.path.dirname(os.path.abspath(machine.__file__))

    def python(self, code, **env):
        kept = {k: v for k, v in os.environ.items() if k != "REFACTORING_TEMP"}
        p = subprocess.run([sys.executable, "-c", self.code + code], env=dict(kept, **env), stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, universal_newlines=True)
        self.assertEqual(0, p.returncode, p.stdout)
        return p.stdout.strip()

    def test_own_folder_also_for_what_we_start_and_gone_at_the_end(self):
        out = self.python("import subprocess;os.environ.pop('REFACTORING_TEMP',None);own=machine.use_temp(%r);"
                          "open(os.path.join(own,'x'),'w').close();os.chmod(os.path.join(own,'x'),0o400);print(own);print(tempfile.gettempdir(),flush=True);"
                          "subprocess.run([sys.executable,'-c','import tempfile;print(tempfile.gettempdir())'])" % self.base).splitlines()
        self.assertEqual(3, len(out), out)
        self.assertEqual(1, len({os.path.normcase(l) for l in out}))
        self.assertTrue(os.path.normcase(out[0]).startswith(os.path.normcase(self.base)), out)
        self.assertEqual([], os.listdir(self.base))

    def test_leftovers_of_dead_processes_go_and_others_stay(self):
        dead = subprocess.Popen([sys.executable, "-c", ""])
        dead.wait()
        names = {"run_%d_a" % dead.pid, "run_%d_b" % os.getpid(), "other"}
        for n in names:
            os.makedirs(os.path.join(self.base, n))
        del dead
        self.python("os.environ.pop('REFACTORING_TEMP',None);machine.use_temp(%r)" % self.base)
        self.assertEqual({n for n in names if not n.endswith("_a")}, set(os.listdir(self.base)))

    def test_a_child_makes_no_second_folder(self):
        self.assertEqual("None", self.python("print(machine.use_temp(%r))" % self.base, REFACTORING_TEMP="x"))
        self.assertEqual([], os.listdir(self.base))

    def test_caches_beside_the_temporary_files(self):
        self.assertEqual(os.path.join(self.base, "cache", os.path.basename(machine.REPO), "x"), self.python("machine.TEMP=%r;print(machine.cache('x'))" % self.base))
        self.assertEqual(os.path.join(machine.REPO, "build", "x"), self.python("machine.TEMP='';print(machine.cache('x'))"))

    def test_old_copies_of_the_source_go(self):
        for n in range(5):
            d = os.path.join(self.base, "src_%016x" % n)
            os.makedirs(d)
            os.utime(d, (time.time() - 1000 * n,) * 2)
        left = lambda: sorted(int(d[4:], 16) for d in os.listdir(self.base))  # noqa: E731
        with mock.patch.object(identical, "WORK", self.base):
            identical.prune(1, 2500)
            self.assertEqual([0, 1, 2], left())
            identical.prune(2, 0)
            self.assertEqual([0, 1], left())

    @unittest.skipUnless(machine.WINDOWS, "joints are made on Windows only")
    def test_joined_source_folder(self):
        with mock.patch.object(identical, "WORK", self.base):
            root, before = identical.snapshot("HEAD"), identical.snapshot("HEAD~30")
            for commit, folder in (("HEAD", root), ("HEAD~30", before)):
                names = subprocess.run(["git", "ls-tree", "-r", "--name-only", commit, "src"], cwd=machine.REPO, stdout=subprocess.PIPE, universal_newlines=True).stdout.split()
                here = [os.path.relpath(os.path.join(d, f), folder).replace("\\", "/") for d, _, fs in os.walk(folder) for f in fs]
                self.assertEqual(sorted(names), sorted(here))
                for f in names[::40]:
                    with open(os.path.join(folder, f), "rb") as h:  # some are no text: compiled shaders
                        now = h.read()
                    kept = subprocess.run(["git", "show", "%s:%s" % (commit, f)], cwd=machine.REPO, stdout=subprocess.PIPE, check=True).stdout
                    self.assertEqual(now.replace(b"\r\n", b"\n"), kept.replace(b"\r\n", b"\n"), f)
            os.makedirs(os.path.join(root, "build"))  # the compiler is started there
            parts = {d: len(os.listdir(os.path.join(self.base, d))) for d in os.listdir(self.base) if d.startswith("part_")}
            identical.prune(0, 0)
            self.assertEqual(parts, {d: len(os.listdir(os.path.join(self.base, d))) for d in os.listdir(self.base) if d != "pruned"})  # only the joints are gone
            for d in parts:
                os.utime(os.path.join(self.base, d), (1, 1))
            identical.prune(0, 0)
            self.assertEqual(["pruned"], os.listdir(self.base))

    def test_one_process_tidies_once(self):
        with mock.patch.object(identical, "WORK", self.base), mock.patch.object(identical, "prune") as prune:
            for _ in range(3):
                identical.prune_once(40, 3600)
            self.assertEqual(1, prune.call_count)
            os.utime(os.path.join(self.base, "pruned"), (time.time() - 3700,) * 2)
            identical.prune_once(40, 3600)
            self.assertEqual(2, prune.call_count)

    def test_settings_share_a_copy(self):
        import settings
        root, rel = os.path.join(self.base, "root"), "src/core/a.cpp"
        os.makedirs(os.path.join(root, "src", "core"))
        for name, text in (("a.cpp", "a"), ("b.cpp", "b"), ("a.h", "h"), ("config.h", "old")):
            with open(os.path.join(root, "src", "core", name), "w") as f:
                f.write(text)
        config = lambda d: open(os.path.join(d, "src", "core", "config.h")).read()  # noqa: E731
        with mock.patch.object(identical, "WORK", os.path.join(self.base, "work")):
            alone = settings.take(root, rel, "0")
            settings.give_back(root, rel, alone)
            self.assertFalse(os.path.exists(alone))  # nobody asks for more
            with settings.copies_kept((root, root), rel):
                one, two = settings.take(root, rel, "1"), settings.take(root, rel, "2")
                self.assertNotEqual(one, two)  # never for two settings at a time
                self.assertEqual(("1", "2", "old"), (config(one), config(two), config(root)))
                self.assertEqual(["a.cpp", "a.h", "config.h"], sorted(os.listdir(os.path.join(one, "src", "core"))))
                settings.give_back(root, rel, one)
                with settings.copies_kept((root,), rel):  # another question in the meantime
                    self.assertEqual(one, settings.take(root, rel, "3"))
                    self.assertEqual(("3", "2", "old"), (config(one), config(two), config(root)))
                    settings.give_back(root, rel, one)
                self.assertTrue(os.path.exists(one))
                self.assertNotEqual(one, settings.take(root, "src/core/b.cpp", "4"))  # another file has another copy
                settings.give_back(root, rel, two)
            self.assertFalse(os.path.exists(one) or os.path.exists(two))
            self.assertFalse(settings.FREE)

    def test_nearly_full(self):
        machine.need_space(0)
        with self.assertRaisesRegex(RuntimeError, "GB free on the drive of"):
            machine.need_space(10 ** 9)


class Score(unittest.TestCase):
    def test_line_endings_do_not_count(self):
        import guard as g
        import score
        try:
            s = score.Scorer()
        except Exception as e:
            self.skipTest("no cs-mcp here: %s" % e)
        try:
            rel = "src/objects/Object.cpp"
            text = g.git("show", "c00f8a95:" + rel).replace("\r\n", "\n")
            unix = s.score_text(rel, text)
            self.assertEqual(unix, s.score_text(rel, text.replace("\n", "\r\n")))
        finally:
            s.close()


@unittest.skipUnless(machine.WINDOWS and os.path.exists(GCC), "needs Windows and MSYS2's gcc for the stub game")
class Gate(unittest.TestCase):
    def test_other_textures_or_render_states_differ(self):
        head = "frame,state2d,state3d,vertices3d,n_draw3d\n"
        with tempfile.TemporaryDirectory() as d:
            old, new = os.path.join(d, "old.csv"), os.path.join(d, "new.csv")

            def write(path, text):
                with open(path + gate.DRAWS, "w") as f:
                    f.write(head + text)
            self.assertIn("the baseline has no draws file", gate.draws_differ(old, new))
            write(old, "0,a,b,c,1\n1,a,b,c,1\n")
            self.assertIn("this build wrote no draws file", gate.draws_differ(old, new))  # an older harness proves nothing
            write(new, "0,a,b,c,1\n1,a,b,c,1\n")
            self.assertIsNone(gate.draws_differ(old, new))
            write(new, "0,a,b,c,1\n1,x,b,y,1\n")
            self.assertEqual(gate.draws_differ(old, new), "draws otherwise at frame 1 (state2d, vertices3d)")
            write(new, "0,a,b,c,1\n")
            self.assertIn("draws otherwise", gate.draws_differ(old, new))
            write(old, "0,a,b,c,1\n1,a,*,*,*\n")  # the original itself varies there
            write(new, "0,a,b,c,1\n1,a,x,y,2\n")
            self.assertIsNone(gate.draws_differ(old, new))
            write(new, "0,a,b,c,1\n1,x,x,y,2\n")
            self.assertEqual(gate.draws_differ(old, new), "draws otherwise at frame 1 (state2d)")

    def test_a_clang_build_may_round_a_drawing(self):
        sys.path.insert(0, os.path.join(machine.REPO, "tools", "replay_harness"))
        import measure
        a = [l.split(",") for l in ("frame,peds,draw2d,n_draw2d", "0,p,d,3", "1,p,d,3")]
        play = lambda *l: a[:1] + [x.split(",") for x in l]  # noqa: E731
        self.assertTrue(measure.same_play(a, play("0,p,d,3", "1,p,x,3")))
        for other in (play("0,p,d,3", "1,q,d,3"), play("0,p,d,3", "1,p,x,4"), play("0,p,d,3")):
            self.assertFalse(measure.same_play(a, other))

    def test_places_where_the_original_varies(self):
        sys.path.insert(0, os.path.join(machine.REPO, "tools", "replay_harness"))
        import draws_baseline
        self.assertEqual(draws_baseline.merge(["f,a,b\n0,1,2\n1,3,4\n", "f,a,b\n0,1,2\n1,3,5\n"]), "f,a,b\n0,1,2\n1,3,*\n")
        with self.assertRaises(ValueError):
            draws_baseline.merge(["f,a\n0,1\n", "f,a\n0,1\n1,1\n"])

    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="gta3gate_")
        with open(os.path.join(cls.tmp, "stub.c"), "w") as f:
            f.write(STUB)
        env = dict(os.environ, PATH=r"C:\msys64\mingw64\bin;" + os.environ["PATH"])
        for name, bug, crash, nostart in (("good", 0, 0, 0), ("bad", 1, 0, 0), ("crash", 0, 1, 0), ("flaky", 0, 0, 2),
                                          ("dead", 0, 0, 99), ("once", 0, 0, 0), ("rarely", 0, 0, 0), ("nodraws", 0, 0, 0), ("otherdraws", 0, 0, 0),
                                          ("nostate", 0, 0, 0), ("otherstate", 0, 0, 0)):
            subprocess.run([GCC, "-w", "-static", "-DNODRAWS=%d" % (name == "nodraws"), "-DOTHERDRAWS=%d" % (name == "otherdraws"), "-DSTATE=%d" % {"nostate": 0, "otherstate": 2}.get(name, 1), "-DONCE=%d" % {"once": 1, "rarely": 2}.get(name, 0), "-DBUG=%d" % bug, "-DCRASH=%d" % crash, "-DNOSTART=%d" % nostart,
                            os.path.join(cls.tmp, "stub.c"), "-o", os.path.join(cls.tmp, name + ".exe")], check=True, env=env)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def setUp(self):
        self.old = machine.GAME_DIR, machine.STATE, gate.BASE_DIR, gate.BASE_EXE, gate.ODD, gate.STATE_DIR
        self.dir = tempfile.mkdtemp(dir=self.tmp)
        machine.GAME_DIR = machine.STATE = self.dir
        gate.BASE_DIR = os.path.join(self.dir, "baseline")
        gate.ODD = os.path.join(self.dir, "odd-runs.csv")
        gate.STATE_DIR = os.path.join(self.dir, "state")
        gate.BASE_EXE = os.path.join(gate.BASE_DIR, "re3_baseline.exe")
        os.makedirs(gate.BASE_DIR)
        shutil.copyfile(os.path.join(self.tmp, "good.exe"), gate.BASE_EXE)
        self.cov = {"runs": {"s%d_seed%d" % (k, s): "newgame" for k in (1, 2, 3) for s in (1, 2, 3)}}

    def tearDown(self):
        machine.GAME_DIR, machine.STATE, gate.BASE_DIR, gate.BASE_EXE, gate.ODD, gate.STATE_DIR = self.old

    def go(self, exe):
        res = gate.run_all(os.path.join(self.tmp, exe + ".exe"), list(self.cov["runs"]), self.cov, "test")
        return gate.verdict(res), res

    def test_pass(self):
        self.assertEqual(self.go("good")[0], "PASS")
        self.assertEqual(self.go("good")[0], "PASS")  # with the stored traces

    def test_fail(self):
        v, res = self.go("bad")
        self.assertEqual(v, "FAIL")
        self.assertIn("frame 6", res[0][2])

    def test_draws_are_a_part_of_the_verdict(self):
        self.go("good")
        for exe, why in (("nodraws", "this build wrote no draws file"), ("otherdraws", "draws otherwise at frame 0 (state2d)")):
            v, res = self.go(exe)
            self.assertEqual(v, "FAIL")
            self.assertIn(why, res[0][2])

    def with_state(self):
        """The third files of the original beside its traces"""
        self.go("good")
        os.makedirs(gate.STATE_DIR)
        for run, scenario in self.cov["runs"].items():
            _, seed = gate.parse(run)
            tmp = os.path.join(self.dir, "tmp.csv")
            self.assertEqual(gate.play(gate.BASE_EXE, scenario, seed, tmp, state=""), "same")
            shutil.move(tmp + gate.STATE_FILE, os.path.join(gate.STATE_DIR, os.path.basename(gate.base_of(run, scenario)) + gate.STATE_FILE))

    def test_the_third_file_is_a_part_of_the_verdict(self):
        self.assertEqual(self.go("otherstate")[0], "PASS")  # a computer that has none of the original
        self.assertEqual(len(gate.without_state(self.cov["runs"])), len(self.cov["runs"]))
        self.with_state()
        self.assertEqual(gate.without_state(self.cov["runs"]), [])
        self.assertEqual(self.go("good")[0], "PASS")
        for exe, why in (("nostate", "this build wrote no state file"), ("otherstate", "state otherwise at frame 1 (shadows)")):
            v, res = self.go(exe)
            self.assertEqual(v, "FAIL")
            self.assertIn(why, res[0][2])
        # an old file of the last play proves nothing
        trace = os.path.join(self.dir, "x.csv")
        open(trace + gate.STATE_FILE, "w").close()
        gate.play(os.path.join(self.tmp, "good.exe"), "newgame", 1, trace)
        self.assertFalse(os.path.exists(trace + gate.STATE_FILE))

    def test_the_mutation_tests_leave_the_third_file_out(self):
        """All their scores are measured alike: they never ask for it."""
        self.with_state()
        run, scenario = sorted(self.cov["runs"].items())[0]
        trace = os.path.join(self.dir, "x.csv")
        self.assertEqual(gate.play(os.path.join(self.tmp, "otherstate.exe"), scenario, 1, trace, gate.base_of(run, scenario)), "same")
        self.assertFalse(os.path.exists(trace + gate.STATE_FILE))
        for tool in ("noticed.py", os.path.join("..", "mutation", "run.py"), os.path.join("..", "mutation", "night.py")):
            path = os.path.join(os.path.dirname(gate.__file__), tool)
            if os.path.exists(path):
                with open(path, encoding="utf-8") as f:
                    self.assertNotIn("harness-state", f.read())

    def test_columns_of_an_older_harness(self):
        with tempfile.TemporaryDirectory() as d:
            old, new = os.path.join(d, "old.state.csv"), os.path.join(d, "new.csv")
            for path, text in ((old, "frame,a,b\n0,1,1\n"), (new + gate.STATE_FILE, "frame,a\n0,1\n")):
                with open(path, "w") as f:
                    f.write(text)
            self.assertIn("not the same columns", gate.state_differ(old, new))

    def test_a_difference_has_to_come_back(self):
        self.cov = {"runs": {"s1_seed1": "newgame"}}
        self.go("good")
        v, res = self.go("once")
        self.assertEqual(v, "PASS")
        self.assertIn("differed once: diverged at frame 6; again 0 of 20, base 0 of 20", res[0][2])
        with open(gate.ODD) as f:  # it stays visible
            self.assertIn(",1,1,diverged at frame 6,0,0,20,", f.read())
        os.remove(os.path.join(self.dir, "odd.txt"))
        v, res = self.go("once")  # the second in the same scenario of the same changes
        self.assertEqual(v, "FAIL")

    def test_a_rare_difference_is_a_failure(self):
        self.cov = {"runs": {"s1_seed1": "newgame"}}
        self.go("good")
        v, res = self.go("rarely")
        self.assertEqual(v, "FAIL")
        self.assertRegex(res[0][2], r"again [1-9]\d* of 20, base 0 of 20")

    def test_crash(self):
        self.assertEqual(self.go("crash")[0], "FAIL")

    def test_failed_start_is_tried_again(self):
        self.cov = {"runs": {"s1_seed1": "newgame"}}
        self.assertEqual(self.go("flaky")[0], "PASS")
        self.cov = {"runs": {"s1_seed1": "newgame"}}
        os.remove(os.path.join(self.dir, "starts.txt"))
        v, res = self.go("dead")
        self.assertEqual(v, "FAIL")
        self.assertIn("does not start", res[0][2])

    def drift(self):
        gate.DRIFTED.clear()
        self.addCleanup(gate.DRIFTED.clear)
        self.assertEqual(self.go("good")[0], "PASS")
        with open(os.path.join(self.dir, "environment.txt"), "w") as f:
            f.write("5")
        return self.go("good")

    def test_all_drift(self):
        """2026-12-25: a round "passed" against a hundred baselines recorded with a wrong game file."""
        self.assertGreater(len(self.cov["runs"]), gate.DRIFT_AT_MOST)
        v, res = self.drift()
        self.assertEqual(v, "ERROR")
        self.assertIn("something around the game has changed", " ".join(r[2] for r in res))

    def test_drift(self):
        self.cov = {"runs": {"s1_seed1": "newgame"}}
        v, res = self.drift()
        self.assertEqual(v, "PASS")
        self.assertIn("drifted", res[0][2])
        self.assertEqual(self.go("bad")[0], "FAIL")

    def test_nothing_covers(self):
        self.assertEqual(gate.verdict([]), "UNPROTECTED")


class NoticedValues(unittest.TestCase):
    """noticed.py: a switch at every line that works out a value"""

    def test_lines(self):
        import noticed
        for line, value in (("\tint x = 5;", "5"), ("\treturn a < b;", "a < b"), ("\tif(x == 3) y += 4 * z;", "4 * z"),
                            ("\ta[b] = f(1, 2);", "f(1, 2)"), ("\tCPed *p = nil;", "nil"), ("\tbool y = a == b;", "a == b")):
            at = noticed.value_in(line)
            self.assertEqual(line[at[0]:at[1]], value)
        for line in ("\tx += a, b;", "\tCVector &p = q;", "\tfloat m[2] = { 1, 2 };", "\treturn;", "\tstatic int k = 3;", "\tx >= 3;",
                     "\tfor(i = 0; i < 3; i++) x = 1;", "\tfloat a = 1.0f, b = 2.0f;", "\tCVector2D p[3] = {", "\tf(x);", "\tcase A: x = 3; break;"):
            self.assertIsNone(noticed.value_in(line), line)

    def test_switch(self):
        import noticed
        text = "int\nF(int a)\n{\n\tint x = a + 1; // one more\n\tG(x);\n\treturn x;\n}\n"
        found, without = noticed.places("a.cpp", text, {4, 5})
        self.assertEqual([(p.line, p.function, p.new[0] % 7 + p.new[1]) for p in found], [(4, "F", "\tint x = Noticed(7, a + 1); // one more")])
        self.assertEqual(without, [5])

    def test_search(self):
        import concurrent.futures
        import noticed
        hits = {k: {"s%d_seed1" % s for s in range(1, 20)} for k in range(8)}
        sees = {0: {"s1_seed1"}, 1: {"s15_seed1"}, 2: set(), 3: {"s2_seed1"}, 4: {"s19_seed1"}, 5: set(), 6: {"s3_seed1"}, 7: {"s9_seed1"}}

        def play(run, on):
            return any(run in sees[k] for k in on)
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            left = noticed.one_by_one(play, hits, 3, pool)
            self.assertEqual(left, {1, 2, 4, 5, 7})
            self.assertEqual(noticed.together(play, hits, left, 3, pool), {2, 5})
            hits[1] = {"s1_seed1", "s2_seed1"}  # it was alone in all of them already
            self.assertEqual(noticed.together(play, hits, {1}, 3, pool), {1})


class ArgumentStructs(unittest.TestCase):
    """fields.py: a new struct that only carries arguments is read as the arguments."""
    OLD = "void\nf(CCar *car, int n)\n{\n\tif(car->Hit(LEFT, 2.0f))\n\t\tcar->Open(LEFT, DOOR_L);\n\tone();\n\tif(car->Hit(RIGHT, 2.0f))\n\t\tcar->Open(RIGHT, DOOR_R);\n}\n"
    STRUCT = "struct CDoor\n{\n\tint32 part;\n\teDoors door;\n};\n\n"
    HELPER = "static void\nhit(CCar *car, const CDoor &d, int n)\n{\n\tif(car->Hit(d.part, 2.0f))\n\t\tcar->Open(d.part, d.door);\n}\n\n"
    CALLS = "void\nf(CCar *car, int n)\n{\n\thit(car, { LEFT, DOOR_L }, n);\n\tone();\n\thit(car, { RIGHT, DOOR_R }, n);\n}\n"

    def differences(self, struct=None, helper=None, calls=None, old=None):
        import logic
        new = (struct or self.STRUCT) + (helper or self.HELPER) + (calls or self.CALLS)
        with mock.patch.object(logic, "harmless", lambda *a: frozenset()):
            return logic.check(["a.cpp"], texts_of={"a.cpp": (old or self.OLD, new)})

    def test_the_same_step_is_followed(self):
        import fields
        self.assertEqual(self.differences(), [])
        new = self.STRUCT + self.HELPER + self.CALLS
        got = fields.apart(self.OLD, new)
        self.assertEqual(got.count("\n"), new.count("\n"))  # every line where it was
        self.assertIn("hit(CCar *car, int32 d__part, eDoors d__door, int n)", got)
        self.assertNotIn("CDoor", got)

    def test_planted_faults_are_found(self):
        for a, b in (("{ RIGHT, DOOR_R }", "{ RIGHT, DOOR_L }"), ("{ RIGHT, DOOR_R }", "{ LEFT, DOOR_R }"), ("{ RIGHT, DOOR_R }", "{ RIGHT }")):
            self.assertTrue(self.differences(calls=self.CALLS.replace(a, b)), b)
        self.assertTrue(self.differences(helper=self.HELPER.replace("d.part, d.door", "d.door, d.part")))
        self.assertTrue(self.differences(struct=self.STRUCT.replace("\tint32 part;\n\teDoors door;", "\teDoors door;\n\tint32 part;")))

    def test_other_uses_are_not_followed(self):
        import fields
        new = self.STRUCT + self.HELPER + self.CALLS
        for a, b in (("const CDoor &d", "CDoor &d"), ("const CDoor &d", "CDoor d"), ("Hit(d.part, 2.0f)", "Hit(g(d), 2.0f)"),
                     ("{ LEFT, DOOR_L }", "{ next(), DOOR_L }"), ("{ LEFT, DOOR_L }", "{ i++, DOOR_L }"), ("{ LEFT, DOOR_L }", "kept"),
                     ("\tone();", "\tCDoor kept = { LEFT, DOOR_L };"), ("\tone();", "\tvoid *p = hit;"), ("int32 part;", "int32 part[2];")):
            self.assertIn(a, new)
            self.assertEqual(fields.apart(self.OLD, new.replace(a, b)), new.replace(a, b), b)
        self.assertEqual(fields.apart(self.OLD + "\n// x\nint CDoor;\n", new), new)  # the name was there
        self.assertEqual(fields.apart(self.OLD + "void hit(int);\n", new), new)

    def test_a_value_keeps_its_type(self):
        import fields
        seen = "void f(float x, int n, uint32 u, double y)\n{\n\tCVector pos;\n}\n"
        for kind, value in (("int32", "CAR_DOOR"), ("uint8", "CAR_DOOR"), ("int32", "5"), ("int32", "0x1F"), ("bool", "true"), ("eDoors", "DOOR_L"),
                            ("float", "0.5f"), ("float", "-1.0f"), ("float", "x"), ("uint32", "u"), ("CVector", "pos"), ("CPed *", "ped"), ("CPed *", "nil")):
            self.assertTrue(fields.keeps(kind, value, seen), (kind, value))
        for kind, value in (("float", "5"), ("float", "0.1"), ("float", "n"), ("float", "y"), ("float", "SIZE"), ("double", "0.5f"), ("double", "x"), ("uint32", "5"),
                            ("uint32", "n"), ("int64", "n"), ("int32", "5u"), ("int32", "0.5"), ("float", "x*n"), ("CVector", "x")):
            self.assertFalse(fields.keeps(kind, value, seen), (kind, value))
        seen = "void f(float step)\n{\n\tCVector dir = a - b;\n\tCVector p = o + i*step*dir;\n\tCVector q = o + i/8.0f*dir;\n%s}\n"
        self.assertTrue(fields.keeps("CVector", "dir", seen % ""))  # a product declares nothing
        self.assertTrue(fields.keeps("CVector", "dir", seen % "\tfloat a = A->m_fMass*dir;\n"))  # nor does one with a member in front
        for more in ("\tfloat *dir;\n", "\tfloat dir = 0.0f;\n", "\tuse(1, float *dir);\n", "\tif(x) step *dir;\n"):
            self.assertFalse(fields.keeps("CVector", "dir", seen % more), more)

    def test_an_enum_is_a_plain_field(self):
        import replayed
        left = lambda enum: replayed.outside("int a;\n", replayed.without_plain_structs("int a;\n", self.STRUCT + "int a;\n", lambda n: False, enum))  # noqa: E731
        self.assertIsNone(left(lambda n: n == "eDoors"))
        self.assertIsNotNone(left(lambda n: False))


class Names(unittest.TestCase):
    """names.py: `Roll` and `CPed::Roll` inside a member function of CPlayer, which inherits from CPed."""
    H = "class CEntity\n{\npublic:\n\tvirtual void Move(void);\n\tvoid Stand(void);\n};\nclass CPed : public CEntity\n{\npublic:\n\tstatic void Roll(int a, void *b);\n\tvoid Move(void);\n};\n"
    P = "class CPlayer : public CPed\n{\npublic:\n\tint m_n;\n\tvoid Go(void);\n};\n"
    PED = "void\nCPed::Roll(int a, void *b)\n{\n\tb = nil;\n}\n"
    GO = "void\nCPlayer::Go(void)\n{\n\tif(m_n)\n\t\t%s;\n}\n"

    def go(self, a, b, h=None, p=None, before="", ped=None, more=""):
        """What logic.py says of a step from call a to call b."""
        import logic
        import names
        import replayed
        old, new = before + self.GO % a, before + self.GO % b
        texts = {"src/h.h": h or self.H, "src/p.h": p or self.P, "src/ped.cpp": ped or self.PED, "src/more.cpp": more}
        there = {c: names.Classes(lambda w, t=t: {f: x for f, x in dict(texts, **{"src/a.cpp": t}).items() if w in x}) for c, t in (("old", old), ("new", new))}
        with mock.patch.object(replayed, "show", lambda commit, f: {"old": old, "new": new}[commit]), mock.patch.object(names, "classes", lambda c: there[c]), \
                mock.patch.object(names.guard, "git", lambda *a, **k: None):
            return bool(logic.check(["src/a.cpp"], "old", "new"))

    def test_one_function(self):
        for a, b in (("Use(Roll)", "Use(CPed::Roll)"), ("Use(&CPed::Roll)", "Use(&Roll)"), ("Roll(1, this)", "CPed::Roll(1, this)"), ("Stand()", "CEntity::Stand()")):
            self.assertFalse(self.go(a, b), (a, b))
        self.assertTrue(self.go("Use(Roll)", "Use(COther::Roll)"))
        self.assertTrue(self.go("Use(Roll)", "Use(CEntity::Roll)"))  # not declared there

    def test_hidden(self):
        a, b = "Use(Roll)", "Use(CPed::Roll)"
        for member in ("void Roll(int a);", "int Roll;", "enum { Roll };", "typedef int Roll;"):  # by the own class
            self.assertTrue(self.go(a, b, p=self.P.replace("int m_n;", "int m_n;\n\t" + member)), member)
        between = "class CMiddle : public CPed\n{\npublic:\n\tstatic void Roll(int a, void *b);\n};\n" + self.P.replace("public CPed", "public CMiddle")
        self.assertTrue(self.go(a, b, p=between))
        self.assertFalse(self.go(a, b, p=between.replace("Roll", "Fall")))
        two = "class CRoller\n{\npublic:\n\tvoid Roll(void);\n};\n" + self.P.replace("public CPed", "public CPed, public CRoller")
        self.assertTrue(self.go(a, b, p=two))
        local = "{ int Roll = 1; Use(%s); }"
        self.assertTrue(self.go(local % "Roll", local % "CPed::Roll"))
        for text in ("static void Roll(int a, void *b);\n", "#define Roll Fall\n", "int Roll;\n"):  # by the file
            self.assertTrue(self.go(a, b, before=text), text)
            self.assertTrue(self.go(a, b, more=text), text)
        helper = "static void\nHelp(void)\n{\n\tRoll(1, nil);\n}\n"
        self.assertTrue(self.go("CPed::Roll(1, nil)", "Help()", before=helper))

    def test_a_virtual_function(self):
        """`CPed::Move()` goes past the function that overrides it."""
        self.assertTrue(self.go("Move()", "CPed::Move()"))
        self.assertTrue(self.go("Move()", "CEntity::Move()"))
        p = self.P.replace("int m_n;", "int m_n;\n\tvoid Move(void);")
        self.assertTrue(self.go("Move()", "CPlayer::Move()", p=p))  # the own class: a class derived from it may override it
        self.assertFalse(self.go("Go()", "CPlayer::Go()"))

    def test_virtual_in_another_class(self):
        """`Stand` is virtual in a class that CPlayer has nothing to do with."""
        self.assertFalse(self.go("Go()", "CPlayer::Go()", more="class COther\n{\n\tvirtual void Go(void);\n};\n"))
        self.assertTrue(self.go("Go()", "CPlayer::Go()", h=self.H.replace("\tvoid Stand(void);", "\tvoid Stand(void);\n\tvirtual void\n\t\tGo(void);")))

    def test_unreadable_classes(self):
        for p in (self.P.replace("public CPed", "public List<CPed>"), self.P + self.P, self.P.replace("class CPlayer", "class CNobody")):
            self.assertTrue(self.go("Use(Roll)", "Use(CPed::Roll)", p=p))


class NeverTogether(unittest.TestCase):
    """A type name that a file of another sound system has, too."""
    H = "#pragma once\n\nstruct tEntry\n{\n\tint a;\n};\n"
    A = "#include \"common.h\"\n#ifdef AUDIO_OAL\n#include \"x.h\"\nvoid f(void) {}\n#endif\n"
    B = "#define W\n#ifdef AUDIO_MSS\nstruct tEntry\n{\n\tfloat b;\n};\n#endif\n"

    def go(self, a=None, b=None, other="src/b.cpp", second=None):
        import splits
        parts = {"src/a.cpp": self.A if a is None else a, "src/a2.cpp": second or self.A}
        there = {"src/x.h": self.H, other: self.B if b is None else b}
        return splits.elsewhere("src/x.h", self.H, parts, None, lambda w, tip: {f: t for f, t in there.items() if w in t}, ["src/x.h"])

    def test_it(self):
        self.assertIsNone(self.go())
        swap = lambda t: t.replace("OAL", "?").replace("MSS", "OAL").replace("?", "MSS")  # noqa: E731
        self.assertIsNone(self.go(swap(self.A), swap(self.B), second=swap(self.A)))
        self.assertIsNone(self.go(b=self.B + "/* struct\n */\n"))
        for why, kw in (("no #if", dict(b=self.B.replace("#ifdef AUDIO_MSS\n", "").replace("#endif\n", ""))), ("the same setting", dict(b=self.B.replace("MSS", "OAL"))),
                        ("not whole", dict(b="int n;\n" + self.B)), ("behind it", dict(b=self.B + "int n;\n")), ("in the #else", dict(b=self.B.replace("#ifdef AUDIO_MSS\n", "#ifdef AUDIO_MSS\n#else\n"))),
                        ("#ifndef", dict(b=self.B.replace("ifdef", "ifndef"))), ("another setting", dict(b=self.B.replace("AUDIO_MSS", "RW_GL3"))), ("a header", dict(other="src/b.h")),
                        ("ours not whole", dict(a="int n;\n" + self.A)), ("one of ours not", dict(second="void g(void) {}\n")), ("ours has nothing", dict(a="")),
                        ("both, ours in the other's too", dict(a=self.A.replace("void f(void) {}", "#ifdef AUDIO_MSS\nvoid f(void) {}\n#endif")))):
            self.assertIn("tEntry is declared in", self.go(**kw) or "", why)


class OneEndInTwoHalves(unittest.TestCase):
    """A call whose last arguments and `);` stand in both halves of an #if, as in CCollision::ProcessColModels (copies.py)"""
    CALL = "\t\t\tpoints[i].Set(0, 0,\n#ifdef FIX_BUGS\n\t\t\t\tb[at[j]].surface, b[at[j]].piece);\n#else\n\t\t\t\tb[j].surface, b[j].piece);\n#endif\n"
    OLD = "void\nBig(int *at, int n)\n{\n\tint i, j;\n\tfor(i = 0; i < n; i++){\n%s\t\tfor(j = 0; j < n; j++)\n\t\t\tif(Hit(i, j)){\n" + CALL + "\t\t\t\tGo(i);\n\t\t\t}\n%s\t}\n}\n"
    LOOP = "\t\tfor(j = 0; j < n; j++)\n\t\t\tMore(j);\n"
    HELP = "static void\nMoreOfAll(int j, int n)\n{\n\tfor(j = 0; j < n; j++)\n\t\tMore(j);\n}\n\n"
    NOW = "\t\tMoreOfAll(j, n);\n"

    def lost(self, old, new):
        return [(x.helper, x.argument) for x in copies.lost(old, new)]

    def test_right(self):
        for before, after in ((True, False), (False, True)):  # every loop behind the helper sets j first
            old, new = (self.OLD % tuple(x if y else "" for y in (before, after)) for x in (self.LOOP, self.NOW))
            self.assertEqual(self.lost(old, self.HELP + new), [], (before, after))

    def test_read_afterwards(self):
        for line in ("\t\tUse(j);\n", "\t\tn += j;\n", self.CALL):
            for sets, reads in (("", line), (line, "")):
                old, new = (self.OLD % (sets, x + reads) for x in (self.LOOP, self.NOW))
                if reads or line in sets:
                    self.assertTrue(self.lost(old, self.HELP + new) or not reads, line)
        for one, two in (("j", "0"), ("0", "j")):  # read in one half only
            call = "\t\tPut(\n#ifdef X\n\t\t\t%s);\n#else\n\t\t\t%s);\n#endif\n" % (one, two)
            old, new = (self.OLD % ("", x + call) for x in (self.LOOP, self.NOW))
            self.assertTrue(self.lost(old, self.HELP + new), call)

    HIT = "static bool\nHits(int n)\n{\n\tbool hit = false;\n\tint j;\n\tfor(j = 0; j < n; j++)\n\t\tif(Has(j)) hit = true;\n\treturn hit;\n}\n\n"
    HITS = "void\nBig(int n)\n{\n\tint i, j;\n\tfor(i = 0; i < n; i++){\n\t\tbool hit = false;\n%s%s%s\t}\n%s}\n"

    def hits(self, call="\t\tif(Hits(n))\n\t\t\thit = true;\n", front="", behind="", end=""):
        old = self.HITS % (front, "\t\tfor(j = 0; j < n; j++)\n\t\t\tif(Has(j)) hit = true;\n", behind, end)
        return self.lost(old, self.HIT + self.HITS % (front, call, behind, end))

    def test_in_the_head_of_an_if(self):
        """The next round of the loop ends inside the head where the helper is called."""
        first = "\t\tfor(j = 0; j < 3; j++)\n\t\t\tGo(j);\n"
        for call in ("\t\tif(Hits(n))\n\t\t\thit = true;\n", "\t\tif(n > 1 && Hits(n))\n\t\t\thit = true;\n", "\t\thit = Or(hit, Hits(n));\n"):
            for kw in (dict(), dict(front=first), dict(behind=first), dict(front=first, behind=first, end=first)):
                self.assertEqual(self.hits(call, **kw), [], (call, kw))
        for call, kw in (("\t\tif(Hits(n))\n\t\t\thit = true;\n", dict(front="\t\tGo(j);\n")), ("\t\tif(Hits(n))\n\t\t\thit = true;\n", dict(behind="\t\tGo(j);\n")), ("\t\tif(Hits(n))\n\t\t\thit = true;\n", dict(end="\tGo(j);\n")),
                         ("\t\tif(j > 1 && Hits(n))\n\t\t\thit = true;\n", dict()), ("\t\tif(Hits(n) && j > 1)\n\t\t\thit = true;\n", dict()), ("\t\thit = Or(hit, Hits(n), j);\n", dict()), ("\t\thit = Or(j, Hits(n));\n", dict()),
                         ("\t\tif(Hits(n))\n\t\t\thit = j > 1;\n", dict()), ("\t\tif(Hits(n))\n\t\t\thit = true;\n", dict(front="\t\tif(n > 1) j = 0;\n", behind="\t\tif(n > 1) Go(j);\n"))):
            self.assertTrue(self.hits(call, **kw), (call, kw))

    def test_the_call_itself(self):
        """The helper itself is called with an end in both halves: its arguments stay where they are."""
        two = "\t\tMoreOfAll(j,\n#ifdef X\n\t\t\tn);\n#else\n\t\t\tn-1);\n#endif\n\t\tUse(j);\n"
        self.assertTrue(self.lost(self.OLD % ("", self.LOOP + "\t\tUse(j);\n"), self.HELP + self.OLD % ("", two)))

    def test_what_changes(self):
        text = "{\n" + self.CALL + "}\n"
        now = copies.one_end(text)
        self.assertEqual((len(now), now.count("\n"), now.count("(") - now.count(")"), now.count(";")), (len(text), text.count("\n"), 0, 1))
        self.assertEqual([i for i, (a, b) in enumerate(zip(text, now)) if a != b], [text.index(");"), text.index(");") + 1])

    def test_left_alone(self):
        for why, a, b in (("only one half", "#else\n\t\t\t\tb[j].surface, b[j].piece);\n", ""), ("an #elif", "#else", "#elif defined X"), ("a second statement", ".piece);\n#else", ".piece); Go(j);\n#else"),
                          ("sets something", "b[at[j]].piece);", "k = j);"), ("counts up", "b[at[j]].piece);", "j++);"), ("a block", "b[j].piece);", "b[j].piece); {"), ("a line that goes on", ".surface, b[at", ".surface, \\\n b[at"),
                          ("no semicolon", "b[at[j]].piece);", "b[at[j]].piece)"), ("one bracket more", "b[at[j]].piece);", "b[at[j]].piece));"), ("one bracket fewer", "b[j].piece);", "(b[j].piece);"),
                          ("closes and opens", "b[at[j]].piece);", "1), Set(2);"), ("a choice", "b[at[j]].piece);", "j ? 1 : 2);"), ("begins a call", "0, 0,\n", "0, 0)\n"), ("two calls deep", "Set(0, 0,", "Set(0, Get(0,")):
            text = "{\n" + self.CALL + "}\n"
            self.assertEqual(text.count(a), 1, a)
            text = text.replace(a, b)
            self.assertEqual(copies.one_end(text), text, why)
        text = "{\n" + self.CALL + "}\n"
        self.assertEqual(copies.one_end(text, {"Set"}), text)
        self.assertNotEqual(copies.one_end(text, {"Reset"}), text)


class NeverInOneBuild(unittest.TestCase):
    """glfw.cpp and win.cpp have the same names, and no build compiles both."""
    GL, D3D = "if defined RW_GL3 && !defined LIBRW_SDL2", "if defined RW_D3D9 || defined RWLIBS || defined __MWERKS__"
    A = "#%s\n#include \"x.h\"\nRwInt32 GcurSel;\nRwChar **\nToArgv(void)\n{\n\treturn 0;\n}\n#endif\n" % GL
    B = "#%s\n#include \"winShared.h\"\nRwInt32 GcurSel = 0;\nRwChar **\nToArgv(void)\n{\n\treturn 0;\n}\n#endif\n" % D3D
    H = "#pragma once\nextern RwInt32 GcurSel;\n"

    def go(self, a=None, b=None, more=None, plain=False):
        import splits
        there = {"src/win.cpp": self.B if b is None else b, "src/winShared.h": self.H, **(more or {})}
        find = lambda w, tip: {f: t for f, t in there.items() if w.lower() in t.lower()}  # noqa: E731
        family = {"src/glfw.cpp": self.A if a is None else a, "src/glfwVideo.cpp": self.A, "src/x.h": "extern RwInt32 GcurSel;\n"}
        family = set(family) if plain else family
        return bool(splits.name_is_taken(["GcurSel"], family, None, find, lambda names: {})), bool(splits.used_elsewhere(["ToArgv"], family, None, find, lambda names: {}))

    def test_right(self):
        self.assertEqual(self.go(), (False, False))
        for cond in ("ifdef RW_D3D9", "if defined RW_D3D9", "if defined(RW_D3D9) || defined ( RWLIBS )", "if defined RW_D3D9 && defined ANY"):
            self.assertEqual(self.go(b=self.B.replace(self.D3D, cond)), (False, False), cond)
        self.assertEqual(self.go(a=self.A.replace(self.GL, "ifdef RW_GL3")), (False, False))

    def test_wrong(self):
        for cond in ("ifndef RW_D3D9", "if !defined RW_D3D9", "if defined RW_D3D9 || defined ANY", "if defined RW_D3D9 || !defined RW_GL3", "ifdef RW_GL3", "ifdef _WIN32", "if (defined RW_D3D9 || defined ANY) && defined SOME",
                     "if RW_D3D9", "if defined RW_D3D9 || 1", "if 0", self.GL, "if defined RW_D3D9 && defined RW_GL3"):
            self.assertEqual(self.go(b=self.B.replace(self.D3D, cond)), (True, True), cond)
        for cond in ("ifndef RW_GL3", "if defined RW_GL3 || defined ANY", "if !defined LIBRW_SDL2", "ifdef LIBRW", self.D3D, "if defined RW_GL3 && defined RW_D3D9"):
            self.assertEqual(self.go(a=self.A.replace(self.GL, cond)), (True, True), cond)
        self.assertEqual(self.go(plain=True), (True, True), "without the texts nobody knows")
        for b in (self.B + "int n;\n", "int n;\n" + self.B, self.B.replace("#include", "#else\n#include"), self.B.replace("#include", "#elif defined ANY\n#include"), self.B.replace("#" + self.D3D + "\n", "").replace("#endif\n", "")):
            self.assertEqual(self.go(b=b), (True, True), b)

    def test_a_header(self):
        gl = {"src/other.cpp": "#ifdef RW_GL3\n#include \"winShared.h\"\nint n;\n#endif\n"}
        for more in (gl, {"src/other.cpp": "#include \"winShared.h\"\n"}, {"src/all.h": "#include \"winShared.h\"\n"}, {"src/other.cpp": "#include \"../win/WINSHARED.H\"\n"}):
            self.assertEqual(self.go(more=more), (True, False), more)
        self.assertEqual(self.go(b=self.B.replace('#include "winShared.h"\n', "")), (True, False), "nobody includes it")
        self.assertEqual(self.go(more={"src/winVideo.cpp": self.B}), (False, False))


class InBothHalves(unittest.TestCase):
    """A static function that stands in the #if and in its #else loses `static` in both, and one line declares it."""
    KEYS = "#ifndef X11\nstatic void\nInitKeys(void)\n{\n\tn = 1;\n}\n#else\nstatic void\nInitKeys(void)\n{\n\tn = 2;\n}\n#endif\n"
    USE = "void\nBig(void)\n{\n\tInitKeys();\n}\n"
    HEAD = "#pragma once\nvoid InitKeys(void);\n"

    def go(self, header=None, old=None, keys=None, big=None):
        import splits
        inc = '#include "Shared.h"\n'
        text, parts, found, why = splits.shared_functions("src/Shared.h", header or self.HEAD, (old or self.KEYS) + self.USE,
                                                          {"src/a.cpp": inc + (big or self.USE), "src/b.cpp": inc + (self.KEYS.replace("static ", "") if keys is None else keys)})
        return why, found, parts["src/b.cpp"], text

    def test_right(self):
        why, found, keys, text = self.go()
        self.assertEqual((why, found, keys.split("\n", 1)[1]), (None, ["InitKeys"], self.KEYS))
        self.assertNotIn("InitKeys", text)
        for a, b in (("#ifndef X11", "#ifdef X11"), ("#ifndef X11", "#if defined X11"), ("#ifndef X11", "#if A > 2")):
            old = self.KEYS.replace(a, b)
            self.assertIsNone(self.go(old=old, keys=old.replace("static ", ""))[0], b)

    def test_faults(self):
        new = self.KEYS.replace("static ", "")
        first, second = new.split("#else\n")
        for why, kw in (("one changed", dict(keys=new.replace("n = 2", "n = 3"))), ("the first changed", dict(keys=new.replace("n = 1", "n = 3"))), ("one keeps static", dict(keys=first + "#else\nstatic " + second)),
                        ("the first keeps static", dict(keys="#ifndef X11\nstatic " + new.split("\n", 1)[1])), ("turned round", dict(keys=new.replace("ifndef", "ifdef"))),
                        ("swapped", dict(keys=new.replace("n = 1", "n = 3").replace("n = 2", "n = 1").replace("n = 3", "n = 2"))), ("one is gone", dict(keys=first + "#endif\n")),
                        ("the other is gone", dict(keys="#ifdef X11\n" + second)), ("there three times", dict(keys=new + first + "#endif\n")),
                        ("only in one half", dict(header="#pragma once\n#ifndef X11\nvoid InitKeys(void);\n#endif\n")), ("another type", dict(header=self.HEAD.replace("void Init", "int Init"))),
                        ("another argument", dict(header=self.HEAD.replace("(void)", "(int a)"))), ("twice", dict(header=self.HEAD + "void InitKeys(void);\n"))):
            self.assertTrue(self.go(**kw)[0], why)
        for why, old in (("another type in one half", self.KEYS.replace("#else\nstatic void", "#else\nstatic int")), ("one not static", self.KEYS.replace("#else\nstatic ", "#else\n")), ("one inline", self.KEYS.replace("#else\nstatic ", "#else\nstatic inline ")),
                         ("an #elif", self.KEYS.replace("#else", "#elif defined Y")), ("two that may both be on", self.KEYS.replace("#else", "#endif\n#ifdef Y")),
                         ("three", self.KEYS.replace("#else", "#elif defined Y\nstatic void\nInitKeys(void)\n{\n\tn = 5;\n}\n#else")), ("the same in both", self.KEYS.replace("n = 2", "n = 1")),
                         ("one deeper", self.KEYS.replace("#else\n", "#else\n#ifdef Y\n").replace("#endif\n", "#endif\n#endif\n"))):
            self.assertTrue(self.go(old=old, keys=old.replace("static ", ""))[0], why)

    def test_one_of_them_on_a_single_line(self):
        """`static void _psInitializeVibration() {}` in the #else, as in glfw.cpp"""
        old = self.KEYS.replace("InitKeys(void)\n{\n\tn = 2;\n}", "InitKeys(void) {}").replace("static void\nInitKeys(void) {}", "static void InitKeys(void) {}")
        new = old.replace("static ", "")
        self.assertIn("void InitKeys(void) {}\n#endif", new)
        why, found, keys, text = self.go(old=old, keys=new)
        self.assertEqual((why, found, keys.split("\n", 1)[1]), (None, ["InitKeys"], old))
        self.assertNotIn("InitKeys", text)
        first, second = new.split("#else\n")
        for why, keys in (("does something", new.replace("{}", "{ n = 2; }")), ("keeps static", first + "#else\nstatic " + second), ("is gone", first + "#endif\n"), ("the other is gone", "#ifdef X11\n" + second),
                          ("turned round", new.replace("ifndef", "ifdef")), ("one more", new + "void InitKeys(void) {}\n"), ("another argument", new.replace("InitKeys(void) {}", "InitKeys(int) {}")), ("the first changed", new.replace("n = 1", "n = 3"))):
            self.assertTrue(self.go(old=old, keys=keys)[0], why)
        for why, was in (("one not static", old.replace("#else\nstatic ", "#else\n")), ("one inline", old.replace("#else\nstatic ", "#else\nstatic inline ")), ("both may be on", old.replace("#else", "#endif\n#ifdef Y")), ("an #elif", old.replace("#else", "#elif defined Y")),
                         ("another type", old.replace("#else\nstatic void", "#else\nstatic int")), ("three", old + "static void InitKeys(void) {}\n")):
            self.assertTrue(self.go(old=was, keys=was.replace("static ", ""))[0], why)


class CasesBesideAnIfOfTwoFunctions(unittest.TestCase):
    """Recipe C where an #if begins in one function and ends in the next one, as in Script6.cpp"""
    OLD = "int8 CScript::Go(int32 command)\n{\n\tswitch(command){\n\tcase RED:\n\t\tpCar->Paint(1);\n\t\treturn 0;\n\tcase BLUE:\n\t\tpCar->Paint(2);\n\t\treturn 0;\n" \
          "#if VERSION > 2\n\tcase LATE:\n\t\tpCar->Paint(5);\n\t\treturn 0;\n\tdefault: Stop();\n\t}\n\treturn -1;\n}\n\n" \
          "int8 CScript::GoOn(int32 command)\n{\n\tswitch(command){\n#endif\n\tcase GREEN:\n\t\tpCar->Paint(3);\n\t\treturn 0;\n\tdefault: Stop();\n\t}\n\treturn -1;\n}\n"

    def go(self, colour, before, number, old=None):
        import cases
        old, name = old or self.OLD, "Paint" + colour.title()
        lines = "\t\tpCar->Paint(%d);\n\t\treturn 0;\n" % number
        new = old.replace("\tcase %s:\n%s" % (colour, lines), "\tcase %s:\n\t\treturn %s();\n" % (colour, name))
        self.assertNotEqual(old, new)
        helper = "int8 CScript::%s(void)\n{\n%s}\n\n" % (name, lines.replace("\t\t", "\t"))
        return cases.look(old, new.replace(before, helper + before, 1), "CScript::" + name)

    def test_it(self):
        first, second = "int8 CScript::Go(int32", "int8 CScript::GoOn("
        self.assertEqual(self.go("BLUE", first, 2), "case BLUE :")
        self.assertEqual(self.go("GREEN", first, 3), "#endif case GREEN :", "above both: with VERSION 1 they are one function")
        self.assertEqual(self.go("LATE", second, 5), "case LATE :")

    def test_the_new_function_stands_under_the_same_ifs(self):
        import cases
        for colour, before, number in (("GREEN", "int8 CScript::GoOn(", 3), ("BLUE", "int8 CScript::GoOn(", 2), ("LATE", "int8 CScript::Go(int32", 5)):
            with self.assertRaisesRegex(cases.Refused, "under the same #ifs"):
                self.go(colour, before, number)

    def test_never_with_an_else(self):
        import cases
        old = self.OLD.replace("#if VERSION > 2\n\tcase LATE", "#if VERSION < 1\n\tcase SOON: return 0;\n#else\n\tcase LATE")
        with self.assertRaisesRegex(cases.Refused, "with an #else"):
            self.go("BLUE", "int8 CScript::Go(int32", 2, old)


class WholeMessages(unittest.TestCase):
    """What several compilers say at the same time is not mixed (whole.py)."""
    SLOW = "import sys, time\nfor w in ['src/%s.cpp:1:', ' warning:', ' unused', '\\n'] * 40:\n    sys.stderr.write(w.replace('%s', sys.argv[1])); sys.stderr.flush(); time.sleep(0.001)\nsys.exit(int(sys.argv[2]))\n"
    MAKE = "import subprocess, sys\nps = [subprocess.Popen(sys.argv[1:] + [str(i), '0']) for i in range(6)]\nsys.exit(max(p.wait() for p in ps))\n"

    def test_it(self):
        with tempfile.TemporaryDirectory() as d:
            slow, make = os.path.join(d, "slow.py"), os.path.join(d, "make.py")
            for path, text in ((slow, self.SLOW), (make, self.MAKE)):
                with open(path, "w") as f:
                    f.write(text)
            whole = os.path.join(os.path.dirname(os.path.abspath(machine.__file__)), "whole.py")
            code, lines = machine.said_by([sys.executable, make, sys.executable, whole, sys.executable, slow], d)
            self.assertEqual((code, len(lines)), (0, 240))
            self.assertEqual(set(lines), {"src/%d.cpp:1: warning: unused" % i for i in range(6)})
            self.assertEqual(machine.said_by([sys.executable, whole, sys.executable, slow, "7", "3"], d)[0], 3)

    def test_make_starts_the_compilers_through_it(self):
        for v in machine.in_one_piece():
            self.assertRegex(v, r'^(CC|CXX)=".*" ".*whole\.py" clang(\+\+)?$')


class UnsetInAHeader(unittest.TestCase):
    """2026-12-26: ModelIndices.h does not compile without common.h, and that stopped a round."""
    def test_it(self):
        import unset
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, "a.h"), "w") as f:
                f.write("inline bool\nIsOne(int16 id)\n{\n\tint n = 1;\n\treturn id == n;\n}\n\ninline int\nTwo(int c)\n{\n\tint w, v;\n\tif(c) { float u; u = 1; }\n\treturn w;\n}\n")
            self.assertEqual({"Two": ["u", "v", "w"]}, unset.warned(None, d, "a.h"))
            self.assertEqual({}, unset.code_of(None, d, "a.h"))


class OnlySeemedUnset(unittest.TestCase):
    """A warning of the old text that the new one no longer gives, with the real compiler."""
    TWO = "void Use(int);\nvoid Get(int *);\nvoid Take(int &);\nvoid\nf(int *c, int n)\n{\n\tint w;\n\tif(c)\n\t\tw = *c;\n\tif(!c)\n\t\tw = 320;\n\tUse(w);\n}\n"
    ONE = TWO.replace("\tif(!c)\n", "\telse\n")

    def go(self, old, new, logic_too=True):
        import logic
        import replayed
        import unset
        cc = unset.compiler()
        with tempfile.TemporaryDirectory() as d:
            roots = {k: os.path.join(d, k) for k in ("old", "new")}
            for k, t in (("old", old), ("new", new)):
                os.makedirs(os.path.join(roots[k], "build"))
                with open(os.path.join(roots[k], "a.cpp"), "w") as h:
                    h.write(t)
            for m in (unset.warned,):
                m.cache_clear()
            raw = lambda cc, root, rel: b"#line 1 \"a.cpp\"\n" + open(os.path.join(root, rel), "rb").read()  # noqa: E731

            def same():
                with mock.patch.object(replayed, "show", lambda commit, f: {"old": old, "new": new}[commit]):
                    return not logic.check(["a.cpp"], "old", "new")
            with mock.patch.object(unset.identical, "preprocess", raw), mock.patch.object(unset, "code_of", lambda cc, root, f: {"f": [root]}), \
                    mock.patch.object(replayed, "compiled_text", lambda text, f: text), mock.patch.object(guard, "git", lambda *a, **k: None):
                return replayed.reads_unset("a.cpp", old, new, lambda: (cc, roots["old"], roots["new"]), True, "new", same if logic_too else lambda: False), dict(unset.warned(cc, roots["new"], "a.cpp"))

    @unittest.skipUnless(os.name == "nt", "needs the compiler of the game's build")
    def test_it(self):
        self.assertEqual(self.go(self.TWO, self.ONE), ([], {}))
        self.assertTrue(self.go(self.TWO, self.ONE, logic_too=False)[0])
        # the warning goes away, and the variable can still be unset
        hole = self.TWO.replace("\tif(!c)\n\t\tw = 320;\n", "")
        for new in (hole.replace("\tUse(w);", "\tGet(&w);\n\tUse(w);"), hole.replace("\tUse(w);", "\tint &r = w;\n\tUse(r);"), hole.replace("\tUse(w);", "\tTake(w);\n\tUse(w);")):
            why, warned = self.go(hole, new)
            self.assertTrue(why, new)
            self.assertEqual(warned, {}, "the compiler does not see it either: " + new)
        import replayed
        real = replayed.only_seemed_unset
        for new, fine in ((hole.replace("\tUse(w);", "\tGet(&w);\n\tUse(w);"), False), (hole.replace("\tUse(w);", "\tint &r = w;\n\tUse(r);"), False), (hole.replace("\tUse(w);", "\tTake(w);\n\tUse(w);"), False),
                          (self.ONE, True)):  # not only logic.py refuses them
            said = []
            with mock.patch.object(replayed, "only_seemed_unset", lambda *a: said.append(real(*a)) or said[-1]):
                self.go(hole if not fine else self.TWO, new)
            self.assertEqual(said, [fine], new)

    @unittest.skipUnless(os.name == "nt", "needs the compiler of the game's build")
    def test_another_value(self):
        hole = self.TWO.replace("\tif(!c)\n\t\tw = 320;\n", "")
        self.assertTrue(self.go(self.TWO, self.ONE.replace("320", "50"))[0])
        zero = self.ONE.replace("int w;", "int w = 0;")
        self.assertEqual(self.go(self.TWO, zero)[0], [])  # both branches set it, so nothing reads the 0
        for a, b in (("\t\tw = 320;", "\t\tn = 320;"), ("\tif(c)\n", "\tUse(w);\n\tif(c)\n"), ("\t\tw = *c;", "\t\tif(n)\n\t\t\tw = *c;"), ("\t\tw = *c;", "\t\tw += *c;")):  # something does
            self.assertEqual(zero.count(a), 1, a)
            self.assertTrue(self.go(self.TWO, zero.replace(a, b))[0], b)
        self.assertTrue(self.go(hole, hole.replace("int w;", "int w = 0;"))[0])
        self.assertTrue(self.go(hole, self.ONE)[0])
        self.assertTrue(self.go(hole, hole.replace("if(c)", "if(c != 0)"))[0])  # still warns


class NotProven(Step):
    """step.py with and without unproven.SWITCH: only the demand for the same machine code goes."""
    go_ = Step.go

    def ask(self, switch=True, judged=([], "2 of 9 lines executed by no known run", []), args=(), **kw):
        import unproven
        kw = dict(dict(verdict="ok", reason="it differs", recipe="E", unready=[("src/a.cpp", "A::B", "x")]), **kw)
        with mock.patch.object(unproven, "SWITCH", switch), mock.patch.object(unproven, "judge", lambda *a, **k: judged), \
                mock.patch("putback.problems", lambda *a, **k: ["no"]):
            return Step.go(self, args=args, **kw)

    def test_only_with_the_switch(self):
        for recipe in "EPGM":
            self.assertEqual((1, True if recipe != "M" else False), self.ask(False, recipe=recipe)[:2], recipe)
            self.assertEqual((0, recipe != "M", False), self.ask(recipe=recipe), recipe)  # not replayed at once: all runs, in a round
            self.assertIn("pending, sensitive (not proven)", self.said)
        self.assertEqual((1, False), self.ask(False, recipe="A")[:2])
        self.assertEqual((0, False, False), self.ask(recipe="A"))
        self.assertIn("pending, sensitive (not proven)", self.said)

    def test_a_better_proof_comes_first(self):
        self.assertEqual(0, self.ask(reason="")[0])
        self.assertNotIn("not proven", self.said)  # identical code
        self.assertEqual(0, self.ask(lines=())[0])
        self.assertNotIn("not proven", self.said)  # replayed lines

    def test_what_stays(self):
        self.assertEqual(1, self.ask(judged=(["reads an unset variable"], "", []))[0])
        self.assertIn("reads an unset variable", self.said)
        self.assertEqual(1, self.ask(random=[("x", 1, 2, "x")], other=["another order"])[0])
        self.assertEqual(1, self.ask(calls=(["F, line 3"], []))[0])
        self.assertEqual(1, self.ask(lost=1)[0])  # a helper that changes its own copy
        self.assertEqual(1, self.ask(switched=([("/DX", "src/a.cpp", True, [(3, "no such name")])], 2, ()))[0])

    def test_what_a_person_has_to_read(self):
        for more in (dict(judged=([], "why", ["logic: F"])), dict(calls=([], ["F, line 3"]))):
            self.assertEqual(1, self.ask(**more)[0])
            self.assertIn("--read-by-eye", self.said)
            self.assertEqual(0, self.ask(args=["--read-by-eye", "both leave at once"], **more)[0])
            self.assertIn("read by eye", self.said)
        self.assertEqual(1, self.ask(judged=([], "why", ["logic: F"]), args=["--read-by-eye", "  "])[0])

    def test_a_split(self):
        for switch, code in ((False, 1), (True, 0)):
            self.assertEqual(code, self.ask(switch, recipe="S", unready=(), untested="no score")[0])

    def test_on_a_mac(self):
        self.assertEqual((0, False, False), self.ask(windows=False))
        self.assertIn("pending, sensitive (not proven)", self.said)

    def test_the_commit(self):
        import step
        with mock.patch.object(step.subprocess, "run") as run, mock.patch.object(step.gate, "pending", lambda *a: []):
            self.assertEqual(0, self.ask(judged=([], "2 of 9 lines executed by no known run", ["logic"]), args=["--commit", "--read-by-eye", "both\n leave"])[0])
            text = [c[0][0] for c in run.call_args_list if c[0][0][:2] == ["git", "commit"]][0][-1]
        self.assertIn("\nNot-proven: 2 of 9 lines executed by no known run\nRead-by-eye: both leave\n", text)
        self.assertIn("\nReplay: pending, sensitive (not proven)\n", text)


for _n in [n for n in dir(Step) if n.startswith("test_")]:  # those run once, in Step
    setattr(NotProven, _n, None)


class WholeCaseInARound(unittest.TestCase):
    """gate.py looks at the commits of Recipe C, and at those of E that rest on putback.py, again."""
    def checked(self, message):
        import gate
        with mock.patch.object(gate, "known", lambda lane: {}), mock.patch.object(gate.identical, "message", lambda c: message), mock.patch.object(gate.members, "of", lambda *a: []), \
                mock.patch.object(gate.identical, "Compiler", mock.MagicMock()), mock.patch.object(gate.wrapped, "in_commit", lambda *a: ""), \
                mock.patch.object(gate.callorder, "of_commits", lambda cs: []), mock.patch.object(gate.unset, "of_commit", lambda x: ""):
            return gate.check_texts("win", ["c" * 40])

    def go(self, message, case="", back="", calls=((), ()), draws=()):
        import gate
        fail = lambda e: mock.MagicMock(side_effect=e)  # noqa: E731
        with mock.patch.object(gate, "known", lambda lane: {}), mock.patch.object(gate.identical, "message", lambda c: message), \
                mock.patch.object(gate.guard, "git", lambda *a: "src/a.cpp"), mock.patch.object(gate.members, "of", lambda *a: []), \
                mock.patch.object(gate.identical, "Compiler", mock.MagicMock()), mock.patch.object(gate.wrapped, "in_commit", lambda *a: ""), \
                mock.patch.object(gate.drawn, "problems", lambda *a: list(draws)), mock.patch.object(gate.callorder, "of_commit", lambda c: calls), \
                mock.patch.multiple(gate, without_names=lambda c: None, on_both_sides=lambda c: None), mock.patch.object(gate.unset, "of_commit", lambda x: ""), \
                mock.patch.object(gate.cases, "check", fail(gate.cases.Refused(case)) if case else lambda *a: "ok"), \
                mock.patch.object(gate.putback, "check", fail(gate.identical.Refused(back)) if back else lambda *a: "ok"):
            return [w for _, w in gate.check_texts("win", ["c" * 40])]

    def test_random_numbers_whose_order_is_not_shown(self):
        for message in ("x\n\nRecipe: E\nReplay: pending, sensitive (random numbers)\n", "x\n\nRecipe: D\n"):
            self.assertIn("several random numbers in one expression", self.go(message, draws=["F, line 3"])[0])
            self.assertEqual([], self.go(message))
        self.assertEqual([], self.go("x\n\nRecipe: E\nEvidence: identical code (MSVC)\n", draws=["F, line 3"]))

    def test_an_unset_variable_that_is_passed_on_is_refused_with_identical_code_too(self):
        import gate
        c = "c" * 40
        with mock.patch.object(gate, "known", lambda lane: {}), mock.patch.object(gate.identical, "message", lambda x: "x\n\nRecipe: E\nEvidence: identical code, pending\n"), \
                mock.patch.object(gate.identical, "check_commits", lambda cc, cs: []), mock.patch.object(gate.identical, "Compiler", mock.MagicMock()), \
                mock.patch.object(gate.guard, "git", lambda *a: "src/a.cpp"), mock.patch.object(gate.members, "of", lambda *a: []), \
                mock.patch.object(gate.wrapped, "in_commit", lambda *a: ""), mock.patch.object(gate, "note", lambda *a: None), mock.patch.object(gate, "one_line", lambda x: "c x"), \
                mock.patch.object(gate.callorder, "of_commits", lambda cs: []), mock.patch.object(gate.unset, "of_commit", lambda x: "`door` may be unset"):
            self.assertEqual([w for _, w in gate.check_texts("win", [c])],
                             ["it passes on a variable that may be unset, which identical code does not excuse: `door` may be unset"])

    def test_every_split_is_compared(self):
        """also one whose lane did not say that its comparison is pending"""
        import gate
        a, b, c, d = ("%s" % x * 40 for x in "abcd")
        said = {a: "x\n\nRecipe: S\n", b: "x\n\nRecipe: E\nEvidence: replayed lines, x\n", c: "x\n\nRecipe: E\nEvidence: replayed lines, x\n", d: "x\n\nRecipe: E\nEvidence: replayed lines, x\n"}
        files, asked = {a: "src/a.cpp\nsrc/b.cpp\n", b: "src/b.cpp\n", c: "src/c.cpp\n", d: "src/a.cpp\n"}, []

        def git(*args):
            if args[0] == "merge-base":
                return None if args[-1] == d else ""  # d is of another branch
            return files.get(args[-3], "src/a.cpp") if args[0] == "diff" else ""

        def compare(cc, commits):
            asked.extend(commits)
            return [(x, "not the same code") for x in commits]
        with mock.patch.object(gate, "known", lambda lane: {}), mock.patch.object(gate.identical, "check_commits", compare), mock.patch.object(gate.identical, "message", said.get), \
                mock.patch.object(gate.guard, "git", git), mock.patch.object(gate.members, "of", lambda *a: []), mock.patch.object(gate.identical, "Compiler", mock.MagicMock()), \
                mock.patch.object(gate, "other_proofs", lambda cs: {x: None for x in cs}), mock.patch.object(gate, "each_alone", lambda f, cs: {}), \
                mock.patch.object(gate, "by_lines", lambda x: "fine"), mock.patch.object(gate.unproven, "found", lambda x: ""), \
                mock.patch.object(gate.splits, "recheck", lambda x: ""), mock.patch.object(gate.callorder, "of_commits", lambda cs: []), mock.patch.object(gate.unset, "of_commit", lambda x: ""):
            bad = dict(gate.check_texts("mac", [a, b, c, d]))
        self.assertEqual([a], asked)
        self.assertEqual([a], list(bad))
        self.assertIn("the newest first: " + b[:10], bad[a])  # what has to go with it
        self.assertNotIn(c[:10], bad[a])
        self.assertNotIn(d[:10], bad[a])

    def test_a_split_that_is_the_same_without_optimisation(self):
        """The played build once drew two random numbers of a function that stayed behind in another order."""
        import gate
        for recipe, seen in (("S", True), ("A", False)):
            known = [{}] + [{"c" * 40: "passed"}] * 9
            with mock.patch.object(gate, "known", lambda lane: known.pop(0)), mock.patch.object(gate.identical, "check_commits", lambda *a: []), \
                    mock.patch.object(gate, "note", lambda *a: None), mock.patch.object(gate.identical, "message", lambda c: "x\n\nRecipe: %s\nEvidence: identical code, pending\n" % recipe), \
                    mock.patch.object(gate.guard, "git", lambda *a: "src/a.cpp"), mock.patch.object(gate.members, "of", lambda *a: []), \
                    mock.patch.object(gate.identical, "Compiler", mock.MagicMock()), mock.patch.object(gate.wrapped, "in_commit", lambda *a: ""), \
                    mock.patch.object(gate.splits, "recheck", lambda c: ""), mock.patch.object(gate.unset, "of_commit", lambda x: ""), mock.patch.object(gate.callorder, "of_commits", lambda cs: [(c, (["F, line 3"], [])) for c in cs]):
                self.assertEqual(seen, any("in another order" in w for _, w in gate.check_texts("win", ["c" * 40])), recipe)

    def test_it(self):
        message = "x\n\nRecipe: C\nPut-back: F put back\n"
        self.assertEqual(self.go(message), [])
        self.assertIn("other words", self.go(message, case="other words")[0])
        self.assertIn("put back", self.go(message, back="not the same code")[0])
        self.assertIn("in another order", self.go(message, calls=(["F, line 3"], []))[0])
        self.assertEqual(self.go(message, calls=([], ["F, line 3"])), [])
        # Recipe E too, with its other rules; and no other recipe may claim it
        import gate
        import unproven
        for switch, judged, more, bad in ((False, ([], "why", []), "", "not allowed"), (True, ([], "why", []), "", ""), (True, (["an unset variable"], "", []), "", "unset"),
                                          (True, ([], "why", ["logic"]), "", "Read-by-eye"), (True, ([], "why", ["logic"]), "Read-by-eye: the same\n", ""),
                                          (True, ([], "why", ["logic"]), "Read-by-eye:  \n", "Read-by-eye")):
            text = "x\n\nRecipe: E\nNot-proven: why\n" + more
            with mock.patch.object(unproven, "SWITCH", switch), mock.patch.object(unproven, "judge", lambda *a: judged), mock.patch.object(gate.guard, "git", lambda *a: text if a[0] == "log" else "src/a.cpp"):
                found = [w for _, w in self.checked(text)]
                self.assertEqual([bad in w for w in found], [True] if bad else [], (switch, judged, more, found))
        for problems, back, recipe, bad in (([], "", "E", ""), ([], "not the same code", "E", "put back"), (["reads an unset variable"], "", "E", "put back"),
                                            ([], "", "P", ""), (["stands at 2 places"], "", "P", "put back"),
                                            ([], "", "M", "put back"), ([], "", "G", "put back")):
            with mock.patch.object(gate.putback, "problems", lambda *a: problems):
                self.assertEqual([bad in w for w in self.go(message.replace("Recipe: C", "Recipe: " + recipe), case="x", back=back)], [True] if bad else [], (problems, back, recipe))


class PackedArguments(unittest.TestCase):
    """packed.py: a function whose arguments a step packs into a struct is compared with them written out."""
    def test_values_from_plain_getters(self):
        """Skidmarks.cpp: `GetForward().x` reads a member through two functions that only return one."""
        import packed
        matrix = "class CMatrix\n{\npublic:\n\tCVector &GetForward(void) { return *(CVector*)&fx; }\n\tconst CVector &GetForward(void) const { return *(CVector*)&fx; }\n};\n"
        place = "class CPlaceable\n{\npublic:\n\tCVector &GetForward(void) { return m_matrix.GetForward(); }\n};\n"
        user = "void\nFoo(void)\n{\n\tx = GetForward();\n\tif(a) return GetForward();\n}\n"

        def go(text, *more, files=None):
            packed.plain_getter.cache_clear()
            try:
                with mock.patch.object(packed.splits, "grep", lambda name, tip=None: files if files is not None else {"a.h": matrix, "b.h": place, "c.cpp": user, **{"d%d.h" % i: m for i, m in enumerate(more)}}):
                    return packed.only_value(text)
            finally:
                packed.plain_getter.cache_clear()
        for good in ("GetForward().x", "car->GetForward().y", "GetForward().x + 1.0f"):
            self.assertTrue(go(good), good)
        for bad, more in (("GetForward(1).x", ""), ("GetForward().x + GetForward(n).y", ""), ("GetForward().Normalise()", ""), ("GetForward().x++", ""),
                          ("GetForward().x", "class A {\n\tfloat GetForward(void) { n++; return x; }\n};\n"),
                          ("GetForward().x", "class A {\n\tfloat GetForward(void) { return n++; }\n};\n"),
                          ("GetForward().x", "class A {\n\tfloat GetForward(void) { return x = 2; }\n};\n"),
                          ("GetForward().x", "class A {\n\tfloat GetForward(void) { return Next(); }\n};\nfloat Next(void) { return n++; }\n"),
                          ("GetForward().x", "class A {\n\tfloat GetForward(int n) { return x; }\n};\n"),
                          ("GetForward().x", "float\nA::GetForward(void)\n{\n\tn = 2;\n\treturn x;\n}\n"),
                          ("GetForward().x", "class A {\n\tfloat GetForward(int n);\n};\n")):
            self.assertFalse(go(bad, more), (bad, more))
        self.assertFalse(go("GetForward().x", files={}))  # nobody has its text
        self.assertFalse(go("GetForward().x", files={"a.h": "class A {\n\tfloat GetForward(void);\n};\n"}))

    def test_a_call_beside_the_packed_values(self):
        """`IsOutside(pPed->GetPosition(), CVector2D(x, y))`, from CarCtrlWeave.cpp and ShadowsCast.cpp."""
        import logic
        old = "static bool\nIsOut(const CVector &pos, float x, float y)\n{\n\treturn pos.x < x || pos.y < y;\n}\n\nvoid\nWeave(CPed *pPed, float x_inf, float y_inf)\n{\n\tif(IsOut(pPed->GetPosition(), x_inf, y_inf))\n\t\tStop();\n}\n"
        body = "(const CVector &pos, const %s &box)\n{\n\treturn pos.x < box.x || pos.y < box.y;"
        was = "(const CVector &pos, float x, float y)\n{\n\treturn pos.x < x || pos.y < y;"
        go = lambda new, before=old: logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (before, new)})  # noqa: E731
        two = old.replace(was, body % "CVector2D").replace(", x_inf, y_inf))", ", CVector2D(x_inf, y_inf)))")
        self.assertEqual(go(two), [])
        fields = "struct Box\n{\n\tfloat x, y;%s\n};\n\n"
        plain = fields % "" + old.replace(was, body % "Box").replace(", x_inf, y_inf))", ", { x_inf, y_inf }))")
        maker = fields % "\n\tBox(float a, float b) : x(a), y(b) { }" + old.replace(was, body % "Box").replace(", x_inf, y_inf))", ", Box(x_inf, y_inf)))")
        self.assertEqual(go(plain), [])
        self.assertEqual(go(maker), [])
        for right, now, then in ((two, "(x_inf, y_inf)", "(y_inf, x_inf)"), (two, "pos.y < box.y", "pos.y < box.x"), (plain, "{ x_inf, y_inf }", "{ y_inf, x_inf }"), (plain, "float x, y", "float y, x"),
                                 (maker, "x(a), y(b)", "x(b), y(a)"), (maker, "x(a)", "x(-a)"), (maker, "Box(x_inf, y_inf)", "Box(y_inf, x_inf)")):
            self.assertEqual(right.count(now), 1)
            self.assertNotEqual(go(right.replace(now, then)), [], then)
        # the call could change what is packed: a member, a variable whose address is known, two calls
        for x in ("m_x", "pPed->m_x", "gX"):
            with_x = [t.replace("(x_inf,", "(%s," % x).replace(", x_inf, y_inf)", ", %s, y_inf)" % x) for t in (old, two)]
            self.assertEqual(go(with_x[1], with_x[0]), [], x)  # GetPosition() only returns a member: a plain getter
            other = [t.replace("pPed->GetPosition()", "pPed->StepAside()") for t in with_x]
            self.assertNotEqual(go(other[1], other[0]), [], x)
        for line in ("\tfloat *p = &x_inf;\n", "\tfloat &p = x_inf;\n"):
            with_it = lambda t: t.replace("pPed->GetPosition()", "pPed->StepAside()").replace("\tif(IsOut", line + "\tif(IsOut")  # noqa: E731
            self.assertNotEqual(go(with_it(two), with_it(old)), [], line)
        outer = [t.replace("pPed->GetPosition()", "pPed->Move(x_inf)") for t in (old, two)]
        self.assertNotEqual(go(outer[1], outer[0]), [])

    def test_a_new_helper_gets_a_struct(self):
        """`HitObject(victim, { shooter, source, point })`: logic.py reads `hit.point` in the helper as `point`."""
        import logic
        old = "void\nCWeapon::Impact(CEntity *shooter, CVector *source, CColPoint *point, CVector2D ahead)\n{\n\tCEntity *victim = Find();\n\tif(victim->IsObject()){\n\t\tPush(shooter, point->point);\n" \
              "\t\tif(source->x > ahead.x)\n\t\t\tSpark(source->x, ahead.y);\n\t\tMark(shooter);\n\t}\n\tDone();\n}\n"
        kind = "struct Hit\n{\n\tCEntity *shooter;\n\tCVector *source;\n\tCColPoint *point;\n\tCVector2D ahead;\n};\n\n"
        helper = "static void\nHitObject(const Hit &hit)\n{\n\tPush(hit.shooter, hit.point->point);\n\tif(hit.source->x > hit.ahead.x)\n\t\tSpark(hit.source->x, hit.ahead.y);\n\tMark(hit.shooter);\n}\n\n"
        call = "\t\tHitObject({ shooter, source, point, ahead });\n"
        block = old[old.index("\t\tPush"):old.index("\t}\n\tDone")]
        new = kind + helper + old.replace(block, call)
        go = lambda t, was=old: logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (was, t)})  # noqa: E731
        self.assertEqual(go(new), [])
        self.assertEqual(go(new.replace("(const Hit &hit)", "(Hit hit)")), [])
        self.assertEqual(go(new.replace("HitObject({", "HitObject(Hit{")), [])
        maker = kind.replace("ahead;\n", "ahead;\n\tHit(CColPoint *p, CEntity *s, CVector *f, CVector2D a) : shooter(s), source(f), point(p), ahead(a) {}\n") + helper + old.replace(block, call.replace("{ shooter, source, point, ahead }", "Hit(point, shooter, source, ahead)"))
        self.assertEqual(go(maker), [])
        # a helper of the helper gets the whole struct
        two = new.replace(helper, helper[:helper.index("\tif(")].replace("HitObject", "PushIt") .rstrip() + "\n}\n\n" + helper.replace("\tPush(hit.shooter, hit.point->point);\n", "\tPushIt(hit);\n"))
        self.assertEqual(go(two), [])
        for why, right, a, b in (("two of one type", new, "{ shooter, source, point, ahead }", "{ victim, source, point, ahead }"), ("another field", new, "Mark(hit.shooter)", "Mark(hit.point)"), ("another part of it", new, "hit.ahead.y", "hit.ahead.x"),
                                 ("the order of the fields", new, "\tCEntity *shooter;\n\tCVector *source;", "\tCVector *source;\n\tCEntity *shooter;"), ("the constructor", maker, "source(f)", "source(s)"), ("its arguments", maker, "Hit(point, shooter,", "Hit(shooter, point,"),
                                 ("a value that calls something", new, "{ shooter,", "{ FindShooter(),"), ("a value that sets something", new, "{ shooter,", "{ shooter = victim,"), ("one too few", new, ", ahead }", " }"),
                                 ("its address", new, "\tMark(hit.shooter);", "\tMark(hit.shooter);\n\tKeep(&hit);"), ("the address of a field", new, "Mark(hit.shooter)", "Mark(&hit.shooter)"), ("a field is set", new.replace("const Hit &hit", "Hit hit"), "\tMark(hit", "\thit.shooter = nil;\n\tMark(hit"),
                                 ("a function of the struct", new, "\tCVector2D ahead;\n", "\tCVector2D ahead;\n\tvoid Turn();\n"), ("a reference to change it by", new, "const Hit &hit", "Hit &hit")):
            self.assertEqual(right.count(a), 1, why)
            self.assertNotEqual(go(right.replace(a, b)), [], why)
        # what the values point to changes between the call and the use
        member = lambda t: t.replace("{ shooter, source", "{ m_pOwner, source").replace("Push(shooter", "Push(m_pOwner").replace("Mark(shooter", "Mark(m_pOwner")  # noqa: E731
        self.assertNotEqual(go(member(new), member(old)), [])

    def test_a_text_in_quotes(self):
        """`Read({ "data\\\\tracks.dat", &pNodes }, 3)`, from Train.cpp."""
        import logic
        import packed
        old = "static void\nRead(Const char *filename, Node **nodes, int n)\n{\n\tLoad(filename, \"r\");\n\t*nodes = Make(n);\n}\n\nvoid\nInit(void)\n{\n" \
              "\tRead(\"data\\\\a.dat\", &pNodes, 3);\n\tRead(\"data\\\\b, (c.dat\", &pNodes_S, 4);\n}\n"
        new = "struct Track\n{\n\tConst char *filename;\n\tNode **nodes;\n};\n\n" + old.replace("Const char *filename, Node **nodes,", "const Track &track,").replace("Load(filename", "Load(track.filename") \
            .replace("*nodes = Make", "*track.nodes = Make").replace('Read("data\\\\a.dat", &pNodes,', 'Read({ "data\\\\a.dat", &pNodes },').replace('Read("data\\\\b, (c.dat", &pNodes_S,', 'Read({ "data\\\\b, (c.dat", &pNodes_S },')
        go = lambda t, was=old: logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (was, t)})  # noqa: E731
        self.assertIn('Read("data\\\\a.dat", &pNodes, 3)', packed.unpacked({"a.cpp": (old, new)})["a.cpp"][1])
        self.assertEqual(go(new), [])
        for a, b in (("a.dat", "b.dat"), ("&pNodes }", "&pNodes_S }"), ('"data\\\\a.dat"', 'Name("data\\\\a.dat")'), ("Load(track.filename", 'Load("filename"'), ('"r"', '"w"')):
            self.assertEqual(new.count(a), 1, a)
            self.assertNotEqual(go(new.replace(a, b)), [], b)
        # it could be written through, or its address compared
        for a, b, now, then in (("Const char *filename", "char *filename", "Const char *filename", "char *filename"),
                                ("\tLoad(filename", "\tif(filename == gLast)\n\t\treturn;\n\tLoad(filename", "\tLoad(track", "\tif(track.filename == gLast)\n\t\treturn;\n\tLoad(track"),
                                ("Load(filename", "Load((char*)filename", "Load(track", "Load((char*)track")):
            self.assertNotEqual(go(new.replace(now, then), old.replace(a, b)), [], b)
        # a new helper
        was = "void\nInit(Node *pNodes)\n{\n\tLoad(\"a.dat\", \"r\");\n\tMake(pNodes);\n}\n"
        kind = "struct Track\n{\n\tconst char *name;\n\tNode *nodes;\n};\n\n"
        now = kind + "static void\nRead(const Track &track)\n{\n\tLoad(track.name, \"r\");\n\tMake(track.nodes);\n}\n\nvoid\nInit(Node *pNodes)\n{\n\tRead({ \"a.dat\", pNodes });\n}\n"
        self.assertEqual(go(now, was), [])
        self.assertNotEqual(go(now.replace("a.dat", "b.dat"), was), [])
        self.assertNotEqual(go(now.replace("const char *name", "char *name"), was), [])
        self.assertNotEqual(go(now.replace("\tLoad(track", "\tif(track.name == gLast)\n\t\tReturn();\n\tLoad(track"), was.replace("\tLoad(", "\tif(\"a.dat\" == gLast)\n\t\tReturn();\n\tLoad(")), [])

    def test_another_function_of_this_name(self):
        """cDMAudio::Report calls cAudioManager::Report, and a file has its own Report()."""
        import packed
        old = {
            "a.h": "class cDMAudio\n{\npublic:\n\tvoid Report(CEntity *a, float x, float y);\n\tvoid Stop(void);\n};\nextern cDMAudio DMAudio;\n",
            "b.h": "class cAudioManager\n{\npublic:\n\tvoid Report(CEntity *a, float x, float y);\n};\nextern cAudioManager AudioManager;\n",
            "a.cpp": "void\ncDMAudio::Report(CEntity *a, float x, float y)\n{\n\tAudioManager.Report(a, x, y);\n}\n",
            "b.cpp": "void\ncAudioManager::Report(CEntity *a, float x, float y)\n{\n\tQueue(a, x);\n\tQueue(a, y);\n}\n",
            "c.cpp": "static void\nReport(CPed *ped)\n{\n\tStop(ped);\n}\n\nvoid\nCPed::Strike(float gx, float gy)\n{\n\tDMAudio.Report(this, gx, gy + 1.0f);\n\tReport(this);\n}\n"}
        find = lambda n: {f: t for f, t in old.items() if n in t}  # noqa: E731

        def go(change, before=old, look=find):
            now = {f: change(f, t) for f, t in before.items()}
            self.assertNotEqual(now, before)
            return {f: a.replace("struct Hit { float x, y; };\n", "").replace("* a", "*a") for f, (_, a) in packed.unpacked({f: (before[f], now[f]) for f in before}, look).items()} == before
        def one(f, t):  # noqa: E306
            """Only that of cDMAudio is packed."""
            if f == "a.h":
                return "struct Hit { float x, y; };\n" + t.replace("float x, float y", "const Hit &hit")
            if f == "a.cpp":
                return t.replace("float x, float y", "const Hit &hit").replace("a, x, y", "a, hit.x, hit.y")
            return t.replace("gx, gy + 1.0f", "Hit{ gx, gy + 1.0f }") if f == "c.cpp" else t
        def both(f, t):  # noqa: E306
            if f == "a.cpp":
                return t.replace("float x, float y", "const Hit &hit").replace("a, x, y", "a, { hit.x, hit.y }")
            return t.replace("float x, float y", "const Hit &hit").replace("(a, x)", "(a, hit.x)").replace("(a, y)", "(a, hit.y)") if f[0] == "b" else one(f, t)
        self.assertTrue(go(one))
        self.assertTrue(go(both))
        # who is called, or which value goes where, has to be what it was
        for f, a, b in (("a.cpp", "hit.x, hit.y", "hit.y, hit.x"), ("b.cpp", "(a, hit.x)", "(a, hit.y)"), ("c.cpp", "gx, gy + 1.0f", "gy + 1.0f, gx"), ("c.cpp", "DMAudio.Report", "AudioManager.Report")):
            self.assertFalse(go(lambda g, t: both(g, t).replace(a, b) if g == f else both(g, t)), (a, b))
        # both have as many arguments, and nothing tells which class the object has
        self.assertFalse(go(both, look=lambda n: {}))
        self.assertFalse(go(both, dict(old, **{"c.cpp": old["c.cpp"].replace("DMAudio.Report", "pAudio->Report")})))
        self.assertFalse(go(both, dict(old, **{"c.cpp": old["c.cpp"].replace("\tDMAudio.", "\tcAudioManager &DMAudio = AudioManager;\n\tDMAudio.")})), "a local variable of this name")
        # the free function is packed, not the one of the class that is somewhere else
        mark = "static void\nMark(float x, float y)\n{\n\tCEffects::Mark(x, y, 64);\n}\n\nvoid\nCPed::Aim(void)\n{\n\tMark(gX, gY);\n}\n"
        new = "struct Hit { float x, y; };\n" + mark.replace("Mark(float x, float y)", "Mark(const Hit &hit)").replace("Mark(x, y, 64)", "Mark(hit.x, hit.y, 64)").replace("Mark(gX, gY)", "Mark({ gX, gY })")
        read = lambda t: packed.unpacked({"a.cpp": (mark, t)})["a.cpp"][1]  # noqa: E731
        self.assertEqual(read(new), "struct Hit { float x, y; };\n" + mark)
        self.assertNotIn(mark, read(new.replace("Mark(hit.x, hit.y, 64)", "Mark(hit.y, hit.x, 64)")))

    OLD = """static void Draw(float x, float y, uint8 a);

static void
Draw(float x, float y, uint8 a)
{
	if(x > 1.0f)
		Put(x, y * 2.0f);
	Shade(a);
}

void
Show(int n)
{
	Draw(gX, gY + 1.0f, 255);
	if(n > 3)
		Draw(SCREEN_SCALE_X(4.0f), Abs(gY), n);
}
"""
    NEW = """static void Draw(const CVector2D &pos, uint8 a);

static void
Draw(const CVector2D &pos, uint8 a)
{
	if(pos.x > 1.0f)
		Put(pos.x, pos.y * 2.0f);
	Shade(a);
}

void
Show(int n)
{
	Draw(CVector2D(gX, gY + 1.0f), 255);
	if(n > 3)
		Draw(CVector2D(SCREEN_SCALE_X(4.0f), Abs(gY)), n);
}
"""
    STRUCT = "struct CSpot {\n\tfloat x, y;\n\tCSpot(float x, float y) : x(x), y(y) {}\n};\n"

    def test_a_prototype_with_other_names(self):
        """Skidmarks.h says `fwd` where the definition says `direction`."""
        self.assertEqual([], self.go(self.NEW.replace("Draw(const CVector2D &pos, uint8 a);", "Draw(const CVector2D &place, uint8 a);")))
        self.assertNotEqual([], self.go(self.NEW.replace("Draw(const CVector2D &pos, uint8 a);", "Draw(const CVector &place, uint8 a);")))

    def go(self, new, old=None, more=()):
        import logic
        texts = {"a.cpp": (old or self.OLD, new)}
        texts.update(more)
        return logic.check(list(texts), "HEAD", None, texts_of=texts)

    def swap(self, text, *pairs):
        for a, b in pairs:
            self.assertIn(a, text)
            text = text.replace(a, b)
        return text

    def own(self, struct, *pairs):
        return struct + self.swap(self.NEW, ("CVector2D", "CSpot"), *pairs)

    def test_right_steps(self):
        import packed
        self.assertEqual(packed.unpacked({"a.cpp": (self.OLD, self.NEW)})["a.cpp"][1], self.OLD)
        self.assertEqual(self.go(self.NEW), [])
        self.assertEqual(self.go(self.own("struct CSpot {\n\tfloat x;\n\tfloat y;\n\tCSpot(float x, float y) : x(x), y(y) {}\n};\n")), [])
        plain = "struct CSpot {\n\tfloat x;\n\tfloat y;\n};\n"
        self.assertEqual(self.go(self.own(plain, ("CSpot(gX, gY + 1.0f)", "{ gX, gY + 1.0f }"), ("CSpot(SCREEN_SCALE_X(4.0f), Abs(gY))", "{ SCREEN_SCALE_X(4.0f), Abs(gY) }"))), [])
        # by value, the function may change it as it could change its arguments
        self.assertEqual(self.go(self.swap(self.NEW, ("const CVector2D &pos", "CVector2D pos"), ("\tShade(a);", "\tpos.x = 2.0f;\n\tShade(a);")),
                                 self.swap(self.OLD, ("\tShade(a);", "\tx = 2.0f;\n\tShade(a);"))), [])

    def test_a_caller_in_another_file(self):
        old = "void\nOther(void)\n{\n\tDraw(gZ, 3.0f, 9);\n}\n"
        right = self.swap(old, ("gZ, 3.0f", "CVector2D(gZ, 3.0f)"))
        self.assertEqual(self.go(self.NEW, more={"b.cpp": (old, right)}), [])
        self.assertNotEqual(self.go(self.NEW, more={"b.cpp": (old, self.swap(right, ("gZ, 3.0f", "3.0f, gZ")))}), [])
        self.assertNotEqual(self.go(self.NEW, more={"b.cpp": (old, old)}), [])

    def test_faults(self):
        spot = "struct CSpot {\n\tfloat x;\n\tfloat y;\n\tCSpot(float x, float y) : x(x), y(y) {}\n};\n"
        wrong = [self.swap(self.NEW, pair) for pair in (
            ("CVector2D(gX, gY + 1.0f)", "CVector2D(gY + 1.0f, gX)"), ("gY + 1.0f)", "gY + 2.0f)"), ("Put(pos.x, pos.y * 2.0f)", "Put(pos.y, pos.x * 2.0f)"),
            ("if(pos.x", "if(pos.y"), ("Abs(gY)", "Next(gY)"), ("Abs(gY)", "gY++"), ("CVector2D(gX, gY + 1.0f)", "gSpot"), ("Shade(a);", "Shade(a);\n\tKeep(&pos);"),
            ("Shade(a);", "Shade(a + pos.Magnitude());"), ("CVector2D(gX, gY + 1.0f), 255", "CVector2D(gX, gY + 1.0f), Next()"),
            ("CVector2D(gX, gY + 1.0f)", "CVector2D(gX)"), ("uint8 a", "int a"))]
        wrong += [self.own(s) for s in (
            spot.replace("x(x), y(y)", "x(y), y(x)"), spot.replace("float x;", "int x;"), spot.replace("CSpot(float x", "CSpot(int x"), spot.replace("{}", "{ gN++; }"),
            spot.replace("float y;\n", "float y;\n\t~CSpot() { gN++; }\n"), spot.replace("y(y)", "y(y + 1.0f)"), spot.replace(", y(y)", ""), spot.replace("float x;", "float &x;"))]
        for new in wrong:
            self.assertNotEqual(self.go(new), [], new)
        # a name that the function used for something else, too
        old = self.swap(self.OLD, ("\tShade(a);", "\tShade(a + gX);")).replace("gX", "x0")
        self.assertNotEqual(self.go(self.swap(self.NEW, ("\tShade(a);", "\tShade(a + x);")).replace("gX", "x0"), old), [])


class StartValues(unittest.TestCase):
    """starts.py: a local variable with a constant start value goes with the only block that uses it into a helper."""
    OTHER = "static void\nLook(CPed *ped, bool &go)\n{\n\tif(ped->m_near) go = true;\n}\n\n"
    BLOCK = "\t\tif(ped->m_a) go = true;\n\t\tLook(ped, go);\n\t\tif(go) Step(ped);\n\t\telse Punch(ped);\n"
    OLD = OTHER + "void\nFight(CPed *ped)\n{\n\tbool go = false;\n\tif(ped->m_b) Say(ped);\n\tif(ped->m_c){\n" + BLOCK + "\t}\n\tEnd(ped);\n}\n"

    def step(self, start="\tbool go = false;\n", block=None, call="\t\tMove(ped);\n", old=None, kind="static void", more="\tEnd(ped);\n"):
        helper = "%s\nMove(CPed *ped)\n{\n%s%s}\n\n" % (kind, start, (block or self.BLOCK).replace("\t\t", "\t"))
        old = old or self.OLD
        i = old.index("void\nFight")
        return old[:i] + helper + old[i:].replace("\tbool go = false;\n", "").replace(self.BLOCK, call).replace("\tEnd(ped);\n", more)

    def go(self, new, old=None, setters=("Keep",), elsewhere=()):
        import logic
        import starts
        fine = logic.Harmless(("Say", "Step", "Punch", "End", "Move", "Later", "Use"))
        fine.places = {"Look": frozenset([1]), "Keep": frozenset([1])}
        with mock.patch.object(starts, "bodies", lambda name, tip, least=0: [t for n, t in elsewhere if n == name]), mock.patch.object(logic, "takes_a_value", lambda name, k, tip: name not in setters), mock.patch.object(logic, "harmless", lambda names, *a: fine):
            return logic.check(["a.cpp"], texts_of={"a.cpp": (old or self.OLD, new)})

    def test_right(self):
        self.assertEqual([], self.go(self.step()))
        self.assertEqual([], self.go(self.step("\tbool   go=false; // not yet\n")))
        both = lambda value: (self.OLD.replace("bool go = false;", value), self.step("\t%s\n" % value))  # noqa: E731
        for value in ("float go = -0.5f;", "CPed *go = nil;", "int32 go = 0x10;"):
            old, new = both(value)
            self.assertEqual([], self.go(new, old), value)
        for value in ("CVector go = CVector(0.0f, 1.0f, -1.0f);", "CVector go(0.0f, 0.0f, 0.0f);"):
            old, new = both(value)
            self.assertEqual([], self.go(new, old), value)
        # the declaration in the same loop as the block
        loop = self.OLD.replace("\tbool go = false;\n", "\tfor(int i = 0; i < 3; i++){\n\tbool go = false;\n").replace("\tEnd(ped);\n", "\tEnd(ped);\n\t}\n")
        self.assertEqual([], self.go(self.step(old=loop), loop))

    def test_faults(self):
        """One for each condition, and a changed value."""
        self.assertTrue(self.go(self.step("\tbool go = true;\n")), "another value")
        self.assertTrue(self.go(self.step("\tbool go;\n")), "no value")
        self.assertTrue(self.go(self.step("\tint go = false;\n")), "another type")
        self.assertTrue(self.go(self.step("", "\t\tif(ped->m_a) go = true;\n\t\tbool go = false;\n" + self.BLOCK.split("\n", 1)[1])), "used before it is declared")
        self.assertTrue(self.go(self.step("\tif(ped->m_d){ bool go = false; }\n")), "declared under a condition")
        for kind in ("static bool go = false;", "volatile bool go = false;", "bool go = Ready();", "bool go = m_ready;", "bool go = GO;", "CVector go = CVector(m_x, 0.0f, 0.0f);"):
            old = self.OLD.replace("bool go = false;", kind)
            self.assertTrue(self.go(self.step("\t%s\n" % kind).replace("Fight(CPed *ped)\n{\n\t%s\n" % kind, "Fight(CPed *ped)\n{\n"), old), kind)
        for what, a, b in (("read after the block", "\tEnd(ped);\n", "\tEnd(ped, go);\n"), ("written before the block", "\tif(ped->m_b) Say(ped);\n", "\tif(ped->m_b) go = true;\n"),
                           ("its address before the block", "\tif(ped->m_b) Say(ped);\n", "\tif(ped->m_b) Keep(&go);\n")):
            old = self.OLD.replace(a, b)
            for new in (self.step(old=old, more="\tEnd(ped);\n"), self.step(), self.step(old=old).replace("void\nFight(CPed *ped)\n{\n", "void\nFight(CPed *ped)\n{\n\tbool go = false;\n")):
                self.assertTrue(self.go(new, old), what)
        loop = self.OLD.replace("\tif(ped->m_c){\n", "\twhile(ped->m_c){\n")
        self.assertTrue(self.go(self.step(old=loop), loop), "the block is in a loop, the declaration is not")
        loop = self.OLD.replace("\tif(ped->m_b) Say(ped);\n", "\tdo{\n").replace("\tEnd(ped);\n", "\tEnd(ped);\n\t}while(ped->m_e);\n")
        self.assertTrue(self.go(self.step(old=loop), loop))
        back = self.OLD.replace("\tif(ped->m_b) Say(ped);\n", "again:\n").replace("\tEnd(ped);\n", "\tif(ped->m_e) goto again;\n\tEnd(ped);\n")
        self.assertTrue(self.go(self.step(old=back, more="\tEnd(ped);\n"), back), "goto")
        for line in ("ped->m_kept = &go;", "bool &same = go; ped->Use(same);", "bool *p = &go; *p = true;", "Keep(ped, go);", "Later([&]{ Punch(ped); });"):
            block = self.BLOCK + "\t\t" + line + "\n"
            old = self.OLD.replace(self.BLOCK, block)
            i = old.index("void\nFight")
            new = old[:i] + "static void\nMove(CPed *ped)\n{\n\tbool go = false;\n" + block + "}\n\n" + old[i:].replace("\tbool go = false;\n", "").replace(block, "\t\tMove(ped);\n")
            self.assertTrue(self.go(new, old), "keeps its address: " + line)
        old = self.OLD.replace("if(ped->m_near) go = true;", "ped->m_kept = &go;")
        self.assertTrue(self.go(self.step(old=old), old), "another function of the file keeps its address")
        twice = self.OLD.replace("\tEnd(ped);\n", "\tif(ped->m_e){\n" + self.BLOCK + "\t}\n\tEnd(ped);\n")
        self.assertTrue(self.go(self.step(old=twice), twice), "called twice")
        self.assertTrue(self.go(self.step(call="\t\tMove(ped);\n\t\tMove(ped);\n")), "called twice")
        self.assertTrue(self.go(self.step(block=self.BLOCK.replace("go = true", "go = false"))), "the block changes, too")
        self.assertTrue(self.go(self.step(block=self.BLOCK.replace("if(go) Step(ped);\n\t\telse Punch(ped);", "if(go) Punch(ped);\n\t\telse Step(ped);"))), "the block changes, too")
        self.assertTrue(self.go(self.step(call="\t\tif(ped->m_a) Move(ped);\n")), "not always called")

    def test_a_function_of_another_file_sets_it(self):
        """Its bodies are looked up; each of that name has to leave the address alone."""
        old = self.OLD.replace("\t\tLook(ped, go);\n", "\t\tLook(ped, go);\n\t\tKeep(ped, go);\n")
        block = self.BLOCK.replace("\t\tLook(ped, go);\n", "\t\tLook(ped, go);\n\t\tKeep(ped, go);\n")
        i = old.index("void\nFight")
        new = old[:i] + "static void\nMove(CPed *ped)\n{\n\tbool go = false;\n" + block + "}\n\n" + old[i:].replace("\tbool go = false;\n", "").replace(block, "\t\tMove(ped);\n")
        sets = "void\nKeep(CPed *ped, bool &x)\n{\n\tx = ped->m_a;\n\tDeeper(x);\n}\n"
        deeper, stores = "void\nDeeper(bool &y)\n{\n\ty = true;\n}\n", "void\nDeeper(bool &y)\n{\n\tpKept = &y;\n}\n"
        both = ("Keep", "Deeper")
        self.assertEqual([], self.go(new, old, both, (("Keep", sets), ("Deeper", deeper))))
        for what, there in (("no body is found", ()), ("no body of what it calls", (("Keep", sets),)), ("it stores it further down", (("Keep", sets), ("Deeper", stores))),
                            ("another of that name stores it", (("Keep", sets), ("Keep", sets.replace("x = ped->m_a;", "ped->m_kept = &x;")), ("Deeper", deeper))),
                            ("it stores it", (("Keep", sets.replace("x = ped->m_a;", "ped->m_kept = &x;")), ("Deeper", deeper)))):
            self.assertTrue(self.go(new, old, both, there), what)

    def test_one_helper_for_equal_copies(self):
        """Each of the functions has to meet all conditions."""
        other = self.OLD[self.OLD.index("void\nFight"):].replace("Fight", "Brawl").replace("m_b", "m_d")
        old = self.OLD + "\n" + other
        first = self.step()
        new = first + "\n" + other.replace("\tbool go = false;\n", "").replace(self.BLOCK, "\t\tMove(ped);\n")
        self.assertEqual([], self.go(new, old))
        for what, a, b in (("another value", "bool go = false;", "bool go = true;"), ("read after it", "\tEnd(ped);\n", "\tEnd(ped, go);\n"), ("in a loop", "if(ped->m_c){", "while(ped->m_c){"),
                           ("set before it", "if(ped->m_d) Say(ped);", "if(ped->m_d) go = true;")):
            changed = other.replace(a, b)
            self.assertNotEqual(changed, other)
            now = first + "\n" + changed.replace("\tbool go = false;\n", "").replace("\tbool go = true;\n", "").replace(self.BLOCK, "\t\tMove(ped);\n").replace("End(ped, go)", "End(ped)")
            self.assertTrue(self.go(now, self.OLD + "\n" + changed), what)
        self.assertTrue(self.go(new.replace("\t\tMove(ped);\n", "\t\tMove(ped);\n\t\tMove(ped);\n"), old), "twice in one")

    def test_bodies(self):
        import starts
        texts = {"src/a.cpp": "void\nC::Set(int &x)\n{\n\tx = 1;\n}\nvoid f(void)\n{\n\tif(Set(y)){\n\t\tg();\n\t}\n}\n", "src/b.h": "class D\n{\n\tvoid Set(int &x) { keep = &x; }\n};\n", "src/c.h": "#define Set(x) (x = 1)\n"}
        for files, n in ((["src/a.cpp"], 1), (["src/a.cpp", "src/c.h"], 0), ([], 0)):
            with mock.patch.object(starts.splits.guard, "git", lambda *a: "\n".join("tip:" + f for f in files) if a[0] == "grep" else texts[a[1].split(":")[1]]):
                self.assertEqual(n, len(starts.bodies("Set", "tip")), files)
        with mock.patch.object(starts.splits.guard, "git", lambda *a: "tip:src/a.cpp\ntip:src/b.h" if a[0] == "grep" else texts[a[1].split(":")[1]]):
            found = starts.bodies("Set", "tip")
            self.assertTrue(not found or any("keep" in t for t in found), "a body in a class counts, or nothing does")
        for n, middle in ((1, "#ifdef X\n\tkeep = &x;\n#else\n\tx = 1;\n#endif\n"), (1, "#if defined(X)\n\tif(x){\n\t\tx = 1;\n\t}\n#endif\n"), (0, "#ifdef X\n\tif(x){\n#else\n\tif(!x){\n#endif\n\t\tx = 1;\n\t}\n"),
                          (0, "\tif(x){\n#ifdef X\n\t}\n#else\n\t}\n#endif\n"), (0, "#ifdef X\n\t}{\n#endif\n"), (0, "\tg(x\n#ifdef X\n\t, 1);\n#else\n\t);\n#endif\n"), (0, "#define Y x = 1\n\tY;\n")):
            with mock.patch.object(starts.splits.guard, "git", lambda *a: "tip:src/a.cpp" if a[0] == "grep" else "void\nSet(int &x)\n{\n" + middle + "\tend(x);\n}\n"):
                found = starts.bodies("Set", "tip")
                self.assertEqual(n, len(found), middle)
                self.assertTrue(all("end(x)" in t and ("keep" in t) == ("keep" in middle) for t in found), middle)

    def test_each_condition_decides(self):
        """The value stays in the text, so it is starts.py and not the rest of logic.py that refuses."""
        import starts
        values = lambda name, k: name != "Keep"  # noqa: E731
        self.assertEqual(["go"], [x for _, _, x in starts.found(self.OLD, self.step(), values)])
        a, b = starts.without(self.OLD, self.step(), values)
        self.assertEqual((1, 1), (a.count("bool go;"), b.count("bool go;")))
        self.assertEqual((self.OLD.count("\n"), self.step().count("\n")), (a.count("\n"), b.count("\n")))
        loop = self.OLD.replace("\tif(ped->m_c){\n", "\twhile(ped->m_c){\n")
        back = self.OLD.replace("\tif(ped->m_b) Say(ped);\n", "again:\n").replace("\tEnd(ped);\n", "\tif(ped->m_e) goto again;\n\tEnd(ped);\n")
        keep = self.OLD.replace("if(ped->m_near) go = true;", "ped->m_kept = &go;")
        after = self.OLD.replace("\tEnd(ped);\n", "\tEnd(ped, go);\n")
        for what, old, new in (("loop", loop, self.step(old=loop)), ("goto", back, self.step(old=back)), ("address", keep, self.step(old=keep)), ("read after it", after, self.step(old=after)),
                               ("value", self.OLD, self.step("\tbool go = true;\n")), ("type", self.OLD, self.step("\tint go = false;\n")), ("twice", self.OLD, self.step(call="\t\tMove(ped);\n\t\tMove(ped);\n"))):
            self.assertEqual([], starts.found(old, new, values), what)
            self.assertEqual((old, new), starts.without(old, new, values), what)

    ONE, TWO, REST = "\t\tif(ped->m_a) go = true;\n\t\tif(go) Step(ped);\n", "\t\tLook(ped, go);\n\t\tif(go) Punch(ped);\n", "\t\tif(ped->m_d) go = true;\n\t\tif(go) Say(ped);\n"
    THREE = OTHER + "void\nFight(CPed *ped)\n{\n\tbool go = false;\n\tif(ped->m_b) Say(ped);\n\tif(ped->m_c){\n" + ONE + "\t}else if(ped->m_e){\n" + TWO + "\t}else{\n" + REST + "\t}\n\tEnd(ped);\n}\n"

    def parts(self, old, blocks, start="\tbool go = false;\n", kept=True):
        """Each of the blocks as a helper with the start value; the function keeps its own if `kept`."""
        i = old.index("void\nFight")
        text, helpers = old[i:], ""
        for block, name in blocks:
            helpers += "static void\n%s(CPed *ped)\n{\n%s%s}\n\n" % (name, start, block.replace("\t\t", "\t"))
            text = text.replace(block, "\t\t%s(ped);\n" % name)
        return old[:i] + helpers + (text if kept else text.replace("\tbool go = false;\n", ""))

    def test_several_blocks_of_which_one_runs(self):
        all_, one = [(self.ONE, "Move"), (self.TWO, "Later"), (self.REST, "Use")], [(self.TWO, "Move")]
        self.assertEqual([], self.go(self.parts(self.THREE, all_, kept=False), self.THREE), "all of them")
        self.assertEqual([], self.go(self.parts(self.THREE, one), self.THREE), "one, the others keep the variable")
        self.assertEqual([], self.go(self.parts(self.THREE, all_[:2]), self.THREE), "two of three")
        same = self.THREE.replace(self.TWO, self.ONE)
        self.assertEqual([], self.go(self.parts(same, [(self.ONE, "Move")]), same), "one helper for two equal branches")
        down = self.THREE.replace("\tif(ped->m_b) Say(ped);\n", "\tif(ped->m_b) goto on;\n\tSay(ped);\non:\n")
        self.assertEqual([], self.go(self.parts(down, all_, kept=False), down), "a goto down, in front of them")
        cases = self.THREE.replace("\tif(ped->m_c){\n", "\tswitch(ped->m_c){\n\tcase 1:\n\tcase 2:\n").replace("\t}else if(ped->m_e){\n", "\t\tbreak;\n\tcase 3:\n").replace("\t}else{\n", "\t\tbreak;\n\tdefault:\n")
        self.assertEqual([], self.go(self.parts(cases, one), cases), "cases of a switch")

    def test_several_blocks_faults(self):
        """The start value has to stay where it was if two of the places that use the variable can run."""
        import starts
        values = lambda name, k: name != "Keep"  # noqa: E731
        one, all_ = [(self.TWO, "Move")], [(self.ONE, "Move"), (self.TWO, "Later"), (self.REST, "Use")]
        self.assertEqual(self.THREE.count("\n"), starts.without(self.THREE, self.parts(self.THREE, one), values)[0].count("\n"))
        self.assertNotEqual(self.THREE, starts.without(self.THREE, self.parts(self.THREE, one), values)[0])
        cases = self.THREE.replace("\tif(ped->m_c){\n", "\tswitch(ped->m_c){\n\tcase 1:\n").replace("\t}else if(ped->m_e){\n", "\tcase 3:\n").replace("\t}else{\n", "\t\tbreak;\n\tdefault:\n")
        for what, a, b in (("two ifs, one after the other", "\t}else if(ped->m_e){\n", "\t}\n\tif(ped->m_e){\n"),
                           ("set before them", "\tif(ped->m_b) Say(ped);\n", "\tif(ped->m_b) go = true;\n"),
                           ("set in the condition", "else if(ped->m_e){", "else if((go = ped->m_e)){"),
                           ("read after them", "\tEnd(ped);\n", "\tif(go) End(ped);\n"),
                           ("a loop around them", "\tif(ped->m_c){\n", "\twhile(ped->m_b) if(ped->m_c){\n"),
                           ("a goto up", "\tEnd(ped);\n", "\tif(ped->m_b) goto again;\n\tEnd(ped);\n"),
                           ("a goto into another branch", "\t\tif(go) Step(ped);\n", "\t\tif(go) goto in;\n"),
                           ("its address is kept", "\t\tLook(ped, go);\n", "\t\tLook(ped, go);\n\t\tKeep(ped, go);\n"),
                           ("a fall-through", self.THREE, cases)):
            old = self.THREE.replace(a, b)
            two = self.TWO
            if "goto again" in b:
                old = old.replace("\tif(ped->m_c){\n", "again:\n\tif(ped->m_c){\n")
            if "goto in" in b:
                old = old.replace(self.TWO, "in:\n" + self.TWO)
            if "Keep" in b:
                two = two.replace(a, b)
            self.assertNotEqual(old, self.THREE)
            new = self.parts(old, [(two, "Move")])
            self.assertNotEqual(old, new)
            self.assertEqual((old, new), starts.without(old, new, values), what)
            self.assertTrue(self.go(new, old), what)
        for what, start in (("another value", "\tbool go = true;\n"), ("no value", "\tbool go;\n"), ("another type", "\tint go = false;\n"), ("static", "\tstatic bool go = false;\n"), ("under a condition", "\tif(ped->m_b) bool go = false;\n")):
            for blocks, kept in ((one, True), (all_, False)):
                new = self.parts(self.THREE, blocks, start, kept)
                self.assertEqual((self.THREE, new), starts.without(self.THREE, new, values), what)
                self.assertTrue(self.go(new, self.THREE), what)
        new = self.parts(self.THREE, all_, kept=False)
        for what, a, b in (("called in another branch, too", "\t\tLater(ped);\n", "\t\tLater(ped);\n\t\tMove(ped);\n"), ("one of them is missing", "\t\tLater(ped);\n", ""),
                           ("one of the helpers starts with another value", "Later(CPed *ped)\n{\n\tbool go = false;", "Later(CPed *ped)\n{\n\tbool go = true;"),
                           ("the wrong one is called", "\t\tLater(ped);\n", "\t\tMove(ped);\n"), ("another function calls it", "static void\nLater(", "static void\nOdd(CPed *ped)\n{\n\tMove(ped);\n}\n\nstatic void\nLater(")):
            self.assertIn(a, new)
            bad = new.replace(a, b)
            if "another function" in what:
                self.assertEqual((self.THREE, bad), starts.without(self.THREE, bad, values), what)
            self.assertTrue(self.go(bad, self.THREE), what)
        good, hidden = self.parts(self.THREE, one), self.THREE.replace("\tif(ped->m_b) Say(ped);\n", "#ifdef SOME_SWITCH\n\tgo = true;\n#endif\n")
        for what, old, new in (("the value that stays changes", self.THREE, good.replace("Fight(CPed *ped)\n{\n\tbool go = false;", "Fight(CPed *ped)\n{\n\tbool go = true;")),
                               ("one use more", self.THREE, good.replace("\tif(go) Punch(ped);\n", "\tif(go) Punch(ped);\n\tif(go) End(ped);\n")),
                               ("a goto in the helper", self.THREE, good.replace("\tLook(ped, go);\n", "again:\n\tLook(ped, go);\n\tif(ped->m_b) goto again;\n")),
                               ("a use under an #if", hidden, self.parts(hidden, one))):
            self.assertNotEqual(good, new)
            with mock.patch("replayed.switches", lambda *a: ({}, {})):  # else it reads all of src/ for them
                self.assertEqual((old, new), starts.without(old, new, values), what)
                self.assertTrue(self.go(new, old), what)


class CheckedVariables(unittest.TestCase):
    """unset.checked(): a person has read that a variable is always set where it is read."""
    OLD = """void
CAutomobile::PreRender(void)
{
	uint8 r1;
	switch(kind){
	case 1: r1 = 255; break;
	case 2: r1 = 0; break;
	}
	if(lights){
		Glare(pos, 3);
		Flash();
	}
	Corona(r1);
}
"""
    BLOCK = "\t\tGlare(pos, 3);\n\t\tFlash();\n"
    HELPER = "static void\nShowGlare(int pos)\n{\n\tGlare(pos, 3);\n\tFlash();\n}\n\n"

    def go(self, new, listed=("r1",), then=None, function="CAutomobile::PreRender", old=None, warned=("r1",)):
        import unset
        old = old or self.OLD
        rows = [{"file": "a.cpp", "function": function, "variable": v, "commit": "c", "reason": "read"} for v in listed]
        name = "CAutomobile::PreRender"
        with mock.patch.object(unset, "list_of_checked", lambda: rows), mock.patch.object(unset, "warned", lambda cc, root, f: {name: list(warned)}), \
                mock.patch.object(unset.guard, "git", lambda *a: then or self.OLD), mock.patch.object(unset.splits, "root", lambda f: f):
            return unset.checked(None, "old", "new", "a.cpp", name, unset.cppscan.functions(old), unset.cppscan.functions(new))

    def step(self, call="\t\tShowGlare(pos);\n", helper=None):
        return (helper or self.HELPER) + self.OLD.replace(self.BLOCK, call)

    def test_it(self):
        self.assertTrue(self.go(self.step()))
        # lines that do not name the variable may have changed since a person read the function
        self.assertTrue(self.go(self.step(), then=self.OLD.replace("lights", "bLightsOn").replace("r1 = 0;", "r1  =  0; /* off */")))

    def test_faults(self):
        self.assertFalse(self.go(self.step(), listed=()))
        self.assertFalse(self.go(self.step(), listed=("r2",)))
        self.assertFalse(self.go(self.step(), warned=("r1", "r2")), "one of two is not on the list")
        self.assertFalse(self.go(self.step(), function="CBoat::PreRender"))
        self.assertFalse(self.go(self.step(), then=self.OLD.replace("r1 = 0;", "r1 = 7;")), "read before a line with it changed")
        self.assertFalse(self.go(self.step(), then=self.OLD.replace("\tcase 2: r1 = 0; break;\n", "")), "read before a line with it was added")
        self.assertFalse(self.go(self.step(helper=self.HELPER.replace("Flash();", "Flash(r1);"))), "the helper uses it")
        self.assertFalse(self.go(self.step("\t\tShowGlare(r1);\n")), "the helper gets it")
        self.assertFalse(self.go(self.step("\t\tShowGlare(pos + (int)r1);\n")))
        self.assertFalse(self.go(self.step("\t\tr1 = ShowGlare(pos);\n")), "the helper sets it")
        self.assertFalse(self.go(self.step("\t\tShowGlare(pos);\n\t\tuint8 &red = r1;\n")), "another name")
        self.assertFalse(self.go(self.step("\t\tShowGlare(pos);\n\t\tRead(&r1);\n")))
        self.assertFalse(self.go(self.OLD.replace("lights", "bLightsOn")), "a step without a new function")
        self.assertFalse(self.go(self.step().replace("case 2: r1 = 0; break;", "case 2: break;")), "the step changes a line with it")

    LINES = """void
CAutomobile::PreRender(void)
{
	Wheels();
	if(!IsSpecial(kind))
		return;
	if(m_bSiren){
		uint8 r1, g1;
		switch(kind){
		case 1: r1 = 255; g1 = 0; break;
		case 2: r1 = 0; g1 = 1; break;
		}
		if(lights)
			Flash();
		Corona(r1, g1);
	}
	Exhaust();
	Smoke();
}
"""

    def lines(self, new, listed=("r1", "g1"), then=None, old=None, function=None, warned=None, row="CAutomobile::PreRender", scope=""):
        """checked_lines() for the function that the compiler warns of after the step."""
        import unset
        old = old or self.LINES
        rows = [{"file": "a.cpp", "function": row, "variable": v, "commit": "c", "reason": "read", "scope": scope} for v in listed]
        name = function or "CAutomobile::PreRender"
        with mock.patch.object(unset, "list_of_checked", lambda: rows), mock.patch.object(unset, "warned", lambda cc, root, f: {name: list(warned or ("r1", "g1"))}), \
                mock.patch.object(unset.guard, "git", lambda *a: then or self.LINES), mock.patch.object(unset.splits, "root", lambda f: f):
            return unset.checked_lines(None, "old", "new", "a.cpp", name, unset.cppscan.functions(old), unset.cppscan.functions(new))

    def moved(self, change=lambda t: t, call="\t\tShowSiren(this);\n", caller=lambda t: t):
        block = self.LINES[self.LINES.index("\t\tuint8"):self.LINES.index("\t}\n\tExhaust")]
        return change("static void\nShowSiren(CAutomobile *car)\n{\n" + block + "}\n\n") + caller(self.LINES.replace(block, call))

    def test_replayed_lines(self):
        """The step may rest on runs, too, if all that decides whether the variable is set stays as it was read."""
        helper = "static void\nPuff(void)\n{\n\tExhaust();\n\tSmoke();\n}\n\n"
        puff = helper + self.LINES.replace("\tExhaust();\n\tSmoke();\n", "\tPuff();\n")
        self.assertTrue(self.lines(puff))
        self.assertTrue(self.lines(self.LINES.replace("\t\tif(lights)\n\t\t\tFlash();\n", "\t\tFlashIf(lights);\n")))
        # the whole block with the declaration, under the name of either function, and the step after that
        for name in ("ShowSiren", "CAutomobile::PreRender"):
            self.assertTrue(self.lines(self.moved(), function=name))
        self.assertTrue(self.lines(self.moved(lambda t: t.replace("Flash();", "Flash(1);")), old=self.moved(), function="ShowSiren"))
        # `this` gets the name of the parameter
        old = self.LINES.replace("switch(kind)", "switch(GetKind())").replace("Corona(r1, g1)", "Corona((uintptr)this + 21, r1, g1, i)")
        block = old[old.index("\t\tuint8"):old.index("\t}\n\tExhaust")]
        def step(name="car", call="ShowSiren(this, i);", body=lambda t: t):  # noqa: E306
            moved = block.replace("GetKind()", name + "->GetKind()").replace("(uintptr)this", "(uintptr)" + name).replace(", i)", ", n)")
            return "static void\nShowSiren(CAutomobile *%s, int32 n)\n{\n%s}\n\n" % (name, body(moved)) + old.replace(block, "\t\t%s\n" % call)
        self.assertTrue(self.lines(step(), old=old, then=old, function="ShowSiren"))
        self.assertTrue(self.lines(step("self"), old=old, then=old, function="ShowSiren"))
        for what, new in (("another car", step(call="ShowSiren(other, i);")), ("another number", step(call="ShowSiren(this, j);")), ("worked out", step(call="ShowSiren(this, i + 1);")),
                          ("the wrong object", step(body=lambda t: t.replace("car->GetKind()", "other->GetKind()"))), ("no object", step(body=lambda t: t.replace("car->GetKind()", "GetKind()").replace("(uintptr)car", "(uintptr)n"))),
                          ("a parameter that changes", step(body=lambda t: t.replace("Flash();", "n++;")))):
            self.assertFalse(self.lines(new, old=old, then=old, function="ShowSiren"), what)

    PLACES = """bool
CPed::PutOut(void)
{
	CVehicle *veh;
	CVector posNear;
	CVector posClose;
	bool near = false;
	bool close = false;
	int32 leastNear = 999;
	int32 leastClose = 999;
	for(int32 i = 0; i < 15; i++){
		CVector pos = FindPlace(i);
		if(IsFree(pos)){
			float change = GetChange(pos);
			veh = FindVehicleAt(pos);
			if(veh){
				if(change < leastNear){
					posNear = pos;
					near = true;
					leastNear = change;
				}
			}else if(change < leastClose){
				leastClose = change;
				posClose = pos;
				close = true;
			}
		}
	}
	if(!close && !near)
		return false;
	if(close)
		SetPosition(posClose);
	else
		PutBeside(veh->GetSize(), posNear);
	return true;
}
"""

    def places(self):
        """The same with the six values in a struct, and the block in a helper that gets `veh` by value"""
        names = ("posNear", "posClose", "near", "close", "leastNear", "leastClose")
        old = self.PLACES
        within = lambda t: re.sub(r"(?<![\w.])(%s)\b" % "|".join(names), r"places.\1", t)  # noqa: E731
        i, j = old.index("\t\t\tif(veh){"), old.index("\t\t}\n\t}\n\tif(!close")
        block, start = old[i:j], old.index("\tCVector posNear")
        helper = "static void\nKeepNearest(const CVector &pos, float change, CVehicle *veh, PlacesFound &places)\n{\n%s}\n\n" % within(block).replace("\n\t\t", "\n")[2:]
        struct = "struct PlacesFound\n{\n\tCVector posNear;\n\tCVector posClose;\n\tbool near;\n\tbool close;\n\tint32 leastNear;\n\tint32 leastClose;\n};\n\n"
        return struct + helper + old[:start] + "\tPlacesFound places = { CVector(), CVector(), false, false, 999, 999 };\n" + \
            old[old.index("\tfor("):i] + "\t\t\tKeepNearest(pos, change, veh, places);\n" + within(old[j:])

    def test_the_same_program_as_the_one_that_was_read(self):
        """The conditions have other names now, so skeleton() differs. logic.py says that the program is the same."""
        import unset
        new = self.places()

        def go(new, then=None, listed=("veh",)):
            import logic
            with mock.patch.object(unset.identical, "read", lambda root, rel: {"old": self.PLACES, "new": new}[root]), mock.patch.object(logic, "harmless", lambda names, *a: logic.Harmless(names)), \
                    mock.patch.object(logic, "keeps_no_index", lambda tip: True), mock.patch.object(logic, "forget", lambda: None), \
                    mock.patch.object(logic, "bodies", lambda *a, **k: []):
                return self.lines(new, listed, then or self.PLACES, self.PLACES, "CPed::PutOut", ("veh",), "CPed::PutOut")
        self.assertTrue(go(new))
        self.assertFalse(go(new, listed=()), "nobody has read it")
        self.assertFalse(go(new, then=self.PLACES.replace("\t\t\tveh = Find", "\t\t\tif(change < 1.0f)\n\t\t\t\tveh = Find")), "another version was read")
        for what, a, b in (("asked in another case", "if(places.close)", "if(!places.near)"), ("true from the start", "CVector(), false, false", "CVector(), true, false"),
                           ("not set there", "\t\t\tveh = FindVehicleAt(pos);\n", "\t\t\tif(change < 1.0f) veh = FindVehicleAt(pos);\n"),
                           ("used before it is set", "\t\t\tveh = FindVehicleAt(pos);\n\t\t\tKeepNearest(pos, change, veh, places);\n", "\t\t\tKeepNearest(pos, change, veh, places);\n\t\t\tveh = FindVehicleAt(pos);\n"),
                           ("the other condition in the helper", "if(veh){", "if(!veh){"), ("no way out", "if(!places.close && !places.near)", "if(!places.close && places.near)"),
                           ("two values change places", "false, false, 999", "false, true, 999")):
            self.assertEqual(new.count(a), 1, a)
            self.assertFalse(go(new.replace(a, b)), what)

    HEIGHTS = """void
CScript::Locate(int32 command)
{
	float X, Z, dZ;
	bool b3D = Is3D(command);
	X = Read(1);
	if (b3D) {
		Z = Read(2);
		dZ = Read(3);
	}
	bool in_area = b3D ? pos.z > Z - dZ : true;
	Highlight(X, b3D ? Z : -100.0f);
	Update(in_area);
}
"""

    def versions(self, old, new, rows, warned=("Z", "dZ")):
        """checked_lines() with a list whose entries stand for different versions: rows = [(variable, scope, text)]"""
        import unset
        texts = {"c%d" % i: t for i, (_, _, t) in enumerate(rows)}
        rows = [{"file": "a.cpp", "function": "CScript::Locate", "variable": v, "commit": "c%d" % i, "reason": "read", "scope": s} for i, (v, s, _) in enumerate(rows)]
        with mock.patch.object(unset, "list_of_checked", lambda: rows), mock.patch.object(unset, "warned", lambda cc, root, f: {"CScript::Locate": list(warned)}), \
                mock.patch.object(unset.guard, "git", lambda *a: texts[a[1].split(":")[0]]), mock.patch.object(unset.splits, "root", lambda f: f):
            return unset.checked_lines(None, "old", "new", "a.cpp", "CScript::Locate", unset.cppscan.functions(old), unset.cppscan.functions(new))

    def test_each_version_has_been_read(self):
        """A step changes a condition around the variable. It needs an entry for the version before and one for the version after."""
        old = self.HEIGHTS
        new = "static bool\nIsAbove(float z)\n{\n\treturn z > 0.0f;\n}\n\n" + old.replace("if (b3D) {", "if (b3D && IsAbove(pos.z)) {")
        both = [(v, "", t) for v in ("Z", "dZ") for t in (old, new)]
        self.assertTrue(self.versions(old, new, both))
        self.assertTrue(self.versions(old, new, both[::-1]))
        for k in range(4):
            self.assertFalse(self.versions(old, new, both[:k] + both[k + 1:]), "one of the four was not read")
        for a, b in (("&& IsAbove", "|| IsAbove"), ("if (b3D &&", "if (!b3D &&"), ("Z = Read(2)", "Z = Read(4)"), ("? pos.z > Z - dZ", "? pos.z > Z + dZ"), ("Highlight(X, b3D ? Z", "Highlight(X, !b3D ? Z"), ("\t\tdZ = Read(3);\n", "")):
            self.assertIn(a, new)
            self.assertFalse(self.versions(old, new.replace(a, b), both), (a, b))
            self.assertFalse(self.versions(new.replace(a, b), new, both), (a, b))

    def test_read_together_with_its_helpers(self):
        """`scope` helpers: the new helper gets the variable by reference, and a person has read exactly these texts."""
        old, call = self.HEIGHTS, "Highlight(X, HeightOf(b3D, Z));"
        new = "static float\nHeightOf(bool b3D, const float &Z)\n{\n\treturn b3D ? Z : -100.0f;\n}\n\n" + old.replace("Highlight(X, b3D ? Z : -100.0f);", call)
        rows = [("Z", "", old), ("Z", "", new), ("dZ", "", old), ("dZ", "", new), ("Z", "helpers", new)]
        self.assertTrue(self.versions(old, new, rows))
        for k in (0, 4):
            self.assertFalse(self.versions(old, new, rows[:k] + rows[k + 1:]), k)
        self.assertFalse(self.versions(old, new, [(v, "helpers", t) for v, _, t in rows]), "this kind does not stand for the other")
        self.assertFalse(self.versions(old, new, rows[:4]))
        for a, b in (("return b3D ? Z", "return !b3D ? Z"), ("return b3D ? Z : -100.0f", "return Z"), ("-100.0f", "-10.0f"), ("(b3D, Z)", "(true, Z)"), ("(b3D, Z)", "(b3D, dZ)"), ("const float &Z", "float &Z"), ("X = Read(1)", "X = Read(2)")):
            self.assertIn(a, new)
            self.assertFalse(self.versions(old, new.replace(a, b, 1), rows), (a, b))
        value = new.replace("const float &Z", "float Z")  # read by the call itself, also where it is unset: not even if a person signs it
        self.assertFalse(self.versions(old, value, [(v, s, value if t == new else t) for v, s, t in rows]))
        more = new.replace("static float", "static void\nShow(const float &Z)\n{\n\tPrint(Z);\n}\n\nstatic float", 1).replace(call, call + "\n\tShow(Z);")
        self.assertFalse(self.versions(old, more, rows), "another helper that nobody read")

    def test_an_address_in_a_call(self):
        """`curNode` of GenerateOneEmergencyServicesCar: its address goes into the call that sets it, and nowhere else."""
        import unset
        for body in ("Find(&a);", "if(paths.Find({ x, &a, 5 }, { &b, &a }, false)) Go(a);", "while(x && y < 5){ if(P.F({ 1 }, { &s, &a })) C(s); }"):
            self.assertFalse(unset.has_another_name("{ int a; %s }" % body, "a"), body)
        for body in ("int *p = &a;", "int &r = a;", "Place p = { &a, 5 };", "Place p(&a);", "const Place p(x, &a);", "if(x) Place p(&a);", "Place p { &a };", "p = &a;", "x.p = &a;", "q[0] = { &a };",
                     "int *p = Find(&a);", "p = Find({ &a });", "return Find(&a);", "Find(&a + 1);", "auto p = new Place(&a);", "p = b ? &a : 0;", "Place p = Place(&a);"):
            self.assertTrue(unset.has_another_name("{ int a; %s }" % body, "a"), body)
        for body, fine in (("Find(b, (int*)&a);", True), ("int *p = (int*)&a;", False), ("p = (int*)&a;", False), ("int *p = Find((int*)&a);", False), ("Find(b, (int*)&a + 1);", False), ("Find(b, c + (int)&a);", False)):
            self.assertEqual(not fine, unset.has_another_name("{ int a; %s }" % body, "a"), body)  # rule V: a cast straight into the call
            with unittest.mock.patch.object(unset, "CAST", False):
                self.assertTrue(unset.has_another_name("{ int a; %s }" % body, "a"), body)
        old = """bool
CGen::Park(void)
{
	bool created = false;
	int node;
	while(!created && m_tries++ < 5)
		if(Find({ 1, m_x }, { &m_place, &node }))
			created = true;
	if(!created)
		return false;
	Place(node);
	float z = 0.0f;
	if(Look(z))
		z += 1.0f;
	Put(z);
	return true;
}
"""
        moved = "\tfloat z = 0.0f;\n\tif(Look(z))\n\t\tz += 1.0f;\n"
        def go(old, change=lambda t: t):  # noqa: E306
            new = "static float\nFindZ(void)\n{\n%s\treturn z;\n}\n\n" % moved + change(old.replace(moved, "\tfloat z = FindZ();\n"))
            return self.lines(new, listed=("node",), then=old, old=old, warned=("node",), row="CGen::Park", function="CGen::Park")
        self.assertTrue(go(old))
        # that `created` means what it meant is the question of logic.py
        self.assertFalse(go(old, lambda t: t.replace("{ &m_place, &node }", "{ &node, &m_place }")))
        self.assertFalse(go(old, lambda t: t.replace("if(!created)", "if(m_tries >= 9)")))
        self.assertFalse(go(old.replace("\tint node;\n", "\tint node;\n\tint *also = &node;\n")))

    FIGHT = """bool
CPed::Strike(CVector &node)
{
	CPed *nearPed;
	bool pedFound = false;
	for(int i = 0; i < m_num; i++){
		nearPed = m_nearPeds[i];
		if(IsHit(nearPed)){
			pedFound = true;
			break;
		}
	}
	if(pedFound){
		nearPed->ReactToAttack(this);
		if(nastyGame && nearPed->m_nPedState == PED_DIE)
			Bleed(node, nearPed);
	}
	return pedFound;
}
"""

    def test_a_helper_gets_it(self):
        """`nearPed` of CPed::FightStrike: read only inside `if(pedFound)`, which is set only after it."""
        import logic
        import unset
        block = self.FIGHT[self.FIGHT.index("\t\tnearPed->React"):self.FIGHT.index("\t}\n\treturn pedFound")]
        def step(helper=lambda t: t, call="HitIt(this, node, nearPed);", old=self.FIGHT, moved=block, name="nearPed"):  # noqa: E306
            body = re.sub(r"\bnearPed\b", name, moved.replace("Attack(this)", "Attack(ped)"))
            return helper("static void\nHitIt(CPed *ped, CVector &node, CPed *%s)\n{\n%s}\n\n" % (name, body)) + old.replace(moved, "\t\t%s\n" % call)
        def go(new, old=self.FIGHT, listed=("nearPed",)):  # noqa: E306
            """(by replayed lines, by putback.py, may it be handed over)"""
            rows = [{"file": "a.cpp", "function": "CPed::Strike", "variable": v, "commit": "c", "reason": "read", "scope": ""} for v in listed]
            texts = {"old": old, "new": new}
            with mock.patch.object(unset, "list_of_checked", lambda: rows), mock.patch.object(unset, "warned", lambda cc, root, f: {"CPed::Strike": ["nearPed"]}), \
                    mock.patch.object(unset.guard, "git", lambda *a: self.FIGHT), mock.patch.object(unset.splits, "root", lambda f: f), \
                    mock.patch.object(unset.identical, "read", lambda root, f: texts[root]), mock.patch.object(logic, "harmless", lambda names, *a: logic.Harmless(names)), \
                    mock.patch.object(logic, "keeps_no_index", lambda tip: True), mock.patch.object(logic, "forget", lambda: None), mock.patch.object(logic, "bodies", lambda *a, **k: []), \
                    mock.patch.object(logic.ownrefs, "private", lambda *a: frozenset()):
                a = [None, "old", "new", "a.cpp", "CPed::Strike", unset.cppscan.functions(old), unset.cppscan.functions(new)]
                return unset.checked_lines(*a), unset.checked(*a), not unset.handed_over(mock.Mock(compiles=lambda rel: True), "old", "new", "a.cpp")
        self.assertEqual(go(step()), (True, True, True))
        self.assertEqual(go(step(name="victim")), (True, True, True))
        self.assertEqual(go(step(), listed=()), (False, False, True))
        # what was read before in some cases only may not be handed over, even if a person has read the function
        maybe = "\t\tif(nastyGame && nearPed->m_nPedState == PED_DIE)\n\t\t\tBleed(node, nearPed);\n"
        self.assertEqual(go(step(moved=maybe)), (True, True, True), "read just before the call")
        late = self.FIGHT.replace("\t\tnearPed->ReactToAttack(this);\n", "")
        self.assertEqual(go(step(old=late, moved=maybe), old=late), (True, True, False))
        early = step(old=late, moved=maybe, helper=lambda t: t.replace("{\n", "{\n\tint state = nearPed->m_nPedState;\n").replace("nearPed->m_nPedState ==", "state =="))
        self.assertEqual(go(early, old=late), (False, False, False), "the helper reads it earlier than the code before")
        # Load() may take a reference: it would set the helper's copy, and the caller reads its own after that
        sets = self.FIGHT.replace("\t\tnearPed->React", "\t\tLoad(nearPed);\n\t\tnearPed->React")
        self.assertEqual(go(step(old=sets, moved="\t\tLoad(nearPed);\n"), old=sets)[:2], (False, False))
        known = "static void\nLoad(CPed *p)\n{\n\tp->Wake();\n}\n\n" + sets
        self.assertEqual(go(step(old=known, moved="\t\tLoad(nearPed);\n"), old=known)[:2], (True, True))
        loop = sets.replace("\tif(pedFound){", "\twhile(pedFound){")
        moved = loop[loop.index("\t\tLoad"):loop.index("\t}\n\treturn pedFound")]
        self.assertEqual(go(step(old=loop, moved=moved), old=loop)[:2], (False, False))
        # the call or the helper is not what was there
        for why, new in (("outside the condition", step().replace("\tif(pedFound){\n\t\tHitIt(this, node, nearPed);\n\t}\n", "\tHitIt(this, node, nearPed);\n")), ("another condition", step().replace("if(pedFound)", "if(m_num)")),
                         ("not set in the loop", step().replace("\t\tnearPed = m_nearPeds[i];\n", "\t\tif(i)\n\t\t\tnearPed = m_nearPeds[i];\n")), ("another object", step(call="HitIt(other, node, nearPed);").replace("Attack(ped)", "Attack(nearPed)")),
                         ("worked out", step(call="HitIt(this, node, nearPed + 1);")), ("the helper sets it", step(lambda t: t.replace("\t\tif(nasty", "\t\tnearPed = nil;\n\t\tif(nasty"))),
                         ("it leaves the helper", step(lambda t: t.replace("\t\tif(nasty", "\t\tif(ped)\n\t\t\treturn;\n\t\tif(nasty"))), ("called twice", step(call="HitIt(this, node, nearPed);\n\t\tHitIt(this, node, nearPed);")),
                         ("its address", step().replace("\treturn pedFound", "\tKeep(&nearPed);\n\treturn pedFound"))):
            self.assertNotEqual(new, step(), why)
            self.assertEqual(go(new)[:2], (False, False), why)

    def test_replayed_lines_faults(self):
        """One fault for each limit."""
        here = lambda a, b: self.LINES.replace(a, b)  # noqa: E731
        self.assertFalse(self.lines(self.moved(), listed=("r1",), function="ShowSiren"), "one of two is not on the list")
        self.assertFalse(self.lines(here("Smoke", "Fog"), listed=("r1",)), "one of two is not on the list")
        for what, new in (("a line that sets it", here("r1 = 0;", "r1 = 1;")), ("one less", here("case 2: r1 = 0; g1 = 1; break;", "case 2: break;")), ("a line that reads it", here("Corona(r1, g1)", "Corona(g1, r1)")),
                          ("the condition around it", here("if(m_bSiren)", "if(m_bSiren || lights)")), ("the inner switch", here("\t\tswitch(kind)", "\t\tswitch(sort)")), ("a label", here("case 2:", "case 3:")),
                          ("who gets there", here("if(!IsSpecial(kind))\n\t\treturn;\n", "")), ("who gets there", here("!IsSpecial(kind)", "!IsSpecial(kind + 1)")),
                          ("a way out", here("\t\tif(lights)\n\t\t\tFlash();", "\t\tif(lights)\n\t\t\treturn;")), ("a new way around it", here("\t\tswitch(kind)", "\t\tif(lights) switch(kind)")),
                          ("another name", here("Corona(r1, g1)", "Corona(r1, g1);\n\t\tRead(&r1)")),
                          ("handed over", "static void\nShow(uint8 r1, uint8 g1)\n{\n\tCorona(g1, r1);\n}\n\n" + here("Corona(r1, g1)", "Show(r1, g1)")),
                          ("written by a helper", "static void\nPick(uint8 &r1, uint8 &g1)\n{\n\tr1 = 0; g1 = 1;\n}\n\n" + here("r1 = 0; g1 = 1;", "Pick(r1, g1);")),
                          ("returned", "static uint8\nPick(void)\n{\n\tuint8 r1 = 0;\n\treturn r1;\n}\n\n" + here("r1 = 0;", "r1 = Pick();"))):
            self.assertFalse(self.lines(new), what)
            self.assertFalse(self.lines(self.LINES, then=new), "read before: " + what)
        for what, new in (("called twice", self.moved(caller=lambda t: t.replace("Smoke();", "Smoke();\n\tShowSiren(this);"))), ("under another condition", self.moved(caller=lambda t: t.replace("if(m_bSiren)", "if(lights)"))),
                          ("called where all get there", self.moved(caller=lambda t: t.replace("\t\tShowSiren(this);\n", "").replace("\tWheels();", "\tWheels();\n\tShowSiren(this);"))),
                          ("a line changed on the way", self.moved(lambda t: t.replace("r1 = 0;", "r1 = 2;"))), ("part of an expression", self.moved(call="\t\tn = Two(ShowSiren(this), 1);\n")),
                          ("it leaves only the helper", self.moved(lambda t: t.replace("Flash();", "return;"))), ("not all of the block", self.moved(lambda t: t.replace("\t\tCorona(r1, g1);\n", ""), "\t\tShowSiren(this);\n\t\tCorona(r1, g1);\n")),
                          ("comes from outside", self.moved(lambda t: t.replace("(CAutomobile *car)", "(CAutomobile *car, uint8 r1)").replace("uint8 r1, g1;", "uint8 g1;")))):
            for name in ("ShowSiren", "CAutomobile::PreRender"):
                self.assertFalse(self.lines(new, function=name), what)
        import unset
        with mock.patch.object(unset, "KNOWN", {"CAutomobile::PreRender": "r1"}):
            self.assertFalse(self.lines(here("Smoke", "Fog")))

    def test_never_for_those_known_to_be_unset(self):
        import unset
        with mock.patch.object(unset, "KNOWN", {"CAutomobile::PreRender": "r1"}):
            self.assertFalse(self.go(self.step()))

    def test_a_member_function_in_another_file(self):
        """Another lane has split the file, and this copy does not know that yet."""
        import unset
        row = lambda name: {"file": "src/a.cpp", "function": name}  # noqa: E731
        self.assertTrue(unset.about(row("CScript::Go"), "src/aLong.cpp"))
        self.assertTrue(unset.about(row("Go"), "src/a.cpp"))
        self.assertFalse(unset.about(row("Go"), "src/b.cpp"), "a namesake")

    def test_the_list(self):
        """Each entry still stands: a person read the lines that this version has."""
        import unset
        for r in unset.list_of_checked():
            self.assertTrue(unset.touching(next(f.text for f in unset.cppscan.functions(unset.guard.git("show", "%s:%s" % (r["commit"], r["file"])).replace("\r\n", "\n"))
                                                if f.name == r["function"]), r["variable"]), r)
            self.assertIn(r["scope"], ("", "block", "helpers"), r)
            if r["scope"] == "block":
                then = unset.splits.functions(unset.guard.git("show", "%s:%s" % (r["commit"], r["file"])).replace("\r\n", "\n"))
                self.assertTrue(unset.skeleton(then, r["function"], r["variable"], r["function"], block=True), r)

    CASES = "int8\nCScript::Go(int32 command)\n{\n\tswitch(command){\n\tcase SIREN:\n\t\tpVehicle->m_bSiren = true;\n\t\treturn 0;\n\tcase PARK:\n\t{\n" \
            "\t\tif(model == -1)\n\t\t\treturn 0;\n\t\tCVehicle* car;\n\t\tif(!IsBike(model))\n\t\t\tcar = new CAutomobile(model);\n\t\tcar->SetPosition(pos);\n\t\treturn 0;\n\t}\n\t}\n\treturn -1;\n}\n"

    def test_a_reason_about_one_block(self):
        """`scope` block: another case of the switch may change, the block that declares the variable may not."""
        def go(new, scope="block", then=self.CASES):
            return self.lines(new, listed=("car",), old=self.CASES, then=then, function="CScript::Go", warned=("car",), row="CScript::Go", scope=scope)
        siren = "int8\nCScript::Siren(void)\n{\n\tpVehicle->m_bSiren = true;\n\treturn 0;\n}\n\n" + self.CASES.replace("\t\tpVehicle->m_bSiren = true;\n\t\treturn 0;\n", "\t\treturn Siren();\n")
        self.assertTrue(go(siren))
        self.assertFalse(go(siren, scope=""), "the reason may speak of what is around the block")
        for what, a, b in (("the condition", "!IsBike(model)", "IsCar(model)"), ("a line that sets it", "new CAutomobile(model)", "FindCar(model)"), ("a line that reads it", "car->SetPosition", "car->SetHeading"),
                           ("who gets there", "\t\tif(model == -1)\n\t\t\treturn 0;\n", ""), ("a way out", "\t\tcar->SetPosition(pos);\n", "\t\tif(pos.x > 0)\n\t\t\treturn 0;\n\t\tcar->SetPosition(pos);\n"),
                           ("another variable of this name", "\t\treturn Siren();\n", "\t\tcar = nil;\n\t\treturn Siren();\n"), ("another name", "\t\tcar->SetPosition(pos);\n", "\t\tcar->SetPosition(pos);\n\t\tRead(&car);\n"),
                           ("a label in the block", "\t\tcar->SetPosition(pos);\n", "\tcase LATE:\n\t\tcar->SetPosition(pos);\n"),
                           ("declared further out", "\tcase PARK:\n\t{\n", "\tcase PARK:\n\t{\n\t\tCVehicle* car;\n")):
            self.assertEqual(siren.count(a), 1, what)
            self.assertFalse(go(siren.replace(a, b)), what)
        block = self.CASES[self.CASES.index("\t\tif(model"):self.CASES.index("\t}\n\t}\n")]
        self.assertFalse(go("int8\nCScript::Park(int32 model)\n{\n" + block + "}\n\n" + self.CASES.replace("\t{\n" + block + "\t}\n", "\t\treturn Park(model);\n")), "it moved to a helper: read it again")

    def test_one_block_that_moves(self):
        """A case that moves whole to a function without parameters; other cases may have a variable of this name with a value."""
        old = self.CASES.replace("\tcase PARK:", "\tcase PAINT:\n\t{\n\t\tCVehicle *car = Find(id);\n\t\tcar->Paint();\n\t\treturn 0;\n\t}\n\tcase PARK:")
        block = old[old.index("\t\tif(model"):old.index("\t}\n\t}\n")]
        new = "void\nCScript::Park(void)\n{\n" + block.replace("(pos);\n\t\treturn 0;", "(pos);") + "}\n\n" + old.replace("\t{\n" + block + "\t}\n", "\t\tPark();\n\t\treturn 0;\n")

        def go(new, function="CScript::Park", old=old):
            return self.lines(new, listed=("car",), old=old, then=old, function=function, warned=("car",), row="CScript::Go", scope="block")
        self.assertTrue(go(new))
        self.assertTrue(go(new, "CScript::Go"))
        self.assertTrue(go(old.replace("pVehicle->m_bSiren = true;", "Siren();"), "CScript::Go"))
        self.assertFalse(go(new.replace("Park(void)", "Park(int32 model)").replace("Park();", "Park(model);")))
        for what, a, b in (("the condition", "!IsBike(model)", "IsCar(model)"), ("a line that sets it", "new CAutomobile(model)", "FindCar(model)"), ("a line that reads it", "car->SetPosition", "car->SetHeading"),
                           ("who gets there", "\t\tif(model == -1)\n\t\t\treturn 0;\n", ""), ("a way out", "\t\tcar->SetPosition(pos);\n", "\t\tif(pos.x > 0)\n\t\t\treturn;\n\t\tcar->SetPosition(pos);\n"),
                           ("another name", "\t\tcar->SetPosition(pos);\n", "\t\tcar->SetPosition(pos);\n\t\tRead(&car);\n"), ("the other one has no value", "*car = Find(id);\n", "*car;\n"),
                           ("the other one is named before", "\t\tCVehicle *car = Find(id);\n", "\t\tcar = nil;\n\t\tCVehicle *car = Find(id);\n"), ("no declaration", "CVehicle *car = Find(id)", "car = Find(id)")):
            self.assertEqual(new.count(a), 1, what)
            self.assertFalse(go(new.replace(a, b)), what)
        # an #if in another case that has a variable of its own says nothing about this one; anywhere else it does
        port = "#ifdef FIX_BUGS\n\t\tcar->Fix();\n#endif\n"

        def both(where, port=port):
            return go(new.replace(where, port + where), old=old.replace(where, port + where))
        self.assertTrue(both("\t\tcar->Paint();\n"))
        self.assertFalse(both("\t\tcar->SetPosition(pos);\n"), "in the block itself")
        self.assertFalse(both("\t\tpVehicle->m_bSiren = true;\n"), "in a case that declares none")
        self.assertFalse(both("\t\tCVehicle *car = Find(id);\n"), "before the declaration")
        self.assertTrue(both("\t\tpVehicle->m_bSiren = true;\n", port.replace("car->", "")), "it does not name it")


class WholeCase(unittest.TestCase):
    """Recipe C: a case of a big switch becomes a member function."""
    CASE = "\t{\n\t\tif(m_a){\n\t\t\tfor(int i = 0; i < 3; i++){\n\t\t\t\tif(d.x > i) break;\n\t\t\t\tif(i == m_b) continue;\n\t\t\t}\n#ifdef PORTS\n\t\t\tGo(m_a, \"a b\");\n#endif\n\t\t}else\n\t\t\tStop();\n\t\tbreak;\n\t}\n"
    OLD = "void\nCPed::Order(void)\n{\n\tCVector d;\n\twhile(m_b){\n\tswitch(m_o){\n\tcase NONE:\n\t\tStop();\n\t\tbreak;\n\tcase WAIT:\n\tcase GUARD:\n" + CASE + "\tdefault:\n\t\tbreak;\n\t}\n\t}\n}\n"
    HELPER = "void\nCPed::Guard(const CVector &d)\n" + CASE[1:].replace("\t\tbreak;\n\t}\n", "}\n") + "\n"
    NEW = HELPER + OLD.replace(CASE, "\t\tGuard(d);\n\t\tbreak;\n")

    def go(self, old=None, new=None):
        import cases
        try:
            return cases.look(old or self.OLD, new or self.NEW, "CPed::Guard")
        except cases.Refused as e:
            return "REFUSED " + str(e)

    def swap(self, text, was, now):
        self.assertEqual(text.count(was), 1, was)
        return text.replace(was, now)

    def test_a_case(self):
        self.assertEqual(self.go(), "case WAIT : case GUARD :")

    def test_a_bracket_that_two_branches_open(self):
        """`#ifdef FIX_BUGS if(a){ #else if(b){ #endif`: each branch is read by itself."""
        was = "\t\tif(m_a){\n"
        two = "#ifdef FIX\n\t\tif(m_a > 1){\n#else\n\t\tif(m_a){\n#endif\n"
        both = lambda text: self.swap(text, was, two)  # noqa: E731
        self.assertEqual(self.go(both(self.OLD), both(self.NEW)), "case WAIT : case GUARD :")
        # with a loop around it, a break in each branch, and an #if in an #if
        deep = "#ifdef FIX\n#if VERSION > 2\n\t\tif(m_a > 1){\n#else\n\t\tif(m_a > 2){\n#endif\n#else\n\t\tif(m_a){\n#endif\n"
        self.assertEqual(self.go(self.swap(self.OLD, was, deep), self.swap(self.NEW, was, deep)), "case WAIT : case GUARD :")
        for old, new, why in (
                (both(self.OLD), self.swap(self.NEW, was, two.replace("m_a > 1", "m_a > 2")), "not the words"),
                (both(self.OLD), self.swap(self.NEW, was, two.replace("if(m_a){", "if(m_b){")), "not the words"),
                (both(self.OLD), self.swap(self.NEW, was, two.replace("FIX", "FAX")), "not the words"),
                # one branch opens a bracket more: they end in different places
                (self.swap(self.OLD, was, two.replace("m_a > 1){", "m_a > 1){{")), self.swap(self.NEW, was, two.replace("m_a > 1){", "m_a > 1){{")), ""),
                # one branch makes a loop of it, whose break stays
                (self.swap(self.OLD, was, "#ifdef FIX\n\t\tcontinue;\n#endif\n" + was), self.swap(self.NEW, was, "#ifdef FIX\n\t\tcontinue;\n#endif\n" + was), "`continue`"),
                (self.swap(self.OLD, was, "#ifdef FIX\n\t\treturn 1;\n#endif\n" + was), self.swap(self.NEW, was, "#ifdef FIX\n\t\treturn 1;\n#endif\n" + was), "returns a value")):
            said = self.go(old, new)
            self.assertIn("REFUSED", said)
            self.assertIn(why, said)
        import cases
        loop = cases.words("#ifdef FIX\nwhile(a){\n#else\nif(a){\n#endif\nb(); break; } c(); break;")
        with self.assertRaisesRegex(cases.Refused, "disagree about what a `break` leaves"):
            cases.turned(loop)
        many = cases.words("".join("#ifdef A%d\na();\n#endif\n" % i for i in range(7)) + "break;")
        with self.assertRaisesRegex(cases.Refused, "too many #ifs"):
            cases.turned(many)

    def test_a_case_with_returns(self):
        old = self.swap(self.OLD, "\t\t}else\n\t\t\tStop();\n", "\t\t}else{\n\t\t\tStop();\n\t\t\treturn;\n\t\t}\n\t\tif(m_c) break;\n")
        case = old[old.index("\t{\n\t\tif(m_a)"):old.index("\tdefault:")]
        helper = "bool\nCPed::Guard(const CVector &d)\n" + case[1:].replace("return;", "return false;").replace("if(m_c) break;", "if(m_c) return true;").replace("\t\tbreak;\n\t}\n", "\t\treturn true;\n}\n")
        new = helper + "\n" + old.replace(case, "\t\tif(!Guard(d))\n\t\t\treturn;\n\t\tbreak;\n")
        self.assertEqual(self.go(old, new), "case WAIT : case GUARD :")
        for was, now in (("return false;", "return true;"), ("if(m_c) return true;", "if(m_c) return false;"), ("if(!Guard(d))", "if(Guard(d))"), ("bool\n", "int\n"),
                         ("\t\treturn true;\n}", "}"), ("if(d.x > i) break;", "if(d.x > i) return true;")):
            self.assertIn("REFUSED", self.go(old, self.swap(new, was, now)), was)
        self.assertIn("REFUSED", self.go(old, new.replace("if(!Guard(d))\n\t\t\treturn;", "Guard(d);")))

    def test_a_case_that_returns_literals(self):
        """As in the script files: `return 0;` at the end of each case, `return 1;` on the way."""
        case = "\t{\n\t\tCollect(1);\n\t\tif(m_a)\n\t\t\treturn 1;\n\t\tfor(int i = 0; i < 3; i++)\n\t\t\tif(m_b == i) break;\n\t\treturn -1;\n\t}\n"
        old = "int8\nCPed::Order(int32 d)\n{\n\tswitch(d){\n\tcase NONE:\n\t\treturn 0;\n\tcase WAIT:\n" + case + "\tdefault:\n\t\tbreak;\n\t}\n\treturn -1;\n}\n"
        helper = "int8\nCPed::Guard(int32 d)\n" + case[1:].replace("\t}\n", "}\n") + "\n"
        new = helper + old.replace(case, "\t\treturn Guard(d);\n")
        self.assertEqual(self.go(old, new), "case WAIT :")
        for was, now, why in (("return Guard(d);", "Guard(d);\n\t\tbreak;", "the call is `return Guard"), ("return Guard(d);", "if(!Guard(d))\n\t\t\treturn 0;\n\t\tbreak;", "REFUSED"),
                              ("return Guard(d);", "return -Guard(d);", "REFUSED"), ("return Guard(d);", "return Guard(d);\n\t\tbreak;", "behind the call"),
                              ("int8\nCPed::Guard", "int32\nCPed::Guard", "has to return `int8`"), ("int8\nCPed::Guard", "bool\nCPed::Guard", "has to return `int8`"),
                              ("return 1;", "return 0;", "not the words"), ("return -1;\n}\n\n", "return 1;\n}\n\n", "not the words"), ("Guard(int32 d)\n", "Guard(int32 d) const\n", "not be const")):
            said = self.go(old, self.swap(new, was, now))
            self.assertIn("REFUSED", said)
            self.assertIn(why, said, now)
        both = lambda was, now: self.go(self.swap(old, was, now), self.swap(new, was, now))  # noqa: E731
        self.assertIn("a `break;` leaves it", both("\t\tif(m_a)\n\t\t\treturn 1;", "\t\tif(m_a)\n\t\t\tbreak;"))
        self.assertIn("no literal", both("return 1;", "return m_a;"))
        self.assertIn("no literal", both("return 1;", "return Next();"))
        self.assertIn("no literal", both("return 1;", "return;"))
        self.assertIn("run on into the next", both("== i) break;\n\t\treturn -1;", "== i) break;\n\t\tif(m_c) return -1;"))
        self.assertIn("run on into the next", both("== i) break;\n\t\treturn -1;", "== i) break;\n#ifdef PORTS\n\t\treturn -1;\n#endif"))
        # the case before it runs on into it
        both_run_on = [self.swap(t, "\t\treturn 0;\n\tcase WAIT", "\t\tStop();\n\tcase WAIT") for t in (old, new)]
        self.assertEqual(self.go(*both_run_on), "case WAIT :")

    def test_other_words(self):
        for was, now in (("i < 3", "i <= 3"), ('"a b"', '"a  b"'), ("#ifdef PORTS", "#ifndef PORTS"), ("\t\t\tStop();\n}\n", "\t\t\tStop();\n\t\tStop();\n}\n"),
                         ("const CVector &d", "const CVector &e"), ("\t\tGuard(d);", "\t\tGuard(m_d);"), ("\t\tGuard(d);", "\t\tGuard(d); Stop();"),
                         ("CVector d;", "CVector d, e;"), ("\tdefault:\n", "\tdefault:\n\t\tStop();\n"), ("\t\tGuard(d);\n\t\tbreak;\n", "\t\tGuard(d);\n"),
                         ("(const CVector &d)", "(const CVector &d) const"), ("(const CVector &d)", "(const CVector &d, int, int, int, int e)"),
                         ("\tcase WAIT:\n", ""), ("void\nCPed::Guard", "bool\nCPed::Guard")):
            self.assertIn("REFUSED", self.go(new=self.swap(self.NEW, was, now)), now)

    def test_the_next_case_is_in_a_branch(self):
        """`#ifdef A case B: ... #endif` behind a case is not a part of it."""
        both = lambda was, now: self.go(self.swap(self.OLD, was, now), self.swap(self.NEW, was, now))  # noqa: E731
        was = "\tdefault:\n"
        more = "\tcase OTHER:\n\t\tStop();\n\t\tbreak;\n"
        for now in ("#ifdef PORTS\n%s#endif\n" % more, "#ifdef PORTS\n%s#else\n\tcase OTHER2:\n\t\tbreak;\n#endif\n" % more, "#if A\n#ifdef PORTS\n%s#endif\n#endif\n" % more,
                    "#ifdef PORTS\n%s#endif\n#ifdef B\n%s#endif\n" % (more, more.replace("OTHER", "OTHER3"))):
            self.assertEqual(both(was, now + was), "case WAIT : case GUARD :", now)
        # words of the case itself in a branch at its end are a part of it
        for now in ("#ifdef PORTS\n\t\tStop();\n#endif\n", "#ifdef PORTS\n\t\tStop();\n%s#endif\n" % more):
            self.assertIn("REFUSED", both(was, now + was), now)
        # and the other case has to stay
        branch = "#ifdef PORTS\n%s#endif\n" % more
        for then in ("", more, branch.replace("Stop", "Go"), branch.replace("PORTS", "PORT"), branch.replace("#ifdef", "#ifndef")):
            self.assertIn("REFUSED", self.go(self.swap(self.OLD, was, branch + was), self.swap(self.NEW, was, then + was)), then)

    def test_the_case_before_runs_on(self):
        """From above and by its label the same call is reached. What it needs has to be there either way."""
        both = lambda was, now: self.go(self.swap(self.OLD, was, now), self.swap(self.NEW, was, now))  # noqa: E731
        was, ok = "\t\tStop();\n\t\tbreak;\n\tcase WAIT", "case WAIT : case GUARD :"
        # the upper case changes a variable of the function that this one gets
        for now in ("\t\td.x = 2.0f;\n\tcase WAIT", "\t\tStop();\n\t\tif(m_a) break;\n\tcase WAIT", "\t\tStop();\n#ifdef PORTS\n\t\tbreak;\n#endif\n\tcase WAIT",
                    "\t\t{\n\t\t\tint m_b2 = 3;\n\t\t\tStop();\n\t\t}\n\tcase WAIT", "\t\tint other;\n\t\tStop();\n\tcase WAIT"):
            self.assertEqual(both(was, now), ok, now)
        # a variable that only the way from above sets
        for line in ("float m_a;", "int m_a, other;", "int other, m_a;", "CVector *m_a;", "static int m_a;", "unsigned int m_a;", "const CPed *m_a;", "A::B m_a;", "float m_a[3];",
                     "std::vector<int> m_a;", "\n#ifdef PORTS\n\t\tint m_a;\n#endif\n"):
            for end in ("", "\t\tbreak;\n"):
                self.assertIn("uses `m_a`", both(was, "\t\t%s\n\t\tm_a = 3;\n%s\tcase WAIT" % (line, end)), line)
        self.assertIn("uses `d`", self.go(*[self.swap(self.swap(t, "\tCVector d;\n", ""), was, "\t\tCVector d;\n\t\tGet(d);\n\tcase WAIT") for t in (self.OLD, self.NEW)]))
        # the upper case has to stay as it was
        run_on = "\t\td.x = 2.0f;\n\t\tStop();\n\tcase WAIT"
        for then in ("\t\td.x = 3.0f;\n\t\tStop();\n\tcase WAIT", "\t\tStop();\n\tcase WAIT", "\t\td.x = 2.0f;\n\t\tStop();\n\t\tbreak;\n\tcase WAIT", "\t\tStop();\n\t\td.x = 2.0f;\n\tcase WAIT"):
            self.assertIn("in front of the call", self.go(self.swap(self.OLD, was, run_on), self.swap(self.NEW, was, then)))
        # and the upper one itself, which runs on, may not move
        up = "\t\tif(m_a)\n\t\t\tStop();\n"
        old = self.swap(self.OLD, "\t\tStop();\n\t\tbreak;\n\tcase WAIT", up + "\tcase WAIT")
        new = "void\nCPed::Guard(void)\n{\n" + up + "}\n\n" + self.swap(old, up, "\t\tGuard();\n\t\tbreak;\n")
        self.assertIn("REFUSED", self.go(old, new))
        self.assertIn("REFUSED", self.go(old, new.replace("\t\tGuard();\n\t\tbreak;\n", "\t\tGuard();\n")))

    def test_what_may_not_move(self):
        both = lambda was, now: self.go(self.swap(self.OLD, was, now), self.swap(self.NEW, was, now))  # noqa: E731
        old = self.swap(self.OLD, "\t\t\tStop();\n\t\tbreak;\n\t}\n", "\t\t\tStop();\n\t}\n")
        self.assertIn("REFUSED", self.go(old))
        for line, why in (("if(m_c) continue;", "loop around"), ("if(m_c) goto out;", "goto"), ("out: Stop();", "label")):
            here = "\t{\n\t\tif(m_a){\n"
            self.assertIn(why, self.go(self.swap(self.OLD, here, "\t{\n\t\t" + line + "\n\t\tif(m_a){\n"), self.swap(self.NEW, here[1:], "{\n\t\t" + line + "\n\t\tif(m_a){\n")), line)

    def test_only_a_part_of_the_case(self):
        part = self.CASE.replace("\t{\n", "\t{\n\t\tStop();\n", 1)
        old = self.OLD.replace(self.CASE, part)
        self.assertIn("REFUSED", self.go(old, self.HELPER + old.replace(part, "\t{\n\t\tStop();\n\t\tGuard(d);\n\t\tbreak;\n\t}\n")))
        self.assertIn("REFUSED", self.go(old))

    def test_the_member_rule(self):
        import members
        head = "class CPed\n{\npublic:\n\tint m_a;\n\tvoid Order(void);\n};\n"
        def look(new, line="\tvoid Guard(const CVector &d);\n", others=None):  # noqa: E306
            texts = {"src/p/Ped.h": (head, head.replace("(void);\n", "(void);\n" + line)), "src/p/Ped.cpp": (self.OLD, new)}
            world = dict({f: b for f, (_, b) in texts.items()}, **(others or {}))
            try:
                return [m.name for m in members.look(texts, lambda w, tip=None: {f: b for f, b in world.items() if w in b}, lambda names: {})]
            except members.Refused as e:
                return str(e)
        self.assertEqual(look(self.NEW), ["Guard"])
        self.assertIn("no whole case of a switch", look(self.NEW.replace("i < 3", "i < 4")))
        line = "\tvoid Guard(const CVector &d);\n"
        for more in ("\t// An order\n" + line, "private:\n" + line, line + "\tint m_n;\n", line + "\tvoid Other(void);\n",
                     line.replace("void", "virtual void"), line.replace("void", "static void"), line.replace(");", ") const;")):
            self.assertIsInstance(look(self.NEW, more), str, more)
        self.assertIsInstance(look(self.NEW, others={"src/q/Else.cpp": "void Guard(int);\n"}), str)


class IfAndElse(unittest.TestCase):
    """`if(c) A` and `if(!c) B` against `if(c) A else B`: Graph.paired()."""
    TWO = "void\nf(P *q, int n)\n{\n\tP *c = q->first;\n\tif(c){\n\t\tone(c->a);\n\t\tc->a = 1;\n\t}\n\tif(!c)\n\t\ttwo(n);\n\tthree(n);\n}\n"
    ONE = TWO.replace("\tif(!c)\n", "\telse\n")

    def differs(self, old, new, more=""):
        import logic
        import replayed
        def git(*a, **k):
            return more if a[0] == "grep" else None
        with mock.patch.object(replayed, "show", lambda commit, f: {"old": old, "new": new}[commit]), mock.patch.object(logic.guard, "git", git):
            return bool(logic.check(["a.cpp"], "old", "new"))

    def test_both_ways(self):
        for a, b in ((self.TWO, self.ONE), (self.ONE, self.TWO)):
            self.assertFalse(self.differs(a, b))
        turned = [t.replace("if(c)", "if(!c)", 1).replace("\tif(!c)\n\t\ttwo", "\tif(c)\n\t\ttwo") for t in (self.TWO, self.ONE)]
        self.assertFalse(self.differs(*turned))
        for t in ("int", "bool"):
            self.assertFalse(self.differs(*[x.replace("P *c = q->first", t + " c = q->n").replace("c->a = 1;", "n = 1;").replace("one(c->a)", "one(n)") for x in (self.TWO, self.ONE)]))
        left = [t.replace("c->a = 1;", "return;") for t in (self.TWO, self.ONE)]
        self.assertFalse(self.differs(*left))
        given = [t.replace("\tP *c = q->first;\n", "").replace("P *q", "P *c") for t in (self.TWO, self.ONE)]  # a parameter
        self.assertFalse(self.differs(*given))

    def test_what_may_change_it(self):
        for what, a, b in (("set", "c->a = 1;", "c = nil;"), ("counted", "c->a = 1;", "c++;"), ("set in a condition", "c->a = 1;", "if((c = q->next) != nil) one(1);"),
                           ("set in a loop", "c->a = 1;", "for(c = q; n; n--) one(1);"), ("address", "c->a = 1;", "Next(&c);"), ("address in brackets", "c->a = 1;", "Next(&(c));"),
                           ("address earlier", "P *c = q->first;", "P *c = q->first; P **d = &c;"), ("address later", "three(n);", "three(n); Keep(&c);"),
                           ("a reference", "P *c = q->first;", "P *c = q->first; P *&d = c;"), ("given to a reference", "c->a = 1;", "Next(c);"),
                           ("given to a reference before", "P *c = q->first;", "P *c = q->first; Next(c);"), ("a reference parameter", "int n)\n{\n\tP *c = q->first;", "P *&c, int n)\n{"),
                           ("static", "P *c =", "static P *c ="), ("no local", "P *c = q->first;", "one(1);"), ("volatile", "P *c =", "P *volatile c ="),
                           ("a class", "P *c = q->first;", "Q c;"), ("a jump into A", "one(c->a);", "one(1); inside:"), ("a jump into B", "\t\ttwo(n);", "\t\t{ one(2); inside: two(n); }"),
                           ("something between", "\tif(!c)", "\tfour(n);\n\tif(!c)"), ("another variable", "if(!c)", "if(!q)"), ("not turned", "if(!c)", "if(c)")):
            two = self.TWO.replace(a, b, 1)
            self.assertNotEqual(two, self.TWO, what)
            one = two.replace("\tif(!c)\n", "\telse\n") if "if(!c)" in two and what != "something between" else self.ONE
            head = "void Next(P *&p);\n"
            self.assertTrue(self.differs(two, one, head) or self.differs(two, one, head) is None, what)

    def test_a_test_that_reads_through_it(self):
        for c in ("c->a", "*c", "c->a == 1", "(*c)", "g_c", "q[0]", "Is(c)"):
            two = self.TWO.replace("if(c)", "if(%s)" % c).replace("if(!c)", "if(!(%s))" % c)
            self.assertTrue(self.differs(two, two.replace("\tif(!(%s))\n" % c, "\telse\n")), c)

    def test_in_a_switch(self):
        two = "void\nf(int c, int n)\n{\n\tswitch(n){\n\tcase 1:\n\t\tif(c){\n\t\t\tone(1);\n\t\t%s}\n\t\tif(!c)\n\t\t\ttwo(n);\n\t\tbreak;\n\t}\n}\n"
        for case, bad in (("", False), ("case 2:\n\t\t\tone(2);\n\t\t", True), ("switch(n){ case 3: one(3); }\n\t\t", False)):
            self.assertEqual(self.differs(two % case, (two % case).replace("\t\tif(!c)\n", "\t\telse\n")), bad, case)

    def test_a_reference_parameter_of_a_helper(self):
        """The helper's c is a variable of the caller, which others may change."""
        help_ = "static void\nHelp(P *&c, int n)\n{\n\tif(c)\n\t\tone(c->a);\n\t%s\n\t\ttwo(n);\n}\n\n"
        rest = "void\nf(P *q, int n)\n{\n\tP *c = q->first;\n\tKeep(&c);\n\tHelp(c, n);\n}\n"
        self.assertTrue(self.differs(help_ % "if(!c)" + rest, help_ % "else" + rest))

    def test_executed_lines(self):
        """The line of the second condition is executed whenever the first one leaves A by its end."""
        import logic
        import replayed
        both = self.ONE, self.TWO
        for (old, new), runs, count in ((both, lambda l: {"r1"}, True), (both, lambda l: {"r1"} if l < 9 else set(), False)):
            lines = {}
            with mock.patch.object(replayed, "show", lambda commit, f: {"old": old, "new": new}[commit]), mock.patch.object(logic.guard, "git", lambda *a, **k: None):
                self.assertEqual(logic.check(["a.cpp"], "old", "new", runs_of=runs, lines=lines), [])
            self.assertEqual(bool(lines.get(9) and lines[9][0]), count, lines)
        # from two conditions to one: runs that reach the second condition say nothing of B
        lines = {}
        with mock.patch.object(replayed, "show", lambda commit, f: {"old": both[1], "new": both[0]}[commit]), mock.patch.object(logic.guard, "git", lambda *a, **k: None):
            logic.check(["a.cpp"], "old", "new", runs_of=lambda l: {"r1"} if l < 10 else set(), lines=lines)
        self.assertFalse(any(lines.get(10, [])), lines)


class Harmless(unittest.TestCase):
    """Which variables that a call is given may it set?"""

    def of(self, text, names=("Print",), found=""):
        import logic
        logic.forget()  # another text for the same names
        try:
            with mock.patch.object(logic.guard, "git", lambda *a, **k: found):
                return logic.harmless(set(names), "c", [text])
        finally:
            logic.forget()

    def test_places(self):
        h = self.of("void\nCredits::Print(float a, wchar *text, uint32 &line, float b)\n{\n}\n")
        self.assertNotIn("Print", h)
        self.assertEqual(h.places, {"Print": frozenset([2])})
        import logic
        call = "Print ( 1.7f , f ( a , b ) , line , off )".split()
        self.assertEqual([logic.may_set(call, call.index(x), h) for x in ("line", "off")], [True, False])
        self.assertTrue(logic.may_set("Other ( off )".split(), 2, h))  # a function that was not looked at
        self.assertTrue(logic.may_set("Print ( 1 , 2 , 3 , & off )".split(), 9, h))
        self.assertEqual(self.of("void Print(int a, int b);\nvoid Print(int &a, int b);\n").places, {"Print": frozenset([0])})  # overloads
        self.assertIn("Print", self.of("void Print(const CVector &a, int b);\n"))
        h = self.of("void Print(int a,\n#ifdef X\n\tint &b,\n#endif\n\tint c);\n")  # which one it is depends on the build
        self.assertTrue("Print" not in h and "Print" not in h.places)

    def test_the_search(self):
        """The search must find a declaration whose first parameter begins with a letter."""
        import logic
        said = []
        logic.forget()
        with mock.patch.object(logic.guard, "git", lambda *a, **k: said.append(a) or ""):
            logic.harmless({"Print"}, "c", [])
        logic.forget()
        rule = said[0][said[0].index("-A8") + 1]
        self.assertNotIn("-w", said[0])
        rule = rule.replace("[[:space:]]", "\\s").replace("[^[:alnum:]_]", "\\W")
        for line, yes in (("Credits::Print(float a, uint32 &b)", True), ("Print(uint32 &b)", True), ("\tPrint (a);", True), ("#define Print Other", True), ("Prints(a)", False), ("DoPrint(a)", False)):
            self.assertEqual(bool(re.search(rule, line)), yes, line)

    def test_macros(self):
        import logic
        for head, body, only in (("a,b", " ((a) > (b) ? (a) : (b))", 1), ("x,y", " p[(x)*E + (y)]", 1), ("x", " ((x) == 1)", 1), ("a,b", " ((a) && (b))", 1), ("x", " ((x) - (x))", 1),
                                 ("x", " x*2", 0), ("x", " F<int>((x))", 0), ("x", " f(x)", 0), ("x", " f((x))", 0), ("x", " f(1, (x))", 0), ("x", " ((x) = 1)", 0), ("x", " ((x)=1)", 0), ("x", " ((x) += 1)", 0), ("x", " ((x)++)", 0),
                                 ("x", " (++(x))", 0), ("x", " (&(x))", 0), ("x", " ((x).f)", 0), ("x", " ((x)[1])", 0), ("x", " q##x", 0), (None, " Other", 0), ("x", " { (x) }", 0), ("...", " (1)", 0), ("x", " (x) \\", 0)):
            self.assertEqual(logic.only_reads(head, body), bool(only), (head, body))
        self.assertNotIn("M", self.of("#define M(x) ((x))\n#define M(x) f(x)\n", ["M"]))
        self.assertIn("M", self.of("#define M(x) ((x))\n", ["M"]))
        for text, good in (("#define M One\n#define M Two // or\nvoid One(P *p);\nvoid Two(P *p);\n", True), ("#define M One\n#define M Two\nvoid One(P *p);\nvoid Two(P *&p);\n", False),
                           ("#define M One\n#define One M\n", False), ("#define M One\n#define One(x) ((x)++)\n", False), ("#define M *One\n", False)):
            self.assertEqual("M" in self.of(text, ["M"]), good, text)


class Ways(unittest.TestCase):
    """ways.py: the jump of a new guard clause is executed where the old condition went the other way."""
    OLD = "void\nf(CPed *p, int n)\n{\n\tfor(int i = 0; i < n; i++){\n\t\tone(i);\n\t\tif(p->Hit(i)){\n\t\t\ttwo(i);\n\t\t\tthree(i);\n\t\t}\n\t}\n}\n"
    NEW = "void\nf(CPed *p, int n)\n{\n\tfor(int i = 0; i < n; i++){\n\t\tone(i);\n\t\tif(!p->Hit(i))\n\t\t\tcontinue;\n\t\ttwo(i);\n\t\tthree(i);\n\t}\n}\n"

    def go(self, new=None, old=None, way=("r1 r2", "r2 r3"), text="p->Hit(i)", line=6):
        """The runs of the added jumps. Every line is executed by r1 and r2."""
        import replayed
        old, new = old or self.OLD, new or self.NEW
        both = frozenset(["r1", "r2"])
        known = {n: replayed.Known(both, True, both) for n in range(1, old.count("\n") + 1)}
        known[line] = known[line]._replace(ways=((text,) + tuple(frozenset(w.split()) for w in way),))
        out, lines = replayed.carry("a.cpp", old, new, known)
        self.out = out
        return [" ".join(sorted(l.runs)) for l in lines if re.match(r"(continue|return|break)\b", l.text)]

    def test_a_guard(self):
        self.assertEqual(self.go(), ["r2 r3"])
        # a second step finds the condition again, the other way around
        self.assertEqual([k.ways for k in self.out.values() if k.ways], [(("p->Hit(i)", frozenset(["r1", "r2"]), frozenset(["r2", "r3"])),)])
        # planted: never false in any run, or nothing is known of it
        self.assertEqual(self.go(way=("r1 r2", "")), [""])
        self.assertEqual(self.go(text="p->Miss(i)"), [""])

    def test_planted_faults(self):
        for a, b in (("if(!p->Hit(i))", "if(p->Hit(i))"),  # the condition turned wrongly
                     ("\t\ttwo(i);\n\t\tthree(i);\n", "\t\ttwo(i);\n\t\tthree(i);\n\t\tfour(i);\n"),
                     ("continue;", "break;"), ("continue;", "return;"), ("!p->Hit(i)", "!p->Hit(n)")):
            self.assertIn(a, self.NEW)
            self.assertEqual(self.go(self.NEW.replace(a, b)), [""], b)
        # a line that ran after the block is skipped now
        after = self.OLD.replace("\t\t}\n\t}\n", "\t\t}\n\t\tfour(i);\n\t}\n")
        self.assertEqual(self.go(self.NEW.replace("\t\tthree(i);\n", "\t\tthree(i);\n\t\tfour(i);\n"), after), [""])

    def test_a_condition_that_stands_twice(self):
        twice = lambda t: t.replace("\t\tone(i);\n", "\t\tone(i);\n\t\tif(p->Hit(i))\n\t\t\tzero(i);\n")  # noqa: E731
        self.assertEqual(self.go(twice(self.NEW), twice(self.OLD), line=8), [""])

    def test_several_conditions(self):
        import ways
        self.assertEqual(ways.anyone("!(a && b != c)"), [("a", True), ("b==c", False)])
        self.assertEqual(ways.anyone("!a || (b || !(c && d))"), [("a", True), ("b", False), ("c", True), ("d", True)])
        for text in ("a && b", "!(a || b)", "!(a && (b || c))", "a ? b : c", "a || b && c"):
            self.assertIsNone(ways.anyone(text), text)
        old, new = self.OLD.replace("if(p->Hit(i))", "if(p->Hit(i) && n > 2)"), self.NEW.replace("if(!p->Hit(i))", "if(!(p->Hit(i) && n > 2))")
        self.assertEqual(self.go(new, old), [""])  # nothing is known of the second one
        # as two guards: each counts by itself
        two = self.NEW.replace("\t\ttwo(i);", "\t\tif(!(n > 2))\n\t\t\tcontinue;\n\t\ttwo(i);")
        self.assertEqual(self.go(two, old), ["r2 r3", ""])

    def test_reading_a_condition(self):
        import ways
        for text, found in (("!(a)", ("a", True)), ("a != b", ("a==b", True)), ("!(a < b)", ("a<b", True)), ("!a == b", ("!a==b", False)),
                            ("!f(a) + g(b)", ("!f(a)+g(b)", False)), ("!this->bOn", ("bOn", True)), ("a >= b", ("a>=b", False))):
            self.assertEqual(ways.single(text), found, text)

    def test_where_a_condition_stands(self):
        import cppscan
        import ways
        f = cppscan.functions("void f()\n{\n\tbool hit = false;\n\tg(&hit);\n\thit = h();\n\tif(!hit && a != b)\n\t\treturn;\n\tif(hits || p->hit)\n\t\tk(a == b);\n}\n")[0]
        self.assertEqual(ways.stands(f, "a==b"), [5])  # the other one is an argument
        self.assertEqual(ways.stands(f, "hits"), [7])
        self.assertEqual(ways.stands(f, "p->hit"), [7])
        self.assertEqual(ways.stands(f, "hit"), [3, 5])  # an address taken counts too: rather one too many
        self.assertEqual(ways.stands(f._replace(text=f.text.replace("&hit", "2, hit").replace("h()", "h(hit)")), "hit"), [5])
        self.assertEqual(ways.stands(f._replace(text=f.text.replace("&hit", "2, hit || a").replace("h()", "h(!hit)")), "hit"), [3, 4, 5])

    def test_measured(self):
        import ways
        source = "void f()\n{\n\tif(!a && b != 2)\n\t\tg();\n}\n"
        got = ways.measured(source, {"f@1": [[[3, 5, 3, 7], [3, 11, 3, 17]], {"r1": "6", "r2": "2", "bad": "f"}]}, {"bad"})
        fs = lambda *a: frozenset(a)  # noqa: E731
        self.assertEqual(got, {3: (("a", fs("r1", "r2"), fs()), ("b==2", fs(), fs("r1")))})


class FetchAtOnce(unittest.TestCase):
    """The watcher and a round fetch into the same refs: 2026-12-24 a round passed and was not published."""
    def fetch(self, *answers):
        import rounds
        left = [subprocess.CompletedProcess([], code, text) for code, text in answers]
        with mock.patch.object(rounds.subprocess, "run", side_effect=lambda *a, **k: left.pop(0)), mock.patch.object(rounds.time, "sleep"):
            try:
                return rounds.git(".", "fetch", "origin"), len(left)
            except RuntimeError:
                return "refused", len(left)

    def test_a_locked_ref_is_tried_again(self):
        locked = (1, "error: cannot lock ref 'refs/remotes/origin/x': is at 1 but expected 2")
        self.assertEqual(self.fetch(locked, locked, (0, "")), ("", 0))
        self.assertEqual(self.fetch(*[locked] * 4), ("refused", 0))
        self.assertEqual(self.fetch((1, "fatal: no such remote"), (0, "")), ("refused", 1))


if __name__ == "__main__":
    unittest.main()
