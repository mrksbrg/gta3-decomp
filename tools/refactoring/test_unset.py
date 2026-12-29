#!/usr/bin/env python
"""Tests of unset.py that need no compiler: a variable that a step begins to copy into a struct written in the call."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unset  # noqa: E402

BEFORE = """void
Add(int kind)
{
	int model;
	int amount;
	if(kind == 1)
		model = 3;
	amount = 2;
	for(int i = 0; i < amount; i++){
		if(kind != 1)
			model = Choose(i);
		Place(i);
	}
}
"""
CALL = """struct CGroup
{
	int model;
	int amount;
};

static void
AddGroup(int kind, CGroup group)
{
	for(int i = 0; i < group.amount; i++){
		if(kind != 1)
			group.model = Choose(i);
		Place(i);
	}
}

void
Add(int kind)
{
	int model;
	int amount;
	if(kind == 1)
		model = 3;
	amount = 2;
	AddGroup(kind, %s);
}
"""


def found(after, unsure):
    return [(f, v) for f, v, _ in unset.begins_to_hand(BEFORE, after, "src/x.cpp", lambda: {"Add": unsure})]


class StructInTheCall(unittest.TestCase):
    def test_a_copied_value_counts(self):
        self.assertEqual(found(CALL % "{ model, amount }", ["model"]), [("Add", "model")])

    def test_with_the_name_of_the_struct_or_a_cast(self):
        self.assertEqual(unset.by_value("void f() { g(1, { (int)model, 2 }); }", "model", {})["g"], 1)

    def test_what_the_compiler_knows_to_be_set_does_not(self):
        self.assertEqual(found(CALL % "{ model, amount }", []), [])

    def test_a_value_made_from_it_or_a_field_of_that_name_is_not_a_copy(self):
        self.assertEqual(unset.by_value("void f() { g({ other.model, 2 }); }", "model", {})["g"], 0)


if __name__ == "__main__":
    unittest.main()
