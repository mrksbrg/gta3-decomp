#!/usr/bin/env python3
"""Tests of lateset.py: a result struct whose fields have no start value, as the old variables had none (rule J)."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import guard  # noqa: E402
import lateset  # noqa: E402
import own  # noqa: E402
import splits  # noqa: E402
import starts  # noqa: E402
import taken  # noqa: E402
import trial  # noqa: E402

HEAD = "void Play(int a, float b, bool c);\nint Now(void);\n\n"
STRUCT = "struct Sound\n{\n	int volume;\n	float range;\n	bool loops;\n};\n\n"
OLD = HEAD + """void
Process(int kind, int count)
{
	int volume;
	float range;
	bool loops;

	for (int i = 0; i < count; i++) {
		switch (kind) {
		case 1:
			volume = 90;
			range = 50.0f;
			loops = false;
			break;
		case 2:
			if (Now() > 7)
				continue;
			volume = Now();
			range = 30.0f;
			loops = true;
			break;
		default:
			continue;
		}
		Play(volume, range, loops);
	}
}
"""
HELPER = """static bool
Choose(int kind, Sound &sound)
{
	switch (kind) {
	case 1:
		sound.volume = 90;
		sound.range = 50.0f;
		sound.loops = false;
		break;
	case 2:
		if (Now() > 7)
			return false;
		sound.volume = Now();
		sound.range = 30.0f;
		sound.loops = true;
		break;
	default:
		return false;
	}
	return true;
}

"""
USER = """void
Process(int kind, int count)
{
	Sound sound;

	for (int i = 0; i < count; i++) {
		if (!Choose(kind, sound))
			continue;
		Play(sound.volume, sound.range, sound.loops);
	}
}
"""
NEW = HEAD + STRUCT + HELPER + USER
FILE = "src/audio/Sounds.cpp"


def problems(old, new, recipe="R"):
    with mock.patch.object(trial, "texts", lambda f, base, tip: (old, new)):
        return own.fields_followed(recipe, [FILE], "HEAD", None)[0]


def unset(new, old=OLD):
    return lateset.problems({FILE: (old, new)})


class On(unittest.TestCase):
    def setUp(self):
        self.was, lateset.ON = lateset.ON, True

    def tearDown(self):
        lateset.ON = self.was


class Steps(On):
    def test_right_step(self):
        self.assertEqual(problems(OLD, NEW), [])
        self.assertEqual(unset(NEW), [])

    def test_off(self):
        lateset.ON = False
        self.assertTrue(problems(OLD, NEW))

    def test_only_results(self):
        self.assertTrue(problems(OLD, NEW, "V"))

    def planted(self, *pairs):
        for a, b in pairs:
            self.assertIn(a, NEW)
            with self.subTest(a=a, b=b):
                self.assertTrue(problems(OLD, NEW.replace(a, b, 1)))

    def test_changed_steps_1(self):
        self.planted(("volume = 90", "volume = 91"), ("		sound.loops = false;\n", ""), ("			return false;\n		sound.volume", "			return true;\n		sound.volume"), ("		sound.volume = Now();\n", ""))

    def test_changed_steps_2(self):
        self.planted(("	default:\n		return false;\n", ""), ("	return true;", "	return false;"), ("		if (!Choose(kind, sound))\n			continue;\n", "		Choose(kind, sound);\n"),
                     ("		if (!Choose", "		if (Choose"))

    def test_changed_steps_3(self):
        self.planted(("Sound &sound", "Sound sound"), ("		Play(sound.volume, sound.range, sound.loops);\n	}", "	}\n	Play(sound.volume, sound.range, sound.loops);"),
                     ("	Sound sound;\n", "	Sound sound;\n	Play(sound.volume, 0.0f, false);\n"), ("	Sound sound;\n", "	static Sound sound;\n"))

    def test_start_value(self):
        for a, b in (("	int volume;", "	int volume = 0;"), ("	float range;", "	float range = 1.0f;"), ("	bool loops;", "	bool loops = false;")):
            with self.subTest(b=b):
                old = OLD.replace("	default:\n		continue;\n", "	default:\n		break;\n").replace("		default:\n			continue;\n", "		default:\n			break;\n").replace(a, b)
                self.assertNotEqual(old, OLD)
                new = NEW.replace("	default:\n		return false;\n", "")
                self.assertTrue(problems(old, new))

    def test_start_value_that_nobody_read(self):
        for a, b, line in (("	int volume;", "	int volume = 0;", "volume = 0"), ("	float range;", "	float range = 1.0f;", "range = 1.0f"), ("	bool loops;", "	bool loops = true;", "loops = true")):
            with self.subTest(b=b):
                old = OLD.replace(a, b)
                self.assertTrue(problems(old, NEW))
                self.assertEqual(problems(old, NEW.replace("	Sound sound;\n", "	Sound sound;\n	sound.%s;\n" % line)), [])

    def test_a_field_of_its_own(self):
        self.assertTrue(problems(OLD, NEW.replace("	bool loops;\n};", "	bool loops;\n	int more;\n};")))

    def test_start_value_kept(self):
        old = OLD.replace("	int volume;", "	int volume = 5;").replace("			volume = 90;\n", "")
        new = NEW.replace("	Sound sound;\n", "	Sound sound;\n	sound.volume = 5;\n").replace("		sound.volume = 90;\n", "")
        self.assertEqual(problems(old, new), [])
        self.assertTrue(problems(old, new.replace("	sound.volume = 5;\n", "")))


class Paths(On):
    """Only the question whether a field may be read before it is set, as the same fault could stand in the old code"""
    def body(self, text, more=""):
        found = unset(HEAD + STRUCT + more + "void\nProcess(int kind, int count)\n{\n" + text + "}\n")
        self.assertFalse([x for x in found if "start value" in x or "not there once" in x])
        return found

    FILL = "static void\nFill(int kind, Sound &sound)\n{\n	sound.volume = 1;\n	sound.range = 2.0f;\n%s}\n\n"
    ALL = "	Play(sound.volume, sound.range, sound.loops);\n"

    def test_fine(self):
        full = self.FILL % "	sound.loops = true;\n"
        for text in ("	Sound sound;\n	Fill(kind, sound);\n" + self.ALL,
                     "	Sound sound;\n	if (kind == 1)\n		Fill(1, sound);\n	else\n		Fill(2, sound);\n" + self.ALL,
                     "	Sound sound;\n	if (kind == 1)\n		return;\n	Fill(kind, sound);\n" + self.ALL,
                     "	Sound sound;\n	do {\n		Fill(kind, sound);\n	} while (Now() > 3);\n" + self.ALL,
                     "	for (int i = 0; i < count; i++) {\n		Sound sound;\n		Fill(kind, sound);\n" + self.ALL + "	}\n"):
            with self.subTest(text=text):
                self.assertEqual(self.body(text, full), [])

    def test_a_path_too_early(self):
        full = self.FILL % "	sound.loops = true;\n"
        for text in ("	Sound sound;\n" + self.ALL + "	Fill(kind, sound);\n",
                     "	Sound sound;\n	if (kind == 1)\n		Fill(1, sound);\n" + self.ALL,
                     "	Sound sound;\n	for (int i = 0; i < count; i++)\n		Fill(i, sound);\n" + self.ALL,
                     "	Sound sound;\n	while (sound.volume < count)\n		Fill(1, sound);\n",
                     "	for (int i = 0; i < count; i++) {\n		Sound sound;\n		if (i > 0)\n" + self.ALL + "		Fill(kind, sound);\n	}\n",
                     "	Sound sound;\n	sound.volume++;\n	Fill(kind, sound);\n" + self.ALL,
                     "	Sound sound;\n	int *p = &sound.volume;\n	Fill(kind, sound);\n" + self.ALL,
                     "	Sound sound;\n	switch (kind) {\n	case 1:\n		Fill(1, sound);\n		break;\n	case 2:\n		Fill(2, sound);\n		break;\n	}\n" + self.ALL,
                     "	Sound sound;\n	if (kind == 1)\n		goto done;\n	Fill(1, sound);\ndone:\n" + self.ALL):
            with self.subTest(text=text):
                self.assertTrue(self.body(text, full))

    def test_a_path_that_never_sets(self):
        for rest in ("", "	if (kind == 3)\n		sound.loops = true;\n", "	if (kind == 3)\n		return;\n	sound.loops = true;\n", "	while (Now() > kind)\n		sound.loops = true;\n",
                     "	sound.loops = !sound.loops;\n", "	switch (kind) {\n	case 1:\n		sound.loops = true;\n		break;\n	case 2:\n		sound.loops = false;\n	}\n"):
            with self.subTest(rest=rest):
                self.assertTrue(self.body("	Sound sound;\n	Fill(kind, sound);\n" + self.ALL, self.FILL % rest))
                # as long as nobody reads that field, nothing is wrong, unless the helper itself does
                self.assertEqual(bool(self.body("	Sound sound;\n	Fill(kind, sound);\n	Play(sound.volume, sound.range, false);\n", self.FILL % rest)), "!sound" in rest)

    def test_through_two_functions(self):
        show = "static void\nShow(Sound &sound)\n{\n	Play(sound.volume, sound.range, sound.loops);\n}\n\n"
        keep = "static void\nKeep(const Sound &sound)\n{\n	Play(sound.volume, 1.0f, false);\n}\n\n"
        outer = "static bool\nOuter(int kind, Sound &sound)\n{\n	if (kind > 4)\n		return %s;\n	Fill(kind, sound);\n	return true;\n}\n\n"
        full = self.FILL % "	sound.loops = true;\n"
        call = "	Sound sound;\n	if (Outer(kind, sound))\n		Show(sound);\n"
        self.assertEqual(self.body(call, full + show + outer % "false"), [])
        self.assertTrue(self.body(call, full + show + outer % "true"))
        self.assertTrue(self.body("	Sound sound;\n	Outer(kind, sound);\n	Show(sound);\n", full + show + outer % "false"))
        self.assertTrue(self.body("	Sound sound;\n	Keep(sound);\n", keep))
        self.assertTrue(self.body("	Sound sound;\n	Show(sound);\n", show))

    def test_single_fields(self):
        loud = "static void\nLoud(int &volume, float &range)\n{\n%s	range = 2.0f;\n}\n\n"
        fill = "static void\nFill(Sound &sound)\n{\n	Loud(sound.volume, sound.range);\n	sound.loops = true;\n}\n\n"
        call = "	Sound sound;\n	Fill(sound);\n" + self.ALL
        self.assertEqual(self.body(call, loud % "	volume = 1;\n" + fill), [])
        for line in ("", "	if (range > 1.0f)\n		volume = 1;\n", "	volume++;\n", "	if (Now() > 1)\n		return;\n	volume = 1;\n"):
            with self.subTest(line=line):
                self.assertTrue(self.body(call, loud % line + fill))
        self.assertTrue(self.body(call, fill))  # nobody knows what it does

    def test_a_function_of_another_file(self):
        fill = "static void\nFill(Sound &sound)\n{\n	Loud(sound.volume, sound.range);\n	sound.loops = true;\n}\n\n"
        call = "	Sound sound;\n	Fill(sound);\n" + self.ALL
        there = {"src/b.cpp": "void\nLoud(int &volume, float &range)\n{\n	volume = 1;\n	range = 2.0f;\n}\n"}

        def ask(files):
            with mock.patch.object(guard, "git", lambda *a: "\n".join(files)), mock.patch.object(splits, "text_of", lambda f, tip=None: files.get(f)), \
                    mock.patch.object(starts, "bodies", lambda n, tip=None, least=0: [t for t in files.values() if "\n%s(" % n in t]):
                return self.body(call, fill)
        self.assertEqual(ask(there), [])
        text = there["src/b.cpp"]
        self.assertTrue(ask({}))
        self.assertTrue(ask({"src/b.cpp": text, "src/c.cpp": text}))
        self.assertTrue(ask({"src/b.cpp": text.replace("	volume = 1;", "	if (range > 1.0f)\n		volume = 1;")}))
        self.assertTrue(ask({"src/b.cpp": text.replace("	volume = 1;", "#ifdef X\n	volume = 1;\n#endif")}))

    def test_types(self):
        fill = "static void\nFill(Sound &sound)\n{\n	sound.volume = 1;\n	sound.range = 2.0f;\n	sound.loops = true;\n}\n\n"
        text = HEAD + STRUCT + fill + "void\nProcess(int kind, int count)\n{\n	Sound sound;\n	Fill(sound);\n	Play(sound.volume, sound.range, sound.loops);\n}\n"
        self.assertEqual(unset(text), [])
        self.assertTrue(unset(text.replace("	bool loops;", "	CString loops;", 1)))
        self.assertTrue(unset(text.replace("	Sound sound;\n", "	Sound sound;\n#define LOUD sound.volume\n")))
        self.assertEqual(unset(text.replace("	Sound sound;\n", "	Sound sound = { 0, 0.0f, false };\n")), [])

    def test_switched_on(self):
        self.assertTrue(self.was)
        self.assertIs(taken.lateset, lateset)


if __name__ == "__main__":
    unittest.main()
