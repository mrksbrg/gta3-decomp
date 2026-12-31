"""Tests of setitself.py: python -m unittest test_setitself. No compiler and no game."""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import setitself  # noqa: E402
import unset  # noqa: E402

CODE = """template<typename T>
class Table
{
private:
	using Rows = std::vector<std::pair<std::string, T>>;
	std::unordered_map<std::string, std::size_t> places;
	Rows rows;
	inline void Add(std::string &key)
	{
#ifndef EXACT
		Lower(key);
#endif
		if(key.empty()) { int n; n = 1; }
	}
public:
	Table() { }
	std::size_t size() const { return rows.size(); }
};
using Pages = Table<Table<std::string>>;
using Lines = std::vector<std::string>;
class Reader
{
	using Lines = std::vector<std::string>;
	std::ifstream file;
	std::shared_ptr<Lines> last;
};
inline void
Read(Reader &r)
{
	std::string section;
	Lines output;
	Pages old;
	Reader other;
	struct stat buf;
	int n;
	r.Fill(section, output, old, other, buf, n);
}
"""


class SetsItself(unittest.TestCase):
    def ask(self, kind, code=CODE):
        return setitself.sets_itself(kind, code)

    def test_right(self):
        for kind in ("std::string", "const std::string", "Lines", "Pages", "Table<int>", "Reader", "std::pair<int, float>", "Any::Lines"):
            self.assertTrue(self.ask(kind), kind)

    def test_other_types(self):
        for kind in ("int", "T", "struct stat", "std::size_t", "std::array<int, 3>", "std::vector<int>::iterator", "std::string *", "std::string &", "CVector", "CVector2D", "string", "Unknown", "my::vector<int>", "Rows::iterator", "bool"):
            self.assertFalse(self.ask(kind), kind)

    def test_other_fields(self):
        field = "\tstd::ifstream file;\n"
        for new in ("int n;", "CVector pos;", "std::string *p;", "Reader *next;", "Reader next;", "std::string &r;", "int a[3];", "std::size_t n;", "std::string a, b;", "bool open = false;", "T x;", "struct { int n; };", "union { int n; float f; };",
                    "#ifdef X\n\tint n;\n#endif", "FIELDS\n", "unsigned int n;", "int n : 3;", "void Do() {\n#ifdef X\n\t}\n#endif\n\tint n;\n#ifdef X\n\tvoid Go() {\n#endif\n\t}"):
            code = CODE.replace(field, field + "\t" + new + "\n")
            self.assertNotEqual(code, CODE)
            self.assertFalse(self.ask("Reader", code), new)
        self.assertFalse(self.ask("Reader", CODE.replace("class Reader", "class Reader : public Base")))
        self.assertFalse(self.ask("Reader", CODE.replace(field, "").replace("\tstd::shared_ptr<Lines> last;\n", "")))

    def test_two_meanings(self):
        for more in ("using Lines = int;\n", "using Lines = int *;\n", "typedef int Lines;\n", "#define Lines int\n", "struct Lines { int n; };\n", "template<typename Lines> void F();\n", "enum Lines { ONE };\n", "enum class Lines { ONE };\n", "union Lines { int n; };\n"):
            self.assertFalse(self.ask("Lines", CODE + more), more)
        self.assertTrue(self.ask("Lines", CODE + "using Lines = std::string;\n"))

    def test_in_a_header(self):
        with tempfile.TemporaryDirectory() as d:
            for name, code, unsure in (("a.h", CODE, ["buf", "n"]), ("b.h", CODE.replace("std::string section;", "std::string *section;"), ["buf", "n", "section"]),
                                       ("c.h", CODE.replace("Lines output;", "Lines output[2];"), ["buf", "n", "output"]), ("d.h", CODE.replace("Lines output;", "Lines *output, more;"), ["buf", "more", "n", "output"])):
                with open(os.path.join(d, name), "w") as f:
                    f.write(code)
                self.assertEqual(unset.warned(None, d, name).get("Read"), unsure, name)


if __name__ == "__main__":
    unittest.main()
