"""numbertypes.py, what logic.py makes of it, and the reading of the compiler's words in narrowed.py"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import classes  # noqa: E402
import logic  # noqa: E402
import narrowed  # noqa: E402
import numbertypes  # noqa: E402
from unittest import mock  # noqa: E402

OLD = "void\nCCar::All(const CVector &at, float a, int n)\n{\n\tfloat own = a * 2.0f;\n\tLine(%s);\n\tMore(own, n);\n}\n"
CAR = {("CCar", "m_fX"): "float", ("CCar", "m_nGear"): "uint8", ("CCar", "m_pNext"): "CCar *", ("CCar", "m_nTime"): "uint32"}


def ask(value, kind):
    new = "static void\nHelp(%sx)\n{\n\tLine(x);\n}\n\n" % kind + (OLD % value).replace("Line(%s);" % value, "Help(%s);" % value)
    real = classes.field
    with mock.patch.object(classes, "field", lambda cls, name, texts=None: CAR.get((cls, name)) or real(cls, name, lambda c: [])):
        return logic.compared(["a.cpp"], texts_of={"a.cpp": (OLD % value, new)}, alone=True)


class NumberTypes(unittest.TestCase):
    def test_a_float_stays_one(self):
        for v in ("own", "m_fX", "this->m_fX", "at.x", "a + own", "m_fX * 2.0f", "m_pNext->m_fX", "0.5f"):
            for kind in ("float ", "const float &"):
                self.assertEqual(ask(v, kind), [], (v, kind))
            for kind in ("int ", "const int &", "int32 ", "bool ", "uint8 ", "uint32 "):
                self.assertTrue(ask(v, kind), (v, kind))

    def test_whole_numbers(self):
        for v, kind, same in (("m_nGear", "uint8 ", True), ("m_nGear", "int32 ", True), ("m_nGear", "int8 ", False), ("m_nGear", "bool ", False), ("m_nGear", "float ", False),
                              ("m_nTime", "uint32 ", True), ("m_nTime", "int32 ", False), ("m_nTime", "uint16 ", False), ("m_nTime", "float ", False),
                              ("255", "uint8 ", True), ("256", "uint8 ", False), ("-1", "uint8 ", False), ("-1", "int8 ", True), ("7", "float ", True), ("16777217", "float ", False)):
            self.assertEqual(not ask(v, kind), same, (v, kind))

    def test_a_bool_where_only_the_truth_is_asked(self):
        old = "void\nCCar::All(int n)\n{\n\t%s\n\tDone();\n}\n"
        for text, same in (("if(n) Go();", True), ("Set(n ? 1 : 2);", True), ("if(!n) Go();", True), ("if(n && m_fX > 1.0f) Go();", True), ("Set(n);", False), ("m_x = n;", False), ("if(n) Set(n);", False),
                           ("if(n == 1) Go();", False), ("m_x += n;", False), ("switch(n){ case 2: Go(); break; }", False), ("m_x = a[n] ? 1 : 2;", False), ("Set(n * 2 ? 1 : 2);", False)):
            text = re.sub(r"\bn\b", "m_nGear", text)
            new = "static void\nHelp(bool n)\n{\n\t%s\n}\n\n" % text.replace("m_nGear", "n") + old % "Help(m_nGear);"
            with mock.patch.object(classes, "field", lambda cls, name, texts=None: CAR.get((cls, name))):
                got = logic.compared(["a.cpp"], texts_of={"a.cpp": (old % text, new)}, alone=True)
            self.assertEqual(not got, same, (text, got))
            whole = new.replace("Help(bool n)", "Help(int n)")
            self.assertEqual(logic.compared(["a.cpp"], texts_of={"a.cpp": (old % text, whole)}, alone=True), [], text)

    def test_vectors(self):
        self.assertEqual(ask("at", "const CVector &"), [])
        self.assertTrue(ask("at", "const CVector2D &"))

    def test_nobody_knows(self):
        for v in ("GetX()", "gX", "m_fOther"):
            self.assertEqual(ask(v, "int "), [])

    def test_the_words_of_the_compiler(self):
        text = "static uint8\nHalf(int32 n)\n{\n\treturn n / 2;\n}\n\nvoid\nCCar::All(float a)\n{\n\tm_n = Half(a);\n\tm_n = Half(3);\n}\n"
        made = narrowed.heads([text])
        self.assertEqual(made["Half"], [(["int32"], "uint8")])
        found = [(4, "C4244: 'return': conversion from 'int32' to 'uint8', possible loss of data"), (10, "C4244: 'argument': conversion from 'float' to 'int32', possible loss of data"),
                 (10, "C4244: '=': conversion from 'float' to 'uint16', possible loss of data")]
        self.assertEqual([(n, f) for n, _, f in narrowed.places(text, found, {"Half": made["Half"]})], [(4, "Half"), (10, "Half")])
        self.assertEqual(narrowed.places(text, found, {}), [])
        self.assertEqual(narrowed.target("C4800: Implicit conversion from 'int32' to bool. Possible information loss"), "bool")


if __name__ == "__main__":
    unittest.main()
