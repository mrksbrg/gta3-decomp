#!/usr/bin/env python
"""Recipe A without a run: does every argument still end up in the parameter that it had?

    python tools/refactoring/argmap.py COMMIT...

A step of Recipe A packs arguments into a struct. Two that change places compile as well as before, and no game shows it
where none gets there. So this file asks the text, in every changed file, also between the #ifs of other platforms:

  * the function's body says which field stands for which old parameter: with `pos.x` written where `x` stood, it is word for
    word the old body. A parameter that the body never uses is found by its name
  * each field has exactly the type of its parameter, and the struct only stores (packed.py)
  * each call, with its values written out in the order of the old parameters, is word for word the old call. A struct that a
    function got as a parameter may be handed on as a whole; one that stood there before, if nothing can change it (ownrefs.py)
  * everything else in the file is word for word as before, but for the new struct. The struct may also stand there already, and
    move up if it stays the same
  * a `static` function of the file that took a struct made of the parameters may get the new one as a whole
  * of several functions of one name, only one may change, and the number of arguments has to tell them apart
  * a macro of the file that only stands for a list of arguments, `#define ARGS a, b`, is written out where it stands
  * an #if between the arguments of a call is taken apart: all of this holds for each way to choose its lines
  * a parameter with a default value may go into the struct if every call wrote it already
  * no call is left that is written the old way, in no file of src/
  * the arguments that call something stand in the order they had, and no two of them set or read the same (callorder.py)

What it can't follow is refused. Parameters of one type beside each other are listed if the body never reads one of them:
a person reads those once more.
"""

import collections
import itertools
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import callorder  # noqa: E402
import callerslocal  # noqa: E402
import heldcopy  # noqa: E402
import ownrefs  # noqa: E402
import commandtable  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import packed  # noqa: E402
import ownstruct  # noqa: E402
import pointed  # noqa: E402
import splits  # noqa: E402

KNOWN = {"CVector2D": ([("float", "x"), ("float", "y")], [0, 1]), "CRGBA": ([("uint8", "r"), ("uint8", "g"), ("uint8", "b"), ("uint8", "a")], [0, 1, 2, 3])}
OPEN, CLOSE = ("(", "[", "{"), (")", "]", "}")
CHANGES = re.compile(r"\+\+|--|(?:[-+*/%&|^]|<<|>>)?=")
Changed = collections.namedtuple("Changed", "name short owner alone old new leaves optional foreign", defaults=(0, {}))  # old: [(type, name)]; new: [(type, name, struct or "")]
# optional: how many of the last parameters have a default value; foreign: {global object of another class that has a function of this name: its parameters}
# leaves: [(type, (name,) or (name, field))] in the order in which a call writes them


class Refused(Exception):
    pass


def words(text):
    """[(word, line)]: an #if or #define with all its lines is one word"""
    out, rows, n = [], cppscan.blank(text.replace("\r\n", "\n"), True).split("\n"), 0
    while n < len(rows):
        if rows[n].lstrip().startswith("#"):
            first, whole = n, rows[n]
            while rows[n].endswith("\\") and n + 1 < len(rows):
                n += 1
                whole += " " + rows[n]
            out.append((" ".join(whole.split()), first + 1))
        else:
            out += [(m.group(0), n + 1) for m in cppscan.TOKEN_RE.finditer(rows[n])]
        n += 1
    return out


def closing(t, i):
    depth = 0
    for k in range(i, len(t)):
        depth += (t[k] in OPEN) - (t[k] in CLOSE)
        if not depth:
            return k
    raise Refused("a bracket stays open")


def pieces(t):
    """The words between the commas outside all brackets"""
    out, depth = [[]], 0
    for x in t:
        depth += (x in OPEN) - (x in CLOSE)
        if x == "," and not depth:
            out.append([])
        else:
            out[-1].append(x)
    return [] if out == [[]] else out


def parameter(t):
    """(type, name) of the words of one parameter"""
    if "=" in t:
        raise Refused("a parameter has a default value")
    if t and t[-1] == "]" or "(" in t:
        raise Refused("a parameter is an array or a function")
    named = len(t) > 1 and re.match(r"[A-Za-z_]\w*$", t[-1]) and t[-1] not in ("int", "float", "char", "bool", "double", "long", "short", "unsigned") and \
        not (len(t) == 2 and t[0] in ("const", "struct", "unsigned"))
    return (" ".join(t[:-1]), t[-1]) if named else (" ".join(t), "")


ONE_TYPE = {"int32": ["int"], "uint32": ["unsigned", "int"], "bool8": ["uint8"]}  # as common.h has them


def like(kind):
    return [y for x in kind.split() for y in ONE_TYPE.get(x, [x])]


def declaration(t, i, own, name):
    """(its end, [words of each default value]) if the words at i declare the function with these parameters [(type, name)].
    Types and default values count. The names may be missing, but one that the definition has, too, has to stand at its place."""
    end = closing(t, i + 1)
    if t[end + 1:end + 2] == ["{"]:
        return None
    given = pieces(t[i + 2:end])
    try:
        found = [parameter(p[:p.index("=")] if "=" in p else p) for p in given]
    except Refused:
        return None
    if [like(k) for k, _ in found] != [like(p[0]) for p in own]:
        return None
    names = [p[1] for p in own]
    for n, (_, x) in enumerate(found):
        if x in names and names[n] != x:
            raise Refused("the declaration of %s has %s at another place than the definition" % (name, x))
    return end, [p[p.index("=") + 1:] if "=" in p else [] for p in given]


def declared(t, i, c, values):
    """The words of a declaration with the old types, and these default values"""
    return [t[i], "("] + [x for (k, _), v in zip(c.old, values) for x in k.split() + (["="] + v if v else []) + [","]] + [")"]


def heads(text):
    """{function: [(type, name)]}; a name that stands twice gets None"""
    out = {}
    for g in splits.functions(text.replace("\r\n", "\n")):
        t = [w for w, _ in words(g.text)]
        try:
            i = t.index("(")
            p = [parameter(x) for x in pieces(t[i + 1:closing(t, i)]) if x != ["void"]]
        except (Refused, ValueError):
            p = "?"
        out[g.name] = None if g.name in out else (p, bool(re.match(r"\s*(?:inline\s+)?static\b", g.text)))
    return out


def structs(text, before):
    """{name: (fields, order)} of the plain structs that are new, and the text without them"""
    found, seen = {}, cppscan.blank(text)
    for m in reversed(list(re.finditer(r"(?m)^struct\s+(\w+)\s*\{", seen))):
        if re.search(r"\b%s\b" % m.group(1), before):
            continue
        end = packed.fields.closing(seen, m.end() - 1) + 1
        tail = re.match(r"\s*;", seen[end:])
        it = packed.struct(text, m) if tail else None
        if not it:
            raise Refused("the new struct %s does more than to store" % m.group(1))
        found[m.group(1)] = it[0], it[1] if it[1] is not None else list(range(len(it[0])))
        text = text[:m.start()] + re.sub(r"[^\n]", " ", text[m.start():end + tail.end()]) + text[end + tail.end():]
        seen = cppscan.blank(text)
    return found, text


MOST_WAYS = 5  # different #ifs between arguments
PLAIN = set("class struct union enum public private protected const static inline extern virtual void bool char short int long float double "
            "unsigned signed int8 uint8 int16 uint16 int32 uint32 bool8 bool16 bool32 nil true false typedef operator".split())


def brought(text):
    """The names that a header brings into a file: its macros, all it declares outside braces, and what its enums hold."""
    text = text.replace("\r\n", "\n")
    if re.search(r"(?m)^[ \t]*#[ \t]*(?:include|pragma|undef)\b", text):
        raise Refused("the header that defines the struct includes others, or has a #pragma or #undef")
    out = set(re.findall(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)", text))
    depth, enum = 0, []
    flat = re.sub(r"(?m)^[ \t]*#(?:.*\\\n)*.*$", "", cppscan.blank(text))
    only_named = set(re.findall(r"(?m)^(?:class|struct)\s+(\w+)\s*;", flat))
    flat = re.sub(r"(?m)^(?:class|struct)\s+\w+\s*;", "", flat)
    if re.search(r"(?m)^(?:static|const|namespace|template|using)\b", flat):
        raise Refused("the header that defines the struct has more than types and declarations")
    head = ""
    for w in re.findall(r"\w+|[{};]", flat):
        if w == "{":
            enum.append(bool(re.search(r"\benum\b[^{};]*$", head)))
            depth += 1
        elif w == "}":
            depth -= 1
            enum.pop()
        elif w != ";" and not w[0].isdigit() and (depth == 0 or enum[-1]):
            out.add(w)
        head = "" if w in "{};" else head + " " + w
    return out - PLAIN - only_named


def without_include(f, was, now, asked, headers):
    """The new text without the one #include that brings in a struct of this step. It is the last one of the file's head,
    under no #if, and no name that the header brings stands in the old file: then nothing there can get another meaning."""
    lines, old = now.split("\n"), was.split("\n")
    new = [i for i, l in enumerate(lines) if re.match(r'#include "[\w.]+"\s*$', l) and l not in old]
    if not f.endswith(".cpp") or not new:
        return now
    name = re.search(r'"(.*)"', lines[new[0]]).group(1)
    texts = [t for h, t in headers.items() if h.rpartition("/")[2] == name]
    if len(new) > 1 or len(texts) != 1 or not any(re.search(r"(?m)^struct\s+%s\s*\{" % n, texts[0].replace("\r\n", "\n")) for n in asked):
        raise Refused("%s: only the header that defines a struct of this step may be included" % f)
    if any(re.match(r"\s*#\s*include\b", l) for l in lines[new[0] + 1:]) or sum(bool(re.match(r"\s*#\s*if", l)) - bool(re.match(r"\s*#\s*endif", l)) for l in lines[:new[0]]):
        raise Refused("%s: the new #include has to be the last one, and under no #if" % f)
    both = brought(texts[0]) & set(re.findall(r"\w+", was))
    if both:
        raise Refused("%s: the included header brings names that stand here already: %s" % (f, ", ".join(sorted(both)[:5])))
    return "\n".join(lines[:new[0]] + lines[new[0] + 1:])


def without_struct_include(f, was, now, step, headers):
    """The new text without the #include that a caller in another file needs to make the struct, for replayed.py. `step`: {file: (old, new)},
    `headers`: a function that gives {header: text}. A step within one file needs none, and what without_include() refuses stays."""
    lines = was.split("\n")
    if not f.endswith(".cpp") or not any(h.endswith(".h") for h in step) or not any(re.match(r'#include "', l) and l not in lines for l in now.split("\n")):
        return now
    taken = lambda side: {n for t in step.values() for n in re.findall(r"\bconst\s+(\w+)\s*&", t[side] or "")}  # noqa: E731
    declared = {n for h, t in step.items() if h.endswith(".h") for n in re.findall(r"\bconst\s+(\w+)\s*&", t[1] or "") if len(re.findall(r"\b%s\s*&" % n, t[1])) > len(re.findall(r"\b%s\s*&" % n, t[0] or ""))}
    try:
        return without_include(f, was, now, taken(1) & declared, headers())
    except Refused:
        return now


def struct_of(kind, known):
    m = re.fullmatch(r"(?:const )?(\w+)(?: &)?", kind)
    if not m or m.group(1) not in known:
        return ""
    if "&" in kind and not kind.startswith("const "):
        raise Refused("%s is handed over by a reference that is not const" % m.group(1))
    return m.group(1)


APART = "_with_%d"  # how one_name_each() calls a function that shares its name


def arguments_at(seen, i):
    """The arguments between the brackets that open at or after i, or None if there are none"""
    m = re.compile(r"\s*\(").match(seen, i)
    if not m:
        return None
    depth = 0
    for k in range(m.end() - 1, len(seen)):
        depth += (seen[k] in OPEN) - (seen[k] in CLOSE)
        if not depth:
            return [x for x in pieces([w.group(0) for w in cppscan.TOKEN_RE.finditer(seen[m.end():k])]) if x != ["void"]]
    raise Refused("a bracket stays open")


def one_name_each(old, new, others):
    """The three with a name of its own for each function that shares its name with the one that changes, and stays as it is itself.
    The number of arguments says which one a call means, so the new number may be that of no other."""
    twins = {}
    for f in new:
        mine = [[(g.name, g.text) for g in splits.functions(t[f].replace("\r\n", "\n"))] for t in (old, new)]
        for name in {n for n, _ in mine[1] if sum(n == x for x, _ in mine[1]) > 1}:
            sets = [sorted(arguments_at(cppscan.blank(x), cppscan.blank(x).index("(")) for n, x in side if n == name) for side in mine]
            if sets[0] == sets[1]:
                continue
            sides = []
            for side in mine:
                own = [arguments_at(cppscan.blank(x), cppscan.blank(x).index("(")) for n, x in side if n == name]
                sides.append({len(a): a for a in own})
                if len(sides[-1]) != len(own):
                    raise Refused("%s: several functions %s have the same number of parameters" % (f, name))
            stay = [n for n in sides[0] if sides[1].get(n) == sides[0][n]]
            if len(stay) == len(sides[0]) == len(sides[1]):
                continue
            if len(stay) != len(sides[0]) - 1 or len(sides[0]) != len(sides[1]):
                raise Refused("%s: of the functions %s more than one changes" % (f, name))
            short = name.split("::")[-1]
            if short in twins:
                raise Refused("two functions of one name change")
            twins[short] = set(stay)
    for short, stay in twins.items():
        def renamed(text):
            if not re.search(r"\b%s\b" % short, text):
                return text
            seen, out, last = cppscan.blank(text), [], 0
            if len(seen) != len(text):
                raise Refused("%s cannot be told apart in a file" % short)
            for m in re.finditer(r"\b%s\b" % short, seen):
                given = arguments_at(seen, m.end())
                if given is None or re.match(r"\s*#", seen[seen.rfind("\n", 0, m.start()) + 1:]):
                    raise Refused("%s stands in a macro, or is used without a call, and there are several of that name" % short)
                if any("=" in x for x in given):
                    raise Refused("there are several functions %s, and one has a default value" % short)
                if len(given) in stay:
                    out += [text[last:m.end()], APART % len(given)]
                    last = m.end()
            return "".join(out) + text[last:]
        old, new, others = [{f: renamed(t.replace("\r\n", "\n")) for f, t in x.items()} for x in (old, new, others)]
    return old, new, others


PLAIN_DEFAULT = re.compile(r"-?(?:\d[\w.]*|nil|NULL|true|false)$")


def own_defaults(text, short):
    """(where the brackets of the head open, [(words of the type and name, default)], start and end of each ` = default`) of the function that a text
    defines once, outside a class, with default values that are plain numbers. None if it has no default value."""
    seen = cppscan.blank(text)
    found = [m for m in re.finditer(r"(?m)^(?:[\w*&]+[ \t]+)*[*&]*%s\s*\(" % re.escape(short), seen) if re.match(r"[^;{}]*\)\s*\{", seen[m.end():])]
    if len(found) != 1:
        return None
    first = found[0].end()
    last = packed.fields.closing(seen, first - 1)
    out, cuts = [], []
    for a, b in packed.fields.arguments(seen, first, last):
        m = re.search(r"\s*=\s*(.*?)\s*$", seen[a:b], re.S)
        if m and not PLAIN_DEFAULT.match(m.group(1)):
            return None
        cuts += [(a + m.start(), b)] if m else []
        out.append((seen[a:a + m.start() if m else b].split(), m.group(1) if m else ""))
    return (first, out, cuts) if cuts else None


def without_defaults(old, new, others):
    """Both texts with the default values of a function's own head written into the calls that leave them out. Only a function outside a
    class that one file defines and no other names, and only if the same last parameters have the same default values before and after."""
    old, new = dict(old), dict(new)
    for f in new:
        a, b = heads(old[f]), heads(new[f])
        for name in [n for n in b if n in a and "::" not in n and b[n] and a[n] and (a[n] != b[n] or "?" in (a[n][0], b[n][0]))]:
            both = [own_defaults(t[f].replace("\r\n", "\n"), name) for t in (old, new)]
            word = re.compile(r"\b%s\b" % re.escape(name))
            if not all(both) or any(word.search(t) for t in others.values()) or any(word.search(t) for x in (old, new) for g, t in x.items() if g != f):
                continue
            tails = []
            for _, own, _ in both:
                n = next((i for i, (_, v) in enumerate(own) if v), len(own))
                if not all(v for _, v in own[n:]):
                    raise Refused("%s has a parameter without a default value behind one that has it" % name)
                tails.append(own[n:])
            if tails[0] != tails[1]:
                raise Refused("the default values of %s are not the same as before" % name)
            for t, (first, own, cuts) in zip((old, new), both):
                t[f] = calls_in_full(t[f].replace("\r\n", "\n"), word, first, own, cuts)
    return old, new


def calls_in_full(text, word, first, own, cuts):
    """The text with every argument at each call, and without the default values in the head"""
    seen, changes = cppscan.blank(text), [(a, b, "") for a, b in cuts]
    least = len([1 for _, v in own if not v])
    for m in word.finditer(seen):
        at = re.compile(r"\s*\(").match(seen, m.end())
        if not at:
            raise Refused("%s is used without a call" % m.group(0))
        if at.end() == first:
            continue
        last = packed.fields.closing(seen, at.end() - 1)
        n = len(packed.fields.arguments(seen, at.end(), last))
        if "#" in seen[at.end():last] or not least <= n <= len(own):
            raise Refused("a call of %s, which has default values, cannot be read" % m.group(0))
        changes.append((last, last, "".join(", " + v for _, v in own[n:])))
    if len({a for a, _, _ in changes}) != len(changes):
        raise Refused("two calls end at one place")
    for a, b, new in sorted(changes, reverse=True):
        text = text[:a] + new + text[b:]
    return text


def without_moved(was, now, names):
    """Both texts without the structs of these names that stand in both, word for word, at another place. They stand under no #if, and
    all lines with a # are on the same side of them as before."""
    for n in sorted(names):
        found = []
        for text in (was, now):
            seen = cppscan.blank(text)
            ms = list(re.finditer(r"(?m)^struct\s+%s\s*\{" % n, seen))
            end = packed.fields.closing(seen, ms[0].end() - 1) + 1 if len(ms) == 1 else 0
            tail = re.match(r"\s*;", seen[end:]) if end else None
            if not tail:
                break
            end += tail.end()
            found.append((ms[0].start(), end, [w for w, _ in words(text[ms[0].start():end])], re.findall(r"(?m)^[ \t]*#.*$", seen[:ms[0].start()])))
        if len(found) < 2 or found[0][2] != found[1][2] or found[0][3] != found[1][3]:
            continue
        if sum(bool(re.match(r"\s*#\s*if", l)) - bool(re.match(r"\s*#\s*endif", l)) for l in found[0][3]):
            continue
        was, now = [t[:a] + re.sub(r"[^\n]", " ", t[a:b]) + t[b:] for t, (a, b, _, _) in zip((was, now), found)]
    return was, now


def takers_of(was, now, known):
    """{function: [struct or ""] of its parameters} for the `static` functions that the step leaves alone and that take a struct as const &"""
    a, b = heads(was), heads(now)
    out = {}
    for n, it in a.items():
        if it and it == b.get(n) and it[0] != "?" and it[1] and "::" not in n:
            kinds = [struct_of(k, known) if k.startswith("const ") and k.endswith("&") else "" for k, _ in it[0]]
            if any(kinds):
                out[n] = kinds
    return out


def taken_in_full(t, c, known, takers):
    """A new body with each struct that c hands on as a whole to one of `takers` written as { its fields }, as the old body made it"""
    out, i, mine = [], 0, {n: s for _, n, s in c.new if s}
    while i < len(t):
        out.append(t[i])
        if t[i] in takers and t[i + 1:i + 2] == ["("] and t[i - 1:i] not in (["."], ["->"], ["::"]):
            end = closing(t, i + 1)
            given = pieces(t[i + 2:end])
            for n, v in enumerate(given):
                s = mine.get(v[0]) if len(v) == 1 else None
                plain = s and known[s][1] == list(range(len(known[s][0]))) and s not in KNOWN
                whole = plain and len(given) == len(takers[t[i]]) and takers[t[i]][n] == s
                given[n] = ["{"] + [x for k, (_, name) in enumerate(known[s][0]) for x in ([","] if k else []) + [v[0], ".", name]] + ["}"] if whole \
                    else taken_in_full(v, c, known, takers)
            out += ["("] + [x for n, v in enumerate(given) for x in ([","] if n else []) + v] + [")"]
            i = end
        i += 1
    return out


def with_places(parameters):
    """The parameters, one without a name called `?1`, `?2`, ... by its place among those: no body can read it, but its calls still give a value"""
    out = []
    for t, n in parameters:
        out.append((t, n or "?%d" % (1 + sum(x[0] == "?" for _, x in out))))
    return out


def changed_functions(old, new, known):
    """[Changed] for the functions whose parameters a step packs. `old`, `new`: {file: text}"""
    out = []
    for f in new:
        a, b = heads(old[f]), heads(new[f])
        for name in b:
            if name not in a or a[name] == b[name]:
                continue
            if a[name] is None or b[name] is None or "?" in (a[name][0], b[name][0]):
                raise Refused("%s: the parameters of %s cannot be read, or there are several of that name" % (f, name))
            (was, alone), (now, _) = a[name], b[name]
            if was == now:
                continue
            was, now = with_places(was), with_places(now)
            kinds = [struct_of(t, known) if (t, n) not in was else "" for t, n in now]
            if not any(kinds):
                raise Refused("%s: %s has other parameters, but no arguments packed into a struct" % (f, name))
            leaves = [leaf for (t, n), s in zip(now, kinds) for leaf in ([(known[s][0][i][0], (n, known[s][0][i][1])) for i in known[s][1]] if s else [(t, (n,))])]
            plain = lambda k: like(heldcopy.value_type(k) or k)  # map_of() compares each one exactly  # noqa: E731
            if sorted(plain(k) for k, _ in leaves) != sorted(plain(k) for k, _ in was):
                raise Refused("%s: with the struct written out, %s has not exactly the types that it had" % (f, name))
            owner, _, short = name.rpartition("::")
            out.append(Changed(name, short, owner, alone and not owner, was, [(t, n, s) for (t, n), s in zip(now, kinds)], leaves))
    shorts = [c.short for c in out]
    if len(set(shorts)) != len(shorts):
        raise Refused("two functions of one name change")
    return out


def written_out(arg, struct, known, around):
    """The values of one argument: those that a struct is made of here, [("field", variable, name)] for one that is handed on"""
    if not struct:
        return [arg]
    own, order = known[struct]
    if len(arg) == 1 and around and any(n == arg[0] and s == struct for _, n, s in around.new):
        return [[arg[0], ".", own[i][1]] for i in order]
    made = arg[1:] if arg[:1] == [struct] else arg
    if not made or made[0] not in ("(", "{") or closing(made, 0) != len(made) - 1 or made[0] == "(" and arg[:1] != [struct]:
        raise Refused("`%s` is no %s that is made in the call" % (" ".join(arg), struct))
    values = pieces(made[1:-1])
    if len(values) != len(own):
        raise Refused("`%s` does not give every field" % " ".join(arg))
    return values


PLAIN_NUMBERS = {"float", "double", "bool", "char", "short", "int", "int8", "int16", "uint8", "uint16", "unsigned int"}  # after like()


def is_one_value(t):
    """`x`, `-x`, `a.b->c[i]`, `F(a)(b)`: words that a cast in front of them takes as a whole"""
    t = t[1:] if t[:1] == ["-"] else t
    if not t or not re.match(r"[A-Za-z_0-9.]", t[0]) or t[0] in (".", "sizeof"):
        return False
    i = 1
    while i < len(t):
        if t[i] in (".", "->", "::") and i + 1 < len(t) and re.match(r"[A-Za-z_]\w*$", t[i + 1]):
            i += 2
        elif t[i] in ("(", "["):
            i = closing(t, i) + 1
        else:
            return False
    return True


def without_brackets(t):
    while len(t) > 2 and t[0] == "(" and closing(t, 0) == len(t) - 1 and len(pieces(t[1:-1])) == 1:
        t = t[1:-1]
    return t


def without_cast(v, kind):
    """An argument that goes into a field of the type `kind`, without a cast to just this type. Braces do not turn a wider number
    into a narrower one by themselves, as a call does, so the cast has to be written there. It does what the call did. By the
    owner's decision of 30 December 2026. Only for plain numbers, and only if the cast takes the whole argument."""
    v = without_brackets(v)
    if " ".join(like(kind)) in PLAIN_NUMBERS and v[:1] == ["("]:
        end = closing(v, 0)
        rest = v[end + 1:]
        if like(" ".join(v[1:end])) == like(kind) and (is_one_value(rest) or without_brackets(rest) != rest):
            return without_brackets(rest)
    return v


def is_foreign(t, i, c):
    if i > 4 and t[i - 2:i] == ["]", "."] and t[i - 4] == "[":  # `aClocks[0].F(...)`
        return t[i - 5] + "[]" in c.foreign and t[i - 6:i - 5] not in (["."], ["->"], ["::"])
    return i > 1 and t[i - 1] == "." and t[i - 2] in c.foreign and t[i - 3:i - 2] not in (["."], ["->"], ["::"])


def foreign(c, texts, effects):
    """{object: parameters} for the calls `object.F(...)` that certainly mean a function F of another class: every header says
    of the object that it is a global one of that class, the class has an F of its own, and no file with such a call declares
    something else of the object's name."""
    out, call = {}, r"(?<![\w.>:)\]])(\w+)\s*\.\s*%s\s*\(" % c.short
    seen = {f: cppscan.blank(t) for f, t in texts.items() if re.search(r"\b%s\b" % c.short, t)}
    for x in {m.group(1) for t in seen.values() for m in re.finditer(call, t)} if c.owner else ():
        said = r"\bextern\s+(\w+)\s+%s\s*;" % x
        types = {m.group(1) for t in texts.values() if x in t for m in re.finditer(said, cppscan.blank(t))}
        kind = types.pop() if len(types) == 1 else ""
        there = [b for b in effects.bodies.get(c.short, []) if b.owner == kind]
        again = r"\b(?!(?:return|else|case|goto)\b)\w[\w:<>]*[\s*&]+%s\s*[;=,)({\[]" % x
        if kind and kind != c.owner.split("::")[-1] and len(there) == 1 and not any(
                re.search(again, re.sub(said, "", t)) for t in seen.values() if re.search(r"\b%s\s*\.\s*%s\b" % (x, c.short), t)):
            out[x] = there[0].parameters
    return {**out, **foreign_elements(c, texts, seen, effects)}


def foreign_elements(c, texts, seen, effects):
    """{`array[]`: parameters} for the calls `array[0].F(...)`, with a number or a plain name between the brackets. Each declaration of that
    name in all of src/ says that it is an array of that one class. Each file with such a call has it itself, or a header has it as `extern`."""
    out, call = {}, r"(?<![\w.>:)\]])(\w+)\s*\[\s*\w+\s*\]\s*\.\s*%s\s*\(" % c.short
    for x in {m.group(1) for t in seen.values() for m in re.finditer(call, t)} if c.owner else ():
        said = r"(?:\b(?:extern|static)\s+)?\b(?!(?:return|else|case|goto|delete)\b)(\w+)\s+%s\s*\[[^\[\]]*\]\s*;" % x
        plain = {f: cppscan.blank(t) for f, t in texts.items() if x in t}
        types = {m.group(1) for t in plain.values() for m in re.finditer(said, t)}
        kind = types.pop() if len(types) == 1 else ""
        there = [b for b in effects.bodies.get(c.short, []) if b.owner == kind]
        shared = any(f.endswith(".h") and re.search(r"\bextern\s+%s\s+%s\s*\[" % (kind, x), t) for f, t in plain.items())
        again = r"\b(?!(?:return|else|case|goto)\b)\w[\w:<>]*[\s*&]+%s\s*[;=,)({\[]" % x
        users = [t for f, t in plain.items() if f in seen and any(m.group(1) == x for m in re.finditer(call, t))]
        if kind and kind != c.owner.split("::")[-1] and len(there) == 1 and all(
                (shared or re.search(r"(?m)^(?:static\s+)?%s\s+%s\s*\[" % (kind, x), t)) and not re.search(again, re.sub(said, "", t)) for t in users):
            out[x + "[]"] = there[0].parameters
    return out


def is_call_of(t, i, c):
    """Do the words at i call this function? None: perhaps, another class may have one of that name"""
    before = t[i - 1] if i else ""
    if is_foreign(t, i, c):
        return False
    if before == "::":
        return i > 1 and t[i - 2] == c.owner.split("::")[-1]
    if before in (".", "->"):
        return None if c.owner else False
    return True if not c.owner else None


def of_another_number(t, i, c):
    """Does a call `p->F(...)` have a number of arguments that neither the old nor the new form of this function takes? Then it calls the
    function of another class, since it would not compile otherwise. Its words have to stay as they are."""
    if t[i - 1:i] != ["->"]:
        return False
    given = len(pieces(t[i + 2:closing(t, i + 1)]))
    return not any(len(form) - c.optional <= given <= len(form) for form in (c.old, c.new))


def classes_around(t, shorts=()):
    """For each word the class between whose brackets it stands directly, as in a declaration of a member, or \"\". One of `shorts` that is called
    by its bare name in a body inside of a class gets that class too, if the class itself declares such a function: C++ looks there first."""
    out, opened, start, inside = [], [], 0, {}
    for i, x in enumerate(t):
        out.append(opened[-1] if opened else "")
        if x in shorts and not out[-1] and any(opened) and t[i + 1:i + 2] == ["("] and t[i - 1] not in ("::", ".", "->"):
            inside[i] = [c for c in opened if c][-1]
        if x == "{":
            head = [w for w in t[start:i] if not w.startswith("#")]
            named = head[:1] in (["class"], ["struct"]) and len(head) > 1 and "(" not in head and "=" not in head
            opened.append(head[1] if named else "")
        elif x == "}" and opened:
            opened.pop()
        if x in ("{", "}", ";") or x.startswith("#"):
            start = i + 1
    member = {(out[i], x) for i, x in enumerate(t) if x in shorts and out[i] and t[i + 1:i + 2] == ["("] and i and re.match(r"[A-Za-z_]\w*$|[*&]$", t[i - 1])}
    for i, c in inside.items():
        if (c, t[i]) in member:
            out[i] = c
    return out


def of_another_class(t, i, c, classes):
    """Is this the declaration of a function with the same last name in another class? It is no declaration of c, whatever its types are:
    its words have to stay as they are."""
    return bool(c.owner and classes[i] and classes[i] != c.owner.split("::")[-1] and t[i + 1:i + 2] == ["("] and t[i - 1] not in ("::", ".", "->"))


def rows_of_another(text, c, lines):
    """The places in `lines`, words(text), where a table names a static function of this file that has the last name of the member
    function c: `{ COMMAND_ADD_EXPLOSION, AddExplosion },`. Outside of every function and class such a name can't be the member."""
    if not c.owner or not any(g.name == c.short and re.match(r"static\b", cppscan.blank(g.text).lstrip()) for g in splits.functions(text)):
        return set()
    spans, out, opened = [(g.start, g.end) for g in splits.functions(text)], set(), []
    for i, (x, n) in enumerate(lines):
        if x == "{":
            k = i
            while k and lines[k - 1][0] not in (";", "}", "{"):
                k -= 1
            before = [w for w, _ in lines[k:i]]
            opened.append(bool(opened and opened[-1]) or "=" in before and "(" not in before and "::" not in before)  # the rows of `CLine::aRows[] =` see the members
        elif x == "}" and opened:
            opened.pop()
        elif x == c.short and opened and opened[-1] and lines[i - 1][0] in ("{", ",") and lines[i + 1][0] in ("}", ",") and not any(a <= n <= b for a, b in spans):
            out.add(i)
    return out


def in_full(v, c, around, known):
    """An argument of a call of another class's function: a struct that is handed on as a whole, with its fields written out"""
    s = next((s for _, n, s in around.new if [n] == v and s), "")
    if not s or not any(re.search(r"\b%s\b" % s, p) for p in c.foreign.values()):
        return v
    return ["{"] + [x for n, (_, name) in enumerate(known[s][0]) for x in ([","] if n else []) + [v[0], ".", name]] + ["}"]


def foreign_in_full(t, c, known, by):
    out, i = [], 0
    while i < len(t):
        out.append(t[i])
        if t[i] in by and t[i + 1:i + 2] == ["("] and is_foreign(t, i, by[t[i]]):
            end = closing(t, i + 1)
            out += ["("] + [x for n, v in enumerate(pieces(t[i + 2:end])) for x in ([","] if n else []) + in_full(v, by[t[i]], c, known)] + [")"]
            i = end
        i += 1
    return out


def held(text, name, known, safe):
    """[(type, name, struct)] of the parameters `const S &` of a function that the step leaves alone, of which `safe` says that nothing changes them:
    such a one may go as a whole where the old text gave its fields one by one"""
    head = heads(text).get(name)
    if not head or not head[0] or head[0] == "?" or head[0][0] == "?":
        return []
    kinds = [(k, n, struct_of(k, known) if k.startswith("const ") and k.endswith("&") else "") for k, n in head[0]]
    return [x for x in kinds if x[2] and x[2] not in KNOWN and safe(name, x[1])]


def unpacked(text, functions, known, maps, notes, takers=(), safe=lambda name, var: False):
    """The words of the new text as the old one would write them. `maps`: {function: {leaf: number of the old parameter}}"""
    w = words(text)
    t, lines = [x for x, _ in w], [n for _, n in w]
    spans = [(g.start, g.end, next((c for c in functions if c.name == g.name), None), g.start + cppscan.blank(g.text).split("{")[0].count("\n")) for g in splits.functions(text)]
    by, classes = {c.short: c for c in functions}, classes_around(t, {c.short for c in functions})

    def values(i, c, around):
        """The arguments of the call at i, in the order of the new parameters, all structs written out"""
        end = closing(t, i + 1)
        given = pieces(t[i + 2:end])
        if not len(c.new) - c.optional <= len(given) <= len(c.new):
            raise Refused("line %d: %s gets %d arguments, not %d" % (lines[i], c.name, len(given), len(c.new)))
        leaves = iter(c.leaves)
        return end, [without_cast(v, next(leaves)[0]) if s else (next(leaves), v)[1] for x, (_, _, s) in zip(given, c.new) for v in written_out(x, s, known, around)]

    def turn(a, b, around):
        """The words from a to b, with all calls between them written out"""
        out, i = [], a
        while i < b:
            c = by.get(t[i])
            if c and of_another_class(t, i, c, classes):
                out.append(t[i])
                i += 1
                continue
            if c and i + 1 < len(t) and t[i + 1] == "(" and is_call_of(t, i, c) is not False and not of_another_number(t, i, c):
                found = declaration(t, i, c.new, c.name) if not around else None
                if found:
                    left = len(c.old) - c.optional
                    out += declared(t, i, c, [[]] * left + found[1][len(c.new) - c.optional:])
                    i = found[0] + 1
                    continue
                if around or a:
                    end, given = values(i, c, around)
                    given = [turn_words(v, around) for v in given]
                    order = maps.get(c.name)
                    if order is None:
                        raise Refused("%s is called before its parameters are known" % c.name)
                    place = [order[leaf] for _, leaf in c.leaves][:len(given)]
                    notes.append((lines[i], c, given, place))
                    back = [given[place.index(k)] for k in range(len(given))]
                    out += [t[i], "("] + [x for n, v in enumerate(back) for x in ([","] if n else []) + v] + [")"]
                    i = end + 1
                    continue
            if around and c and is_foreign(t, i, c):  # that function may take the struct as a whole, where the old text made one
                end = closing(t, i + 1)
                out += [t[i], "("] + [x for n, v in enumerate(pieces(t[i + 2:end])) for x in ([","] if n else []) + in_full(v, c, around, known)] + [")"]
                i = end + 1
                continue
            out.append(t[i])
            i += 1
        return out

    def turn_words(v, around):
        if any(x in by for x in v):
            raise Refused("a call of %s stands in an argument of another changed function" % next(x for x in v if x in by))
        return v

    out, i = [], 0
    while i < len(t):
        span = next((s for s in spans if s[0] <= lines[i] <= s[1]), None)
        j = i
        while j < len(t) and next((s for s in spans if s[0] <= lines[j] <= s[1]), None) == span:
            j += 1
        if not span:
            out += turn(i, j, None)
        elif not span[2]:
            head = i + t[i:j].index("{")
            here = next(g for g in splits.functions(text) if g.start == span[0])
            own = held(text, here.name, known, safe) if any(x in by for x in t[head:j]) else []
            out += t[i:head] + turn(head, j, Changed("", "", "", False, [], own, []))
        else:
            c = span[2]
            start = i + t[i:j].index("(")
            end = closing(t, start)
            out += t[i:start] + ["("] + [x for n, (k, name) in enumerate(c.old) for x in ([","] if n else []) + k.split() + ([name] if name[0] != "?" else [])] + [")"]
            out += names_back(taken_in_full(turn(end + 1, j, c), c, known, takers), c, maps[c.name])
        i = j
    return out


def names_back(t, c, order):
    """A body with the old parameters where the fields of the new ones stand"""
    out, i, mine = [], 0, {n: s for _, n, s in c.new}
    while i < len(t):
        if mine.get(t[i]) and (not i or t[i - 1] not in (".", "->", "::")):
            leaf = tuple(t[i:i + 3:2]) if t[i + 1:i + 2] == ["."] else None
            if leaf not in order:
                raise Refused("%s uses %s as a whole" % (c.name, t[i]))
            out.append(c.old[order[leaf]][1])
            i += 3
        else:
            out.append(t[i])
            i += 1
    return out


def flat(t, c, known, by):
    """A new body in which each field is one word, and the structs that it hands on to changed functions are written out"""
    out, i, mine = [], 0, {n: s for _, n, s in c.new}
    while i < len(t):
        if mine.get(t[i]) and (not i or t[i - 1] not in (".", "->", "::")):
            if t[i + 1:i + 2] == ["."]:
                out.append((t[i], t[i + 2]))
                i += 3
                continue
            own, order = known[mine[t[i]]]
            for n, k in enumerate(order):  # handed on as a whole: written_out() says whether it may be
                out += ([","] if n else []) + [(t[i], own[k][1])]
        else:
            out.append(t[i])
        i += 1
    return out


def body(text, name):
    (g,) = [g for g in splits.functions(text) if g.name == name]
    t = [w for w, _ in words(g.text)]
    return t[t.index("{"):]


def is_copy(c, leaf, kind, order):
    """Is this field of a struct a copy of what the function got as `const T &`?"""
    return len(leaf) == 2 and heldcopy.value_type(c.old[order[leaf]][0]) == kind


def copies(c, order, rel, notes, effects, text=""):
    """What may change such an object while the function still reads it, or while the arguments of a call are worked out, or None"""
    mine = {}
    for kind, leaf in c.leaves:
        if is_copy(c, leaf, kind, order):
            mine.setdefault(kind, set()).update((leaf[1], c.old[order[leaf]][1]))
    for kind, names in sorted(mine.items()):
        if kind in heldcopy.PLAIN:
            why = heldcopy.does_something(body(text, c.name), callorder.QUIET | {"return", "if"})
            given_calls = [m.group(2) for _, d, given, _ in notes if d is c for m in callorder.CALL.finditer(" , ".join(" ".join(v) for v in given)) if m.group(2) not in callorder.NO_CALL | callorder.QUIET]
            if why or given_calls:
                return "a %s of %s would be a copy now: %s" % (kind, c.name, why or "an argument calls `%s`" % given_calls[0])
            continue
        whose = [callerslocal.why_not(c.name, n, kind, text, effects) for _, leaf in c.leaves if is_copy(c, leaf, kind, order) for n in [c.old[order[leaf]][1]]] if c.alone else [""]
        if not any(w is not None for w in whose):
            continue  # each caller gives a variable of its own that nobody else can write to
        why = heldcopy.why_not(effects, c.short, c.owner.split("::")[-1], kind, rel, readers=names)
        if why:
            return "a %s of %s would be a copy now, and something may change it: %s" % (kind, c.name, why)
        for _, d, given, _ in notes:
            for m in callorder.CALL.finditer(" , ".join(" ".join(v) for v in given)) if d is c else ():
                if m.group(2) not in callorder.NO_CALL | callorder.QUIET and m.group(2) not in effects.classes:
                    why = heldcopy.why_not(effects, m.group(2), m.group(1) or "", kind, rel)
                    if why:
                        return "a %s of %s would be a copy now, and an argument may change it: %s" % (kind, c.name, why)
    return None


def map_of(c, old, new, known, by, takers=()):
    """{leaf of the new parameters: number of the old parameter}, as the function's body uses them"""
    was, now = body(old, c.name), flat(foreign_in_full(taken_in_full(body(new, c.name), c, known, takers), c, known, by), c, known, by)
    names, out = {n: k for k, (_, n) in enumerate(c.old)}, {}
    calls = any(x in by for x in was)
    if len(was) == len(now):
        for a, b in zip(was, now):
            if isinstance(b, tuple):
                if a not in names or out.get(b, names[a]) != names[a]:
                    raise Refused("in %s, %s stands for `%s`, and elsewhere for something else" % (c.name, ".".join(b), a))
                out[b] = names[a]
            elif a != b and not calls:
                raise Refused("the body of %s changed in more than names: `%s` for `%s`" % (c.name, b, a))
    elif not calls:
        raise Refused("the body of %s changed in more than names" % c.name)
    for kind, leaf in c.leaves:  # not used in the body, or only in a call that changes too: that call is compared with this
        if leaf not in out:
            if leaf[-1] not in names or names[leaf[-1]] in out.values():
                raise Refused("nothing tells which parameter of %s `%s` is" % (c.name, ".".join(leaf)))
            out[leaf] = names[leaf[-1]]
    if sorted(out.values()) != list(range(len(c.old))):
        raise Refused("two fields of %s stand for one parameter" % c.name)
    for kind, leaf in c.leaves:
        if like(c.old[out[leaf]][0]) != like(kind) and not is_copy(c, leaf, kind, out):
            raise Refused("%s in %s is %s, but `%s` was %s" % (".".join(leaf), c.name, kind, c.old[out[leaf]][1], c.old[out[leaf]][0]))
    return out


def old_words(text, functions, maps):
    """The old text as unpacked() writes the new one: a declaration by its types only, and what goes into a struct now without_cast()"""
    t, by, out, i = [w for w, _ in words(text)], {c.short: c for c in functions}, [], 0
    classes = classes_around(t, by)
    while i < len(t):
        c = by.get(t[i])
        c = None if c and of_another_class(t, i, c, classes) else c
        found = declaration(t, i, c.old, c.name) if c and t[i + 1:i + 2] == ["("] else None
        if found:
            # a field has no default value, so each call writes it now: one that left it out is another call than before
            inside = {k for leaf, k in maps[c.name].items() if len(leaf) == 2}
            out += declared(t, i, c, [[] if k in inside else v for k, v in enumerate(found[1])])
            i = found[0] + 1
            continue
        end = closing(t, i + 1) if c and t[i + 1:i + 2] == ["("] and is_call_of(t, i, c) is not False else 0
        packed_now = {k for leaf, k in maps[c.name].items() if len(leaf) == 2} if end else ()
        if end and t[end + 1:end + 2] != ["{"]:
            given = [without_cast(v, c.old[k][0]) if k in packed_now else v for k, v in enumerate(pieces(t[i + 2:end]))]
            out += [t[i], "("] + [x for n, v in enumerate(given) for x in ([","] if n else []) + v] + [")"]
            i = end + 1
            continue
        out.append(t[i])
        i += 1
    return out


def in_order(line, c, given, place, effects, rel):
    """The arguments of a call that change or call something"""
    busy = []
    for n, v in enumerate(given):
        if any(re.search(APART.replace("%d", r"\d+") + "$", x) for x in v):
            raise Refused("line %d: an argument of %s calls the other function of a name that stands twice" % (line, c.name))
        if any(CHANGES.fullmatch(x) for x in v):
            raise Refused("line %d: an argument of %s changes something" % (line, c.name))
        calls = [(m.group(1) or "", m.group(2)) for m in callorder.CALL.finditer(" ".join(v)) if m.group(2) not in callorder.NO_CALL | callorder.QUIET]
        if calls:
            busy.append((n, calls))
    places = [place[n] for n, _ in busy]
    if places != sorted(places):
        raise Refused("line %d: the arguments of %s that call something stand in another order" % (line, c.name))
    for i, (_, a) in enumerate(busy):
        for _, b in busy[i + 1:]:
            for x in a:
                for y in b:
                    if callorder.RANDOM.match(x[1]) and callorder.RANDOM.match(y[1]):
                        raise Refused("line %d: two arguments of %s draw a random number" % (line, c.name))
                    why = effects.clash(x, y, rel)
                    if why:
                        raise Refused("line %d: %s and %s are arguments of %s, and %s" % (line, x[1], y[1], c.name, why))


def had_defaults(c, texts):
    """How many of the last parameters had a default value in the old declaration"""
    most = 0
    for text in texts.values():
        t = [w for w, _ in words(text)] if re.search(r"\b%s\b" % c.short, text) else []
        for i, x in enumerate(t):
            found = declaration(t, i, c.old, c.name) if x == c.short and t[i + 1:i + 2] == ["("] else None
            most = max(most, len([v for v in found[1] if v]) if found else 0)
    return most


def left_behind(functions, others, effects, defaults):
    """(problems, notes): calls in files that the step did not change"""
    bad, read = [], []
    for f, text in others.items():
        mine = [c for c in functions if not c.alone and re.search(r"\b%s\b" % c.short, text)]
        if not mine:
            continue
        t = [w for w, _ in words(text)]
        for c in mine:
            for i, x in enumerate(t):
                if x.startswith("#") and re.search(r"\b%s\b" % c.short, x):
                    bad.append("%s: %s stands in a macro" % (f, c.short))
                if x != c.short or t[i + 1:i + 2] != ["("]:
                    continue
                sure = is_call_of(t, i, c)
                if sure is False or not len(c.old) - defaults[c.name] <= len(pieces(t[i + 2:closing(t, i + 1)])) <= len(c.old):
                    continue
                twins = [b for b in effects.bodies.get(c.short, []) if b.owner != c.owner]
                if sure or not twins:
                    bad.append("%s still calls or declares %s the old way" % (f, c.name))
                else:
                    read.append("%s: is %s here that of %s?" % (f, c.short, c.owner or "no class"))
    return sorted(set(bad)), sorted(set(read))


def beside(c, texts):
    """The parameters of one type that stand beside each other, if the old function never reads one of them: then only its name says which
    field it is. For all others the body says it, and every call was put back to its old words with that."""
    body = "\n".join(cppscan.blank(g.text, True)[cppscan.blank(g.text, True).index("{"):] for t in texts.values() for g in splits.functions(t) if g.name == c.name and "{" in cppscan.blank(g.text, True))
    out, run = [], [c.old[0]]
    for p in c.old[1:] + [("", "")]:
        if p[0] == run[-1][0]:
            run.append(p)
            continue
        if len(run) > 1 and not all(re.search(r"(?<!\.)(?<!->)\b%s\b" % re.escape(n), body) for _, n in run):
            out.append("%s: %s are all %s, are they in their places at every call?" % (c.name, ", ".join(n for _, n in run), run[0][0]))
        run = [p]
    return out


def optional(c, texts):
    """How many of the last parameters have a default value, in the new declaration. None may be in a struct."""
    most = 0
    for text in texts.values():
        t = [w for w, _ in words(text)] if re.search(r"\b%s\b" % c.short, text) else []
        for i, x in enumerate(t):
            found = declaration(t, i, c.new, c.name) if x == c.short and t[i + 1:i + 2] == ["("] else None
            if found and any(found[1]):
                n = len([v for v in found[1] if v])
                if not all(found[1][len(c.new) - n:]) or any(s for _, _, s in c.new[len(c.new) - n:]):
                    raise Refused("a struct of %s has a default value" % c.name)
                most = max(most, n)
    return most


HEAD_LINE = re.compile(r"(\S+\.h):\d+ is outside functions and no plain declaration: (.*)$")
UNSET = re.compile(r"(\S+) (\S+): ((?:`\w+`(?:, )?)+) may be read before it is set, so it needs identical code$")


def without_unset(problems, old, new):
    """(the problems that stay, what a person has to read) of a step that compare() allows. That a function may read an unset variable stays
    a problem, unless only the arguments of calls of changed functions differ in it, and the variable is not among them, or only its
    address: then nothing reads it at the call. Or the function is the one that gets the struct, and a person has read that each
    of these variables is always set (checked-variables.csv). A declaration with a default value in a header is none: compare() has read it."""
    stay, read = [], []
    heads_of = [{f: heads(t) for f, t in texts.items()} for texts in (old, new)]
    shorts = {n.split("::")[-1] for f in new for n in heads_of[1][f] if heads_of[0][f].get(n, 0) != heads_of[1][f][n]}  # of the definitions

    def rest(text, name):
        """(the function's words without those arguments, the words of the arguments)"""
        same = [g for g in splits.functions(text.replace("\r\n", "\n")) if g.name == name]
        t, out, given, i = [w for w, _ in words(same[0].text)] if len(same) == 1 else [], [], [], 0
        while i < len(t):
            out.append(t[i])
            if t[i] in shorts and t[i + 1:i + 2] == ["("]:
                end = closing(t, i + 1)
                given += t[i + 1:end + 1]
                i = end
            i += 1
        return out, given
    def by_value(names, given):
        return any(x in names and not (given[i - 1] == "&" and given[i - 2] in ("(", ",", "{") and given[i + 1] in (")", ",", "}")) for i, x in enumerate(given))
    for p in problems:
        m = HEAD_LINE.match(p)
        if m and m.group(1) in new and any(re.search(r"\b%s\s*\(" % s, m.group(2)) for s in shorts):
            continue
        m = UNSET.match(p)
        if m and m.group(1) in new and m.group(2).split("::")[-1] in shorts:  # it gets the struct itself, and compare() has found its body unchanged but for the names
            import unset
            fs = cppscan.functions(old[m.group(1)].replace("\r\n", "\n"))
            if all(unset.as_it_was_read(m.group(1), m.group(2), v, [(fs, m.group(2))]) for v in re.findall(r"`(\w+)`", m.group(3))):
                continue
        if m and m.group(1) in new and m.group(2).split("::")[-1] not in shorts:
            (a, x), (b, y) = rest(old[m.group(1)], m.group(2)), rest(new[m.group(1)], m.group(2))
            if a and a == b and x and not any(by_value(set(re.findall(r"\w+", m.group(3))), z) for z in (x, y)):
                read.append("%s %s: %s may be read before it is set, and the step does not touch it: does every path that reads it set it?" % m.group(1, 2, 3))
                continue
        stay.append(p)
    return stay, read


def texts_of(files, base, tip):
    return {f: cppscan.const_first(guard.git("show", "%s:%s" % (base, f)) or "") for f in files}, {f: cppscan.const_first(splits.text_of(f, tip) or "") for f in files}


BRANCH = re.compile(r"[ \t]*#[ \t]*(ifdef|ifndef|if|elif|else|endif)\b(.*)")


def between_arguments(text):
    """[(line of the #if, [lines of its #elif and #else], line of the #endif)], from 0, of the #ifs that stand between the brackets of a
    call. Refused if one of them holds another #if, or if its branches do not close the brackets that they open."""
    rows, out, open_, depth = cppscan.blank(text, True).split("\n"), [], [], 0
    heads = {f.start - 1 for f in cppscan.functions(text)}
    for n, l in enumerate(rows):
        m = BRANCH.match(l)
        if not m:
            if l.lstrip().startswith("#"):
                continue
            depth = 0 if n in heads else depth
            for w in l:
                depth += (w == "(") - (w == ")")
                if open_ and open_[-1][3] and depth < open_[-1][3]:
                    raise Refused("line %d: a branch of an #if between arguments closes a bracket that stood open before it" % (n + 1))
            continue
        kind = m.group(1)
        if kind.startswith("if"):
            if open_ and open_[-1][3]:
                raise Refused("line %d: an #if in an #if between arguments" % (n + 1))
            open_.append([n, [], None, max(depth, 0)])
            continue
        if not open_:
            raise Refused("line %d: an #if without its beginning" % (n + 1))
        if open_[-1][3] and depth != open_[-1][3]:
            raise Refused("line %d: a branch of an #if between arguments leaves a bracket open" % (n + 1))
        if kind == "endif":
            first, others, _, inside = open_.pop()
            if inside:
                out.append((first, others, n))
        else:
            open_[-1][1].append(n)
    return out


def with_lists(text, before=None):
    """The text with every macro written out that only stands for a list of arguments, as `#define ARGS a, b, F(c)`. Every line keeps its number.
    Only one without parameters, defined once in this file, under no #if of its own, and used behind that line and in front of its #undef.
    `before`: the text before the step. A macro that was written out there, and that stands here with the same words but is used nowhere any more, is
    left out as well: guard.py lets no #define go, so it stays behind."""
    text = text.replace("\r\n", "\n")
    rows = cppscan.blank(text, True).split("\n")
    real, code, depth, n, found = text.split("\n"), cppscan.blank(text), 0, 0, []
    while n < len(rows):
        last, m = n, re.match(r"\s*#\s*(\w+)", rows[n])
        while rows[last].rstrip().endswith("\\") and last + 1 < len(rows):
            last += 1
        if m:
            depth += m.group(1).startswith("if") - (m.group(1) == "endif")
            whole = " ".join(l.rstrip().rstrip("\\") for l in rows[n:last + 1])
            d = re.match(r"\s*#\s*define\s+(\w+)[ \t]+(.*\S)", whole)
            if d and not depth and "#" not in d.group(2) and "//" not in d.group(2) and is_list(d.group(2)):
                found.append((d.group(1), re.sub(r"\s+", " ", d.group(2)), n, last))
        n = last + 1
    was = lists_of(before) if before is not None else {}
    for name, body, first, last in found:
        at = lambda k: sum(len(l) + 1 for l in real[:k])  # noqa: E731
        text, code = "\n".join(real), cppscan.blank("\n".join(real))
        ends = [k for k, l in enumerate(rows) if re.match(r"\s*#\s*undef\s+%s\s*$" % name, l)]
        used = [m.start() for m in re.finditer(r"\b%s\b" % name, code)]
        used = [u for u in used if not at(first) <= u < at(last + 1) and not any(at(k) <= u < at(k + 1) for k in ends)]
        end = at(ends[0]) if ends else len(text)
        plain = [code[code.rfind("\n", 0, u) + 1:].lstrip()[:1] != "#" for u in used]
        if len(ends) > 1 or re.search(r"\b%s\b" % name, body) or not all(plain) or not all(at(last + 1) <= u < end for u in used):
            continue
        if not used and (was.get(name) != body or [n for n, _, _, _ in found].count(name) > 1):
            continue
        for u in reversed(used):
            k = text.count("\n", 0, u)
            c = u - (text.rfind("\n", 0, u) + 1)
            real[k] = real[k][:c] + body + real[k][c + len(name):]
        for k in list(range(first, last + 1)) + ends:
            real[k] = ""
    return "\n".join(real)


def lists_of(text):
    """{name: words} of the macros that with_lists() writes out in this text"""
    done, code = with_lists(text), cppscan.blank(text.replace("\r\n", "\n"), True)
    out = {}
    for m in re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+((?:.*\\\n)*.*)$", code):
        if not re.search(r"\b%s\b" % m.group(1), cppscan.blank(done)):
            out[m.group(1)] = re.sub(r"\s+", " ", " ".join(l.rstrip().rstrip("\\") for l in m.group(2).split("\n"))).strip()
    return out


def is_list(body):
    """Is this text several arguments, with every bracket closed?"""
    depth, commas = 0, 0
    for w in body:
        depth += (w in OPEN) - (w in CLOSE)
        commas += w == "," and not depth
        if depth < 0 or w == ";" and not depth:
            return False
    return not depth and commas > 0


def in_one_way(text, truth):
    """The text with only the lines that are left between arguments when the conditions have these values. All others stay, and every line
    keeps its number."""
    rows, seen = text.split("\n"), cppscan.blank(text, True).split("\n")
    for first, others, last in between_arguments(text):
        marks, taken = [first] + others + [last], False
        for a, b in zip(marks, marks[1:]):
            m = BRANCH.match(seen[a])
            on = not taken
            if m.group(1) != "else":
                name, turned = commandtable.condition(m.group(1) if m.group(1) != "elif" else "if", m.group(2))
                on = on and truth[name] != turned
            taken = taken or on
            rows[a] = ""
            if not on:
                rows[a:b] = [""] * (b - a)
        rows[last] = ""
    return "\n".join(rows)


def same_heads(text):
    """{function: [(first line, last line, words up to the body, the #ifs around it)]} of the functions that stand more than once with the same
    parameters, each under #ifs of its own. No build has two of them: the compiler would refuse the second."""
    text, found, now, around = text.replace("\r\n", "\n"), collections.defaultdict(list), [], []
    for l in cppscan.blank(text, True).split("\n"):
        m = BRANCH.match(l)
        if m and m.group(1).startswith("if"):
            now = now + [" ".join(l.split())]
        elif m:
            now = now[:-1] + ([now[-1] + " | " + " ".join(l.split())] if m.group(1) != "endif" and now else [])
        around.append(tuple(now))
    for g in splits.functions(text):
        t = [w for w, _ in words(g.text)]
        head = t[:t.index("{")] if "{" in t else t
        found[g.name].append((g.start, g.end, head, around[g.start - 1]))
    return {n: x for n, x in found.items() if len(x) > 1 and all(y[2] == x[0][2] for y in x) and len({y[3] for y in x}) == len(x) and all(y[3] for y in x)}


def one_of_each(old, new):
    """[(old, new)] with only one of the functions that stand once per build: every line keeps its number, and the first pair has the first
    of them, and so on. Each body is in one pair, so nothing stays unread. None if there are none, or not the same number before and after."""
    twins = [(f, n) for f in new for n, x in same_heads(new[f]).items() if len(same_heads(old.get(f, "")).get(n, ())) == len(x)
             and [y[3] for y in same_heads(old[f])[n]] == [y[3] for y in x] and same_heads(old[f])[n][0][2] != x[0][2]]
    if len(twins) != 1:
        return None
    (f, n), out = twins[0], []
    for k in range(len(same_heads(new[f])[n])):
        pair = []
        for texts in old, new:
            rows = texts[f].replace("\r\n", "\n").split("\n")
            for i, (first, last, _, _) in enumerate(same_heads(texts[f])[n]):
                if i != k:
                    rows[first - 1:last] = [""] * (last - first + 1)
            pair.append({**texts, f: "\n".join(rows)})
        out.append(tuple(pair))
    return out


def compare(old, new, others, effects, safe=lambda name, var: False):
    """compare_texts(), once for each function that stands once per build"""
    pairs, reads = one_of_each(old, new), []
    for a, b in pairs or [(old, new)]:
        bad, read = compare_texts(a, b, others, effects, safe)
        if bad:
            return bad, read
        reads += [x for x in read if x not in reads]
    return [], reads


def compare_texts(old, new, others, effects, safe):
    """compare_pointed(), and once more with a struct of its own where the step takes one that an earlier step has made: see ownstruct.py"""
    bad, read = compare_pointed(old, new, others, effects, safe)
    if bad and ownstruct.SWITCH:
        other = ownstruct.with_copies(old, new, others)
        if other:
            no, more = compare_pointed(old, other, others, effects, safe)
            return (bad + ["with a struct of its own: " + x for x in no], read) if no else (no, more)
    return bad, read


def compare_pointed(old, new, others, effects, safe):
    """compare_ways(), and once more with references where a new struct holds the address of what was one: see pointed.py"""
    bad, read = compare_ways(old, new, others, effects, safe)
    if bad and pointed.SWITCH:
        try:
            other = pointed.as_references(old, new, others)
        except pointed.Refused as e:
            return bad + [str(e)], read
        if other:
            packed.REFERENCES = True
            try:
                return compare_ways(*other, others, effects, safe)
            finally:
                packed.REFERENCES = False
    return bad, read


def compare_ways(old, new, others, effects, safe=lambda name, var: False):
    """-> (problems, what a person has to read). `old`, `new`: {file: text} of the step, `others`: the rest of src/. With an #if between
    the arguments of a call, all is asked once for each way to choose those lines (the owner, 30 December 2026). `safe`: see held()."""
    new = {f: with_lists(t, old.get(f)) if f.endswith(".cpp") else t for f, t in new.items()}
    old = {f: with_lists(t) if f.endswith(".cpp") else t for f, t in old.items()}
    bad, read = compare_one(old, new, others, effects, safe)
    if not bad:
        return bad, read
    try:
        both = [{f: t.replace("\r\n", "\n") for f, t in x.items()} for x in (old, new)]
        asked = set()
        for x in both:
            for t in x.values():
                rows = cppscan.blank(t, True).split("\n")
                for first, more, _ in between_arguments(t):
                    asked |= {commandtable.condition("if" if m.group(1) == "elif" else m.group(1), m.group(2))[0] for m in (BRANCH.match(rows[n]) for n in [first] + more) if m.group(1) != "else"}
        if not asked:
            return bad, read
        if len(asked) > MOST_WAYS:
            return bad + ["%d different #ifs stand between arguments, at most %d can be asked" % (len(asked), MOST_WAYS)], read
        reads = []
        for values in itertools.product((True, False), repeat=len(asked)):
            truth = dict(zip(sorted(asked), values))
            no, read = compare_one(*[{f: in_one_way(t, truth) for f, t in x.items()} for x in both], others, effects, safe)
            if no:
                return ["with %s: %s" % (", ".join("%s %s" % (n, "true" if v else "false") for n, v in truth.items()), x) for x in no], read
            reads += [x for x in read if x not in reads]
        return [], reads
    except (Refused, commandtable.Refused) as e:
        return bad + [str(e)], read


def compare_one(old, new, others, effects, safe):
    """compare() of the texts as they stand"""
    try:
        old, new = without_defaults(old, new, others)
        old, new, others = one_name_each(old, new, others)
        everything, known, bare = "\n".join(old.values()), dict(KNOWN), {}
        for f in new:
            found, bare[f] = structs(new[f].replace("\r\n", "\n"), everything)
            known.update(found)
        # one that an earlier step has made, here or in a file that this step leaves alone
        asked = {n for t in new.values() for n in re.findall(r"\bconst\s+(\w+)\s*&", t)} - set(known)
        rest = [t for t in others.values() if any(re.search(r"\bstruct\s+%s\s*\{" % n, t) for n in asked & set(re.findall(r"\w+", t)))]
        was_there = packed.structs(list(old.values()) + rest)
        for n, it in packed.structs(list(new.values()) + rest).items():
            if was_there.get(n) == it:
                known.setdefault(n, (it[0], it[1] if it[1] is not None else list(range(len(it[0])))))
        was = {f: t.replace("\r\n", "\n") for f, t in old.items()}
        for f in bare:
            bare[f] = without_include(f, was[f], bare[f], asked, {**others, **new})
        for f in bare:  # `struct X;` in front, so that a header need not include the file that defines X
            bare[f] = re.sub(r"(?m)^struct (\w+);[ \t]*$", lambda m: "" if m.group(1) in known and m.group(0) not in was[f] else m.group(0), bare[f])
            was[f], bare[f] = without_moved(was[f], bare[f], (set(known) - set(KNOWN)) & asked)
        functions = changed_functions(was, bare, known)
        if not functions:
            raise Refused("no function gets its arguments packed")
        functions = [c._replace(optional=optional(c, bare), foreign=foreign(c, {**others, **bare}, effects)) for c in functions]
        takers = {f: takers_of(was[f], bare[f], known) for f in bare}
        by, maps = {c.short: c for c in functions}, {}
        for c in functions:
            (home,) = [f for f in bare if any(g.name == c.name for g in splits.functions(bare[f]))]
            maps[c.name] = map_of(c, was[home], bare[home], known, by, takers[home])
            last = [maps[c.name][leaf] for _, leaf in c.leaves][len(c.leaves) - c.optional:]
            if last != list(range(len(c.old)))[len(c.old) - c.optional:]:
                raise Refused("the parameters of %s with a default value are not the last ones that they were" % c.name)
        for c in functions:
            for t in was, bare:
                for f in t:
                    lines = words(t[f])
                    w = [x for x, _ in lines]
                    rows = rows_of_another(t[f], c, lines)
                    if any(x.startswith("#") and re.search(r"\b%s\b" % c.short, x) or x == c.short and w[i + 1:i + 2] != ["("] and w[i - 1:i] not in (["."], ["->"]) and i not in rows for i, x in enumerate(w)):
                        raise Refused("%s: %s stands in a macro, or is used without a call" % (f, c.short))
        noted = []
        for f in bare:
            notes = []
            now = unpacked(bare[f], functions, known, maps, notes, takers[f], safe)
            then = old_words(was[f], functions, maps)
            if now != then:
                k = next((i for i, (a, b) in enumerate(zip(then, now)) if a != b), min(len(then), len(now)))
                raise Refused("%s: with the arguments back in their old places it is not the old text: `%s` for `%s`" % (f, " ".join(now[max(0, k - 6):k + 6]), " ".join(then[max(0, k - 6):k + 6])))
            for line, c, given, place in notes:
                in_order(line, c, given, place, effects, f)
            noted += notes
        for c in functions:
            why = copies(c, maps[c.name], next(f for f in bare if any(g.name == c.name for g in splits.functions(bare[f]))), noted, effects, next(was[f] for f in was if any(g.name == c.name for g in splits.functions(was[f]))))
            if why:
                raise Refused(why)
    except Refused as e:
        return [str(e)], []
    bad, read = left_behind(functions, others, effects, {c.name: max(c.optional, had_defaults(c, was)) for c in functions})
    return bad, read + [x for c in functions for x in beside(c, was)]


def check(files, base="HEAD", tip=None):
    commit = guard.git("rev-parse", tip or base).strip()
    old, new = texts_of(files, base, tip)
    texts = callorder.src_texts(commit)
    texts = dict(texts) if not isinstance(texts, dict) else texts
    return compare(old, new, {f: cppscan.const_first(t) for f, t in texts.items() if f not in files}, callorder.effects(commit), lambda name, var: var in ownrefs.private(name, tip))


def main():
    if len(sys.argv) < 2 or sys.argv[1].startswith("-"):
        print(__doc__)
        return 2
    bad = 0
    for c in sys.argv[1:]:
        no, read = check(guard.git("diff", "--name-only", c + "^", c, "--", "src").split(), c + "^", c)
        bad += bool(no)
        print("%s  %s" % (c, "REFUSED" if no else "every argument is in its place"))
        print("".join("    %s\n" % x for x in no[:10] + ["read: " + r for r in read[:20]]), end="")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
