"""`case 3: break;` in a switch without a default does what no case does (logic.py, Graph.sequence)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import logic


class EmptyCase(unittest.TestCase):
    BODY = "\tswitch(state){\n%s\t}\n\tEnd();\n"
    ONE, GO = "\tcase 1:\n\t\tOne();\n\t\tbreak;\n", "void F(int state, int n)\n{\n%s}\n"

    def same(self, old, new, body=BODY):
        texts = tuple(self.GO % (body % t) for t in (old, new))
        there, back = [logic.check(["src/a.cpp"], texts_of={"src/a.cpp": t}) for t in (texts, texts[::-1])]
        self.assertEqual(bool(there), bool(back))
        return not there

    def test_right(self):
        for more in ("\tcase 2:\n\t\tbreak;\n", "\tcase 2:\n\tcase 3:\n\t\tbreak;\n", "\tcase 2:\n\t\t{\n\t\t\tbreak;\n\t\t}\n"):
            self.assertTrue(self.same(self.ONE + more, self.ONE), more)
        self.assertTrue(self.same("\tcase 2:\n\t\tbreak;\n" + self.ONE, self.ONE))  # in front of the other
        self.assertTrue(self.same(self.ONE + "\tcase 2:\n\tdefault:\n\t\tTwo();\n", self.ONE + "\tdefault:\n\t\tTwo();\n"))  # it goes where the default goes
        loop = "\twhile(n--){\n\t\tswitch(state){\n%s\t\t}\n\t\tEnd();\n\t}\n"
        self.assertTrue(self.same(self.ONE + "\tcase 2:\n\t\tbreak;\n", self.ONE, loop))

    def test_wrong(self):
        for why, old, new in (("it falls into the next one", "\tcase 2:\n" + self.ONE, self.ONE), ("so does an empty statement", "\tcase 2: ;\n" + self.ONE, self.ONE),
                              ("a default that does something", self.ONE + "\tcase 2:\n\t\tbreak;\n\tdefault:\n\t\tTwo();\n", self.ONE + "\tdefault:\n\t\tTwo();\n"),
                              ("it does something", self.ONE + "\tcase 2:\n\t\tTwo();\n\t\tbreak;\n", self.ONE), ("it returns", self.ONE + "\tcase 2:\n\t\treturn;\n", self.ONE),
                              ("the break of a loop inside", self.ONE + "\tcase 2:\n\t\twhile(n--)\n\t\t\tbreak;\n\t\tbreak;\n", self.ONE),
                              ("the break of a switch inside, which falls on", "\tcase 2:\n\t\tswitch(n){\n\t\tcase 5:\n\t\t\tbreak;\n\t\t}\n" + self.ONE, self.ONE),
                              ("another value goes", self.ONE + "\tcase 2:\n\t\tbreak;\n", self.ONE.replace("1", "2")),
                              ("the case with the code goes", self.ONE + "\tcase 2:\n\t\tbreak;\n", "\tcase 2:\n\t\tbreak;\n"),
                              ("the case before it loses its break", self.ONE + "\tcase 2:\n\t\tbreak;\n\tcase 3:\n\t\tTwo();\n", self.ONE.replace("\t\tbreak;\n", "") + "\tcase 3:\n\t\tTwo();\n")):
            with self.subTest(why):
                self.assertFalse(self.same(old, new))
        loop = "\twhile(n--){\n\t\tswitch(state){\n%s\t\t}\n\t\tEnd();\n\t}\n"
        self.assertFalse(self.same(self.ONE + "\tcase 2:\n\t\tcontinue;\n", self.ONE, loop))


if __name__ == "__main__":
    unittest.main()
