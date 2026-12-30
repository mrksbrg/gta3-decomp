"""Tests for fixedorder.py: python tools/refactoring/test_fixedorder.py"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import drawn  # noqa: E402
import fixedorder  # noqa: E402

OLD = """void
Smash(CVector pos, float z)
{
	for(int i = 0; i < 25; i++){
		CVector dir(CGeneral::GetRandomNumberInRange(-0.35f, 0.35f),
			CGeneral::GetRandomNumberInRange(-0.4f, 0.4f),
			CGeneral::GetRandomNumberInRange(0.1f, 0.25f) + z);
		Throw(pos, dir);
	}
	for(int j = 0; j < 3; j++)
		CParticle::AddParticle(RAIN, pos + CVector(CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), 0.0f, 0.0f), CGeneral::GetRandomNumber() & 1);
}
"""
DIR = OLD[OLD.index("\t\tCVector dir("):OLD.index("\t\tThrow")]
Z, Y, X = ("\t\tfloat %s = CGeneral::GetRandomNumberInRange(%s);\n" % p for p in (("dirZ", "0.1f, 0.25f"), ("dirY", "-0.4f, 0.4f"), ("dirX", "-0.35f, 0.35f")))
NEW_DIR = Z + Y + X + "\t\tCVector dir(dirX, dirY, dirZ + z);\n"
RAIN = OLD[OLD.index("\t\tCParticle"):OLD.rindex("}")]
NEW_RAIN = ("\t{\n\t\tuint16 kind = CGeneral::GetRandomNumber();\n\t\tfloat side = CGeneral::GetRandomNumberInRange(-0.4f, 0.4f);\n"
            "\t\tCParticle::AddParticle(RAIN, pos + CVector(side, 0.0f, 0.0f), kind & 1);\n\t}\n")


def expression(first, last, order, places=None):
    e = drawn.Expression("Smash", first, last, "text %d" % first, range(1, len(order) + 1))
    e.places = {"?Smash": [order]} if places is None else places
    return e


FIRST, SECOND = expression(5, 7, (2, 1, 0)), expression(11, 11, (1, 0))


class FixedOrder(unittest.TestCase):
    def ask(self, *changes, was=(FIRST, SECOND), now=(SECOND,), old=OLD):
        new = old
        for a, b in changes:
            self.assertEqual(new.count(a), 1, a)
            new = new.replace(a, b)
        return fixedorder.compare(old, new, list(was), list(now))

    def refused(self, text, *changes, **more):
        self.assertIn(text, "; ".join(self.ask(*changes, **more)))

    def test_right_steps(self):
        self.assertEqual(self.ask((DIR, NEW_DIR)), [])
        self.assertEqual(self.ask((DIR, NEW_DIR), (RAIN, NEW_RAIN), now=()), [])

    def test_new_braces_around_one_statement(self):
        self.assertEqual(self.ask((RAIN, NEW_RAIN), now=(FIRST,)), [])
        self.refused("new braces hold more", (RAIN, NEW_RAIN.replace("\t}\n", "\t\tpos.x += 1.0f;\n\t}\n")), now=(FIRST,))

    def test_another_order(self):
        self.refused("in the order", (DIR, NEW_DIR.replace(Z + Y, Y + Z)))
        self.refused("in the order", (DIR, X + Y + Z + "\t\tCVector dir(dirX, dirY, dirZ + z);\n"))

    def test_two_values_change_places(self):
        self.refused("is not the old one", (DIR, NEW_DIR.replace("dirX, dirY", "dirY, dirX")))
        self.refused("is not the old one", (DIR, NEW_DIR.replace("0.1f, 0.25f", "0.1f, 0.2f")))

    def test_another_type(self):
        self.refused("is int32, its call returns float", (DIR, NEW_DIR.replace("float dirZ", "int32 dirZ")))
        self.refused("is uint8, its call returns uint16", (RAIN, NEW_RAIN.replace("uint16", "uint8")), now=(FIRST,))

    def test_a_number_used_twice_or_later(self):
        self.refused("is not used once", (DIR, NEW_DIR.replace("dir(dirX, dirY", "dir(dirX, dirX")))
        self.refused("is used after the statement", (DIR, NEW_DIR), ("Throw(pos, dir)", "Throw(pos, dir * dirZ)"))

    def test_a_statement_between(self):
        self.refused("", (DIR, NEW_DIR.replace(X, "\t\tz += 1.0f;\n" + X)))
        self.assertNotEqual(self.ask((DIR, NEW_DIR.replace(X, "\t\tz += 1.0f;\n" + X))), [])

    def test_the_loop_takes_only_the_first_variable(self):
        inner = NEW_RAIN[NEW_RAIN.index("\n") + 1:NEW_RAIN.rindex("\t}")]
        self.refused("only one statement", (RAIN, inner), now=(FIRST,))

    def test_another_change(self):
        self.refused("is not the old one", (DIR, NEW_DIR), ("i < 25", "i < 24"))
        self.refused("another change", (DIR, NEW_DIR), ("Throw(pos, dir);", "Throw(dir, pos);"))
        self.refused("no random number got a variable")

    def test_a_name_that_exists(self):
        self.assertNotEqual(self.ask((DIR, NEW_DIR.replace("dirZ", "z"))), [])

    def test_a_call_that_may_not_run(self):
        old = OLD.replace("CGeneral::GetRandomNumber() & 1)", "z > 1.0f ? CGeneral::GetRandomNumber() : 0)")
        rain = old[old.index("\t\tCParticle"):old.rindex("}")]
        self.refused("`?` stands", (rain, NEW_RAIN.replace("kind & 1", "z > 1.0f ? kind : 0")), now=(FIRST,), old=old)
        old = OLD.replace("CGeneral::GetRandomNumber() & 1)", "z > 1.0f && CGeneral::GetRandomNumber())")
        rain = old[old.index("\t\tCParticle"):old.rindex("}")]
        self.refused("`&&` stands", (rain, NEW_RAIN.replace("kind & 1", "z > 1.0f && kind")), now=(FIRST,), old=old)

    def test_another_call_beside_them(self):
        old = OLD.replace("pos + CVector(", "Shake() + CVector(")
        rain = old[old.index("\t\tCParticle"):old.rindex("}")]
        self.refused("`Shake()` is called beside", (rain, NEW_RAIN.replace("pos +", "Shake() +")), now=(FIRST,), old=old)

    def test_a_random_number_stays_behind(self):
        self.refused("still draws", (DIR, Z + Y + "\t\tCVector dir(CGeneral::GetRandomNumberInRange(-0.35f, 0.35f), dirY, dirZ + z);\n"))

    def test_limits_that_are_no_numbers(self):
        old = OLD.replace("0.1f, 0.25f", "low, high")
        part = old[old.index("\t\tCVector dir("):old.index("\t\tThrow")]
        self.refused("have to be numbers", (part, NEW_DIR.replace("0.1f, 0.25f", "low, high")), old=old)

    def test_several_orders_or_none(self):
        two = expression(5, 7, (2, 1, 0), {"?Smash": [(2, 1, 0)], "?Other": [(0, 1, 2)]})
        self.refused("several orders", (DIR, NEW_DIR), was=(two, SECOND))
        self.refused("not known", (DIR, NEW_DIR), was=(expression(5, 7, (2, 1, 0), {}), SECOND))
        self.refused("not exactly one", (DIR, NEW_DIR), was=(SECOND,))

    def test_the_other_statement_gets_another_order(self):
        self.refused("in another order", (DIR, NEW_DIR), now=(expression(11, 11, (0, 1)),))


if __name__ == "__main__":
    unittest.main()
