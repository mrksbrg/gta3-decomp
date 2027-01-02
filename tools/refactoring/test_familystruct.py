"""One struct for a family of functions: what the check takes and what it refuses"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import familystruct  # noqa: E402

H, C, T = "src/extras/Value.h", "src/extras/Value.cpp", "src/control/Print.cpp"
STRUCT = "struct CPlace\n{\n\tint line;\n\tint field;\n};\n\n"
HEAD = ("class Value\n{\npublic:\n\tvirtual void Read(char *s, int line, int field) = 0;\n};\n\n"
        "class Number : public Value\n{\npublic:\n\tvoid Read(char *s, int line, int field);\n};\n")
CODE = ('#include "Value.h"\n\nvoid\nNumber::Read(char *s, int line, int field)\n{\n\tscan(s, &data[line][field]);\n}\n\n'
        "void\nReadAll(Value &v, char *s, int line)\n{\n\tint field = 0;\n\tv.Read(s, line, field);\n}\n")
NEW = "const CPlace &place"
HEAD2 = STRUCT + HEAD.replace("int line, int field", NEW)
CODE2 = CODE.replace("int line, int field", NEW).replace("[line][field]", "[place.line][place.field]").replace("s, line, field)", "s, { line, field })")
VIRTUAL = {H: (HEAD, HEAD2), C: (CODE, CODE2)}
TABLE = ("static void\nPrintA(char *s, int value, bool var)\n{\n\tput(s, var ? value : 0);\n}\n\nstatic void\nPrintB(char *s, int value, bool var)\n{\n\tput(s, value);\n}\n\n"
         "typedef void (*tPrint)(char *s, int value, bool var);\nstruct tRow\n{\n\tint type;\n\ttPrint print;\n};\nstatic const tRow rows[] = {\n\t{ 1, PrintA },\n\t{ 2, PrintB },\n};\n\n"
         "static void\nPrint(char *s, const tRow &row, int value, bool var)\n{\n\trow.print(s, value, var);\n}\n")
ARG = "const tArg &arg"
TABLE2 = "struct tArg\n{\n\tint value;\n\tbool var;\n};\n" + TABLE.replace("(char *s, int value, bool var)", "(char *s, %s)" % ARG).replace("var ? value : 0", "arg.var ? arg.value : 0").replace("put(s, value)", "put(s, arg.value)").replace("print(s, value, var)", "print(s, { value, var })")


def why(both, others=None):
    return familystruct.check(both, None, lambda name, tip=None: others or {}, lambda *x: "")[0][1]


class FamilyStruct(unittest.TestCase):
    def faults(self, step, f, pairs):
        for a, b in pairs:
            self.assertIn(a, step[f][1])
            self.assertTrue(why(dict(step, **{f: (step[f][0], step[f][1].replace(a, b, 1))})), a + " -> " + b)

    def test_virtual(self):
        self.assertEqual(why(VIRTUAL), "")
        self.faults(VIRTUAL, C, [("[place.line][place.field]", "[place.field][place.line]"), ("{ line, field }", "{ field, line }"), ("{ line, field }", "{ line, field++ }"), ("int field = 0", "int field = 1"),
                                 ("\tscan(", "\tplace.line = 0;\n\tscan("), ("\tscan(", "\tKeep(place);\n\tscan(")])
        self.faults(VIRTUAL, H, [("\tint line;\n\tint field;", "\tint field;\n\tint line;"), ("\tint line;", "\tshort line;"), ("const CPlace &place);", "CPlace &place);"), ("const CPlace &place);", "int line, int field);"), (" = 0", "")])

    def test_another_class_of_the_family(self):
        self.assertTrue(why(VIRTUAL, {"src/x.h": "class Other : public Value { void Read(char *s, int line, int field); };"}))
        self.assertEqual(why(VIRTUAL, {"src/x.h": "extern Value *v;"}), "")

    def test_table(self):
        step = {T: (TABLE, TABLE2)}
        self.assertEqual(why(step), "")
        self.faults(step, T, [("{ value, var }", "{ var, value }"), ("{ value, var }", "{ Next(), var }"), ("arg.var ?", "arg.value ?"), ("{ 1, PrintA }", "{ 1, PrintB }"), ("static void\nPrintB", "void\nPrintB"), ("bool var;", "int var;")])

    def test_one_function_is_no_family(self):
        a, b = [t.split("static void\nPrintB")[0] for t in (TABLE, TABLE2)]
        self.assertTrue(why({T: (a + "void Go(char *s)\n{\n\tPrintA(s, 1, true);\n}\n", b + "void Go(char *s)\n{\n\tPrintA(s, { 1, true });\n}\n")}))

    def test_its_heads_are_no_new_member_functions(self):
        """members.py refuses a new virtual function, and lets a whole family pass, but only when nothing else changes"""
        import members
        how = dict(grep=lambda name, tip=None: {}, taken=lambda *x: "")
        with self.assertRaises(members.Refused):
            members.look(VIRTUAL, find=lambda name, tip=None: {})
        self.assertTrue(members.whole_family(VIRTUAL, **how))
        for f, a, b in ((H, "\tvirtual void Read(", "\tvirtual void Skip(void);\n\tvirtual void Read("), (H, "class Number : public Value\n{\npublic:\n", "class Number : public Value\n{\npublic:\n\tint more;\n"),
                        (H, "\tvoid Read(char *s, const CPlace &place);", "\tvoid Read(char *s, int line, int field);"), (H, " = 0;", ";"), (H, "\tint line;", "\tint16 line;"),
                        (C, "{ line, field }", "{ field, line }"), (C, "\tint field = 0;\n", "\tint field = 0;\n\tline++;\n")):
            self.assertIn(a, VIRTUAL[f][1])
            step = dict(VIRTUAL, **{f: (VIRTUAL[f][0], VIRTUAL[f][1].replace(a, b, 1))})
            self.assertFalse(members.whole_family(step, **how), a + " -> " + b)
        self.assertFalse(members.whole_family(VIRTUAL, grep=lambda name, tip=None: {"src/x.h": "class Other : public Value { };"}, taken=how["taken"]))
        self.assertFalse(members.whole_family({H: VIRTUAL[H]}, **how))

    def test_on(self):
        import own
        self.assertTrue(familystruct.ON)
        self.assertIn(familystruct.RECIPE, own.RECIPES)


if __name__ == "__main__":
    unittest.main()
