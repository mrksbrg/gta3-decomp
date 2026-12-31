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


class OneValue(unittest.TestCase):
    """A switch with one value is `if(x == value)`"""
    IF = "\tif(%s)\n\t\tOne();\n\tEnd();\n"

    def same(self, old, new):
        texts = tuple(EmptyCase.GO % t for t in (old, new))
        there, back = [logic.check(["src/a.cpp"], texts_of={"src/a.cpp": t}) for t in (texts, texts[::-1])]
        self.assertEqual(bool(there), bool(back))
        return not there

    def switch(self, cases, of="state"):
        return "\tswitch(%s){\n%s\t}\n\tEnd();\n" % (of, cases)

    def test_right(self):
        one, by_if = "\tcase 1:\n\t\tOne();\n\t\tbreak;\n", self.IF % "state == 1"
        self.assertTrue(self.same(self.switch(one), by_if))
        self.assertTrue(self.same(self.switch(one + "\tcase 2:\n\tcase 3:\n\t\tbreak;\n"), by_if))
        self.assertTrue(self.same(self.switch(one.replace("1:", "STATE_ON:")), self.IF % "state == STATE_ON"))
        self.assertTrue(self.same(self.switch(one + "\tdefault:\n\t\tTwo();\n"), "\tif(state == 1)\n\t\tOne();\n\telse\n\t\tTwo();\n\tEnd();\n"))
        self.assertTrue(self.same(self.switch(one, "Next(n)"), self.IF % "Next(n) == 1"))
        self.assertTrue(self.same(self.switch(one, "state & 3"), self.IF % "(state & 3) == 1"))
        self.assertTrue(self.same("\tif(n){\n" + self.switch(one).replace("\tEnd();\n", "") + "\t}\n\tEnd();\n", self.IF % "n && state == 1"))
        loop = "\twhile(n--){\n%s\t}\n"
        self.assertTrue(self.same(loop % self.switch(one), loop % by_if))

    def test_wrong(self):
        one, by_if = "\tcase 1:\n\t\tOne();\n\t\tbreak;\n", self.IF % "state == 1"
        loop = "\twhile(n--){\n%s\t}\n"
        for why, old, new in (("another value", self.switch(one), self.IF % "state == 2"), ("the condition turned round", self.switch(one), self.IF % "state != 1"),
                              ("another variable", self.switch(one), self.IF % "n == 1"), ("no value", self.switch(one), self.IF % "state"),
                              ("two values", self.switch("\tcase 2:\n" + one), by_if), ("a second case that does something", self.switch(one + "\tcase 2:\n\t\tTwo();\n\t\tbreak;\n"), by_if),
                              ("a default that does something", self.switch(one + "\tdefault:\n\t\tTwo();\n"), by_if),
                              ("it falls into the default", self.switch(one.replace("\t\tbreak;\n", "") + "\tdefault:\n\t\tTwo();\n"), "\tif(state == 1)\n\t\tOne();\n\telse\n\t\tTwo();\n\tEnd();\n"),
                              ("the value is read twice", self.switch(one, "Next(n)"), "\tif(Next(n) == 1 && Next(n) == 1)\n\t\tOne();\n\tEnd();\n"),
                              ("the call goes", self.switch("\tcase 1:\n\t\tbreak;\n", "Next(n)"), "\tEnd();\n"),
                              ("a break that belonged to the switch now leaves the loop", loop % self.switch("\tcase 1:\n\t\tif(n) break;\n\t\tOne();\n\t\tbreak;\n"),
                               loop % "\tif(state == 1){\n\t\tif(n) break;\n\t\tOne();\n\t}\n\tEnd();\n"),
                              ("without its brackets", self.switch(one, "state & 3"), self.IF % "state & 3 == 1"),
                              ("a number that not every type holds", self.switch(one.replace("1:", "4294967295:")), self.IF % "state == 4294967295"),
                              ("a value to be worked out", self.switch(one.replace("1:", "A - 1:")), self.IF % "state == A - 1")):
            with self.subTest(why):
                self.assertFalse(self.same(old, new))


if __name__ == "__main__":
    unittest.main()
