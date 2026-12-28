#!/usr/bin/env python
"""Tests of commandtable.py: a table with one function per command against the old switch, with planted faults."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import names  # noqa: E402

HEADER = """
class CBase { public: int m_nBase; };
class CRunningScript : public CBase
{
	uint32 m_nIp, m_nWait;
	int m_aVars[8];
	int32 m_nCount;
	void CollectParameters(uint32 *pIp, int16 total);
	int8 Andor();
	int8 ProcessCommands0To99(int32 command);
};
class CPed { public: int m_nCount; void Stop(void); };
"""
OLD = """#include "Script.h"
static int gTotal;

static int
Next(int n)
{
	return n + gTotal;
}

int8 CRunningScript::ProcessCommands0To99(int32 command)
{
	float X;
	int k;
	switch (command) {
	case COMMAND_NOP:
		return 0;
	case COMMAND_WAIT:
	{
		CollectParameters(&m_nIp, 1);
		m_nWait = Next(m_nCount);
		return 1;
	}
	case COMMAND_ANDOR:
		return Andor();
	case COMMAND_LOCATE:
	case COMMAND_LOCATE_3D:
		CollectParameters(&m_nIp, command);
		return 0;
#ifdef LONG
	case COMMAND_STOP:
	{
		CPed *ped = Find(this);
		X = m_aVars[2];
		for (k = 0; k < 3; k++) {
			if (ped->m_nCount == k)
				break;
			ped->Stop();
		}
		if (X > 2.0f)
			break;
		m_nBase = X;
		return 0;
	}
#endif
	case COMMAND_LAST:
		gTotal++;
		break;
	default:
		script_assert(0);
	}
	return -1;
}
"""
NEW = """#include "Script.h"
static int gTotal;

static int
Next(int n)
{
	return n + gTotal;
}

static int8
Nop(CRunningScript *script, int32)
{
	return 0;
}

static int8
Wait(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->m_nWait = Next(script->m_nCount);
	return 1;
}

static int8
RunAndor(CRunningScript *script, int32)
{
	return script->Andor();
}

static int8
Locate(CRunningScript *script, int32 command)
{
	script->CollectParameters(&script->m_nIp, command);
	return 0;
}

#ifdef LONG
static int8
Stop(CRunningScript *script, int32)
{
	float X;
	int k;
	CPed *ped = Find(script);
	X = script->m_aVars[2];
	for (k = 0; k < 3; k++) {
		if (ped->m_nCount == k)
			break;
		ped->Stop();
	}
	if (X > 2.0f)
		return -1;
	script->m_nBase = X;
	return 0;
}
#endif

static int8
Last(CRunningScript *script, int32)
{
	gTotal++;
	return -1;
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_NOP, Nop },
	{ COMMAND_WAIT, Wait },
	{ COMMAND_ANDOR, RunAndor },
	{ COMMAND_LOCATE, Locate },
	{ COMMAND_LOCATE_3D, Locate },
#ifdef LONG
	{ COMMAND_STOP, Stop },
#endif
	{ COMMAND_LAST, Last },
};

static int8
RunCommand(CRunningScript *script, int32 command)
{
	for (const CommandHandler &handler : Handlers) {
		if (handler.command == command)
			return handler.run(script, command);
	}
	script_assert(0);
	return -1;
}

int8 CRunningScript::ProcessCommands0To99(int32 command)
{
	return RunCommand(this, command);
}
"""
KNOWN = names.Classes(lambda word: {"src/Script.h": HEADER} if word in HEADER else {})
FAULTS = (
    ("{ COMMAND_NOP, Nop }", "{ COMMAND_NOP, Wait }"), ("{ COMMAND_LAST, Last },\n", ""), ("{ COMMAND_LAST, Last }", "{ COMMAND_NOP, Last }"), ("{ COMMAND_LOCATE_3D, Locate }", "{ COMMAND_LOCATE_2D, Locate }"),
    ("{ COMMAND_WAIT, Wait },", "{ COMMAND_WAIT, Wait },\n\t{ COMMAND_WAIT, Nop },"), ("{ COMMAND_LAST, Last },", "{ COMMAND_LAST, Last },\n\t{ COMMAND_MORE, Last },"),
    ("#ifdef LONG\n\t{ COMMAND_STOP, Stop },\n#endif\n", ""), ("#ifdef LONG\n\t{ COMMAND_STOP", "#ifndef LONG\n\t{ COMMAND_STOP"), ("#ifdef LONG\nstatic", "#ifdef SHORT\nstatic"),
    ("\treturn 1;", "\treturn 0;"), ("&script->m_nIp, 1", "&script->m_nWait, 1"), ("Next(script->m_nCount)", "Next(m_nCount)"), ("Next(script->m_nCount)", "Next(script->m_nBase)"),
    ("ped->m_nCount == k", "script->m_nCount == k"), ("return script->Andor()", "return Andor()"), ("script->m_nIp, command", "script->m_nIp, 1"), ("X > 2.0f)\n\t\treturn -1;", "X > 2.0f)\n\t\treturn 0;"),
    ("\t\t\tbreak;", "\t\t\treturn -1;"), ("X > 2.0f", "X > 2.5f"), ("k < 3", "k <= 3"), ("\tint k;\n", "\tint k = 1;\n"), ("\tint k;\n", ""), ("Find(script)", "Find(nil)"), ("\tgTotal++;\n", ""), ("\tgTotal++;\n", "\tgTotal++;\n\tgTotal++;\n"),
    ("handler.command == command", "handler.command != command"), ("handler.command == command", "handler.command <= command"), ("run(script, command)", "run(script, 0)"), ("\tscript_assert(0);\n", ""),
    ("\tscript_assert(0);\n\treturn -1;", "\tscript_assert(0);\n\treturn 0;"), ("RunCommand(this, command)", "RunCommand(this, command + 1)"), ("RunCommand(this, command)", "RunCommand(nil, command)"),
    ("return n + gTotal", "return n - gTotal"), ("static int gTotal;", "static int gTotal = 1;"), ("Locate(CRunningScript *script, int32 command)", "Locate(CRunningScript *script, int32)"),
    ("static int8\nLast(", "static int8\nOdd(CRunningScript *script, int32)\n{\n\treturn 0;\n}\n\nstatic int8\nLast("), ("\tscript->m_nWait = Next(script->m_nCount);\n\treturn 1;", "\treturn 1;\n\tscript->m_nWait = Next(script->m_nCount);"),
)


def why(old, new, known=KNOWN):
    return commandtable.check(old, new, "CRunningScript", known)[0]


class CommandTable(unittest.TestCase):
    def test_the_same(self):
        self.assertEqual(commandtable.check(OLD, NEW, "CRunningScript", KNOWN), ("", 2, 7))

    def test_planted_faults(self):
        for a, b in FAULTS:
            self.assertIn(a, NEW)
            self.assertTrue(why(OLD, NEW.replace(a, b, 1)), (a, b))

    def test_faults_in_the_old_text_show_as_well(self):
        for a, b in (("return 1;", "return 0;"), ("case COMMAND_LAST:", "case COMMAND_FIRST:"), ("m_nBase = X;", "m_nBase = k;"), ("return -1;\n}\n", "return 0;\n}\n"), ("script_assert(0);", "script_assert(1);")):
            self.assertIn(a, OLD)
            self.assertTrue(why(OLD.replace(a, b, 1), NEW), (a, b))

    def test_a_case_that_runs_on(self):
        self.assertIn("runs on", why(OLD.replace("\tcase COMMAND_NOP:\n\t\treturn 0;", "\tcase COMMAND_NOP:\n\t\tgTotal = 0;"), NEW.replace("Nop(CRunningScript *script, int32)\n{\n", "Nop(CRunningScript *script, int32)\n{\n\tgTotal = 0;\n")))

    def test_a_name_that_the_file_used(self):
        for f in ("Next", "Find"):
            self.assertTrue(why(OLD, NEW.replace("Nop", f)), f)
        # as another function of that name, chosen by its parameters, before
        old, new = [t.replace("return n + gTotal;", "return Wait(n) + gTotal;") for t in (OLD, NEW)]
        self.assertIn("was used in the file before", why(old, new))

    def test_a_static_variable(self):
        old = OLD.replace("\t\treturn 0;\n\tcase COMMAND_WAIT", "\t\tstatic int n;\n\t\treturn n++;\n\tcase COMMAND_WAIT").replace("\t\tgTotal++;\n\t\tbreak;", "\t\tstatic int n;\n\t\treturn n++;")
        new = NEW.replace("\treturn 0;\n}\n\nstatic int8\nWait", "\tstatic int n;\n\treturn n++;\n}\n\nstatic int8\nWait").replace("\tgTotal++;\n\treturn -1;", "\tstatic int n;\n\treturn n++;")
        self.assertEqual(why(old, new), "")
        one = new.replace("static int8\nLast(CRunningScript *script, int32)\n{\n\tstatic int n;\n\treturn n++;\n}\n\n", "").replace("COMMAND_LAST, Last", "COMMAND_LAST, Nop")
        self.assertIn("static variable", why(old, one))

    def test_two_switches_in_one_table(self):
        head = "int8 CRunningScript::ProcessCommands0To99(int32 command)\n"
        second = head.replace("0To99", "100To199") + "{\n\tswitch (command) {\n\tcase COMMAND_MORE:\n\t\treturn 0;\n\tdefault:\n\t\tscript_assert(0);\n\t}\n\treturn -1;\n}\n"
        new = NEW.replace("\t{ COMMAND_LAST, Last },", "\t{ COMMAND_LAST, Last },\n\t{ COMMAND_MORE, Nop },") + head.replace("0To99", "100To199") + "{\n\treturn RunCommand(this, command);\n}\n"
        self.assertIn("Give each its own", why(OLD + second, new))
        self.assertTrue(why(OLD + second, new.replace("\t{ COMMAND_MORE, Nop },", "")))

    def test_an_if_that_begins_in_one_switch_and_ends_in_the_next(self):
        """Script6.cpp: where the condition is off, both functions are one"""
        first = "\tcase COMMAND_LAST:\n\t\tgTotal++;\n\t\tbreak;\n"
        self.assertEqual(1, OLD.count(first))
        second = "int8 CRunningScript::ProcessCommands100To199(int32 command)\n{\n\tint n;\n\tswitch (command) {\n"
        old = OLD.replace(first, "#ifdef PC\n\tdefault:\n\t\tscript_assert(0);\n\t}\n\treturn -1;\n}\n\n" + second + "#endif\n" + first + "\tcase COMMAND_MORE:\n\t\tn = Next(1);\n\t\treturn n;\n")
        old = old.replace("\tint k;\n", "\tint k;\n#ifndef PC\n\tint n;\n#endif\n", 1)
        more = "static int8\nMore(CRunningScript *script, int32)\n{\n\tint n;\n\tn = Next(1);\n\treturn n;\n}\n\nstruct CommandHandler"
        between = "#ifdef PC\n};\n\nstatic const CommandHandler MoreHandlers[] = {\n#endif\n"
        new = NEW.replace("struct CommandHandler", more, 1).replace("\t{ COMMAND_LAST, Last },\n", between + "\t{ COMMAND_LAST, Last },\n\t{ COMMAND_MORE, More },\n")
        end = NEW[NEW.index("static int8\nRunCommand"):]
        end = end.replace("RunCommand", "RunMore").replace(": Handlers", ": MoreHandlers").replace("0To99", "100To199")
        new += "\n#ifdef PC\n" + end + "#endif\n"
        self.assertEqual(commandtable.check(old, new, "CRunningScript", KNOWN), ("", 4, 8))
        both = {"CRunningScript::ProcessCommands0To99", "CRunningScript::ProcessCommands100To199"}
        for name in both:
            self.assertEqual(commandtable.tied(old, name), both)  # step.py takes them in one step
        self.assertEqual(commandtable.tied(old, "Next"), {"Next"})
        self.assertEqual(commandtable.tied(OLD + "#ifdef PC\n" + second + "\t}\n\treturn 0;\n}\n#endif\n", "CRunningScript::ProcessCommands0To99"), {"CRunningScript::ProcessCommands0To99"})
        last = new.rindex
        wrong = {
            "a row in the wrong table": new.replace("\t{ COMMAND_LAST, Last },\n", "").replace(between, "\t{ COMMAND_LAST, Last },\n" + between),
            "a row in both": new.replace(between, "\t{ COMMAND_LAST, Last },\n" + between),
            "the other table, second": new.replace(": MoreHandlers", ": Handlers"),
            "the other table, first": new.replace(": Handlers", ": MoreHandlers"),
            "each the other's": new.replace(": MoreHandlers", ": X").replace(": Handlers", ": MoreHandlers").replace(": X", ": Handlers"),
            "the other search, second": new[:last("RunMore(this")] + new[last("RunMore(this"):].replace("RunMore", "RunCommand"),
            "the other search, first": new.replace("return RunCommand(this", "return RunMore(this"),
            "another condition": new.replace(between, between.replace("ifdef", "ifndef")),
            "no condition": new.replace(between, between.replace("#ifdef PC\n", "").replace("#endif\n", "")),
            "one table on every build": new.replace(between, ""),
            "the #endif a row later": new.replace(between + "\t{ COMMAND_LAST, Last },\n", between.replace("#endif\n", "\t{ COMMAND_LAST, Last },\n#endif\n")),
            "another end for an unknown command": new[:last("script_assert(0)")] + new[last("script_assert(0)"):].replace("script_assert(0)", "script_assert(1)"),
            "a table that nobody uses": new + "static const CommandHandler Third[] = {\n\t{ COMMAND_NOP, Nop },\n};\n",
            "the function on every build": new.replace("\n#ifdef PC\nstatic int8\nRunMore", "\nstatic int8\nRunMore").rsplit("#endif\n", 1)[0],
            "another body": new.replace("n = Next(1)", "n = Next(2)"),
        }
        for what, text in wrong.items():
            self.assertNotEqual(text, new, what)
            self.assertTrue(why(old, text), what)
        for a, b in FAULTS:
            self.assertTrue(why(old, new.replace(a, b, 1)), (a, b))
        # one search for both, which gets the table
        one = new.replace("static int8\nRunCommand(CRunningScript", "template<size_t N>\nstatic int8\nRunCommand(const CommandHandler (&handlers)[N], CRunningScript").replace(": Handlers)", ": handlers)")
        more = one[one.index("static int8\nRunMore"):one.index("int8 CRunningScript::ProcessCommands100To199")]
        one = one.replace(more, "").replace("RunCommand(this", "RunCommand(Handlers, this").replace("RunMore(this", "RunCommand(MoreHandlers, this")
        self.assertEqual(commandtable.check(old, one, "CRunningScript", KNOWN), ("", 4, 8))
        for a, b in (("RunCommand(MoreHandlers,", "RunCommand(Handlers,"), ("RunCommand(Handlers,", "RunCommand(MoreHandlers,"), ("RunCommand(MoreHandlers,", "RunCommand(Third,"), (": handlers)", ": Handlers)"),
                     ("[N], CR", "[2], CR"), ("[N], CR", "[N + 1], CR"), ("size_t N", "size_t N = 3"), ("const CommandHandler (&", "const OtherHandler (&"), ("handler.command == command", "handler.command != command"),
                     ("RunCommand(MoreHandlers, this, command)", "RunCommand(MoreHandlers, nil, command)"), ("RunCommand(MoreHandlers, this, command)", "RunCommand(MoreHandlers, this, command + 1)"),
                     (between, "\t{ COMMAND_LAST, Last },\n" + between), (between, between.replace("ifdef", "ifndef")), (between, ""),
                     ("\tscript_assert(0);\n", ""), ("template<size_t N>\n", "")):
            self.assertIn(a, one)
            self.assertTrue(why(old, one.replace(a, b, 1)), (a, b))

    def test_a_variable_with_the_name_of_a_member(self):
        old = OLD.replace("\tint k;\n", "\tint k;\n\tint m_nWait;\n")
        self.assertTrue(why(old, NEW))
        self.assertTrue(why(old, NEW.replace("\tscript->CollectParameters(&script->m_nIp, 1);\n\tscript->m_nWait", "\tint m_nWait;\n\tscript->CollectParameters(&script->m_nIp, 1);\n\tscript->m_nWait")))

    def test_conditions_that_are_contraries(self):
        text = "#if V <= 3\na\n#endif\n#if V > 3\nb\n#endif\n#if V < 3\nc\n#endif\n#if !defined X // why\nd\n#endif"
        self.assertEqual(commandtable.conditions(text), ["V > 3", "V >= 3", "! defined X"])
        self.assertEqual(commandtable.chosen(text, {"V > 3": True, "V >= 3": True, "! defined X": False}), "b")
        self.assertEqual(commandtable.chosen(text, {"V > 3": False, "V >= 3": False, "! defined X": True}), "a\nc\nd")

    def test_what_cannot_be_read(self):
        nobody = names.Classes(lambda word: {})
        self.assertIn("can't be read", why(OLD, NEW, nobody))
        self.assertIn("#pragma", why(OLD, NEW.replace("static int8\nNop", "#pragma optimize(\"\", off)\nstatic int8\nNop")))
        self.assertTrue(why(OLD, OLD))
        self.assertTrue(why(NEW, NEW))


if __name__ == "__main__":
    unittest.main()
