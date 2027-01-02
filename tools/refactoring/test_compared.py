"""compared.py: a program that compares the old and the new functions as a proof. No compiler is needed here."""
import os
import subprocess
import sys
import unittest
import unittest.mock as mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compared  # noqa: E402

EAST = "static void\nGoEast(int r)\n{\n\tfor(int i = 0; i < r; i++)\n\t\tGo(x + i, y);\n}\n\n"
NORTH = EAST.replace("East", "North").replace("x + i, y", "x, y + i")
BOTH = "static void\nGoOn(int r, bool alongX)\n{\n\tfor(int i = 0; i < r; i++)\n\t\tGo(x + (alongX ? i : 0), y + (alongX ? 0 : i));\n}\n\n"
WAS = "void\nCWay::Walk(int r)\n{\n\tGoEast(r);\n\tGoNorth(r);\n\tthis->n = r;\n}\n"
NOW = WAS.replace("GoEast(r)", "GoOn(r, true)").replace("GoNorth(r)", "GoOn(r, false)")


def free(text):
    return text.replace("CWay::Walk(int r)", "Walk(CWay *self, int r)").replace("this->", "self->")


def program(old, new, front=""):
    return front + "int x, y;\nnamespace Old {\n" + old + "}\nnamespace New {\n" + new + "}\nint main() { return 0; }\n"


STEP = {"src/core/Way.cpp": ("int a;\n" + EAST + NORTH + WAS, "int a;\n" + BOTH + NOW)}
RIGHT = program(EAST + NORTH + free(WAS), BOTH + free(NOW))


class Missing(unittest.TestCase):
    def test_right(self):
        self.assertEqual(compared.missing(RIGHT, STEP), [])
        self.assertEqual(compared.missing(RIGHT.replace("\t", "  "), STEP), [], "only the layout")
        self.assertEqual(compared.missing(RIGHT, {k: tuple(t.replace("\n", "\r\n") for t in v) for k, v in STEP.items()}), [])

    def test_another_function(self):
        for a, b in (("i < r", "i <= r"), ("x + i, y", "x, y"), ("GoEast(r);", ""), ("alongX ? i : 0", "alongX ? 0 : i"), ("GoOn(r, false)", "GoOn(r, true)"), ("n = r", "n = 1")):
            self.assertIn(a, RIGHT)
            self.assertTrue(compared.missing(RIGHT.replace(a, b, 1), STEP), a)
            self.assertTrue(compared.missing(b.join(RIGHT.rsplit(a, 1)), STEP), a)

    def test_the_wrong_side(self):
        self.assertTrue(compared.missing(program(BOTH + free(NOW), EAST + NORTH + free(WAS)), STEP))
        self.assertTrue(compared.missing(program(BOTH + free(NOW), BOTH + free(NOW)), STEP))
        self.assertTrue(compared.missing("namespace Old {\n" + EAST + NORTH + free(WAS) + "}\n" + BOTH + free(NOW), STEP))
        self.assertTrue(compared.missing(RIGHT.replace(BOTH, "/*" + BOTH + "*/"), STEP), "in a comment")

    def test_what_is_not_compared_is_named(self):
        less = program(EAST + NORTH, BOTH)
        self.assertEqual(len(compared.missing(less, STEP)), 2)
        self.assertEqual(compared.missing("// not compared: CWay::Walk, it only calls the others\n" + less, STEP), [])
        self.assertTrue(compared.missing("// not compared: CWay::Walk,\n" + less, STEP), "no reason")
        self.assertTrue(compared.missing("// not compared: CWay::Run, it only calls the others\n" + less, STEP))

    def test_nothing_compared(self):
        self.assertTrue(compared.missing(RIGHT, {"src/core/Way.h": ("int a;\n", "int b;\n")}))

    def test_outside(self):
        new = "struct Way\n{\n\tint speed;\n};\n\n"
        step = {"src/core/Way.cpp": (STEP["src/core/Way.cpp"][0], new + STEP["src/core/Way.cpp"][1])}
        self.assertEqual(compared.outside(RIGHT, STEP), [])
        self.assertTrue(compared.outside(RIGHT, step))
        self.assertEqual(compared.outside(program(EAST + NORTH + free(WAS), new + BOTH + free(NOW)), step), [])
        self.assertTrue(compared.outside(program(EAST + NORTH + free(WAS), new.replace("int speed", "float speed") + BOTH + free(NOW)), step))
        table = {"src/core/Way.cpp": (STEP["src/core/Way.cpp"][0], "static const int table[] = { 1, 2 };\n" + STEP["src/core/Way.cpp"][1])}
        self.assertTrue(compared.outside(RIGHT, table))
        self.assertEqual(compared.outside(RIGHT, {"src/core/Way.cpp": ("int a;\n", "#include \"x.h\"\nint a;\nvoid Go(int x, int y);\n")}), [])

    def test_several_parts(self):
        two = "namespace Old {\n#ifdef A\nint a(){\n#else\nint b(){\n#endif\nreturn 1;}\n}\nnamespace New { int c; }\nnamespace Old { int d; }\n"
        self.assertEqual([two[a:b].split()[-1] for a, b in compared.namespace(two, "Old")], ["1;}", "d;"])
        self.assertEqual(compared.namespace("namespace Old { int a; ", "Old"), [])

    def test_settings(self):
        self.assertEqual(compared.unnamed_settings("// not compared under: FIX_BUGS, no caller is there\n", {"src/a.cpp": ("void a()\n{\n#ifdef FIX_BUGS\n\tx();\n#endif\n}\n", "void a()\n{\n#ifdef FIX_BUGS\n\ty();\n#endif\n}\n")}), [])
        self.assertTrue(compared.unnamed_settings("// not compared under: FIX_BUGS,\n", {"src/a.cpp": ("void a()\n{\n#ifdef FIX_BUGS\n\tx();\n#endif\n}\n", "void a()\n{\n#ifdef FIX_BUGS\n\ty();\n#endif\n}\n")}))
        cond = lambda t: t.replace("\tGoEast", "#ifdef FIX_BUGS\n\tx++;\n#endif\n\tGoEast").replace("\tGoOn(r, true", "#ifdef FIX_BUGS\n\tx++;\n#endif\n\tGoOn(r, true")  # noqa: E731
        step = {k: tuple(cond(t) for t in v) for k, v in STEP.items()}
        self.assertEqual(compared.unnamed_settings(RIGHT, STEP), [])
        self.assertTrue(compared.unnamed_settings(cond(RIGHT), step))
        self.assertEqual(compared.unnamed_settings("// settings: FIX_BUGS\n" + cond(RIGHT), step), [])
        self.assertTrue(compared.unnamed_settings("// settings: GTA_PS2\n" + cond(RIGHT), step))
        self.assertEqual(compared.ways(RIGHT), [()])
        self.assertEqual(compared.ways("// settings: A, B\n"), [(), ("B",), ("A",), ("A", "B")])


class Faults(unittest.TestCase):
    def test_they_stand_in_the_new_ones(self):
        found = compared.faults(RIGHT, 12)
        (a, b), = compared.namespace(RIGHT, "New")
        self.assertTrue(len(found) >= 6)
        self.assertEqual(len({t for _, _, t in found}), len(found))
        for what, line, text in found:
            self.assertNotEqual(text, RIGHT)
            self.assertEqual(text[:a], RIGHT[:a])
            self.assertTrue(text.endswith(RIGHT[b:]))
            self.assertIn(line, RIGHT)
        self.assertEqual(found, compared.faults(RIGHT, 12), "the same ones every time")

    def test_none_in_a_comment(self):
        text = program(EAST, EAST.replace("Go(x + i, y);", "Go(x, y); // true && false == 1"))
        self.assertFalse([w for w, _, _ in compared.faults(text, 99) if "&&" in w or "true" in w])

    def test_judged(self):
        r = lambda n, out: [("F", "line", out)] * n  # noqa: E731
        self.assertEqual(compared.judged(r(20, "differs"))[0], [])
        self.assertEqual(compared.judged(r(18, "hangs") + r(2, "same: 5"))[0], [])
        self.assertEqual(len(compared.judged(r(18, "hangs") + r(2, "same: 5"))[1]), 2)
        self.assertTrue(compared.judged(r(15, "differs") + r(5, "same: 5"))[0])
        self.assertTrue(compared.judged(r(4, "differs"))[0], "too few")
        self.assertTrue(compared.judged(r(4, "differs") + r(40, "no build: error"))[0], "those that don't build don't count")

    def test_a_fault_that_builds_with_some_settings_only(self):
        self.assertEqual(compared.outcome(["same: 5", "no build: x", "differs: 1"]), "differs: 1")
        self.assertEqual(compared.outcome(["same: 5", "same: 6"]), "same: 5")
        self.assertEqual(compared.outcome(["no build: x", "no build: y"]), "no build: x")
        partly = compared.outcome(["same: 5", "no build: x"])
        r = lambda n, out: [("F", "line", out)] * n  # noqa: E731
        bad, missed = compared.judged(r(18, "hangs") + r(8, partly))
        self.assertEqual((bad, len(missed)), ([], 8), "not counted, but each needs its reason")
        self.assertTrue(compared.judged(r(5, "hangs") + r(8, partly))[0], "too few that build")

    def test_it_is_on(self):
        self.assertTrue(compared.ON)

    def test_a_file_that_stays_out(self):
        bad = compared.check({"src/audio/AudioLogicScriptPlaces.cpp": ("", "")})[0][1]
        self.assertIn("is not under this rule", bad)

    def test_a_limit_for_the_memory(self):
        """Takes twice what it may have, and no more, so that it does no harm if the limit fails"""
        take = lambda n: [sys.executable, "-c", "x = bytearray(%d << 20); print('same: all of it')" % n]  # noqa: E731
        enough = compared.limited(take(20), ".", 60, 300 << 20)
        self.assertEqual((enough.returncode, enough.stdout.strip()), (0, b"same: all of it"))
        if os.name == "nt":
            r = compared.limited(take(600), ".", 60, 300 << 20)
            self.assertNotEqual(r.returncode, 0)
            self.assertNotIn(b"same", r.stdout)

    def test_a_limit_for_the_time(self):
        with self.assertRaises(subprocess.TimeoutExpired):
            compared.limited([sys.executable, "-c", "import time; time.sleep(30)"], ".", 1)

    def test_a_found_fault_needs_no_other_setting(self):
        """Each fault is asked with one setting after the other until one shows it, and never again; the count is the same"""
        kinds = {"a": ("differs: x", "same: 1"), "b": ("same: 1", "differs: x"), "c": ("same: 1", "same: 1"), "d": ("no build: x", "crashes: 0x1")}
        names = [k + str(n) for n in range(4) for k in "abd"] + ["c0"]
        asked = []

        def run(cl, env, text, way=(), speed="/O2"):
            if text == PROGRAM:
                return "same: 1"
            asked.append((text, way))
            return kinds[text[0]][bool(way)]
        PROGRAM = "// settings: X\n// missed: c0 in `l`, it changes nothing here\n"
        with mock.patch.object(compared, "run", run), mock.patch.object(compared, "tools", lambda tree: ("cl", {})), \
                mock.patch.object(compared, "faults", lambda program, number: [(n, "l", n) for n in names]):
            bad, said = compared.executed(PROGRAM)
        self.assertEqual(bad, [])
        self.assertIn("found 12 of 13 planted faults", said)
        self.assertEqual(sorted(asked), sorted([(n, ()) for n in names] + [(n, ("X",)) for n in names if n[0] != "a"]))

    def test_a_file_that_is_still_held(self):
        """It may stay for a while, and is no error; an error inside the folder is still one"""
        with compared.folder() as d:
            held = open(os.path.join(d, "p.exe"), "wb")
        held.close()
        compared.machine.remove_tree(d)
        self.assertFalse(os.path.exists(d))
        with self.assertRaises(ZeroDivisionError):
            with compared.folder() as d:
                1 // 0
        self.assertFalse(os.path.exists(d))

    def test_no_crash_reports(self):
        compared.no_crash_reports()
        if os.name == "nt":
            self.assertEqual(compared.ctypes.windll.kernel32.GetErrorMode() & 3, 3)


if __name__ == "__main__":
    unittest.main()
