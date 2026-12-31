#!/usr/bin/env python
"""Does a table with several values per row do the same as the old switch, or the old chain of name comparisons?

    python tools/refactoring/rowtable.py [COMMIT]          # the working tree, or a commit
    python tools/refactoring/rowtable.py --text [COMMIT]   # only the texts, no compiler: any computer

The check of Recipe L, in force since 29 December 2026 by the owner's decision. Recipe W (constants.py) covers a switch that gives one constant; this one covers

    for(const Row &row : aRows)                         and     static const char *const aTexts[] = { ... };
        if(row.key == input) {                                  int32 choice = CGeneral::GetRandomNumber() % 40;
            ... row.sample ... row.volume ...                   switch(choice) { ... default: text = aTexts[choice]; break; }
            return;     // or break;
        }

A value may also be a function that the old case calls: `return (this->*row.getSfx)(sound);` for `return GetCopTalkSfx(sound);`, with a typedef
for the kind of function, and several such loops may stand in front of a smaller switch, which keeps the other cases. Such a step is marked MARK in its message.

The texts: for each label the statements that the old code runs from the switch to the end of the function are written down,
and those of the new code with the constants of that row in the place of row.sample and so on. They have to be the same, word
for word; also those for everything else. That is done for each way to choose the #if lines, and nothing else in the file may
have changed. The compiler: the table is made of constants (nothing is filled in at the start of the game), the input is
compared in its own type, and no constant changes its type or value on the way through the table, except a whole number that
is only handed on. Whatever this tool cannot read, it refuses.
"""
import collections
import itertools
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import constants  # noqa: E402
import classes  # noqa: E402
import cppscan  # noqa: E402
import gotocase  # noqa: E402
import machine  # noqa: E402
import splits  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "L"
FUNCTIONS = True  # may a row name a function, and a second loop or a smaller switch stand behind the loop? Off: only constants
OBJECTS = True  # may a row hold a function of another class, called for a pointer that the function is given: `(cam->*row.process)(...)`?
LEAVES = True  # may a row end with a bare `return;` in front of a second loop or a smaller switch?
RUNS_ON = True  # may a case run on into `default: break;`? All three since 30 December 2026, by the owner's decision
class_text = splits.class_text  # where the declaration of a class is read
MARK = "Recipe L (with functions)"  # in the message of each such step, so that they are easy to find and to undo
GOTOS = True  # may a `goto` into the end of another case be written out first (gotocase.py)? Since 31 December 2026, by the owner's decision
INSIDE = True  # may the switch stand in a branch of an `if`? The rest behind it is compared for each branch
GIVES = {("CPad", "::", "GetPad")}  # only gives the address of one of the pads, so it may be asked again: read on 31 December 2026
PURE = {"GetModelIndex"}  # only gives back a field, so it may be asked again: CEntity
RANDOM = ["CGeneral", "::", "GetRandomNumber", "(", ")", "%"]  # never negative

Old = collections.namedtuple("Old", "before selector names paths otherwise")
Table = collections.namedtuple("Table", "name kind fields types rows local calls")  # calls: {field: class of the function, or ""}
Pair = collections.namedtuple("Pair", "name table selector names constants several")  # several: more than one loop, or a switch behind it


def statement_end(t, i):
    """Behind the statement that begins at i"""
    if t[i] == "{":
        return closing(t, i) + 1
    if t[i] in ("if", "for", "while", "switch"):
        i = statement_end(t, closing(t, i + 1) + 1)
        return statement_end(t, i + 1) if t[i:i + 1] == ["else"] else i
    if t[i] in ("do", "else", "case", "default", "goto"):
        raise Refused("a statement that can't be read: " + " ".join(t[i:i + 6]))
    depth = 0
    while t[i] != ";" or depth:
        depth += (t[i] in "({[") - (t[i] in ")}]")
        if depth < 0:
            raise Refused("a statement without its end")
        i += 1
    return i + 1


def statements(t):
    out, i = [], 0
    while i < len(t):
        end = statement_end(t, i)
        out.append(t[i:end])
        i = end
    return out


def same_start(a, b):
    """The length of the statements that two bodies have in common at their start"""
    if not INSIDE:
        return 0
    i = 0
    while i < len(a) and a[i:i + 1] == b[i:i + 1]:
        end = statement_end(a, i)
        if a[i:end] != b[i:end]:
            break
        i = end
    return i


def finished(t):
    """These statements up to the first return that every way reaches; a bare return at the end is no difference"""
    out = []
    for s in statements(t):
        if s != ["return", ";"]:
            out += s
        if s[0] == "return":
            break
    return out


def empty_default(inside, i):
    """Do only labels stand at i, `default` among them, and then nothing but a `break;` or the end of the switch?"""
    default = False
    while i < len(inside) and inside[i] in ("case", "default"):
        default = default or inside[i] == "default"
        i = inside.index(":", i) + 1
    return default and (i == len(inside) or inside[i:i + 2] == ["break", ";"])


NO_CALL = ("if", "for", "while", "switch", "do", "else", "case", "default", "goto", "throw", "delete", "sizeof")


def opened(inside, i):
    """The inside of a switch, with the braces of the block at i taken away if it only sets values, calls functions, breaks or
    returns. Such a block declares nothing, so its lines mean the same without the braces. `T(x);` could declare an x."""
    end = closing(inside, i)
    for s in statements(inside[i + 1:end]):
        if s[0] in ("break", "return"):
            continue
        k = 1
        while s[k] in (".", "->", "::") or s[k - 1] in (".", "->", "::") and re.match(r"[A-Za-z_]", s[k]):
            k += 1
        if s[k:k + 1] == ["["]:
            k = closing(s, k) + 1
        call = s[k] == "(" and closing(s, k) == len(s) - 2 and len([w for w in s[k + 1:-2] if w not in ("(", ")", "*", "&")]) != 1
        if not re.match(r"[A-Za-z_]", s[0]) or s[0] in NO_CALL or s[k] != "=" and not call:
            return inside
    return inside[:i] + inside[i + 1:end] + inside[end + 1:]


def whole_block(inside, i):
    """(statements, "break" or "return", place behind it) of a case that is one block with its `break;` or `return` inside, or None.
    The block keeps its braces, so what it declares stays its own, and only a case with the same words is the same."""
    end = closing(inside, i)
    parts = statements(inside[i + 1:end])
    at = next((k for k, s in enumerate(parts) if s == ["break", ";"] or s[0] == "return"), None)
    if at is None or any(s != ["break", ";"] for s in parts[at + 1:]):  # nothing reaches a `break;` behind a `return`
        return None
    end += 1
    while inside[end:end + 2] == ["break", ";"]:
        end += 2
    if end < len(inside) and inside[end] not in ("case", "default"):
        return None
    how = parts[at][0]
    return ["{"] + sum(parts[:at + (how == "return")], []) + ["}"], how, end


def read_cases(inside):
    """[(labels, statements, "break", "return" or "end")] of the inside of a switch"""
    out, labels, i = [], [], 0
    while i < len(inside):
        if inside[i] in ("case", "default"):
            to = inside.index(":", i)
            labels.append(" ".join(inside[i + 1:to]) if inside[i] == "case" else None)
            i = to + 1
            continue
        if not labels:
            raise Refused("a statement without a label")
        t, how = [], "end"
        if inside[i] == "{":
            inside = opened(inside, i)
        block = whole_block(inside, i) if inside[i] == "{" else None
        if block:
            t, how, i = block
        while i < len(inside) and not block:
            if inside[i] in ("case", "default"):
                if RUNS_ON and empty_default(inside, i):
                    how = "break"  # nothing happens there, so it is the same as a `break;` here
                    break
                raise Refused("a case runs on into the next one")
            end = statement_end(inside, i)
            s = inside[i:end]
            i = end
            if s == ["break", ";"]:
                how = "break"
                break
            t += s
            if s[0] == "return":
                how = "return"
                if inside[i:i + 2] == ["break", ";"]:
                    i += 2  # nothing reaches it
                break
        if any(w in ("break", "continue", "goto", "case", "default") for w in t):
            raise Refused("a case is left from its middle")
        out.append((labels, t, how))
        labels = []
    if labels:
        raise Refused("a label without a statement")
    seen = [l for ls, _, _ in out for l in ls]
    if len(set(seen)) != len(seen):
        raise Refused("a label twice")
    return out


def top_level(t, words, i=0):
    """The first place outside brackets, from i on, where a statement begins with one of these words"""
    while i < len(t):
        if t[i] in words:
            return i
        i = statement_end(t, i)
    return None


def paths_of(body, at):
    """(selector, {label: statements up to the end of the function}, those for everything else) of the switch at `at`"""
    close = closing(body, at + 1)
    end = closing(body, close + 1)
    after, paths, otherwise = body[end + 1:], collections.OrderedDict(), None
    for labels, t, how in read_cases(body[close + 2:end]):
        path = finished(t if how == "return" else t + after)
        for l in labels:
            if l is None:
                otherwise = path
            else:
                paths[l] = path
    return body[at + 2:close], paths, finished(after) if otherwise is None else otherwise


def read_old(body, new=()):
    """What the old code does for each label; `new`: a switch in front of the first statement that is another one there stays as it is"""
    at = top_level(body, ("switch",), same_start(body, new))
    names = None
    for i in [k for k in range(len(body)) if body[k:k + 4] == ["if", "(", "strcmp", "("]][:1]:
        if at is None or i < at:
            names = i
    if names is None:
        if at is None:
            raise Refused("no switch and no chain of names")
        selector, paths, otherwise = paths_of(body, at)
        return Old(body[:at], selector, False, paths, otherwise)
    i, paths, selector = names, collections.OrderedDict(), None
    while body[i:i + 4] == ["if", "(", "strcmp", "("]:
        close = closing(body, i + 1)
        asked = body[i + 4:close]
        if len(asked) != 6 or asked[1] != "," or asked[3:] != [")", "==", "0"] or not re.match(r"\w+$", asked[0]) or asked[2][0] != '"':
            raise Refused("a name is compared in another way: " + " ".join(asked))
        if selector not in (None, asked[0]):
            raise Refused("the names are compared with different variables")
        selector = asked[0]
        end = statement_end(body, i)
        t = commandtable.without_block(body[close + 1:end])
        if not t or statements(t)[-1][0] != "return" or "else" in t:
            raise Refused("a name that is found does not leave the function")
        if asked[2] in paths:
            raise Refused("the name %s twice" % asked[2])
        paths[asked[2]] = finished(t)
        i = end
    return Old(body[:names], [selector], True, paths, finished(body[i:]))


def rows_at(t, at):
    """The rows of the table whose { is at `at`: each a list of token lists"""
    def items(t):
        out, depth = [[]], 0
        for w in t:
            depth += (w in "({[") - (w in ")}]")
            if w == "," and not depth:
                out.append([])
            else:
                out[-1].append(w)
        return [p for p in out if p]
    return [items(commandtable.without_block(r)) if r[0] == "{" else [r] for r in items(t[at + 1:closing(t, at)])]


def take_tables(t, known, local):
    """({name: Table}, the tokens without the new tables and the new structs). `known`: the names that the old text has"""
    t, kinds, tables, i, calls = list(t), {}, {}, 0, {}
    while i < len(t):
        if FUNCTIONS and known and t[i] == "typedef":
            text = " ".join(t[i:t.index(";", i) + 1])
            m = re.match(r"typedef (?:const )?\w+(?: \*)? \( (?:(\w+) :: )?\* (\w+) \) \( [\w :*&,]*\) ;$", text)
            if m and m.group(2) not in known:
                calls[m.group(2)] = m.group(1) or ""
                del t[i:t.index(";", i) + 1]
                continue
        if t[i] == "struct" and t[i + 2:i + 3] == ["{"] and t[i + 1] not in known:
            end = closing(t, i + 2)
            inside = t[i + 3:end]
            if t[end + 1] != ";" or any(w in "({[=:" for w in inside):
                if not known:  # an old struct of another kind
                    i += 1
                    continue
                raise Refused("the struct of the rows is more than fields")
            fields = collections.OrderedDict()
            for f in " ".join(inside).split(" ; "):
                f = f.replace(" ;", "").split()
                if f:
                    if ("," in f or "&" in f or f[-1] in fields) and known:
                        raise Refused("a field that can't be read: " + " ".join(f))
                    fields[f[-1]] = " ".join(f[:-1])
            kinds[t[i + 1]] = fields
            del t[i:end + 2]
            continue
        if t[i:i + 2] == ["static", "const"]:
            head = t[i + 2:t.index(";", i)]
            head = head[:head.index("=")] if "=" in head else []
            if head[-2:] == ["[", "]"] and head[-3] not in known:
                eq = i + 2 + len(head)
                if t[eq + 1] != "{" or t[closing(t, eq + 1) + 1] != ";":
                    raise Refused("a table that can't be read")
                kind = " ".join(head[:-3])
                fields = kinds.get(kind)
                if fields is None and kind != "char * const":
                    if not known:  # an old table of another kind
                        i += 1
                        continue
                    raise Refused("a new table of %s: its rows are not known" % kind)
                rows = rows_at(t, eq + 1)
                if fields is not None and any(len(r) != len(fields) for r in rows):
                    raise Refused("a row of %s has another number of values than the struct has fields" % head[-3])
                tables[head[-3]] = Table(head[-3], kind, list(fields or []), fields, rows, local, {f: calls[k] for f, k in (fields or {}).items() if k in calls})
                del t[i:closing(t, eq + 1) + 2]
                continue
        i += 1
    if known and [k for k in kinds if k not in [x.kind for x in tables.values()]]:
        raise Refused("a new struct without a table")
    if [k for k in calls if not any(k in (x.types or {}).values() for x in tables.values())]:
        raise Refused("a new typedef without a table")
    return tables, t


def is_simple(c):
    """Stands in an expression without brackets around it"""
    return len(c) == 1 or c[0] == "sizeof" and c[1] == "(" and closing(c, 1) == len(c) - 1 or all(w == "::" if i % 2 else re.match(r"\w+$", w) for i, w in enumerate(c)) and len(c) % 2


def checked_constant(c):
    inner = c[1:] if c[0] in ("&", "-") else c
    while c[0] == "&" and len(inner) > 2 and inner[-2] == "." and re.match(r"[A-Za-z_]\w*$", inner[-1]):
        inner = inner[:-2]  # the address of a field, `&CPad::TempKeyState.ESC`; the compiler says whether it is a constant
    if not inner or not is_simple(inner) or not re.match(r'[\w"]', inner[0]):
        raise Refused("no plain constant: " + " ".join(c[:12]))
    return c


def points_to(head, before, what, kind):
    """Is `what` a pointer to just this class? Either a parameter `kind *name` of the function with this head, not declared again in front of
    the loop, or a call `Class::Function(...)` of a static function that the class declares once, as one that returns `kind *`"""
    if len(what) > 4 and re.match(r"[A-Za-z_]\w*$", what[0]) and what[1] == "::" and what[3] == "(" and closing(what, 3) == len(what) - 1:
        t = head + before
        if any(t[i:i + 2] in (["struct", what[0]], ["class", what[0]], ["using", what[0]]) for i in range(len(t))):
            return False
        return classes.returned(what[0], what[2], class_text) == (True, "%s *" % kind)
    if len(what) != 1:
        return False
    n, name = len(head), what[0]
    given = [i for i in range(n) if head[i] == name]
    if len(given) != 1 or given[0] < 3 or head[given[0] - 2:given[0]] != [kind, "*"] or head[given[0] + 1:given[0] + 2] not in ([","], [")"]):
        return False
    if head[given[0] - 3] not in ("(", ",", "const", "struct", "class"):
        return False  # `Other::CCam *cam`
    return not any(before[i] == name and (i + 1 < len(before) and before[i + 1] in ("=", ";", ",", "(", "{", "[", ":") and i and (before[i - 1] in ("*", "&") or re.match(r"[A-Za-z_]\w*$", before[i - 1]) and before[i - 1] not in ("return", "else", "do"))) for i in range(len(before)))


def hidden_words(cells, head_and_before, own_class):
    """The names in the constants of a table that mean something else inside the function. A name behind `::` is looked up in its class, and
    the one in front of `::` is a class, which only a class, an enum or a typedef of the function itself could hide."""
    plain, classes = set(), set()
    for c in cells:
        if c[:1] == ["&"] and c[1] == own_class:
            c = c[-1:]
        for i, w in enumerate(c):
            if re.match(r"[A-Za-z_]", w) and c[i - 1:i] != ["::"]:
                (classes if OBJECTS and c[i + 1:i + 2] == ["::"] else plain).add(w)
    t = head_and_before
    declared = {t[i + 1] for i in range(len(t) - 1) if t[i] in ("struct", "class", "enum", "union", "namespace")} | {t[t.index(";", i) - 1] for i in range(len(t)) if t[i] == "typedef"} | {t[i + 1] for i in range(len(t) - 1) if t[i] == "using"}
    return plain & set(t) | classes & declared


def filled(t, row, values, whole, calls=None, inside="", given=None):
    """These tokens with the constants of a row for row.field; `whole` gets the fields that are more than handed on.
    `calls`: the fields that hold a function, `inside`: the class of the function that has the loop, `given(name, class)`: see points_to()"""
    out, i = [], 0
    while i < len(t):
        if t[i] != row:
            out.append(t[i])
            i += 1
            continue
        if t[i + 1:i + 2] != ["."] or t[i + 2] not in values:
            raise Refused("the row is used other than by its fields")
        field, c = t[i + 2], values[t[i + 2]]
        behind = t[i + 3:i + 4]
        if field in (calls or {}):
            of = calls[field]
            if of:
                if c[:1] != ["&"] or c[1:3] != [of, "::"] or len(c) != 4:
                    raise Refused("%s is no function of the class whose function calls it" % " ".join(c))
                at, depth = len(out) - 3, 0  # the bracket in front of `cam->*`
                while at >= 0 and (out[at] != "(" or depth):
                    depth += (out[at] in ")]}") - (out[at] in "([{")
                    at -= 1
                called = out[at + 1:-2]
                if at < 0 or not called or out[-2:] != ["->", "*"] or t[i + 3:i + 5] != [")", "("]:
                    raise Refused("the function of a row is not only called")
                if called == ["this"]:
                    if of != inside:
                        raise Refused("%s is no function of the class whose function calls it" % " ".join(c))
                    del out[-4:]
                elif OBJECTS and given and given(called, of):
                    out[at:] = called + ["->"]  # `cam->Process()`: the pointer has just this class, so no class below it can have a function of that name
                else:
                    raise Refused("%s is called for something of which it is not known that it is a %s" % (" ".join(c), of))
                i += 1  # its bracket
            elif len(c) != 1 or not re.match(r"[A-Za-z_]\w*$", c[0]) or behind != ["("] or out[-1:] and out[-1] in (".", "->", "::", "&", "*"):
                raise Refused("the function of a row is not only called")
            out.append(c[-1])
            i += 3
            continue
        if out[-2:] == ["if", "("] and behind == [")"] and (c == ["nil"] or c[0] == "&"):
            end = statement_end(t, i + 4)
            if t[end:end + 1] == ["else"]:
                raise Refused("an else behind the question for a pointer")
            del out[-2:]
            if c == ["nil"]:
                i = end
            else:
                i += 4
            whole.setdefault(field, True)
            continue
        if out[-1:] == ["*"] and c[0] == "&" and (len(out) < 2 or not re.match(r"[\w)\]]", out[-2])):
            out[-1:] = c[1:]
            whole.setdefault(field, True)
        else:
            handed = out[-1:] and out[-1] in ("=", "(", ",", "return") and behind and behind[0] in (";", ",", ")")
            if not handed and not is_simple(c):
                raise Refused("%s is part of an expression, and %s is no single word" % (field, " ".join(c)))
            whole[field] = bool(handed) and whole.get(field, True)
            out += c
        i += 3
    return out


def loops(new, before, selector, names, tables, seen_before, inside, given=None):
    """([Table], paths, path of everything else, [fields only handed on]) of one loop, or with FUNCTIONS of several and the smaller switch behind them"""
    table, paths, rest, whole = loop_paths(new, before, selector, names, tables, seen_before, inside, given)
    if not FUNCTIONS or names or rest[:1] not in (["for"], ["switch"]):
        return [table], paths, rest, [whole]
    found, wholes = [table], [whole]
    if rest[0] == "for":
        others, more, rest, others_whole = loops(rest, [], selector, names, {k: x for k, x in tables.items() if k != table.name}, seen_before, inside, given)
        found, wholes = found + others, wholes + others_whole
    else:
        asked, more, rest = paths_of(rest, 0)
        if asked != selector:
            raise Refused("the switch behind the loop asks for something else")
    if set(more) & set(paths):
        raise Refused("%s is found twice" % sorted(set(more) & set(paths))[0])
    # loop_paths() lets no row end with a `break;` in front of a loop or a switch, so a row that is found leaves the function
    if not LEAVES and any(p[-1:] != [";"] or "return" not in [s[0] for s in statements(p)] for p in paths.values()):
        raise Refused("a row that is found does not leave the function")
    paths.update(more)
    return found, paths, rest, wholes


def loop_paths(new, before, selector, names, tables, seen_before, inside="", given=None):
    """(Table, {key: path}, path of everything else, {field: only handed on}) of the code with the loop"""
    t = new[len(before):]
    if t[:3] != ["for", "(", "const"]:
        raise Refused("where the switch stood there is no loop over a table")
    close = closing(t, 1)
    head = t[3:close]
    if len(head) != 5 or head[1] != "&" or head[3] != ":" or head[4] not in tables or tables[head[4]].kind != head[0]:
        raise Refused("the loop can't be read: " + " ".join(head))
    table, row = tables[head[4]], head[2]
    end = statement_end(t, 0)
    of_class = inside
    inside, rest = commandtable.without_block(t[close + 1:end]), t[end:]
    if inside[:2] != ["if", "("] or statement_end(inside, 0) != len(inside) or "else" in inside:
        raise Refused("the loop does more than to look for a row")
    asked = inside[2:closing(inside, 1)]
    found = commandtable.without_block(inside[closing(inside, 1) + 1:])
    if found[:1] == ["{"] and closing(found, 0) == len(found) - 1:
        found = opened(found, 0)  # as read_cases() reads the old case
    key = table.fields[0]
    wanted = [["strcmp", "("] + selector + [",", row, ".", key, ")", "==", "0"]] if names else [[row, ".", key, "=="] + selector, selector + ["==", row, ".", key]]
    if asked not in wanted:
        raise Refused("the loop asks for something else: " + " ".join(asked))
    if row in seen_before or row in rest or table.name in rest or table.name in found or key in [found[i + 2] for i in range(len(found) - 2) if found[i:i + 2] == [row, "."]]:
        raise Refused("the row or the table is used in another place")
    last = statements(found)[-1]
    if last == ["break", ";"]:
        found = found[:-2] + rest
        if FUNCTIONS and rest[:1] in (["for"], ["switch"]):
            raise Refused("a row that is found does not leave the function")
    elif last[0] != "return":
        raise Refused("the loop goes on behind the row that was found")
    if any(w in ("break", "continue", "goto") for w in found):
        raise Refused("the loop is left from its middle")
    for f in table.fields[1:]:
        if not any(found[i:i + 3] == [row, ".", f] for i in range(len(found))):
            raise Refused("the field %s is never used" % f)
    paths, whole = collections.OrderedDict(), {}
    for r in table.rows:
        k = " ".join(checked_constant(r[0]))
        if k in paths:
            raise Refused("%s is in the table twice" % k)
        paths[k] = finished(filled(found, row, dict(zip(table.fields, [checked_constant(c) for c in r])), whole, table.calls, of_class, given))
    return table, paths, finished(rest), whole


def index_paths(new, before, selector, tables):
    """The same of the code with choice = ... % N and a table of texts by number"""
    t = new[len(before):]
    if selector[:6] != RANDOM or len(selector) != 7 or not selector[6].isdigit():
        raise Refused("a table by number needs GetRandomNumber() % N")
    if t[:1] != ["int32"] or t[2:3] != ["="] or t[3:3 + len(selector) + 1] != selector + [";"]:
        raise Refused("the number is not chosen as before")
    choice, body = t[1], t[3 + len(selector) + 1:]
    if choice in before or body[:1] != ["switch"]:
        raise Refused("no switch behind the choice of the number")
    asked, kept, otherwise = paths_of(body, 0)
    if asked != [choice] or any(choice in p for p in kept.values()):
        raise Refused("the switch asks for something else")
    at = [i for i in range(len(otherwise)) if otherwise[i] == choice]
    if len(at) != 1 or otherwise[at[0] - 1] != "[" or otherwise[at[0] + 1] != "]" or otherwise[at[0] - 2] not in tables:
        raise Refused("the table is not read once by the number")
    i = at[0]
    table = tables[otherwise[i - 2]]
    if table.fields or otherwise[i - 3] not in ("=", "return") or otherwise[i + 2] != ";" or table.name in otherwise[:i - 2] + otherwise[i + 2:]:
        raise Refused("the text of the table is not only handed on")
    paths = collections.OrderedDict()
    count = int(selector[6])
    for n in range(count):
        if str(n) in kept:
            paths[str(n)] = kept.pop(str(n))
        elif n < len(table.rows):
            text = table.rows[n][0]
            if any(w[0] != '"' for w in text):
                raise Refused("no plain text in row %d" % n)
            paths[str(n)] = finished(otherwise[:i - 2] + text + otherwise[i + 2:])
        else:
            raise Refused("there is no row for %d" % n)
    if kept or len(table.rows) > count - len([1 for n in range(count) if n >= len(table.rows)]):
        raise Refused("a case or a row that no number reaches")
    return table, paths


def without_empty(t):
    """The tokens without a `;` that directly follows another one: such a statement does nothing (`switch (c) { ... };`).
    The two in the head of a loop, `for (;;)`, count, and so does one behind `if (x)`, `else` or a block."""
    out, depth = [], 0
    for w in t:
        depth += (w == "(") - (w == ")")
        if w == ";" and not depth and out[-1:] == [";"]:
            continue
        out.append(w)
    return out


def same_paths(name, old, paths, otherwise):
    if old.names and list(old.paths) != list(paths):
        raise Refused("%s: other names than before, or another order" % name)
    for l in list(old.paths) + [l for l in paths if l not in old.paths]:
        a, b = without_empty(old.paths.get(l, old.otherwise)), without_empty(paths.get(l, otherwise))
        if a != b:
            n = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
            raise Refused("%s: for %s `%s` became `%s`" % (name, l, " ".join(a[max(0, n - 3):n + 6]), " ".join(b[max(0, n - 3):n + 6])))
    if without_empty(old.otherwise) != without_empty(otherwise):
        raise Refused("%s: something else happens for everything else" % name)


def ways(a, b):
    """[(old, new)]: each way through the `if` in which two bodies first differ, written down as one row of statements.

    What runs if the condition holds is what stands in front, the condition, the first branch and all that follows the `if`; in the same way for
    the other branch. So a switch inside a branch is compared like one at the top, and each side has its own rest behind it."""
    if not INSIDE:
        return [(a, b)]
    try:
        x, y = statements(a), statements(b)
    except (Refused, ValueError, IndexError):
        return [(a, b)]
    n = next((i for i, (s, t) in enumerate(zip(x, y)) if s != t), None)
    if n is None or x[n][0] != "if" or y[n][0] != "if":
        return [(a, b)]
    close = closing(x[n], 1)
    head = x[n][2:close]
    if y[n][2:closing(y[n], 1)] != head or any(w in ("=", "{", "[") for w in head):  # nothing declared there
        return [(a, b)]

    def branches(all_of):
        s, before, after = all_of[n], [w for s in all_of[:n] for w in s], [w for s in all_of[n + 1:] for w in s]
        end = statement_end(s, close + 1)
        first, second = commandtable.without_block(s[close + 1:end]), s[end + 1:]
        if second[:1] == ["{"] and closing(second, 0) == len(second) - 1:
            second = commandtable.without_block(second)
        return [before + ["("] + head + [")", ";"] + branch + after for branch in (first, second)]
    out = []
    for one, other in zip(branches(x), branches(y)):
        if finished(one) != finished(other):
            out += ways(one, other)
    return out


def is_asked_again(selector):
    """Is this a field of the thing that a function of the list below gives, for a plain number? `CPad::GetPad(0)->Mode`"""
    return len(selector) == 8 and tuple(selector[:3]) in GIVES and selector[3] == "(" and selector[4].isdigit() and selector[5:7] == [")", "->"] and bool(re.match(r"[A-Za-z_]\w*$", selector[7]))


def pairs(old, new):
    """[Pair] of the changed functions of two texts without any #if; Refused if they do not do the same"""
    functions, rest = commandtable.parts(old, True)
    now, rest_now = commandtable.parts(new, True)
    if list(functions) != list(now):
        raise Refused("other functions than before")
    known = set(rest) | {w for f in functions.values() for w in f}
    shared, bare = take_tables(rest_now, known, False)
    everywhere, _ = take_tables([w for w in rest_now], set(), False) if not shared and rest == rest_now else (shared, None)
    if bare != rest:
        raise Refused("something else in the file has changed")
    out, used = [], set()
    for name in functions:
        a, b = functions[name], now[name]
        if a == b:
            continue
        start = a.index("{")
        if a[:start] != b[:b.index("{")]:
            raise Refused("%s has another head" % name)
        body, new_body = commandtable.body_of(a), commandtable.body_of(b)
        while INSIDE and body[-3:-1] == ["#", "undef"] and body[-3:] == new_body[-3:]:  # no statement, and behind all of them on both sides
            body, new_body = body[:-3], new_body[:-3]
        own, new_body = take_tables(new_body, set(rest) | set(a), True)
        # a member could mean other names than the file does: with FUNCTIONS the compiler compares them, see questions()
        tables = dict(own) if "::" in name and not FUNCTIONS else dict(everywhere, **own)
        used_here, all_ways = [], ways(body, new_body)
        if not all_ways:
            raise Refused("something else in the function has changed")
        for body, new_body in all_ways:
            was = read_old(body, new_body)
            plain = was.selector[:-2] if FUNCTIONS and was.selector[-2:] == ["(", ")"] and was.selector[-3] in PURE else was.selector
            if not is_asked_again(was.selector) and any(not re.match(r"\w+$|->$|\.$|::$", w) for w in plain) and was.selector[:6] != RANDOM:
                raise Refused("the input is no plain name")
            if new_body[:len(was.before)] != was.before:
                raise Refused("something else in the function has changed")
            if new_body[len(was.before):][:1] == ["for"]:
                smaller = "switch" in new_body[len(was.before):]
                these, paths, otherwise, wholes = loops(new_body, was.before, was.selector, was.names, tables, set(a), name.rpartition("::")[0], lambda x, of: points_to(a[:start], was.before, x, of))
                same_paths(name, was, paths, otherwise)
            else:
                table, paths = index_paths(new_body, was.before, was.selector, tables)
                these, wholes, smaller = [table], [{}], False
                if len(was.paths) != len(paths):
                    raise Refused("a number that had no case has one now")
                same_paths(name, was, paths, was.otherwise)
            hidden = hidden_words([c for table in these for r in table.rows for c in r], a[:start] + was.before, name.rpartition("::")[0])
            if hidden:
                raise Refused("%s: the name %s means something else in the function" % (name, sorted(hidden)[0]))
            used_here += [table.name for table in these]
            out += [Pair(name, table, " ".join(was.selector), was.names, whole, len(these) > 1 or smaller) for table, whole in zip(these, wholes)]
        if [x for x in own if x not in used_here]:
            raise Refused("a new table that nothing uses")
        used.update(used_here)
    if not out:
        raise Refused("no function has changed")
    if [x for x in shared if x not in used]:
        raise Refused("a new table that nothing uses")
    return out


def check_texts(old, new):
    """(the names of the changed functions, [MARK] if it needs FUNCTIONS); Refused if they do not do the same for each way to choose the #if lines"""
    found = commandtable.conditions(old)
    if set(found) != set(commandtable.conditions(new)):
        raise Refused("other #if conditions than before")
    if len(found) > commandtable.MOST:
        raise Refused("more than %d different #if conditions" % commandtable.MOST)
    lines = [[re.sub(r"\s+", " ", l.strip()) for l in t.split("\n") if re.match(r"\s*#\s*(define|undef|pragma|include)\b", l)] for t in (old, new)]
    if lines[0] != lines[1]:
        raise Refused("another #include, #define or #pragma")
    names, marks, ways = [], [], 0
    for values in itertools.product((False, True), repeat=len(found)):
        truth = dict(zip(found, values))
        a, b = commandtable.chosen(old, truth), commandtable.chosen(new, truth)
        if split(cppscan.blank(a, True)) == split(cppscan.blank(b, True)):
            continue
        ways += 1
        for p in pairs(a, b):
            if p.name not in names:
                names.append(p.name)
            if (p.table.calls or p.several) and MARK not in marks:
                marks.append(MARK)
    if not ways:
        raise Refused("nothing has changed")
    return names, marks


# ---------------------------------------------------------------------------
# the compiler

ASKED = r"""
template<typename A, typename B> struct RowSame { enum { yes = 0 }; };
template<typename A> struct RowSame<A, A> { enum { yes = 1 }; };
template<typename T> struct RowBare { typedef T type; };
template<typename T> struct RowBare<T&> { typedef typename RowBare<T>::type type; };
template<typename T> struct RowBare<const T> { typedef typename RowBare<T>::type type; };
template<typename T> struct RowPointer { typedef T type; };
template<typename T, unsigned long long n> struct RowPointer<T[n]> { typedef T *type; };
template<typename T> struct RowWhole { enum { yes = __is_enum(T) }; };
""" + "".join("template<> struct RowWhole<%s> { enum { yes = 1 }; };\n" % t for t in ("bool", "char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned int", "long", "unsigned long", "long long", "unsigned long long"))


def questions(p):
    """The lines that the compiler has to accept in front of the loop"""
    if not p.table.fields:
        return "static constexpr const char *rowTable[] = { %s };" % ", ".join(" ".join(r[0]) for r in p.table.rows)
    out = ["static constexpr %s rowTable[] = { %s };" % (p.table.kind, ", ".join("{ %s }" % ", ".join(" ".join(c) for c in r) for r in p.table.rows))]
    bare = "typename RowBare<%s>::type".replace("typename ", "")
    for i, f in enumerate(p.table.fields):
        kind = bare % ("decltype(%s::%s)" % (p.table.kind, f))
        if i == 0 and p.names or p.table.types[f] == "const char *":
            if p.table.types[f] != "const char *" or any(w[0] != '"' for r in p.table.rows for w in r[i]):
                raise Refused("the field %s does not hold plain texts" % f)
            continue
        if i == 0:
            out.append("static_assert(RowSame<%s, %s>::yes, \"ROWS the input is compared in another type\");" % (kind, bare % ("decltype((%s))" % p.selector)))
        for c in sorted({" ".join(r[i]) for r in p.table.rows}):
            if f in p.table.calls:  # a function with a second form of its name has no decltype
                out.append("static_assert(RowSame<%s, decltype(%s)>::yes, \"ROWS %s is another kind of function than %s\");" % (kind, c if c[0] == "&" else "&" + c, f, c.replace("& ", "")))
                continue
            if c == "nil" and "*" in p.table.types[f]:
                continue
            own = bare % ("decltype((%s))" % c)
            if i == 0 or p.constants.get(f):
                # handed on only: a whole number may pass through another whole type that can hold it
                out.append("static_assert(RowSame<%s, RowPointer<%s>::type>::yes || RowWhole<%s>::yes && RowWhole<%s>::yes, \"ROWS %s has another type than %s\");" % (kind, own, kind, own, f, c.replace('"', "")))
                if "*" not in p.table.types[f] and not re.search(r"\.|\d+[eE]", c):
                    out.append("static_assert((long long)(%s)(%s) == (long long)(%s) && ((%s)(%s) < (%s)1) == ((%s) < 1), \"ROWS %s can not hold %s\");" % (kind, c, c, kind, c, kind, c, f, c))
            else:
                out.append("static_assert(RowSame<%s, %s>::yes, \"ROWS %s has another type than %s\");" % (kind, own, f, c.replace('"', "")))
    if "::" in p.name and not p.table.local:  # the names have to mean the same inside the function as at the table
        out += ["static_assert(%s[%d].%s == rowTable[%d].%s, \"ROWS row %d means something else in the function\");" % (p.table.name, n, f, n, f, n + 1) for n in range(len(p.table.rows))
                for f in p.table.fields if p.table.types[f] != "const char *"]
    return " ".join(out)


def refused(cc, root, rel, text, folder):
    """[why the compiler does not take this text, which has the questions of ASKED in it]"""
    path = os.path.join(folder, "rows.cpp")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(ASKED + text)
    run = subprocess.run('"%s" /nologo /c /w %s /I"%s" /Fo"%s.obj" /Tp"%s"' % (cc.exe, cc.options(rel, True), os.path.join(root, *rel.split("/")[:-1]), path, path),
                         cwd=os.path.join(root, "build"), env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x4000)
    said = run.stdout.decode("mbcs", "replace")
    if not run.returncode:
        return []
    own = re.findall(r"ROWS ([^'\"\r\n]*)", said)
    return own[:3] or ["the compiler refuses the table as constants: " + " ".join(re.findall(r"error [^\r\n]*", said)[:2])]


def played(rel, old, new, root, cc=None):
    """[problems] that the compiler of the played build finds in the tables"""
    import identical
    cc = cc or identical.Compiler()
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    folder = tempfile.mkdtemp(prefix="rowtable-")
    try:
        truth = constants.defined(old, cc, root, rel, folder)
        a, b = commandtable.chosen(old, truth), commandtable.chosen(new, truth)
        if split(cppscan.blank(a, True)) == split(cppscan.blank(b, True)):
            raise constants.NotBuilt("the played build does not have this function")
        text = b
        for p in pairs(a, b):
            start, blank = constants.place(text, p.name)
            if p.table.fields:
                m = re.compile(r"\bfor\s*\(\s*const\s+%s\s*&\s*\w+\s*:\s*%s\s*\)" % (p.table.kind, p.table.name)).search(blank, start)
            else:
                m = re.compile(r"\bint32\s+\w+\s*=\s*CGeneral").search(blank, start)
            text = text[:m.start()] + "{ %s } " % questions(p) + text[m.start():]
            if "::" in p.name and not p.table.local:
                text = re.sub(r"\bstatic\s+const(\s+%s\s+%s\s*\[)" % (p.table.kind, p.table.name), r"static constexpr\1", text, 1)
        return refused(cc, root, rel, text, folder)
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def only_default(both):
    """[problem] for a switch that the step leaves with nothing but its default: the compiler warns of it, and it says less than the statement alone.
    Asked of a new step only, not of one that is there already."""
    lone = lambda t: [m.start() for m in re.finditer(r"\bswitch\s*\([^{};]*\)\s*\{\s*default\s*:", cppscan.blank(t or "", True))  # noqa: E731
                      if "case" not in split(cppscan.blank(t, True)[m.end() - 1:])[:closing(["{"] + split(cppscan.blank(t, True)[m.end():]), 0)]]
    return ["%s: a switch has only its default left: write that statement down without the switch" % f for f, (a, b) in sorted(both.items()) if len(lone(b)) > len(lone(a))]


def check(both, root=None, cc=None):
    """[(file, problem or "", what was proven)] of a step, {file: (before, after)}. Without `root` only the texts."""
    out = []
    for f, (a, b) in sorted(both.items()):
        a, b = (a or "").replace("\r\n", "\n"), (b or "").replace("\r\n", "\n")
        if a == b:
            continue
        try:
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only .cpp files that were there may change")
            if GOTOS and gotocase.JUMP.search(a):
                a = gotocase.written_out(a, b)
            names, marks = check_texts(a, b)
            said = "%s%s: each row gives the statements of the old case, word for word" % ("".join(m + ", " for m in marks), ", ".join(names))
            problems = []
            if root:
                try:
                    problems = played(f, a, b, root, cc)
                    said += "; the compiler takes the table as constants of the same types"
                except constants.NotBuilt:
                    said += " (only the texts were compared, as the played build leaves it out)"
            else:
                said += " (only the texts were compared)"
            out.append((f, "; ".join(problems), said))
        except (Refused, ValueError, IndexError, StopIteration, KeyError, AttributeError, RuntimeError) as e:
            out.append((f, str(e) if isinstance(e, (Refused, RuntimeError)) else "can't be read: %r" % e, ""))
    return out


def main():
    args = [a for a in sys.argv[1:] if a != "--text"]
    tip = args[0] if args else None
    base = tip + "^" if tip else "HEAD"
    root = None
    if "--text" not in sys.argv:
        import identical
        root = identical.snapshot(tip) if tip else machine.REPO
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip) if f.startswith("src/")}, root)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if not found or any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
