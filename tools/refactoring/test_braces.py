"""Tests of rowtable.py for a case in braces that calls a function: the braces count only if the block could declare something."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rowtable  # noqa: E402

OLD = """
static wchar *
Text(CManager *self, int32 key, wchar *out)
{
	switch (key)
	{
		case RED:
		case BLUE:
		{
			CMessages::Insert(TheText.Get("FEC"), self->GetKey(key) - 1, out);
			return out;
			break;
		}

		default: return Other(key);
	}

	return nil;
}
"""
TABLE = """
struct tColour
{
	int32 key;
};

static const tColour aColours[] = {
	{ RED },
	{ BLUE },
};
"""
LOOP = """	for (const tColour &row : aColours)
		if (row.key == key) {
			CMessages::Insert(TheText.Get("FEC"), self->GetKey(key) - 1, out);
			return out;
		}

	return Other(key);
"""
NEW = TABLE + OLD[:OLD.index("\tswitch")] + LOOP + "}\n"
CALL = 'CMessages::Insert(TheText.Get("FEC"), self->GetKey(key) - 1, out);'


def ask(old, new):
    try:
        rowtable.check_texts(old, new)
        return ""
    except (rowtable.Refused, ValueError, IndexError) as e:
        return str(e) or "?"


class Braces(unittest.TestCase):
    def test_a_call_in_braces(self):
        self.assertEqual(ask(OLD, NEW), "")

    def test_with_the_braces_kept(self):
        both = NEW.replace("== key) {", "== key) {{").replace("return out;\n\t\t}", "return out;\n\t\t}}")
        self.assertNotEqual(both, NEW)
        self.assertEqual(ask(OLD, both), "")

    def test_planted(self):
        for a, b in (("- 1, out", "- 2, out"), ("return out;\n\t\t}", "return nil;\n\t\t}"), ("return Other(key);\n}", "return nil;\n}"), ("\t{ BLUE },\n", ""),
                     ("{ BLUE }", "{ GREEN }"), ('"FEC"', '"FED"'), ("self->GetKey(key)", "self->GetKey(row.key + 1)"), (CALL, CALL + " " + CALL), (CALL, "")):
            self.assertIn(a, NEW)
            self.assertNotEqual(ask(OLD, NEW.replace(a, b)), "", (a, b))

    def test_a_block_that_could_declare_keeps_its_braces(self):
        inside = lambda words: rowtable.opened(["case", "A", ":", "{"] + words.split() + ["break", ";", "}"], 3)  # noqa: E731
        for text in ("Go ( ) ;", "Go ( a , b ) ;", "a . Go ( ) ;", "a = b ;", "CLine :: Go ( a , 1 ) ;", "p -> x [ 2 ] = Go ( b ) ;", "Go ( a + 1 ) ;"):
            self.assertNotIn("{", inside(text), text)
        for text in ("int a ;", "int a = 2 ;", "T ( a ) ;", "T ( * a ) ;", "T ( ( a ) ) ;", "N :: T ( a ) ;", "T a ( b , c ) ;", "T * a = b ;", "T < 3 > a ;", "if ( a ) b = 1 ;",
                     "for ( a = 0 ; a < 3 ; a = a + 1 ) Go ( ) ;", "Go ( ) . x ( ) ;", "T ( a ) [ 3 ] ;", "{ int a ; }", "static T a ;", "Go ( a , b ) , c = 2 ;"):
            self.assertIn("{", inside(text), text)


if __name__ == "__main__":
    unittest.main()
