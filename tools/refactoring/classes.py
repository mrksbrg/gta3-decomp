#!/usr/bin/env python
"""What the declaration of a class says: the type that a function of it returns, and the type of a field.

    python tools/refactoring/classes.py CPad GetPad        # static CPad *
    python tools/refactoring/classes.py CPathNode pos      # CVector

It reads the one definition of the class in src/. Where there are two, or the name stands in it twice, or it is written in a way that this
does not know (a template, a macro, several names in one line unless they are plain numbers), the answer is None, and who asked has to refuse. A class inherits from
others: a name that is not in its own text is looked for in the classes above it, if each of them has one plain name.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import splits  # noqa: E402

NAME = r"[A-Za-z_]\w*"
TYPE = r"(?:const\s+)?(?:(?:struct|class|enum)\s+)?(?:unsigned\s+|signed\s+)?%s(?:\s*::\s*%s)*(?:\s+const)?(?:\s*[*&])*" % (NAME, NAME)
FLOATS = {"CVector": "xyz", "CVector2D": "xy", "RwV3d": "xyz", "RwV2d": "xy"}  # RenderWare declares them, outside of src/
PLAIN = r"(?:float|double|bool|int|short|char|unsigned\s+int|u?int(?:8|16|32))"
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


def is_parameter(text, at):
    """Does the name at `at` stand between the brackets of a function that the class declares, behind a type: `Line(const CVector &p0)`? Not in
    `void (*p0)(int)`, which declares p0, and not in a macro, which could declare anything."""
    depth, i = 0, at - 1
    while i >= 0 and (depth or text[i] != "("):
        if text[i] in ";{}" and not depth:
            return False
        depth += (text[i] == ")") - (text[i] == "(")
        i -= 1
    head = re.search(r"(%s)\s*$" % NAME, text[:max(i, 0)])
    return i >= 0 and bool(head) and not head.group(1).isupper() and bool(re.search(r"\w", text[i + 1:at].split(",")[-1]))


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
    if name in FLOATS.get(cls, ()) and "(" not in ending:
        return False, "float"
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
        if len(here) > 1:  # a parameter of that name is something else, and the field may stand only once besides
            here = [m for m in here if not is_parameter(plain, m.start())]
        if len(here) != 1:
            return None
        before = plain[:here[0].start()]
        several = re.search(r"(?:^|[;{}:\n])[ \t]*(%s)\s+(?:%s\s*,\s*)*$" % (PLAIN, NAME), before)  # `float x, y, z;`
        if several and re.match(r"(?:\s*,\s*%s)*\s*;" % NAME, plain[here[0].end():]) and "(" not in ending:
            return False, written(several.group(1))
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


def of_value(value, seen, texts=None):
    """The type of `node.pos.x` or `pNode->pos`, where `node` is declared in this file (without comments), always as the same type; or None.
    A class that the file defines itself counts, too."""
    parts = re.findall(r"\s*(\.|->|)\s*(%s)" % NAME, value)
    if len(parts) < 2 or re.sub(r"\s+", "", value) != "".join(a + b for a, b in parts) or parts[0][0] or any(not a for a, _ in parts[1:]):
        return None

    def both(name):
        here = []
        for m in re.finditer(r"\b(?:class|struct)\s+%s\b\s*(:[^{;]*)?\{" % re.escape(name), seen):
            depth, i = 1, m.end()
            while depth and i < len(seen):
                depth += {"{": 1, "}": -1}.get(seen[i], 0)
                i += 1
            here.append((m.group(1) or "") + seen[m.end():i - 1])
        out = [b for b in (texts or splits.class_text)(name) if b.split() not in [h.split() for h in here]]  # the file itself is among those in src/
        return tuple(here + out)
    first = parts[0][1]
    kinds = {written(m.group(1)) for m in re.finditer(r"(?<![\w.>:])(%s)\s*(?<![\w])%s\s*(?=[=;,()\[{]|:(?!:))" % (TYPE, re.escape(first)), seen) if not set(re.findall(NAME, m.group(1))) & NO_TYPE and
             seen[:m.start()].rstrip()[-1:] not in tuple("+-*/%=!|?.^~&")}
    kinds = {re.sub(r"\bconst\b| &", "", k).strip() for k in kinds}
    flat, was = re.sub(r"=[^;,(){}]*", "", seen), ""
    while flat != was:
        flat, was = re.sub(r"\([^()]*\)", "", flat), flat
    more = r"(?:^|[;{}])\s*%s\s*(?<!\w)%s(?:\s*,\s*[*&]*\s*%s)*\s*,\s*[*&]*\s*%s\b|(?:^|[;{}])\s*%s\s*(?<!\w)%s\s*," % (TYPE, NAME, NAME, re.escape(first), TYPE, re.escape(first))
    if len(kinds) != 1 or re.search(more, flat):  # `CVector a, first;`
        return None
    kind = kinds.pop()
    for how, name in parts[1:]:
        kind = " ".join(re.sub(r"\bconst\b| &", "", kind).split())
        if (how == "->") != kind.endswith(" *") or not re.fullmatch(r"%s(?: \*)?" % NAME, kind):
            return None
        kind = field(kind.split()[0], name, both)
        if kind is None:
            return None
    return kind


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    got = returned(*argv)
    print("not certain" if not got and not field(*argv) else "%s%s" % ("static " * got[0], got[1]) if got else field(*argv))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
