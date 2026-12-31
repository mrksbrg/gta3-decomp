#!/usr/bin/env python
"""Does a table with one row per text say the same as the old chain of strncmp?

    python tools/refactoring/starttable.py [COMMIT]     # the working tree, or a commit

The check of Recipe BB, on since 31 December 2026 by the owner's decision. While ON is False, check() refuses everything.

    if ( !strncmp("ABC", typed, 3) )            static const tCheat aCheats[] = { { "ABC", Money }, { "DE", Tank }, };
        Money();
    else if ( !strncmp("DE", typed, 2) )  is    for ( const tCheat &row : aCheats )
        Tank();                                     if ( strncmp(row.buttons, typed, strlen(row.buttons)) == 0 ) {
                                                        row.cheat(); break; }

With every way to choose the #if lines the table has the texts and the functions of the chain, in the old order, and the loop has the known
words. A #define that only stood for the comparison is written out first. In a chain the first text that fits wins, and so it does in the loop.

Refused: a text with anything but letters and digits, a length that is not the whole text, a link with a second condition, a last `else`,
a called function with arguments, a change anywhere else in the file. Whatever this tool cannot read, it refuses."""
import itertools
import os
import re
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import constants  # noqa: E402
import cppscan  # noqa: E402
import groupfirst  # noqa: E402
import machine  # noqa: E402
import rowtable  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, split  # noqa: E402

ON = True  # since 31 December 2026, by the owner's decision
RECIPE = "BB"
LEAST = 3
MACRO = re.compile(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)\((\w+)\)[ \t]+(.*?)[ \t]*$")
LINK = r'if \( ! strncmp \( ("\w+") , (\w+) , (sizeof \( "\w+" \) - 1|\d+) \) \) (\{ )?(\w+(?: :: \w+)*) \( \) ;(?(4) \})'
LOOP = ("for ( const {kind} & {row} : {table} ) if ( strncmp ( {row} . {text} , {typed} , strlen ( {row} . {text} ) ) == 0 ) {{ {row} . {call} ( ) ; break ; }}")
PIECE = r"(?m)^struct (\w+)\n\{\n[^{}]*\n\};\n\n?static const \1 (\w+)\[\] = \{\n(?:.*\n)*?\};\n\n?"


def written_out(text):
    """The function without the one #define that stands for the comparison"""
    found = MACRO.findall(text)
    if not found:
        return text
    if len(found) != 1:
        raise Refused("more than one #define")
    name, parameter, body = found[0]
    if len(re.findall(r"(?m)^[ \t]*#[ \t]*undef[ \t]+%s[ \t]*$" % name, text)) != 1:
        raise Refused("the #define of %s does not end in the function" % name)
    text = re.sub(r"(?m)^[ \t]*#[ \t]*undef[ \t]+%s[ \t]*$" % name, "", MACRO.sub("", text))
    return re.sub(r"\b%s\(((?:\"\w+\"))\)" % name, lambda m: re.sub(r"\b%s\b" % parameter, m.group(1), body), text)


def chain(t):
    """(what stands in front, [(text, function)], the variable, what stands behind)"""
    text = " ".join(t)
    m = re.search(LINK, text)
    if not m:
        raise Refused("there is no chain of strncmp")
    front, rows, typed = text[:m.start()], [], m.group(2)
    if front.rstrip()[-1:] not in (";", "{", "}"):
        raise Refused("the chain does not stand by itself")
    while m:
        words, var, size, _, call = m.groups()
        if var != typed or size not in ("sizeof ( %s ) - 1" % words, str(len(words) - 2)):
            raise Refused("another variable, or a length that is not the whole text: " + words)
        rows.append((words, call))
        text = text[m.end():].lstrip()
        m = re.match("else " + LINK, text)
    if text.startswith("else"):
        raise Refused("the chain has a last else, or a link that can't be read")
    return front.split(), rows, typed, text.split()


def table(t):
    """(kind, name, name of the text, name of the function, rows)"""
    text = " ".join(t)
    m = re.match(r"struct (\w+) \{ const char \* (\w+) ; void \( \* (\w+) \) \( (?:void )?\) ; \} ; static const \1 (\w+) \[ \] = \{ ((?:\{ \"\w+\" , \w+(?: :: \w+)* \} , )+)\} ;$", text)
    if not m:
        raise Refused("the struct or its table can't be read")
    return m.group(1), m.group(4), m.group(2), m.group(3), re.findall(r'\{ ("\w+") , (\w+(?: :: \w+)*) \} ,', m.group(5))


def compare(old, new, piece):
    front, rows, typed, behind = chain(old)
    kind, name, text, call, found = table(piece)
    if rows != found:
        odd = next((i for i, (a, b) in enumerate(itertools.zip_longest(rows, found)) if a != b), 0)
        raise Refused("row %d is not link %d of the chain" % (odd + 1, odd + 1))
    if len(rows) < LEAST:
        raise Refused("fewer than %d links" % LEAST)
    if new[:len(front)] != front or new[len(new) - len(behind):] != behind:
        raise Refused("something in front of the chain or behind it has changed")
    middle = new[len(front):len(new) - len(behind)]
    row = middle[5] if len(middle) > 5 else ""
    at = middle.index(")") + 1 if ")" in middle else 0
    if middle[at:at + 1] == ["{"] and middle[-1] == "}":  # brackets around the one `if`
        middle = middle[:at] + middle[at + 1:-1]
    if not re.match(r"[a-z]\w*$", row) or row in (typed, name, kind) or " ".join(middle) != LOOP.format(kind=kind, row=row, table=name, text=text, typed=typed, call=call):
        raise Refused("the loop does not have the known words")
    return len(rows)


def pieces(old, new):
    """(name of the function, its old text, its new text, the match of the struct and the table)"""
    was, now = [{f.name: f for f in cppscan.functions(t)} for t in (old, new)]
    changed = [n for n in was if n in now and was[n].text != now[n].text]
    if len(changed) != 1 or list(was) != list(now):
        raise Refused("not one function has changed")
    name = changed[0]
    found = [m for m in re.finditer(PIECE, new) if re.search(r"\b%s\b" % m.group(2), cppscan.blank(now[name].text, True))]
    if len(found) != 1 or new.count("\n", 0, found[0].start()) >= now[name].start:
        raise Refused("the struct and its table do not stand in front of the function")
    m = found[0]
    text, after = without(new, m, name)
    if groupfirst.around(old, was[name]) != groupfirst.around(text, after):
        raise Refused("something else in the file has changed")
    if re.search(r"\b(%s|%s)\b" % m.groups(), cppscan.blank(old, True)) or len(re.findall(r"\b%s\b" % m.group(2), cppscan.blank(new, True))) != 2:
        raise Refused("the names of the table are used elsewhere")
    return name, was[name].text, now[name].text, m


def without(text, piece, name):
    """The text without the piece, and the function of this name in it"""
    text = text[:piece.start()] + text[piece.end():]
    return text, next(f for f in cppscan.functions(text) if f.name == name)


def check_texts(old, new):
    """(name of the function, links, ways to choose the #if lines)"""
    name, a, b, m = pieces(old, new)
    a, b, piece = written_out(cppscan.blank(a, True)), cppscan.blank(b, True), cppscan.blank(m.group(0), True)
    if re.search(r"(?m)^\s*#\s*(?!ifdef|ifndef|if|elif|else|endif)\w", a + "\n" + b + "\n" + piece):
        raise Refused("a line with a # that is no #if")
    found = commandtable.conditions(a)
    if set(commandtable.conditions(b + "\n" + piece)) - set(found) or len(found) > commandtable.MOST:
        raise Refused("other #if lines than before, or too many")
    every = [dict(zip(found, v)) for v in itertools.product((False, True), repeat=len(found))]
    return name, max(compare(split(commandtable.chosen(a, w)), split(commandtable.chosen(b, w)), split(commandtable.chosen(piece, w))) for w in every), len(every)


def played(rel, old, new, root, cc=None):
    """[problems] of the compiler: each name means a plain function without arguments, inside the function as well"""
    import identical
    cc = cc or identical.Compiler()
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    folder = tempfile.mkdtemp(prefix="starttable-")
    try:
        truth = constants.defined(old, cc, root, rel, folder)
        a, b = commandtable.chosen(old, truth), commandtable.chosen(new, truth)
        if split(cppscan.blank(a, True)) == split(cppscan.blank(b, True)):
            raise constants.NotBuilt("the played build does not have this function")
        _, _, text, m = pieces(a, b)
        rows = table(split(cppscan.blank(m.group(0), True)))[4]
        asked = " ".join('static_assert(RowSame<void (*)(), decltype(&%s)>::yes, "ROWS %s is no plain function without arguments");' % (c, c) for c in sorted({c for _, c in rows}))
        place = re.compile(r"\bfor\s*\(\s*const\s+%s\b" % m.group(1)).search(b, b.index(text))
        return rowtable.refused(cc, root, rel, b[:place.start()] + "{ %s } " % asked + b[place.start():], folder)
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def check(both, root=None, cc=None):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}. Without `root` only the texts."""
    out = []
    for f, (a, b) in sorted(both.items()):
        try:
            if not ON:
                raise Refused("this recipe is off")
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only a .cpp file that was there may change")
            a, b = a.replace("\r\n", "\n"), b.replace("\r\n", "\n")
            name, count, every = check_texts(a, b)
            problems, how = [], " (only the texts were compared)"
            if root:
                try:
                    problems, how = played(f, a, b, root, cc), "; every name is a plain function"
                except constants.NotBuilt:
                    how = " (only the texts were compared, as the played build leaves it out)"
            out.append((f, "; ".join(problems), "%s: %d rows, the links of the old chain in their order, with each of %d ways to choose the #if lines%s" % (name, count, every, how)))
        except (Refused, ValueError, IndexError, KeyError, AttributeError, StopIteration, RuntimeError) as e:
            out.append((f, str(e) if isinstance(e, (Refused, RuntimeError)) else "can't be read: %r" % e, ""))
    return out if len(out) == 1 else out + [("the step", "one file at a time", "")]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    import identical
    root = (identical.snapshot(tip) if tip else machine.REPO) if machine.WINDOWS else None
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)}, root)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
