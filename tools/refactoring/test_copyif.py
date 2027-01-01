"""Two rules of everybranch.py and unproven.py: an #if goes with the copy that was all it held, and a `goto` becomes something else"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import everybranch  # noqa: E402
import samewords  # noqa: E402
import unproven  # noqa: E402

LEFT = "static void\n%s(CPed *ped, CVehicle *veh)\n{\n	if (IsNear(ped, veh))\n		ped->Step(veh, 0);\n}\n"
KEPT, COPY = LEFT % "StepAway", (LEFT % "LeaveSide").replace("*ped", "*who").replace("ped", "who")
USE = "void\nCPed::%s(CVehicle *veh)\n{\n	%s(this, veh);\n}\n"
OLD = "#ifndef PORTS\n" + KEPT + "\n" + USE % ("Knock", "StepAway") + "#endif\n\n#ifdef PORTS\n" + COPY + "#endif\n\n#ifdef PORTS\n" + USE % ("Hit", "LeaveSide") + "#endif\n"
NEW = KEPT + "\n#ifndef PORTS\n" + USE % ("Knock", "StepAway") + "#endif\n\n#ifdef PORTS\n" + USE % ("Hit", "StepAway") + "#endif\n"


class AnIfWithItsCopy(unittest.TestCase):
    def ask(self, new=NEW, old=OLD, on=True):
        with mock.patch.object(everybranch, "COPIES", on):
            return everybranch.by_logic({"src/a.cpp": (old, new)}, "HEAD", None)

    def test_a_right_step(self):
        self.assertEqual([], self.ask())
        self.assertTrue(self.ask(on=False))

    def test_an_empty_if_may_stay(self):
        self.assertEqual([], self.ask(NEW.replace("#endif\n\n#ifdef PORTS\n", "#endif\n\n#ifdef PORTS\n#endif\n\n#ifdef PORTS\n", 1)))

    def test_faults(self):
        for old, new in ((OLD.replace("who->Step(veh, 0)", "who->Step(veh, 1)"), NEW),  # the copy differs
                         (OLD.replace("#ifdef PORTS\n" + COPY, "#ifdef PORTS\nint32 nMore;\n" + COPY), NEW),  # something else stood there
                         (OLD.replace(COPY + "#endif", COPY + "#else\nint32 nMore;\n#endif"), NEW), (OLD.replace(COPY + "#endif", COPY + "#else\n#endif"), NEW),
                         (OLD, NEW.replace("#ifdef PORTS\n", "").replace("}\n#endif\n", "}\n", 2).replace("#ifndef PORTS\n", "")),  # the next #if goes, too
                         (OLD, NEW.replace("#ifdef PORTS", "#ifndef PORTS")), (OLD, NEW.replace("#ifdef PORTS", "#ifdef OTHER")),
                         (OLD, "#ifndef PORTS\n" + NEW.replace("#ifndef PORTS\n", "")),  # the twin is not there where the copy was
                         (OLD, NEW.replace("	StepAway(this, veh);\n}\n#endif\n\n#ifdef", "}\n#endif\n\n#ifdef")), (OLD, NEW + "int32 nMore;\n")):
            with self.subTest(new=new, old=old):
                self.assertNotEqual((OLD, NEW), (old, new))
                self.assertTrue(self.ask(new, old))

    def test_what_goes_from_the_old_text(self):
        self.assertEqual(OLD.count("#if") - 1, everybranch.without_copies(OLD, NEW).count("#if"))
        self.assertEqual(OLD, everybranch.without_copies(OLD, NEW.replace("ped->Step(veh, 0)", "ped->Step(veh, 2)")))


JUMP = """static bool
Starts(void)
{
	return IsReady(1);
}

void
Idle(void *arg)
{
	if(IsVisible()){
		Prepare();
		if(!Starts())
			goto popret;
#ifndef FIX_BUGS
		SetFog(1);
#endif
		RenderGame();
	}else{
		if(!Begin(arg))
			goto popret;
	}
	Finish();
	return;

popret:	Pop();
}
"""
AWAY = """static bool
Starts(void)
{
	return IsReady(1);
}

static bool
FailsToRender(void *arg)
{
	if(IsVisible()){
		Prepare();
		if(!Starts())
			return true;
#ifndef FIX_BUGS
		SetFog(1);
#endif
		RenderGame();
	}else{
		if(!Begin(arg))
			return true;
	}
	return false;
}

void
Idle(void *arg)
{
	if(FailsToRender(arg))
		goto popret;
	Finish();
	return;

popret:	Pop();
}
"""


class AJumpThatGoes(unittest.TestCase):
    def ask(self, new, old=JUMP, f="src/a.cpp"):
        with mock.patch.object(samewords, "texts_of", lambda *a: {f: (old, new)}):
            return unproven.goto_problems([f], "HEAD", None)

    def test_a_right_step(self):
        self.assertEqual([], self.ask(AWAY))

    def test_faults(self):
        for a, b in (("	return false;\n}\n\nvoid", "	return true;\n}\n\nvoid"), ("			return true;\n#ifndef", "			return false;\n#ifndef"), ("			return true;\n	}\n", "			return false;\n	}\n"),
                     ("if(FailsToRender(arg))", "if(!FailsToRender(arg))"), ("		goto popret;", "		return;"), ("		SetFog(1);\n", ""), ("#ifndef FIX_BUGS", "#ifdef FIX_BUGS"),
                     ("	return;\n\npopret", "\npopret"), ("popret:	Pop();", "popret:	;"), ("		Prepare();\n		if(!Starts())", "		if(!Starts())"), ("	Finish();\n", "	Finish();\n	Finish();\n"),
                     ("if(!Begin(arg))", "if(Begin(arg))")):
            with self.subTest(a=a, b=b):
                self.assertIn(a, AWAY)
                self.assertTrue(self.ask(AWAY.replace(a, b, 1)))

    def test_only_a_cpp_file_that_was_there(self):
        self.assertTrue(self.ask(AWAY, f="src/a.h"))
        self.assertTrue(self.ask(AWAY, old=""))


if __name__ == "__main__":
    unittest.main()
