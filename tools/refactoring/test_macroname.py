"""macroname.py: a macro under an #if behind `->`"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import macroname  # noqa: E402

DEFINES = "#ifndef GTA_PS2\n#define CHANNEL m_nActive\n#endif\n#define ALWAYS m_nOther\n"


class MacroName(unittest.TestCase):
    def test_which_macros(self):
        self.assertEqual(macroname.under_an_if(DEFINES), {"CHANNEL"})
        self.assertEqual(macroname.under_an_if(DEFINES.replace("\n", "\r\n")), {"CHANNEL"})
        self.assertEqual(macroname.under_an_if("#ifndef A_H\n#define A_H\n#define CHANNEL m_nActive\n#endif\n"), set())
        self.assertEqual(macroname.under_an_if("#ifndef A_H\n#define A_H\n" + DEFINES + "#endif\n"), {"CHANNEL"})
        self.assertEqual(macroname.under_an_if("#ifdef B\n#define SIZE 43\n#define Min(a, b) less\n#else\n#define CHANNEL m_a\n#endif\n"), {"CHANNEL"})

    def test_problems(self):
        ask = lambda a, b: macroname.problems("src/audio/A.cpp", a, b, {"CHANNEL"})  # noqa: E731
        self.assertTrue(ask("Stop(CHANNEL);", "Stop(self->CHANNEL);"))
        self.assertTrue(ask("Stop(self->CHANNEL);", "Stop(self->CHANNEL); Go(self->CHANNEL);"))
        self.assertTrue(ask("Stop(CHANNEL);", "Stop(self.CHANNEL);"))
        self.assertTrue(ask(None, "Stop(self->CHANNEL);"))
        for fine in ("Stop(CHANNEL);", "Stop(self, CHANNEL);", "Stop(self->m_nActive);", "// self->CHANNEL\n", "Stop(self->CHANNELS);"):
            self.assertEqual(ask("Stop(CHANNEL);", fine), [], fine)
        self.assertEqual(ask("Stop(self->CHANNEL);", "Halt(self->CHANNEL);"), [])


if __name__ == "__main__":
    unittest.main()
