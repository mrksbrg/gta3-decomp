"""`*(&x)` is x: what logic.simpler() may take away, and what it must leave."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import logic  # noqa: E402


def read(text):
    return " ".join(logic.simpler(text.split(), ()))


class StarOfAddress(unittest.TestCase):
    def test_a_place_is_itself(self):
        for inside in ("x", "a -> b", "s -> lists [ 3 ]", "a . b [ i + 1 ]", "A :: b"):
            self.assertEqual(read("f ( * ( & %s ) , y )" % inside), read("f ( %s , y )" % inside))
        self.assertEqual(read("* ( & x )"), "x")

    def test_an_arrow_binds_first(self):
        self.assertEqual(read("z = * ( & x ) -> y"), "z = * x . y")

    def test_what_is_something_else_stays(self):
        for text in ("z = * ( & x ) [ 1 ]", "z = * ( & x + 1 )", "z = * ( & x , y )", "z = * ( & x ) . y", "z = * ( & x ) ( 1 )",
                     "z = a * ( & x )", "z = 2 * ( & x )", "z = b [ 1 ] * ( & x )", "z = f ( 1 ) * ( & x )", "z = * ( & x ? y : w )", "z = * ( & x ) ++",
                     "z = * ( & x == y )", "z = * ( & ( T ) x )", "z = * ( & x = y )"):
            self.assertIn("* ( &", read(text), text)


if __name__ == "__main__":
    unittest.main()
