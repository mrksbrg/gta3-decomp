#!/usr/bin/env python
"""samewords.py: an #if that a step puts around a new function holds nothing else"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import samewords  # noqa: E402

OLD = "void\nTurn(int n)\n{\n#ifdef WITH_MOUSE\n\tPut(n);\n\tPut(n + 1);\n#endif\n}\n"
NEW = "#ifdef WITH_MOUSE\nstatic void\nPutBoth(int n)\n{\n\tPut(n);\n\tPut(n + 1);\n}\n#endif\n\nvoid\nTurn(int n)\n{\n#ifdef WITH_MOUSE\n\tPutBoth(n);\n#endif\n}\n"


class OwnIf(unittest.TestCase):
    def test_the_step_itself(self):
        self.assertEqual([], samewords.outside({"src/a.cpp": (OLD, NEW)}))

    def test_no_line_of_the_preprocessor_comes_along(self):
        for line in ("#define Put Get", "#define OTHER 70.0f", "#undef Put", "#pragma pack(1)", "#error no", "# define Put Get"):
            for new in (NEW.replace("static void", line + "\nstatic void"), NEW.replace("}\n#endif\n\nvoid", "}\n" + line + "\n#endif\n\nvoid")):
                self.assertNotEqual(NEW, new)
                self.assertNotEqual([], samewords.outside({"src/a.cpp": (OLD, new)}), line)


if __name__ == "__main__":
    unittest.main()
