#!/usr/bin/env python
"""What the declaration of a class says: the type that a function of it returns, and the type of a field.

    python tools/refactoring/classes.py CPad GetPad        # static CPad *
    python tools/refactoring/classes.py CPathNode pos      # CVector

It reads the one definition of the class in src/. Where there are two, or the name stands in it twice, or it is written in a way that this
does not know (a template, a macro, several names in one line), the answer is None, and who asked has to refuse. A class inherits from
others: a name that is not in its own text is looked for in the classes above it, if each of them has one plain name.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import splits  # noqa: E402

NAME = r"[A-Za-z_]\w*"
TYPE = r"(?:const\s+)?(?:(?:struct|class|enum)\s+)?(?:unsigned\s+|signed\s+)?%s(?:\s*::\s*%s)*(?:\s+const)?(?:\s*[*&])*" % (NAME, NAME)
NO_TYPE = {"return", "else", "case", "goto", "new", "delete", "throw", "typedef", "using", "operator", "friend", "enum", "struct", "class", "public", "private", "protected"}


def bare(body):
    """The text of a class without what stands in brackets of its own: bodies of functions, structs and enums within it. As long as before."""
    out, depth = [], 0
    for c in body:
        depth -= c == "}"
        out.append(c if not depth and c != "}" or c == "\n" else ";" if c == "}" and not depth else " ")
        depth += c == "{"
        if c == "{" and depth == 1:
            out[-1] = "{"
    return "".join(out)


def written(kind):
    """`const CPad  *` as `const CPad *`"""
    return re.sub(r"\s*([*&])\s*", r" \1", " ".join(kind.split())).strip()


def above(body):
    """[the classes that this one inherits from], or None if that can't be read"""
    m = re.match(r"\s*:([^{;]*)", body)
    if not m:
        return []
    line = body[:body.index("\n")] if "\n" in body else body
    names = [re.fullmatch(r"\s*(?:public|private|protected)?\s*(%s)\s*" % NAME, x) for x in re.match(r":((?:\s*(?:public|private|protected)?\s*%s\s*,?)*)" % NAME, line.strip()).group(1).split(",")]
    return [n.group(1) for n in names] if all(names) else None


def found(cls, name, ending, texts, seen):
    """[(what stands in front of the name, the class it was found in)], or None if it isn't certain"""
    if cls in seen or len(seen) > 6:
        return None
    bodies = texts(cls)
    if len(bodies) != 1:
        return None
    text = bodies[0]
    up = above(text)
    plain = bare(text)
    here = [m for m in re.finditer(r"\b%s\b" % re.escape(name), plain)]
    if here:
        if len(here) != 1:
            return None
        m = re.search(r"(?:^|[;{}:\n])[ \t]*((?:static\s+|inline\s+|virtual\s+|mutable\s+)*)(%s)\s*$" % TYPE, plain[:here[0].start()])
        after = re.match(ending, plain[here[0].end():])
        kind = m and written(m.group(2))
        if not m or not after or set(re.findall(NAME, kind)) & NO_TYPE - {"struct", "class", "enum"}:
            return None
        return "static" in m.group(1).split(), re.sub(r"\b(?:struct|class|enum) ", "", kind)
    if up is None:
        return None
    for u in up:
        # a class above whose text is not known could have the name, too
        got = found(u, name, ending, texts, seen + (cls,))
        if got is None or got is not False:
            return got
    return False


def returned(cls, function, texts=None):
    """(is it static?, the type that cls::function returns), or None"""
    return found(cls, function, r"\s*\(", texts or splits.class_text, ()) or None


def field(cls, name, texts=None):
    """The type of the field cls::name, or None. An array or a bit field is None, too."""
    got = found(cls, name, r"\s*;", texts or splits.class_text, ())
    return got[1] if got else None


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    got = returned(*argv)
    print("not certain" if not got and not field(*argv) else "%s%s" % ("static " * got[0], got[1]) if got else field(*argv))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
