#!/usr/bin/env python
"""Does a row that is looked up in a table set what the case of the old switch set?

    python tools/refactoring/lookrow.py [COMMIT]        # the working tree, or a commit

The check of Recipe Z, on since 31 December 2026 by the owner's decision. While ON is False, check() refuses everything.

    switch (sound) {                    static const tSound aSounds[] = { { A, SFX_A, TRUE }, { B, SFX_B, FALSE }, };
    case A: sample = SFX_A;             static const tSound *FindSound(int16 sound) { the words of LOOKUP below }
            loud = TRUE; break;
    case B: sample = SFX_B; break;      const tSound *row = FindSound(sound);
    case C: Other(); break;             if (row != nil) { sample = row->sample; loud = row->loud; }
    default: return;            is      else switch (sound) { case C: Other(); break;  default: return; }
    }

For each row, with every way to choose the #if lines, the check writes down which place holds which constant behind the switch, together
with what the lines right in front of it had set. Both have to be the same. All other cases, and all other words of the file, stay as they were.

Refused: a case of a row that does anything but set plain constants, a row for a label that the switch does not have or still has, a label
twice, a value that is more than a name or a field, a new variable whose name the function has already, a field or a parameter of another type.
Whatever this tool cannot read, it refuses."""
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
from commandtable import Refused, closing, split  # noqa: E402

ON = True  # since 31 December 2026, by the owner's decision
RECIPE = "Z"
CONSTANT = re.compile(r"[A-Z][A-Z0-9_]*$|\d+$")
TARGET = re.compile(r"\w+(?: (?:\.|->) \w+)*$")
LOOKUP = "static const {row} * {find} ( {kind} {name} ) {{ for ( const {row} & row : {table} ) if ( row . {key} == {name} ) return & row ; return nil ; }}"
TYPES = {"int8", "uint8", "int16", "uint16", "int32", "uint32", "bool8", "bool"}


def constants_set(t, start=()):
    """{place: constant} after these statements, None if one is something else. `a = b = C;` sets both"""
    out = dict(start)
    while t:
        end = t.index(";")
        *places, value = " ".join(t[:end]).split(" = ")
        if not places or not CONSTANT.match(value) or not all(TARGET.match(p) for p in places):
            return None
        out.update({p: value for p in places})
        t = t[end + 1:]
    return out


def read_table(t, find):
    """({label: {field: constant}}, [(type, field)], type of the parameter, names of the struct and the table)"""
    text = " ".join(t) + " "
    m = re.search(r"struct (\w+) \{ ((?:\w+ \w+ ; )+)\} ; static const \1 (\w+) \[ \] = \{ ((?:\{ [^{}]* \} , )+)\} ; (static const \1 \* %s \( (\w+) (\w+) \) \{ .*? \} )" % find, text)
    if not m:
        raise Refused("there is no struct, table and function that looks a row up, one after the other")
    row, fields, table, rows, function, kind, name = m.groups()
    fields = [tuple(f.split()) for f in fields.split(" ; ") if f.strip()]
    if function.strip() != LOOKUP.format(row=row, find=find, kind=kind, name=name, table=table, key=fields[0][1]) or fields[0][0] != kind:
        raise Refused("the function that looks a row up does not have the known words")
    if len({n for _, n in fields}) != len(fields) or not {k for k, _ in fields} <= TYPES:
        raise Refused("a field twice, or of a type that is no whole number")
    out = {}
    for r in re.findall(r"\{ ([^{}]*) \} , ", rows):
        values = r.split(" , ")
        if len(values) != len(fields) or not all(CONSTANT.match(v) for v in values) or values[0] in out:
            raise Refused("a row twice, or with other values than plain constants: " + r)
        out[values[0]] = dict(zip([n for _, n in fields[1:]], values[1:]))
    if (text[:m.start()] + text[m.end():]).strip():
        raise Refused("something else stands beside the table")
    return out, fields, kind, (row, table)


def in_front(t):
    """What the plain statements right in front of the switch have set"""
    out, end = {}, len(t)
    while end and t[end - 1] == ";":
        begin = max([i for i in range(end - 1) if t[i] in (";", "{", "}")] or [-1]) + 1
        one = constants_set(t[begin:end])
        if one is None:
            break
        for k, v in one.items():
            out.setdefault(k, v)
        end = begin
    return out


def compare(old, new, find, rows, kind):
    """How many cases stay in the switch"""
    k = new.index(find)
    if new.count(find) != 1:
        raise Refused("looked up more than once")
    begin = max(i for i in range(k) if new[i] in (";", "{", "}")) + 1
    head = new[begin:k]
    if len(head) != 5 or head[0] != "const" or head[2] != "*" or head[4] != "=" or new[k + 1] != "(":
        raise Refused("the line that looks a row up can't be read")
    row, end = head[3], closing(new, k + 1)
    value = new[k + 2:end]
    if not TARGET.match(" ".join(value)) or new[end + 1] != ";" or row in old:
        raise Refused("the value is no plain name, or the new variable has a name that was used")
    front, var = new[:begin], None
    sw = next((i for i in range(len(old)) if old[i] == "switch" and old[:i][:len(front)] == old[:i]), None)
    tail = []
    if len(value) == 1 and value[0] not in old:  # `sound = X; ... Find(sound)` for `switch (X)`: the value got a variable
        var = value[0]
        at = max(i for i in range(begin - 1) if new[i] in (";", "{", "}")) + 1
        if new[at:at + 2] != [var, "="]:
            raise Refused("the new variable for the value is not set right in front")
        tail, front = new[at + 2:begin - 1], new[:at]
        there = [i for i, x in enumerate(front) if x == var]
        if len(there) != 1 or front[there[0] - 1] != kind or front[there[0] + 1] != ";":
            raise Refused("the new variable for the value is not declared once, with the type of the table")
        front = front[:there[0] - 1] + front[there[0] + 2:]
    sw = len(front)
    if old[:sw] != front or old[sw:sw + 1] != ["switch"]:
        raise Refused("something in front of the switch has changed")
    labels = {(r,) for r in rows}
    asked, was, behind = groupfirst.switch_at(old, sw, lambda found: not labels & set(found))
    if asked != (tail if var else value):
        raise Refused("another value is looked up")
    i = end + 2
    if new[i:i + 7] != ["if", "(", row, "!=", "nil", ")", "{"]:
        raise Refused("no question for nil behind it")
    end = closing(new, i + 6)
    inside = new[i + 7:end]
    if new[end + 1:end + 3] != ["else", "switch"]:
        raise Refused("no `else switch` behind the row")
    asked, now, i = groupfirst.switch_at(new, end + 2, lambda found: not labels & set(found))
    if asked != value or new[i:] != old[behind:] or {row, var} & set(new[i:]):
        raise Refused("the new switch asks for another value, or something behind it has changed")
    if labels & set(now) or labels | set(now) != set(was):
        raise Refused("other labels: " + ", ".join(" ".join(l) for l in sorted(labels ^ (set(was) - set(now)) or labels & set(now))[:4]))
    if any(was[l] != now[l] for l in now):
        raise Refused("another case has changed")
    start = in_front(old[:sw])
    for r, values in sorted(rows.items()):
        words = " ".join(inside)
        for f, v in values.items():
            words = re.sub(r"\b%s -> %s\b" % (row, f), v, words)
        a, b = constants_set(was[(r,)][0], start), constants_set(words.split(), start)
        if was[(r,)][1] or a is None or b is None or a != b:
            raise Refused("%s sets something else than before" % r)
    return len(now)


def questions(rows, fields, kind, asked):
    """What the compiler has to accept at the place where the row is looked up: the types hold every constant, and the value keeps its type"""
    bare = "RowBare<%s>::type"
    out = ["static_assert(RowSame<%s, %s>::yes, \"ROWS the input is compared in another type\");" % (kind, bare % ("decltype((%s))" % " ".join(asked)))]
    for i, (type_, name) in enumerate(fields):
        for c in sorted({r if not i else values[name] for r, values in rows.items()}):
            out.append("static_assert(RowWhole<%s>::yes, \"ROWS %s is no whole number\");" % (bare % ("decltype((%s))" % c), c))
            out.append("static_assert((long long)(%s)(%s) == (long long)(%s), \"ROWS %s can not hold %s\");" % (type_, c, c, name, c))
    return " ".join(out)


def played(rel, old, new, root, cc=None):
    """[problems] that the compiler of the played build finds in the table"""
    import identical
    cc = cc or identical.Compiler()
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    folder = tempfile.mkdtemp(prefix="lookrow-")
    try:
        truth = constants.defined(old, cc, root, rel, folder)
        a, b = commandtable.chosen(old, truth), commandtable.chosen(new, truth)
        was, now = [{f.name: f for f in cppscan.functions(t)} for t in (a, b)]
        find = next(n for n in now if n not in was)
        name = next((n for n in was if was[n].text != now[n].text), None)
        if not name:
            raise constants.NotBuilt("the played build does not have this function")
        rows, fields, kind, _ = read_table(split(cppscan.blank(piece_of(b, find).group(0), True)), find)
        before, after = split(cppscan.blank(was[name].text, True)), split(cppscan.blank(now[name].text, True))
        i = after.index(find)
        value = after[i + 2:closing(after, i + 1)]
        if len(value) == 1 and value[0] not in before:  # the text check has read it: `sound = X;` stands right in front
            begin = max(k for k in range(i) if after[k] == ";")
            value = after[max(k for k in range(begin) if after[k] in (";", "{", "}")) + 3:begin]
        at = b.index(now[name].text)
        place = re.compile(r"\bconst\s+\w+\s*\*\s*\w+\s*=\s*%s\b" % find).search(b, at)
        return rowtable.refused(cc, root, rel, b[:place.start()] + questions(rows, fields, kind, value) + " " + b[place.start():], folder)
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def fits(inside, fields, find):
    """Every field is read"""
    unread = [n for _, n in fields[1:] if n not in inside]
    if unread:
        raise Refused("nobody reads the field " + unread[0])


def piece_of(new, find):
    return re.search(r"(?m)^struct (\w+)\n\{\n[^{}]*\n\};\n\n?static const \1 \w+\[\] = \{\n.*?\n\};\n\n?static const \1\s*\*\s*%s\(.*?\n\}\n\n?" % re.escape(find), new, re.S)


def without(text, piece, name):
    """The text without the piece, and the function of this name in it"""
    text = text[:piece.start()] + text[piece.end():]
    return text, next(f for f in cppscan.functions(text) if f.name == name)


def check_texts(old, new):
    """(name of the function, rows, ways to choose the #if lines)"""
    was, now = [{f.name: f for f in cppscan.functions(t)} for t in (old, new)]
    fresh = [n for n in now if n not in was]
    changed = [n for n in was if n in now and was[n].text != now[n].text]
    if len(fresh) != 1 or len(changed) != 1 or [n for n in was if n not in now]:
        raise Refused("not one function has changed and one is new")
    find, name = fresh[0], changed[0]
    found = commandtable.conditions(old)
    if set(commandtable.conditions(new)) != set(found):
        raise Refused("other #if lines than before")
    a, b = [cppscan.blank(f[name].text, True) for f in (was, now)]
    if re.search(r"(?m)^\s*#\s*(?!ifdef|ifndef|if|elif|else|endif)\w", a + "\n" + b):
        raise Refused("a line with a # that is no #if")
    piece = piece_of(new, find)
    if not piece or new.count("\n", 0, piece.start()) >= now[name].start:
        raise Refused("the struct, the table and the function do not stand one after the other in front of the function that uses them")
    if groupfirst.around(old, was[name]) != groupfirst.around(*without(new, piece, name)):
        raise Refused("something else in the file has changed")
    found = commandtable.conditions(a + "\n" + piece.group(0))
    if len(found) > commandtable.MOST:
        raise Refused("too many #if lines")
    count, every = 0, [dict(zip(found, v)) for v in itertools.product((False, True), repeat=len(found))]
    for w in every:
        rows, fields, kind, names = read_table(split(cppscan.blank(commandtable.chosen(piece.group(0), w), True)), find)
        after = split(commandtable.chosen(b, w))
        if set(names) & set(after[:after.index(find) - 5] + after[after.index(find):]) or re.search(r"\b(%s|%s|%s)\b" % (names + (find,)), cppscan.blank(old, True)):
            raise Refused("the names of the table are used elsewhere")
        fits(after, fields, find)
        compare(split(commandtable.chosen(a, w)), after, find, rows, kind)
        count = max(count, len(rows))
    return name, count, len(every)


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
                    problems, how = played(f, a, b, root, cc), "; every type holds its constants"
                except constants.NotBuilt:
                    how = " (only the texts were compared, as the played build leaves it out)"
            out.append((f, "; ".join(problems), "%s: %d rows, each sets the constants of its old case, with each of %d ways to choose the #if lines" % (name, count, every) + how))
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
