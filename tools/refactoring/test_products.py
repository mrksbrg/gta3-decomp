#!/usr/bin/env python3
"""Tests of fields.only_a_factor(): `(distance * height, ...)` is a product, not the declaration of a pointer. And of `size_t` in replayed.FIELD."""
import os
import re
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fields  # noqa: E402
import replayed  # noqa: E402

TEXT = """static void
Look(CCam *cam, float near)
{
	float CenterDist, RealGroundDist;
	CenterDist = near;
	RealGroundDist = near;
	Place(cam, (CenterDist * RealGroundDist), near);
	Place(cam, CenterDist * RealGroundDist, near);
}
"""


class Products(unittest.TestCase):
    def setUp(self):
        for a in (mock.patch.object(fields, "PRODUCTS", True), mock.patch.object(fields, "is_a_type", lambda n: n in ("CPed", "Elsewhere"))):
            a.start()
            self.addCleanup(a.stop)

    def keeps(self, text=TEXT, kind="float"):
        return fields.keeps(kind, "RealGroundDist", text)

    def test_product(self):
        text = TEXT.replace("float CenterDist, RealGroundDist;", "float CenterDist = 0.0f;\n	float RealGroundDist = 0.0f;")
        self.assertTrue(self.keeps(text))
        with mock.patch.object(fields, "PRODUCTS", False):
            self.assertFalse(self.keeps(text))

    def test_planted(self):
        text = TEXT.replace("float CenterDist, RealGroundDist;", "float CenterDist = 0.0f;\n	float RealGroundDist = 0.0f;")
        for a, b in (("float RealGroundDist = 0.0f;", "int RealGroundDist = 0;"),  # another type
                     ("float RealGroundDist = 0.0f;", "double RealGroundDist = 0.0f;"),
                     ("float RealGroundDist = 0.0f;", ""),  # nobody knows what it is
                     ("float CenterDist = 0.0f;", "CPed CenterDist;"),
                     ("float CenterDist = 0.0f;", ""),
                     ("	CenterDist = near;", "	CenterDist *RealGroundDist = near;"),
                     ("	CenterDist = near;", "	CenterDist &RealGroundDist = near;"),
                     ("float near)\n", "float near, CenterDist *RealGroundDist)\n"),
                     ("Look(CCam *cam", "Look(CenterDist *RealGroundDist, CCam *cam"),
                     ("	CenterDist = near;", "	for(CenterDist *RealGroundDist = near; ;) break;"),
                     ("	CenterDist = near;", "	auto f = [](CenterDist *RealGroundDist) { };"),
                     ("	CenterDist = near;", "	int RealGroundDist;")):
            self.assertIn(a, text)
            with self.subTest(b=b):
                self.assertFalse(self.keeps(text.replace(a, b, 1)))
        self.assertFalse(self.keeps(text.replace("CenterDist", "CPed")))
        self.assertFalse(self.keeps(text.replace("CenterDist", "Elsewhere")))
        self.assertFalse(self.keeps(text, "double"))

    def test_switched_on(self):
        self.assertTrue(fields.PRODUCTS and replayed.SIZES)


class Sizes(unittest.TestCase):
    def test_field(self):
        wide = re.compile(replayed.FIELD.pattern.replace("|RwBool|", "|size_t|RwBool|", 1))
        for text in ("size_t size", "const size_t size", "size_t size, place", "size_t sizes[4]"):
            self.assertTrue(wide.fullmatch(text))
            self.assertEqual(bool(replayed.FIELD.fullmatch(text)), replayed.SIZES)
        for text in ("size_t size = 4", "size_t Size()", "size_t", "ssize_t size", "CString size"):
            self.assertFalse(wide.fullmatch(text))


if __name__ == "__main__":
    unittest.main()
