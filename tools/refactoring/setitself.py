#!/usr/bin/env python
"""Types whose variables are never unset, for unset.py in a header, where no compiler's warning helps.

`std::string section;` is an empty string, whatever the stack held. That is so for the types of the standard library in STANDARD, for
another name of one of them (`using T = ...;`), and for a class of the same file whose fields are all of such types. A std::pair makes
new values of both halves, numbers too. Everything else may be unset: numbers, pointers, `struct stat`, an array, an iterator, the
vectors of the game, a type parameter, and a name that the file gives to more than one type if one of them is not in STANDARD.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402

STANDARD = {"string", "wstring", "vector", "deque", "list", "map", "multimap", "set", "multiset", "unordered_map", "unordered_set", "pair", "shared_ptr", "unique_ptr",
            "weak_ptr", "ifstream", "ofstream", "fstream", "stringstream", "istringstream", "ostringstream"}
NAME = re.compile(r"(?:const\s+|typename\s+)*((?:\w+\s*::\s*)*\w+)\s*(<.*>)?", re.S)


def declared(code, name):
    """[the type or the body of the class] for each place where this file gives the name a meaning"""
    word = re.escape(name)
    out = [("type", m.group(1)) for m in re.finditer(r"\busing\s+%s\s*=\s*([^;]*);" % word, code)]
    out += [("type", None) for _ in re.finditer(r"\btypedef\b[^;]*\b%s\s*;|#[ \t]*define[ \t]+%s\b|\b(?:typename|enum|union)\s+(?:class\s+)?%s\b(?!\s*::)" % (word, word, word), code)]
    for m in re.finditer(r"\b(?:class|struct)\s+%s\b\s*([^;{(]*)([;{])" % word, code):
        if m.group(2) == ";":
            continue
        out.append(("class", None if m.group(1).strip() else inside(code, m.end())))
    return out


def inside(code, at):
    """What stands between the bracket that ends before `at` and its other half, or None"""
    depth, e = 1, at
    while e < len(code) and depth:
        depth += (code[e] == "{") - (code[e] == "}")
        e += 1
    return code[at:e - 1] if not depth else None


def fields_of(body):
    """The types of the fields of a class, or None if one of its lines can't be read. Functions and names of types are none."""
    if any(re.search(r"[{}]", m.group(0)) for m in re.finditer(r"(?ms)^[ \t]*#[ \t]*if.*?^[ \t]*#[ \t]*endif", body)):
        return None  # where a function ends may depend on the setting
    out, depth, flat = [], 0, ""
    for c in body:  # the bodies of its functions go
        depth -= c == "}"
        flat += c if not depth and c != "}" else ";" if c == "}" and not depth else ""
        depth += c == "{"
    if "#" in flat or re.search(r"\b(?:struct|union|class)\s*\{", flat):
        return None  # a setting, or fields of a type without a name
    for part in flat.split(";"):
        part = re.sub(r"\b(?:public|private|protected)\s*:(?!:)", " ", part).strip()
        if not part or re.match(r"(?:using|friend|static|template|typedef)\b", part) or "(" in part or part.endswith("{") and re.match(r"(?:enum|class|struct)\b", part):
            continue
        m = re.fullmatch(r"(.*[\w>])\s+\w+", part, re.S)
        if not m:
            return None
        out.append(m.group(1))
    return out


def sets_itself(kind, code, seen=()):
    """Has a variable `kind x;` a value of its own from the start? `code`: the text of the file."""
    m = NAME.fullmatch(kind.strip())
    if not m:
        return False
    name = re.sub(r"\s", "", m.group(1))
    if name.startswith("std::"):
        return name[5:] in STANDARD
    name = name.split("::")[-1]
    if name in seen:
        return False
    means = declared(code, name)
    for what, text in means:
        if text is None:
            return False
        if what == "class":
            fields = fields_of(text)
            if not fields or not all(sets_itself(f, code, seen + (name,)) for f in fields):
                return False
        elif not sets_itself(text, code, seen + (name,)):
            return False
    return bool(means)


def without(line, names, code):
    """Those of the variables that this declaration leaves without a value"""
    m = re.match(r"(.*?[\w>])\s+%s\s*;" % re.escape(names[0]), line, re.S) if len(names) == 1 else None
    return [] if m and sets_itself(m.group(1), code) else names


def main(argv):
    text = cppscan.blank(open(argv[0], encoding="utf-8", errors="replace").read())
    for name in argv[1:]:
        print(name, sets_itself(name, text))


if __name__ == "__main__":
    main(sys.argv[1:])
