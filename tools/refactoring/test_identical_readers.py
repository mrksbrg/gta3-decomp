#!/usr/bin/env python
"""Tests of identical.readers_of(): which files have to be compared when a header changes. No compiler."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import identical  # noqa: E402

TEXTS = {
    "src/a/One.h": "int one;\n",
    "src/a/Two.h": "#ifdef NEVER\n#include \"One.h\"\n#endif\n",
    "src/a/One.cpp": "#include \"common.h\"\n#include \"a/ONE.H\"\n",
    "src/a/Two.cpp": "  #  include <a\\Two.h>\n",
    "src/a/Long.cpp": "#include \\\n\"One.h\"\n",
    "src/a/Macro.cpp": "#include CONFIG_FILE\n",
    "src/a/Round.h": "#include \"Trip.h\"\n",
    "src/a/Trip.h": "#include \"Round.h\"\n",
    "src/a/Far.cpp": "// #include \"One.h\" was here\n#include \"Round.h\"\n",
}


class Readers(unittest.TestCase):
    def of(self, *headers):
        return [f[6:] for f in identical.readers_of(headers, sorted(TEXTS), TEXTS)]

    def test_directly_and_through_another(self):
        self.assertEqual(["Long.cpp", "Macro.cpp", "One.cpp", "One.h", "Two.cpp", "Two.h"], self.of("src/a/One.h"))
        self.assertEqual(["Macro.cpp", "Two.cpp", "Two.h"], self.of("src/a/Two.h"))

    def test_a_circle_ends(self):
        self.assertEqual(["Far.cpp", "Macro.cpp", "Round.h", "Trip.h"], self.of("src/a/Trip.h"))

    def test_two_headers(self):
        self.assertEqual(len(TEXTS), len(self.of("src/a/One.h", "src/a/Trip.h")))

    def test_another_folder_with_the_same_name_counts(self):
        self.assertIn("One.cpp", self.of("src/b/one.h"))


if __name__ == "__main__":
    unittest.main()
