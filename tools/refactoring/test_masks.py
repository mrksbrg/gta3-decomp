"""`flags & mask` reads the mask; `&mask` hands out its address (logic.may_set)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import logic


class Masks(unittest.TestCase):
    def judged(self, text):
        t = text.split()
        return logic.may_set(t, t.index("x#1"))

    def test_the_operator_only_reads(self):
        for text in ("a#2 & x#1", "a#2 [ i#3 ] & x#1", "ped#2 -> m_flags & x#1", "p#2 . flags & x#1", "7 & x#1", "PED_FLAG_COP & x#1", "f ( a#2 & x#1 )", "return a#2 & x#1", "b#2 = a#3 & x#1", "a#2 && x#1"):
            self.assertFalse(self.judged(text), text)

    def test_an_address_may_be_written_to(self):
        for text in ("& x#1", "f ( a#2 , & x#1 )", "f ( & x#1 )", "return & x#1", "( T * ) & x#1", "( int ) & x#1", "case A : & x#1", "p#2 = & x#1", "{ & x#1 , 1 }", "a#2 ? & x#1 : b#3", "a#2 == & x#1",
                     "a#2 && & x#1", "delete [ ] & x#1", "delete & x#1", "sizeof & x#1", "throw & x#1", "Type & x#1", "a#2 & & x#1"):
            self.assertTrue(self.judged(text), text)

    def test_what_sets_it_still_does(self):
        for text in ("x#1 &= a#2", "x#1 = a#2 & 1", "a#2 & x#1 ++", "a#2 & ++ x#1", "f ( x#1 )", "a#2 & x#1 . Next ( )"):
            self.assertTrue(self.judged(text), text)

    # the shape of the step that was refused: a test reads the mask, and the search for what may be set goes on behind it
    OLD = "int Look(int n);\nvoid F(int flags)\n{\n%s\tint mask = Look(1);\n\tint found = 0;\n%s\tLook(found);\n\tLook(mask);\n}\n"
    HELPER = "static void Find(int flags, int mask, int &found)\n{\n\tif(flags & mask)\n\t\tfound = %s;\n}\n\n"

    def checked(self, value):
        old = self.OLD % ("", "\tif(flags & mask)\n\t\tfound = mask;\n")
        new = self.HELPER % value + self.OLD % ("", "\tFind(flags, mask, found);\n")
        return logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (old, new)})

    def test_a_right_step_passes_and_a_wrong_one_does_not(self):
        self.assertEqual(self.checked("mask"), [])
        self.assertTrue(self.checked("flags"))

    def test_a_helper_that_writes_through_the_address_is_found(self):
        old = self.OLD % ("", "\tif(flags & mask)\n\t\tClear(&mask);\n")
        new = "static void Wipe(int flags, int mask)\n{\n\tif(flags & mask)\n\t\tClear(&mask);\n}\n\n" + self.OLD % ("", "\tWipe(flags, mask);\n")
        self.assertTrue(logic.check(["src/a.cpp"], texts_of={"src/a.cpp": (old, new)}))


if __name__ == "__main__":
    unittest.main()
