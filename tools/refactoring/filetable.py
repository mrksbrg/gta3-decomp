#!/usr/bin/env python
"""Does a constant table only move from the body of its function to the place in front of it?

    python tools/refactoring/filetable.py [COMMIT]      # the working tree, or a commit

The check of Recipe F (PLAYBOOK.md). step.py and every round ask it through own.py. In one function that is no member of a class,

    static const Row aRows[] = { ... };      with the `struct Row { ... };` that stands before it, if it has one

goes in front of the function, word for word. The rest of the file keeps every line. The table is the same to the function if

  * the compiler can fill it in: numbers, texts, constants, and addresses of things that are always there. The value of a variable is
    refused: a table in a function is filled in when the function first runs, one in front of it when the game starts
  * no name in it means something else inside the function: none is a parameter or a variable of it, and it has no #define
  * the names that move are nowhere else in the file, and nothing in the program could collide with them
  * it stood in the body itself, under no #if and in no block. An #if within the table moves with it

Whatever this tool cannot read, it refuses.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import splits  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "F"
NAME = re.compile(r"[A-Za-z_]\w*$")
NUMBER = re.compile(r"(?:\d[\w.]*|'(?:\\.|[^'\\])*'|\"(?:\\.|[^\"\\])*\")$")
LOCAL = True  # may a table without `static const`, which nothing writes, become a static one in front of its function? Rule V, the owner's decision of 2 January 2027
FIXED = {"nil", "NULL", "nullptr", "true", "false", "TRUE", "FALSE"}


def filled(text):
    return [(n, l) for n, l in enumerate(text.split("\n")) if l.strip()]


def moved(before, after):
    """(the function, the old lines in it that moved, the text before them in the function), or Refused"""
    old, new = splits.functions(before), splits.functions(after)
    if [f.name for f in old] != [f.name for f in new]:
        raise Refused("the file has other functions than before")
    other = [(f, g) for f, g in zip(old, new) if f.text != g.text]
    if len(other) != 1:
        raise Refused("%d functions have changed, not one" % len(other))
    f, g = other[0]
    if "::" in f.name:
        raise Refused("%s is a member of a class: a name in the table could be another member" % f.name)
    A, B = before.split("\n"), after.split("\n")
    a, b = f.start - 1, g.start - 1
    if A[:a] != B[:a] or A[f.end:] != B[g.end:] or b <= a:
        raise Refused("more has changed than the lines in front of %s and those in it" % f.name)
    block = [l.strip() for _, l in filled("\n".join(B[a:b]))]
    was, now = filled("\n".join(A[a:f.end])), [l for _, l in filled("\n".join(B[b:g.end]))]
    size = len(block)
    plain = [re.sub(r"^static (?!const\b)", "", l) if n == 0 or LOCAL and block[n - 1] == "};" else l for n, l in enumerate(block)] if LOCAL else block
    for i in range(1, len(was) - size):
        if [l.strip() for _, l in was[i:i + size]] in (block, plain) and [l for _, l in was[:i] + was[i + size:]] == now:
            if LOCAL and plain == block and any(re.match(r"(?!static\b|struct\b)[A-Za-z_][\w: *]*\[[^\]]*\]\s*=", l) for l in block):
                raise Refused("the table in front of %s has to be static" % f.name)
            return f, "\n".join(l for _, l in was[i:i + size]), "\n".join(l for _, l in was[:i])
    raise Refused("the lines in front of %s are not the ones that are missing in it, word for word" % f.name)


def plain_code(text):
    """The text without comments and without its #if lines, which have to be whole groups"""
    out, depth = [], 0
    for l in cppscan.blank(text, True).split("\n"):
        m = re.match(r"\s*#\s*(\w+)", l)
        if m:
            depth += {"if": 1, "ifdef": 1, "ifndef": 1, "endif": -1, "else": 0, "elif": 0}.get(m.group(1), 99)
            if depth < 0 or depth > 90 or m.group(1) in ("else", "elif") and not depth:
                raise Refused("the block has a line that does not belong to an #if of its own: " + l.strip())
            continue
        out.append(l)
    if depth:
        raise Refused("an #if of the block ends outside of it")
    return "\n".join(out)


def readable(text, what):
    if re.search(r"\\\s*(\n|$)|\bR\"|/\*", re.sub(r"/\*[^\n]*?\*/", "", text)):
        raise Refused("%s has a line that goes on in the next one" % what)


def declarations(t):
    """({names that the block declares}, [the tokens of each table's values], {the names of types and sizes}) of the tokens of the block"""
    names, values, others, i = [], [], set(), 0
    while i < len(t):
        if t[i] == "struct":
            end = closing(t, i + 2) if t[i + 2:i + 3] == ["{"] else 0
            if not end or t[end + 1:end + 2] != [";"] or "(" in t[i:end] or "=" in t[i:end] or "{" in t[i + 3:end] or not NAME.match(t[i + 1]):
                raise Refused("a struct has to be `struct Name { fields };` with plain fields")
            if set(t[i:end]) & {"static", "union", "class", "operator", "private", "public", "protected", ":"}:
                raise Refused("a struct with more than plain fields")
            names.append(t[i + 1])
            fields, others_of = [], [w for w in t[i + 3:end] if NAME.match(w)]
            for k in range(i + 3, end):  # a field is named before its ; or , or [
                if NAME.match(t[k]) and t[k + 1] in (";", ",", "["):
                    fields.append(t[k])
            others |= set(others_of) - set(fields)
            i = end + 2
            continue
        at = t.index("=", i) if "=" in t[i:] else 0
        head = t[i:at]
        if LOCAL and head and head[0] not in ("static", "const", "struct", "extern", "register"):
            head = ["static", "const"] + head
        if head[:2] != ["static", "const"] or t[at + 1:at + 2] != ["{"] or "[" not in head:
            raise Refused("only `static const` tables move, not: " + " ".join(t[i:i + 8]))
        end = closing(t, at + 1)
        square = head.index("[")
        if t[end + 1:end + 2] != [";"] or not all(NAME.match(w) or w in ("*", "::") for w in head[2:square]) or not NAME.match(head[square - 1]) or square < 4:
            raise Refused("a table that can't be read: " + " ".join(head))
        if not all(NAME.match(w) or NUMBER.match(w) or w in "[]+-*" for w in head[square:]):
            raise Refused("a table of a size that can't be read: " + " ".join(head))
        names.append(head[square - 1])
        values.append(t[at + 1:end + 1])
        others |= {w for w in head[2:square - 1] + head[square:] if NAME.match(w)}
        i = end + 2
    if not values:
        raise Refused("no table moves")
    if len(set(names)) != len(names):
        raise Refused("a name twice")
    return names, values, others


def pieces(t):
    """The single values between the commas and curly brackets of a table"""
    out, now = [], []
    for w in t:
        if w in ("{", "}", ","):
            out += [now] if now else []
            now = []
        else:
            now.append(w)
    return out + ([now] if now else [])


def of_file_level(text):
    """The text without comments, texts and functions"""
    lines = cppscan.blank(text).split("\n")
    for g in splits.functions(text):
        lines[g.start - 1:g.end] = [""] * (g.end - g.start + 1)
    return "\n".join(lines)


def kinds(name, texts):
    """What the program knows under this name at file level: "constant", "array", "thing", "macro" """
    out = set()
    for f, t in texts.items():
        t = of_file_level(t)
        if not re.search(r"\b%s\b" % re.escape(name), t):
            continue
        for m in re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+%s\b(.*)$" % re.escape(name), t):
            out.add("constant" if re.match(r"[ \t]+\(?[ \t]*-?[ \t]*(0[xX][0-9a-fA-F]+|\d+)[uUlL]*[ \t]*\)?[ \t]*$", m.group(1)) else "macro")
        t = re.sub(r"(?m)^[ \t]*#.*$", "", t)
        for m in re.finditer(r"\benum\b[^{};()]*\{([^{}]*)\}", t):
            if re.search(r"(^|,)\s*%s\s*(=|,|$)" % re.escape(name), m.group(1)):
                out.add("constant")
        rest = re.sub(r"\benum\b[^{};()]*\{[^{}]*\}", "", t)
        last = None
        while last != rest:  # what stands in curly brackets, a class or the values of another table, declares nothing here
            last, rest = rest, re.sub(r"\{[^{}]*\}", " ", rest)
        rest = re.sub(r"\[[^\[\]]*\]", "[ ]", rest)  # the size of another array says nothing about the name in it
        for s in rest.split(";"):
            m = re.match(r"\s*((?:(?:extern|static|const)\s+)*[A-Za-z_][\w:]*[\s*&]+(?:[^;()=]*?[\s*&,])?)%s\s*(\[|=|,|$)" % re.escape(name), s)
            if m:
                out.add("reference" if "&" in m.group(1) else "array" if m.group(2) == "[" else "thing")
            elif re.search(r"\b%s\b" % re.escape(name), s.split("=")[0]):
                out.add("something else")
    return out


def always_there(piece, find):
    """Raises Refused if the compiler could not fill in this value"""
    t = piece[1:] if piece[:1] == ["-"] else piece
    if len(t) == 1 and (NUMBER.match(t[0]) or t[0] in FIXED):
        return
    address = t[:1] == ["&"]
    t = t[1:] if address else t
    if t and NAME.match(t[0]) and (len(t) == 1 or address and len(t) == 4 and t[1] == "[" and re.match(r"\d+$", t[2]) and t[3] == "]"):
        known = find(t[0])
        if known and (known <= {"array", "thing"} and (known == {"array"} or len(t) == 1) if address else known == {"constant"} or known == {"array"} and piece[0] != "-"):
            return
        raise Refused("`%s` is %s: the compiler has to be able to fill in the table" % (" ".join(piece), " and ".join(sorted(known)) or "not found"))
    raise Refused("no plain constant and no address: " + " ".join(piece[:12]))


def written(name, code):
    """Does the function do more with the table than to ask for its size and to read a value into a variable?"""
    code = cppscan.blank(code)
    code = re.sub(r"\bARRAY_SIZE\s*\(\s*%s\s*\)" % name, "0", code)
    code = re.sub(r"(?m)^(\s*[\w \t*]*\b\w+\s*=\s*)%s\s*\[\s*\w+\s*\]\s*;" % name, r"\g<1>0;", code)
    return re.search(r"\b%s\b" % name, code) is not None


def compare(f, before, after, tip=None, grep=splits.grep, taken=splits.name_is_taken):
    """What has moved, or Refused"""
    g, block, front = moved(before, after)
    readable(block, "the table")
    if re.search(r"(?m)^\s*#\s*(define|undef|include|pragma)\b", g.text):
        raise Refused("%s has a line with #define or the like" % g.name)
    code = cppscan.blank(front)
    if "{" not in code or code.count("{") - code.count("}") != 1:
        raise Refused("the table does not stand in the body of %s itself" % g.name)
    if len(re.findall(r"(?m)^\s*#\s*if", code)) != len(re.findall(r"(?m)^\s*#\s*endif", code)):
        raise Refused("the table stands under an #if in %s" % g.name)
    if not re.search(r"[;{}]\s*$", re.sub(r"(?m)^\s*#.*$", "", code)):
        raise Refused("the table stands in the middle of a statement")
    names, values, others = declarations(split(plain_code(block)))
    if LOCAL:
        for n in names:
            head = re.search(r"(?m)^[ \t]*(?!static|struct)[\w:][\w: \t*]*\b%s[ \t]*\[" % re.escape(n), cppscan.blank(block))
            if head and written(n, g.text.replace(block, "")):
                raise Refused("%s is not `static const`, and the function may write it" % n)
    used = {w for v in values for w in v if NAME.match(w)} | others
    if re.match(r"\s*template\b", g.text):
        raise Refused("%s is a template" % g.name)
    mine = trial.declared(trial.tokens(g.text.replace(block, "")))
    if used & mine or set(names) & mine:
        raise Refused("a name that %s declares, too: %s" % (g.name, ", ".join(sorted((used | set(names)) & mine))))
    lines = before.split("\n")
    rest = cppscan.blank("\n".join(lines[:g.start - 1] + lines[g.end:]))
    again = [n for n in names if re.search(r"\b%s\b" % re.escape(n), rest)]
    if again:
        raise Refused("%s stands in another place of the file, too" % again[0])
    why = taken(names, [f], tip)
    if why:
        raise Refused(why)
    seen = {}

    def find(name):
        if name not in seen:
            there = {o: t for o, t in grep(name, tip).items() if o.endswith(".h") and o != f}
            there[f] = before
            seen[name] = kinds(name, there)
        return seen[name]
    for v in values:
        for p in pieces(v):
            always_there(p, find)
    return g.name, names


def check(both, tip=None, grep=splits.grep, taken=splits.name_is_taken):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}"""
    out = []
    for f, (a, b) in sorted(both.items()):
        a, b = (a or "").replace("\r\n", "\n"), (b or "").replace("\r\n", "\n")
        try:
            if not a or not b or not f.endswith((".cpp", ".c")):
                raise Refused("only .cpp files that were there may change")
            name, names = compare(f, a, b, tip, grep, taken)
            out.append((f, "", "%s moved word for word to the place in front of %s, and the compiler can fill in every value" % (" and ".join(names), name)))
        except (Refused, ValueError, IndexError) as e:
            out.append((f, str(e) if isinstance(e, Refused) else "can't be read: %r" % e, ""))
    return out if len(out) == 1 else out + [("the step", "one file at a time", "")]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)}, tip)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
