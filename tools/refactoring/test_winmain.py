"""Rule I: WinMain may be changed without identical code, but not what decides about its unset variable."""
import os
import subprocess
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import cppscan  # noqa: E402
import settings  # noqa: E402
import unset  # noqa: E402

F = "src/skel/win/win.cpp"
TEXT = """static void
Help(void)
{
	Play();
}

int PASCAL
WinMain(HINSTANCE instance, int cmdShow)
{
	MSG message;
	Start();
	while ( TRUE )
	{
		Begin();
#ifdef PS2_MENU
		while( !RsGlobal.quit && !HasToRestart() )
#else
		while( !RsGlobal.quit && !Menu.m_bWantToRestart )
#endif
		{
			if( PeekMessage(&message, nil, 0U, 0U, PM_REMOVE) )
			{
				if( message.message == WM_QUIT )
				{
					break;
				}
				else
				{
					DispatchWindowMessage(message);
				}
			}
			else if( ForegroundApp )
			{
				Play();
			}
		}
		if ( !Menu.m_bWantToRestart )
			break;
	}
	return message.wParam;
}
"""


class WinMain(unittest.TestCase):
    def ask(self, after, before=TEXT, rel=F, function="WinMain", names=("message",), listed=True, same=True):
        row = {"file": F, "function": "WinMain", "variable": "message", "commit": "c", "reason": "read", "scope": ""}
        with mock.patch.object(unset, "list_of_checked", lambda: [row] if listed else []), mock.patch.object(unset.guard, "git", lambda *a: TEXT):
            return unset.stays_unset(rel, function, set(names), cppscan.functions(before), cppscan.functions(after), same=lambda: same)

    def test_a_step_beside_the_messages(self):
        self.assertTrue(unset.IN_WINMAIN)
        self.assertTrue(self.ask(TEXT.replace("				Play();", "				Help();")))
        self.assertTrue(self.ask(TEXT.replace("	Start();\n", "	Help();\n")))

    def test_planted(self):
        for a, b in (
                ("DispatchWindowMessage(message);", "Help(message);"), ("DispatchWindowMessage(message);", "DispatchWindowMessage(message); Use(message);"),
                ("return message.wParam;", "return 0;"), ("return message.wParam;", "return Last(message);"), ("	MSG message;", "	MSG message = {};"),
                ("	MSG message;\n", "	MSG message;\n	message.wParam = 0;\n"), ("!Menu.m_bWantToRestart )\n#endif", "Menu.m_bWantToRestart )\n#endif"),
                ("!HasToRestart()", "HasToRestart()"), ("while ( TRUE )", "while ( Running() )"), ("while ( TRUE )", "for ( int i = 0; i < 2; i++ )"),
                ("message.message == WM_QUIT", "message.message != WM_QUIT"), ("PeekMessage(&message, nil", "PeekMessage(&message, window"),
                ("			if( PeekMessage", "			if( Ready() ) if( PeekMessage"), ("		Begin();\n", "		Begin();\n		Use(&message);\n"),
                ("			if( PeekMessage", "			if( Ready() )\n			if( PeekMessage"), ("	return message", "	if( Ready() )\n	return message"),
                ("			if( PeekMessage", "			while( Ready() )\n\n			if( PeekMessage")):
            self.assertEqual(1, TEXT.count(a), a)
            self.assertFalse(self.ask(TEXT.replace(a, b)), b)
        inside = TEXT.replace("			if( PeekMessage", "			if( Ready() )\n			{\n			if( PeekMessage").replace("		if ( !Menu", "		}\n		if ( !Menu")
        self.assertFalse(self.ask(inside))
        self.assertFalse(self.ask(TEXT.replace("	Play();\n}\n\nint", "	Play();\n}\n\nstatic int\nTake(MSG &message)\n{\n	return message.wParam;\n}\n\nint").replace("return message.wParam;\n}\n\nint", "return message.wParam;\n}\n\nint").replace("	return message.wParam;\n}\n", "	return Take(message);\n}\n")))

    def test_only_this_variable_of_this_function(self):
        step = TEXT.replace("				Play();", "				Help();")
        self.assertFalse(self.ask(step, names=("message", "pos")))
        self.assertFalse(self.ask(step, names=()))
        self.assertFalse(self.ask(step, rel="src/core/main.cpp"))
        self.assertFalse(self.ask(step.replace("WinMain", "WinMain2"), TEXT.replace("WinMain", "WinMain2"), function="WinMain2"))
        self.assertFalse(self.ask(step, listed=False))
        self.assertFalse(self.ask(step, same=False))
        with mock.patch.object(unset, "IN_WINMAIN", False):
            self.assertFalse(self.ask(step))

    def test_config_that_only_asks_for_a_library(self):
        """A line of config.h that asks for RW_D3D9 does not make it a setting of config.h."""
        head, on = "defined RW_D3D9 || defined RWLIBS", {"RW_D3D9"}
        text = "#if " + head + "\nvoid f()\n{\n}\n#endif\n"
        ask = lambda config: settings.always([text, text], [head], config, on)  # noqa: E731
        self.assertEqual({head}, ask("#define MENU\n#if defined(LIBRW) && !defined(RW_D3D9)\n#error no\n#endif\n"))
        for line in ("#define RW_D3D9", "#undef RW_D3D9", "//#define RW_D3D9", "  # define RW_D3D9 1", "// # define RW_D3D9"):
            self.assertEqual(set(), ask("#define MENU\n" + line + "\n"), line)


if __name__ == "__main__":
    unittest.main()
