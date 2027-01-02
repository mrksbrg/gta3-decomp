#!/usr/bin/env python
"""Tests of groupfirst.py: labels of a switch asked for with IsOneOf() first"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import groupfirst  # noqa: E402
import oneof  # noqa: E402
import own  # noqa: E402

TOP = '#include "common.h"\n%s\nint Other(int x) { return x; }\n\n'
OLD = TOP % "" + """void
Show(Thing *t, int n)
{
	Begin(t);
	switch(t->kind) {
	case RED:
	case BLUE:
	case GREEN:
		t->a = n;
		Paint(t);
		break;
	case GREY:
		Fade(t);
		break;
#ifdef EXTRA
	case PINK:
		return;
#endif
	default:
		Drop(t);
		break;
	}
	End(t);
}
"""
NEW = TOP % '#include "OneOf.h"' + """void
Show(Thing *t, int n)
{
	Begin(t);
	if(IsOneOf(t->kind, RED, BLUE, GREEN)) {
		t->a = n;
		Paint(t);
	} else switch(t->kind) {
	case GREY:
		Fade(t);
		break;
#ifdef EXTRA
	case PINK:
		return;
#endif
	default:
		Drop(t);
		break;
	}
	End(t);
}
"""
HEAD, TAIL = TOP % "" + "int\nPick(int c)\n{\n", "}\n"
GROUP = "	switch(c) {\n	case A:\n	case B:\n	case C:\n		%s\n	default:\n		%s\n	}\n"


class GroupFirst(unittest.TestCase):
    def setUp(self):
        self.was, groupfirst.ON = groupfirst.ON, True
        self.files, groupfirst.FILES = groupfirst.FILES, {"src/core/a.cpp"}

    def tearDown(self):
        groupfirst.ON, groupfirst.FILES = self.was, self.files

    def said(self, old, new, f="src/core/a.cpp"):
        return groupfirst.check({f: (old, new)})[0][1]

    def test_off(self):
        self.assertTrue(self.was)  # on since 31 December 2026
        groupfirst.ON = False
        self.assertIn("off", self.said(OLD, NEW))
        self.assertIn("groupfirst.py", own.RECIPES.values())

    def test_only_these_files(self):
        self.assertEqual({"src/control/CarCtrlChooseModel.cpp", "src/core/ControllerTextKeyboard.cpp", "src/skel/events.cpp",
                          "src/peds/PlayerProcessStates.cpp", "src/peds/PedSetEntityObjective.cpp", "src/core/CameraCutscene.cpp",
                          "src/audio/AudioLogicScriptOneShot.cpp", "src/core/CameraTrainNodes.cpp", "src/renderer/SpecialFXLights.cpp"}, self.files)
        self.assertEqual("", self.said(OLD, NEW))
        self.assertIn("is for", self.said(OLD, NEW, "src/core/b.cpp"))

    def test_the_same(self):
        self.assertEqual(self.said(OLD, NEW), "")
        self.assertEqual(self.said(OLD.replace("\n", "\r\n"), NEW), "")
        self.assertEqual([w for _, w, _ in groupfirst.check({"src/core/a.cpp": (OLD, NEW), oneof.HELPER: ("", oneof.HELPER_TEXT)})], [""])
        self.assertNotEqual([w for _, w, _ in groupfirst.check({"src/core/a.cpp": (OLD, NEW), oneof.HELPER: ("", oneof.HELPER_TEXT.replace("||", "&&"))})], [""])

    def test_the_other_forms(self):
        for a, b, new in (("return 1;", "return 0;", "	if(IsOneOf(c, A, B, C))\n		return 1;\n	return 0;\n"),
                          ("return 1;", "return 0;", "	if(IsOneOf(c, A, B, C))\n		return 1;\n	else\n		return 0;\n"),
                          ("x = 1;\n		break;", "return 0;", "	if(!IsOneOf(c, A, B, C))\n		return 0;\n	x = 1;\n"),
                          ("{ x = 1; break; }", "return 0;", "	if(!IsOneOf(c, A, B, C))\n		return 0;\n	x = 1;\n"),
                          ("x = 1;\n		break;", "x = 2;\n		break;", "	if(IsOneOf(c, A, B, C))\n		x = 1;\n	else\n		x = 2;\n"),
                          ("x = 1;\n		break;", "break;", "	if(IsOneOf(c, A, B, C))\n		x = 1;\n")):
            for behind in ("", "	Add(x);\n	return x;\n"):
                if behind and "return 0;\n" in new and "!" not in new:
                    continue  # what stands behind never ran
                self.assertEqual(self.said(HEAD + GROUP % (a, b) + behind + TAIL, HEAD + new + behind + TAIL), "", new)

    def test_the_other_forms_with_a_fault(self):
        for a, b, new in (("return 1;", "return 0;", "	if(!IsOneOf(c, A, B, C))\n		return 1;\n	return 0;\n"),
                          ("x = 1;\n		break;", "return 0;", "	if(IsOneOf(c, A, B, C))\n		return 0;\n	x = 1;\n"),
                          ("x = 1;\n		break;", "return 0;", "	if(!IsOneOf(c, A, B, C))\n		x = 0;\n	x = 1;\n"),
                          ("x = 1;\n		break;", "x = 2;\n		break;", "	if(IsOneOf(c, A, B, C))\n		x = 1;\n	x = 2;\n"),
                          ("x = 1;\n		break;", "x = 2;\n		break;", "	if(IsOneOf(c, A, B, C))\n		x = 1;\n"),
                          ("{ int x = 1; Add(x); break; }", "return 0;", "	if(!IsOneOf(c, A, B, C))\n		return 0;\n	int x = 1; Add(x);\n"),
                          ("x = 1;", "x = 2;\n		break;", "	if(IsOneOf(c, A, B, C))\n		x = 1;\n	else\n		x = 2;\n"),
                          ("x = 1;\n		break;", "break;", "	if(IsOneOf(c, A, B))\n		x = 1;\n"),
                          ("x = 1;\n		break;", "break;", "	if(IsOneOf(c, A, B, C, D))\n		x = 1;\n"),
                          ("x = 1;\n		break;", "break;", "	if(IsOneOf(c, A, B, C) && x)\n		x = 1;\n"),
                          ("x = 1;\n		break;", "break;", "	if(IsOneOf(c, A, B, C)) {\n		x = 1;\n		break;\n	}\n")):
            self.assertNotEqual(self.said(HEAD + GROUP % (a, b) + "	Add(x);\n	return x;\n" + TAIL, HEAD + new + "	Add(x);\n	return x;\n" + TAIL), "", new)

    def test_planted_faults(self):
        for a, b in (("BLUE, GREEN", "BLUE"), ("GREEN))", "GREEN, GREY))"), ("GREEN))", "GREEN, RED))"), ("IsOneOf(t->kind", "IsOneOf(t->a"), ("switch(t->kind", "switch(t->a"), ("if(IsOneOf", "if(!IsOneOf"),
                     ("t->a = n;\n		Paint(t);", "Paint(t);\n		t->a = n;"), ("		Paint(t);\n", ""), ("Fade(t)", "Drop(t)"), ("	case GREY:\n		Fade(t);\n		break;\n", ""), ("else switch", "switch"),
                     ("#ifdef EXTRA", "#ifndef EXTRA"), ("#ifdef EXTRA", "#ifdef MORE"), ("		return;\n", "		break;\n"), ("	End(t);\n", ""), ("	Begin(t);\n", ""), ("Other(int x)", "Other(long x)"),
                     ("		Drop(t);\n		break;\n", "		break;\n"), ("Fade(t);\n		break;\n", "Fade(t);\n"), ("	} else", "		break;\n	} else"), ("(t->kind, RED", "(Kind(t), RED"), ("(t->kind, RED", "(t->kind, RED + 1"),
                     ("void\nShow", "static void\nShow"), ('#include "OneOf.h"', '#include "Pool.h"'), ("	Begin(t);\n", "	Begin(t);\n	if(n)\n")):
            self.assertEqual(NEW.count(a), 1, a)
            self.assertNotEqual(self.said(OLD, NEW.replace(a, b)), "", a + " -> " + b)

    def test_old_code_that_is_refused(self):
        for a, b in (("		Paint(t);\n		break;\n", "		Paint(t);\n"), ("		Paint(t);\n", "		if(n)\n			break;\n		Paint(t);\n"), ("	End(t);\n", "Out:\n	End(t);\n	goto Out;\n")):
            old = OLD.replace(a, b)
            new = NEW.replace(a if a in NEW else "		Paint(t);\n	} else", b if a in NEW else ("		Paint(t);\n	} else"))
            self.assertNotEqual(self.said(old, new), "", b)
        self.assertNotEqual(self.said(OLD, NEW, "src/core/a.h"), "")

    def test_a_loop_around_it(self):
        old = TOP % "" + "void F(int c)\n{\n	while(More()) {\n	switch(c) {\n	case A:\n	case B:\n	case C:\n		return;\n	default:\n		return;\n	}\n	}\n	End();\n}\n"
        new = TOP % "" + "void F(int c)\n{\n	while(More()) {\n	if(IsOneOf(c, A, B, C))\n		return;\n	return;\n	}\n	End();\n}\n"
        self.assertEqual(self.said(old, new), "")
        self.assertNotEqual(self.said(old, new.replace("	End();\n", "")), "")  # reached if the loop never begins


if __name__ == "__main__":
    unittest.main()
