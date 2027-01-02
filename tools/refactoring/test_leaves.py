"""trial.leaves(): which new functions take a jump out of their block along."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import trial  # noqa: E402

OLD = "bool A(int n)\n{\n\twhile(n--){\n\t\tif(n == 3)\n\t\t\treturn true;\n\t\tif(n == 5)\n\t\t\tcontinue;\n\t\tTake(n);\n\t}\n\treturn false;\n}\n"
ONE = "static bool\nB(int n)\n{\n\tif(n == 3)\n\t\treturn true;\n\treturn false;\n}\n"


class Leaves(unittest.TestCase):
    def test_return(self):
        self.assertEqual(trial.leaves(OLD, ONE + OLD.replace("if(n == 3)", "if(B(n))")), ["B"])

    def test_continue(self):
        for call in ("if(!B(n))", "if( cam.B(n) ) {"):
            self.assertEqual(trial.leaves(OLD, ONE + OLD.replace("if(n == 5)", call)), ["B"], call)

    def test_another_use_of_the_answer(self):
        self.assertEqual(trial.leaves(OLD, ONE + OLD.replace("Take(n)", "if(B(n)) Take(n)")), [])

    def test_a_plain_question(self):
        self.assertEqual(trial.leaves(OLD, "static bool\nB(int n)\n{\n\treturn n == 3;\n}\n" + OLD.replace("if(n == 3)", "if(B(n))")), [], "a condition with a name")

    def test_a_function_that_was_there(self):
        self.assertEqual(trial.leaves(ONE + OLD, ONE + OLD.replace("if(n == 3)", "if(B(n))")), [])

    def test_a_loop_body_as_a_whole(self):
        self.assertEqual(trial.leaves(OLD, "static void\nB(int n)\n{\n\tif(n == 5)\n\t\treturn;\n\tif(n == 6)\n\t\treturn;\n\tTake(n);\n}\n" + OLD.replace("Take(n)", "B(n)")), [])


if __name__ == "__main__":
    unittest.main()
