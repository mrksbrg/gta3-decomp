"""trial.py: a moved block with a `return` in code that the played build leaves out"""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import identical  # noqa: E402
import leftout  # noqa: E402
import trial  # noqa: E402

BLOCK = """	if(!given){
		path.start = (char*)malloc(size);
		if(!path.start)
			return NULL;
	}else
		path.start = given;
"""
OLD = """#include "common.h"
#ifdef __SWITCH__
char*
Resolve(const char *name, char *given, int size, tPath &path)
{
	if(!name)
		return NULL;
""" + BLOCK + """#ifdef LONG_PATHS
	path.limit = path.start + 2*size;
#else
	path.limit = path.start + size;
#endif
	return path.start;
}
#endif
"""
HELPER = "static bool\nFindMemory(char *given, int size, tPath &path)\n{\n" + BLOCK.replace("return NULL", "return true") + "	return false;\n}\n\n"
NEW = OLD.replace(BLOCK, "	if(FindMemory(given, size, path))\n		return NULL;\n").replace("char*\nResolve", HELPER + "char*\nResolve")


class AwayReturn(unittest.TestCase):
    def go(self, new=NEW, old=OLD, kinds=("return", "left-out"), on=True, away=("src/p.cpp Resolve",)):
        now = set(kinds)
        with mock.patch.object(trial, "texts", lambda f, b, t: (old, new)), mock.patch.object(leftout, "of", lambda *a: list(away)), \
                mock.patch.object(identical, "other_home", lambda f, t: None), mock.patch.object(trial, "NOW", now), mock.patch.object(trial, "AWAY", on):
            return trial.returns_problem(["src/p.cpp"], "HEAD", None)

    def test_the_rule(self):
        self.assertEqual(self.go(), "")
        self.assertIn("left-out", self.go(kinds=("return",)))
        self.assertIn("left-out", self.go(on=False))

    def test_faults(self):
        for a, b in (("return true;", "return false;"), ("	return false;\n}", "	return true;\n}"), ("if(FindMemory", "if(!FindMemory"), ("if(!path.start)", "if(path.start)"), ("if(!given)", "if(given)"),
                     ("path.start = given;", "path.start = NULL;"), ("malloc(size)", "malloc(2*size)"), ("FindMemory(given, size, path))\n		return NULL;", "FindMemory(given, size, path))\n		return given;"),
                     ("FindMemory(given, size, path)", "FindMemory(given, 2*size, path)"), ("path.start + 2*size", "path.start + 3*size"), ("path.start + size;", "path.start - size;"), ("	if(!name)\n		return NULL;\n", ""),
                     ("	return path.start;", "	return given;"), ("#ifdef LONG_PATHS", "#ifndef LONG_PATHS")):
            self.assertIn(a, NEW)
            self.assertTrue(self.go(NEW.replace(a, b, 1)), a)

    def test_after_the_call(self):
        late = NEW.replace("	if(FindMemory(given, size, path))\n		return NULL;\n", "").replace("	return path.start;", "	if(FindMemory(given, size, path))\n		return NULL;\n	return path.start;")
        self.assertIn("logic.py", self.go(late))
        self.assertTrue(self.go(NEW.replace("		return NULL;\n#ifdef", "		;\n#ifdef")))

    def test_a_helper_for_one_setting_only(self):
        self.assertTrue(self.go(NEW.replace(HELPER, "#ifdef LONG_PATHS\n" + HELPER + "#endif\n")))

    def test_a_block_that_gives_back_a_variable(self):
        self.assertIn("no constant", self.go(NEW.replace("path))\n		return NULL;", "path))\n		return given;"), OLD.replace("			return NULL;", "			return given;")))


if __name__ == "__main__":
    unittest.main()
