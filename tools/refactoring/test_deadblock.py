"""A block that no path reaches: what the check takes and what it refuses"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import deadblock  # noqa: E402

DEAD = "\tif(!ok){\n\t\tAgain(id);\n\t\tif(id > 3)\n\t\t\tSay(id);\n\t\treturn false;\n\t}\n\n"
OLD = ("static int count;\n\nbool\nLoad(int id)\n{\n\tbool ok;\n\n\tif(id < 10){\n\t\tif(Lacks(id)){\n\t\t\tClose();\n\t\t\treturn false;\n\t\t}\n\t\tok = LoadModel(id);\n\t\tFinish(id);\n"
       "\t\tif(!ok){\n\t\t\tSay(id);\n\t\t\treturn Retry(id);\n\t\t}\n\t}else{\n\t\tok = LoadTexture(id);\n\t\tif(!ok)\n\t\t\treturn Retry(id);\n\t}\n\n\tClose();\n\n" + DEAD + "\tAdd(id);\n\treturn true;\n}\n")
NEW = OLD.replace(DEAD, "")


def why(a=OLD, b=NEW):
    return deadblock.check({"src/core/Load.cpp": (a, b)})[0][1]


class DeadBlock(unittest.TestCase):
    def test_right(self):
        self.assertEqual(why(), "")

    def test_more_has_changed(self):
        for a, b in (("Add(id)", "Add(id + 1)"), ("\tClose();\n\n\tAdd", "\tAdd"), ("int count", "int counts"), ("return true", "return false")):
            self.assertIn(a, NEW)
            self.assertTrue(why(b=NEW.replace(a, b, 1)), a)

    def test_the_block_can_be_reached(self):
        for a, b in (("\t\tif(!ok)\n\t\t\treturn Retry(id);\n", ""), ("return Retry(id);\n\t\t}", "Retry(id);\n\t\t}"), ("\tClose();\n\n", "\tok = Close();\n\n"), ("\tClose();\n\n", "\tClose(ok);\n\n"),
                     ("\tClose();\n\n", "\tClose(&ok);\n\n"), ("\t}else{\n", "\t}else if(id < 20){\n"), ("Finish(id);", "bool &same = ok;"), ("\t\tif(!ok)\n", "\t\tif(ok)\n"),
                     ("\tbool ok;\n", "\tbool &ok = okay;\n"), ("\tbool ok;\n", ""), ("\t\tif(!ok)\n\t\t\treturn Retry(id);\n", "#ifdef FIX_BUGS\n\t\tif(!ok)\n\t\t\treturn Retry(id);\n#endif\n"),
                     ("\tClose();\n\n", "again:\n\tClose();\n\n"), ("\t\tif(!ok)\n\t\t\treturn Retry(id);\n", "\t\tif(!ok)\n\t\t\treturn Retry(id);\n\t\tok = Last();\n")):
            self.assertIn(a, NEW, a)
            self.assertTrue(why(OLD.replace(a, b, 1), NEW.replace(a, b, 1)), b)

    def test_another_block(self):
        for a, b in (("if(!ok){\n\t\tAgain", "if(ok){\n\t\tAgain"), ("if(!ok){\n\t\tAgain", "if(!okay){\n\t\tAgain"), ("\t\treturn false;\n\t}\n\n\tAdd", "\t\treturn false;\n\t}else\n\t\tGo();\n\n\tAdd")):
            self.assertIn(a, OLD)
            self.assertTrue(why(a=OLD.replace(a, b, 1)), b)

    def test_off(self):
        import own
        self.assertFalse(deadblock.ON)
        self.assertNotIn(deadblock.RECIPE, own.RECIPES)


if __name__ == "__main__":
    unittest.main()
