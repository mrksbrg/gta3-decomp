"""Tests of argmap.py where a table names a static function that has the last name of the changed member function."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
from test_argmap import MEMBER_NEW, MEMBER_OLD  # noqa: E402

COMMANDS = """static int8
Draw(CRunningScript *script, int32)
{
	CLine::Draw(g_x, g_y, 1, 2);
	return 0;
}

static const tCommand aCommands[] = {
	{ COMMAND_DRAW, Draw },
	{ COMMAND_LAST, Last },
};
"""


def ask(change=lambda t: t):
    was = change(COMMANDS)
    old, new = dict(MEMBER_OLD), dict(MEMBER_NEW)
    old["src/b.cpp"], new["src/b.cpp"] = was, was.replace("CLine::Draw(g_x, g_y,", "CLine::Draw({ g_x, g_y },")
    for t in old, new:
        t["src/a.h"] = t["src/a.h"].replace("CVector2D &pos", "Spot &pos")
        t["src/a.cpp"] = t["src/a.cpp"].replace("CVector2D &pos", "Spot &pos")
    new["src/a.h"] = "struct Spot\n{\n\tfloat x, y;\n};\n\n" + new["src/a.h"]
    effects = mock.Mock(bodies={})
    return argmap.compare(old, new, {}, effects)[0]


class TableRow(unittest.TestCase):
    def test_the_static_function_in_a_row(self):
        self.assertEqual(ask(), [])

    def test_everything_else_stays_refused(self):
        for what, change in (
                ("no static function of that name", lambda t: t.replace("static int8\nDraw(", "static int8\nDrawIt(")),
                ("a function that is not static", lambda t: t.replace("static int8\nDraw(", "int8\nDraw(")),
                ("the member itself", lambda t: t.replace("DRAW, Draw }", "DRAW, CLine::Draw }")),
                ("its address", lambda t: t.replace("DRAW, Draw }", "DRAW, &CLine::Draw }")),
                ("the rows of a member see the members", lambda t: t.replace("aCommands[]", "CLine::aCommands[]")),
                ("a table in a function", lambda t: t.replace("static const tCommand", "void\nCLine::Go(void)\n{\n\tstatic const tCommand") + "}\n"),
                ("a class", lambda t: t.replace("static const tCommand aCommands[] = {", "class CLine {").replace("{ COMMAND_LAST, Last },", "")),
                ("a macro", lambda t: t.replace("static const", "#define GO Draw\nstatic const")),
                ("part of an expression", lambda t: t.replace("DRAW, Draw }", "DRAW, 1 + Draw }")),
                ("without a table", lambda t: t + "tHandler *handler = Draw;\n")):
            self.assertNotEqual(change(COMMANDS), COMMANDS, what)
            self.assertNotEqual(ask(change), [], what)


if __name__ == "__main__":
    unittest.main()
