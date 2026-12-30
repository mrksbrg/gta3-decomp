"""Tests of splitswitch.py: a value of an enum of the class, which the new static function writes with the class in front."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import splitswitch  # noqa: E402
from test_splitswitch import ACT, OLD  # noqa: E402

ENUMS = {"FRENCH", "GERMAN"}
WAS = OLD.replace("Set(count);", "Set(count);\n\t\t\tSpeak(this, FRENCH);")
NEW = ACT.replace("menu->Set(count);", "menu->Set(count);\n\t\t\tSpeak(menu, CMenu::FRENCH);")
BODY = """
public:
	enum LANGUAGE { FRENCH, GERMAN = 3,
#ifdef MORE
		POLISH,
#endif
	};
	enum { NONE = -1 };
	enum class Colour { RED };
	struct Inner { enum { DEEP }; };
	void Go(void) { enum { LOCAL }; }
	int m_a;
"""


def said(new, old=WAS, enums=ENUMS):
    try:
        splitswitch.check_texts(old, new, lambda cls: {"m_a", "m_b", "Set", "Show"} | enums, lambda function, k: function == "Set", lambda cls: enums)
        return ""
    except splitswitch.Refused as e:
        return str(e)


class EnumOfTheClass(unittest.TestCase):
    def test_with_the_class_in_front(self):
        self.assertIn("CMenu::FRENCH", NEW)
        self.assertEqual(said(NEW), "")

    def test_planted(self):
        for a, b in (("CMenu::FRENCH", "CMenu::GERMAN"), ("CMenu::FRENCH", "FRENCH"), ("CMenu::FRENCH", "CGame::FRENCH"), ("CMenu::FRENCH", "&CMenu::FRENCH"), ("CMenu::FRENCH", "CMenu::m_a"),
                     ("CMenu::FRENCH", "CMenu::FRENCH + 1"), ("CMenu::FRENCH", "CGame::CMenu::FRENCH"), ("CMenu::FRENCH", "CMenu::FRENCH::x"), ("CMenu::FRENCH", "menu->FRENCH + 0")):
            self.assertNotEqual(said(NEW.replace(a, b)), "", b)

    def test_a_variable_of_that_name(self):
        hides = lambda t: t.replace("	int count = 0;\n", "	int count = 0;\n	int FRENCH = 1;\n")  # noqa: E731
        self.assertNotEqual(said(hides(NEW), hides(WAS)), "")
        takes = lambda t: t.replace("CMenu::Act(int option, bool &back)", "CMenu::Act(int option, bool &back, int FRENCH)")  # noqa: E731
        self.assertNotEqual(said(takes(NEW), takes(WAS)), "")

    def test_no_enum_of_the_class(self):
        self.assertNotEqual(said(NEW, enums=set()), "")
        other = lambda t: t.replace("CMenu::Act", "Act").replace("m_a = 1", "a = 1")  # noqa: E731
        self.assertNotEqual(said(other(NEW), other(WAS)), "")

    def test_the_old_function_writes_both(self):
        self.assertNotEqual(said(NEW, WAS.replace("m_a = 1;", "m_a = CMenu::FRENCH;")), "")

    def test_what_counts_as_one(self):
        self.assertEqual(splitswitch.enumerators([BODY]), {"FRENCH", "GERMAN", "POLISH", "NONE"})


if __name__ == "__main__":
    unittest.main()
