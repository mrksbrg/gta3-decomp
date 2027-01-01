#!/usr/bin/env python
"""Recipes V and R: a struct of plain values, read as the variables that its fields are.

    python tools/refactoring/taken.py V|R [COMMIT]      # is the struct of a step of the kind that the recipe allows?

    struct Motion { CVector pos; bool looped; };                 static void Add(Node *node, CVector &motion__pos, bool &motion__looped) { ... motion__pos ... }
    static void Add(Node *node, Motion &motion) { motion.pos }   ->
    Motion motion = { CVector(0.0f, 0.0f, 0.0f), false };        CVector motion__pos(0.0f, 0.0f, 0.0f); bool motion__looped = false;
    Add(*node, motion);                                          Add(*node, motion__pos, motion__looped);

logic.py knows the second form, and compares it with the old code: every field is a variable of its own there, with its own value, also
through the reference. apart() writes it, in both versions of a step, and only if nothing else is done with the struct:

  * it has plain fields only: no reference, no array, no function, no constructor;
  * a variable of it is made with all its fields between braces, so none is unset, and it is declared once in its function;
  * after that it is only read or written field by field, `motion.pos`, or handed whole to a function that takes this struct;
  * such a function is there once, and everything that says its name is its head, a declaration or a call with all arguments;
  * no call gets the same variable twice.

A function that takes the struct as `Motion &` works on the variables of the caller; `const Motion &` and `Motion` give it copies: it cannot
write the first, and what it writes into the second stays with it. A call may also write the struct there and then, `{ a, b }`: that
one logic.py takes apart itself. In every other case the text stays as it is, and logic.py cannot follow the step, which is then refused.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import copies  # noqa: E402
import cppscan  # noqa: E402
import fields  # noqa: E402
import lateset  # noqa: E402
import packed  # noqa: E402
import splits  # noqa: E402
import unset  # noqa: E402

VALUES, RESULTS = "V", "R"
RECIPES = {VALUES: "shared values", RESULTS: "results"}
LEAST = 3  # fields; with fewer the variables themselves are the arguments
NAME = r"[A-Za-z_]\w*"
Taker = collections.namedtuple("Taker", "short count places")  # places: {number of the parameter: (its name, "in" or "out")}


class Left(Exception):
    """The struct stays as it is, and why"""


def defined(texts):
    """{struct: [(type, field)]} of the plain ones without a constructor that these texts define once"""
    return {n: own for n, (own, order) in packed.structs(list(texts.values())).items() if order is None}


PLAIN_LINES = r"(?:(?![ \t]*#)[^{}\n]*\n)*?"
TWINS = re.compile(r"(?m)^[ \t]*#[ \t]*if.*\n%s[ \t]*(for|while|if|switch)\b[^{}\n]*\{[ \t]*\n[ \t]*#[ \t]*else.*\n%s([ \t]*\1\b[^{}\n]*)\{[ \t]*\n[ \t]*#[ \t]*endif.*$" % (PLAIN_LINES, PLAIN_LINES))


def seen_as(text):
    """The text without comments and strings, every sign where it was. Where both ways of an #if open the same block with a head of
    their own (unset.py's TWINS), only the first bracket stays, or no function after it would have an end. In front of the head may stand
    lines without a bracket: `int first = ...;` in CMenuManager::Draw."""
    seen = cppscan.blank(text)
    for pattern, head in (unset.TWINS, 3), (TWINS, 2):
        for m in pattern.finditer(seen):
            at = m.end(head)
            seen = seen[:at] + " " + seen[at + 1:]
    return copies.one_end(seen)  # a call that ends in both halves; one that takes the struct has too many arguments then, and is refused


def whole(a, b):
    return lambda m: a <= m.start() < b


def line_starts(text):
    return [0] + [m.end() for m in re.finditer("\n", text)]


def spans(text, seen):
    """[(function, start, where its body begins, end)]"""
    starts, out = line_starts(text), []
    for g in splits.functions(text):
        a = starts[g.start - 1]
        b = seen.index("{", a + (re.search(r"\)[^(){};]*\{", seen[a:]) or re.search(r"\{", seen[a:])).start())
        out.append((g, a, b, fields.closing(seen, b) + 1))
    return out


def takers(name, seen, where):
    """{short name: Taker} of the functions in one text whose head has a parameter of this struct"""
    out = {}
    for g, a, b, _ in where:
        head = seen[a:b]
        if not re.search(r"\b%s\b" % name, head):
            continue
        short = g.name.split("::")[-1]
        m = re.search(r"\b%s\s*\(" % re.escape(short), head)
        if not m or short in out:
            raise Left("%s is there twice" % short)
        first, last = a + m.end(), fields.closing(seen, a + m.end() - 1)
        places = {}
        ps = fields.arguments(seen, first, last)
        for i, (x, y) in enumerate(ps):
            if re.search(r"\b%s\b" % name, seen[x:y]):
                p = re.fullmatch(r"\s*(const\s+)?%s\s*(&)?\s*(%s)\s*" % (name, NAME), seen[x:y])
                if not p:
                    raise Left("%s takes a %s as `%s`" % (short, name, seen[x:y].strip()))
                places[i] = (p.group(3), "out" if p.group(2) and not p.group(1) else "in")
        if not places or re.search(r"\b%s\b" % name, seen[a:first]):
            raise Left("%s returns a %s" % (short, name))
        out[short] = Taker(short, len(ps), places)
    return out


DIRECTIVE = re.compile(r"\s*#\s*(\w+)")


def signs_before(lines, i=None):
    """The last signs of the code that may stand in front of the end of these lines, one for every way to choose the #if lines"""
    i = len(lines) if i is None else i
    while i and not lines[i - 1].strip():
        i -= 1
    if not i:
        return {""}
    m = DIRECTIVE.match(lines[i - 1])
    if not m:
        return {re.sub(r"\bconst\s*$", "", lines[i - 1]).rstrip()[-1:] or next(iter(signs_before(lines, i - 1)))}
    kind = m.group(1)
    if kind in ("if", "ifdef", "ifndef") or kind not in ("elif", "else", "endif"):
        return signs_before(lines, i - 1)
    ends, depth, k, whole = set(), 0, i - 1, kind != "endif"  # in the branch behind an #else no other branch of its #if is there
    if kind == "endif":
        ends |= signs_before(lines, i - 1)
    while k:
        k -= 1
        m = DIRECTIVE.match(lines[k])
        word = m.group(1) if m else ""
        if word == "endif":
            depth += 1
        elif word in ("if", "ifdef", "ifndef"):
            if not depth:
                return ends if kind == "endif" and whole else ends | signs_before(lines, k)
            depth -= 1
        elif word in ("else", "elif") and not depth and kind == "endif":
            whole = whole or word == "else"
            ends |= signs_before(lines, k)
    raise Left("an #%s without its #if" % kind)


def made(name, own, seen, text, at):
    """(end, variable, its values as text) of the declaration with braces that starts with the struct's name at `at`"""
    m = re.compile(r"%s\s+(%s)\s*=\s*\{" % (name, NAME)).match(seen, at)
    bare = re.compile(r"%s\s+(%s)\s*;" % (name, NAME)).match(seen, at) if lateset.ON else None
    if bare and signs_before(seen[:at].split("\n")) <= {"{", "}", ";"}:  # no field has a value: lateset.py asks that none is read before it is set
        return bare.end(), bare.group(1), [None] * len(own)
    if not m or not signs_before(re.sub(r"\bconst\s*$", "", seen[:at]).split("\n")) <= {"{", "}", ";"}:
        raise Left("a %s is made in another way than `%s x = { ... };`" % (name, name))
    end = fields.closing(seen, m.end() - 1)
    stop = re.compile(r"\s*;").match(seen, end + 1)
    given = fields.arguments(seen, m.end(), end)
    if not stop or len(given) != len(own) or not all(text[x:y].strip() for x, y in given) or any(re.match(r"\s*[{.]", seen[x:y]) for x, y in given):
        raise Left("a %s does not get a value for each of its %d fields" % (name, len(own)))
    if "#" in seen[at:end]:
        raise Left("an #if among the values of a %s" % name)
    return stop.end(), m.group(1), [text[x:y].strip() for x, y in given]


EMPTY = {"CVector": "src/math/Vector.h"}


def sets_nothing(kind, text=None):
    """Does the constructor of this type without arguments leave its fields as they are? Only then is `x = CVector()` the same as `CVector x;`,
    where nobody set it either. The class is read anew each time: with a start value in the constructor the two would differ. A field with a
    start value of its own (`float x = 0.0f;`), a base other than the plain RwV3d, or `= default`, which would set zeros here, is a no."""
    if kind not in EMPTY:
        return False
    if text is None:
        text = splits.text_of(EMPTY[kind]) or ""
    code = cppscan.blank(text)
    m = re.search(r"\bclass\s+%s\s*:\s*public\s+RwV3d\s*\{" % kind, code)
    if not m or len(re.findall(r"\b(?:class|struct)\s+%s\b\s*[:{]" % kind, code)) != 1:
        return False
    inside = code[m.end():fields.closing(code, m.end() - 1)]
    made = re.findall(r"\b%s\s*\(\s*(?:void)?\s*\)([^;{]*[;{][^;}]*[;}]?)" % kind, inside)
    flat, n = "", 0
    for ch in inside:
        n += (ch == "{") - (ch == "}")
        flat += ch if not n and ch not in "{}" else " "
    return [re.sub(r"\s+", "", x) for x in made] == ["{}"] and not re.search(r"\b(?!operator\b)\w+\s*=[^;(]*;", flat) and "#" not in inside


def declaration(kind, var, value):
    """`CVector x(1.0f, 2.0f, 3.0f);` for the value `CVector(1.0f, 2.0f, 3.0f)`, as the old code says it, and `CVector x;` for `CVector()`"""
    if value is None:
        return "%s %s;" % (kind, var)
    if re.fullmatch(r"%s\s*\(\s*\)" % re.escape(kind), value) and sets_nothing(kind):
        return "%s %s;" % (kind, var)
    m = re.match(r"%s\s*\(" % re.escape(kind), value)
    if m and fields.closing(value, m.end() - 1) == len(value) - 1:
        return "%s %s%s;" % (kind, var, value[m.end() - 1:])
    return "%s %s = %s;" % (kind, var, value)


def with_its_if(code, start, end):
    """The place of a definition, with the #if and the #endif around it if they hold nothing else: the step brought them for it (sameif.py
    asks whether the condition is the one of all that use it), and empty they would look like new lines outside the functions"""
    before = re.search(r"(?m)^[ \t]*#[ \t]*if(?:n?def)?\b[^\n]*\n\s*\Z", code[:start])
    behind = re.compile(r"(?m)\s*^[ \t]*#[ \t]*endif\b[ \t]*(?=\r?\n|\Z)").match(code, end)
    return (before.start(), behind.end()) if before and behind else (start, end)


def one(name, own, texts):
    """{file: text} without this struct; raises Left"""
    seen = {f: seen_as(t) for f, t in texts.items()}
    where = {f: spans(texts[f], seen[f]) for f in texts}
    known = {}
    for f in texts:
        for short, t in takers(name, seen[f], where[f]).items():
            if short in known:
                raise Left("%s is there twice" % short)
            known[short] = t
    bodies = {short: [seen[f][b:e] for f in texts for g, _, b, e in where[f] if g.name.split("::")[-1] == short] for short in known}
    out = {}
    for f, text in texts.items():
        code, changes, fine = seen[f], [], set()  # fine: the places of the struct's name that are read
        if re.search(r"(?m)^[ \t]*#.*\b%s\b" % name, code):
            raise Left("%s in a macro" % name)
        definition = re.search(r"\bstruct\s+%s\s*(?=\{)" % name, code)
        if definition:
            end = fields.closing(code, definition.end())
            fine.add(re.compile(r"\b%s\b" % name).search(code, definition.start()).start())
            changes.append(with_its_if(code, definition.start(), re.compile(r"\s*;").match(code, end + 1).end()) + ("",))
        for g, a, b, e in where[f]:
            variables = {}  # name: is it const, or a parameter that is
            t = known.get(g.name.split("::")[-1])
            if t and re.search(r"\b%s\b" % name, code[a:b]):
                variables.update({p: how for p, how in t.places.values()})
                if len(variables) != len(t.places):
                    raise Left("two parameters of one name")
            for m in re.finditer(r"\b%s\b" % name, code[b:e]):
                at = b + m.start()
                after = re.match(r"\s*\{", code[at + len(name):])
                if after:  # `Name{ a, b }` as an argument: logic.py reads it like `{ a, b }`
                    raise Left("write `{ ... }`, without the name in front")
                stop, var, values = made(name, own, code, text, at)
                if var in variables:
                    raise Left("%s is declared twice" % var)
                variables[var] = "own"
                fine.add(at)
                lines = " ".join(declaration(kind, "%s__%s" % (var, n), v) for (kind, n), v in zip(own, values))
                changes.append((re.search(r"(?:\bconst\s*)?$", code[:at]).start(), stop, lines))
            handed = set()
            for c in re.finditer(r"\b(%s)\s*\(" % "|".join(map(re.escape, known)), code[b:e]) if known else ():
                t, first = known[c.group(1)], b + c.end()
                given = fields.arguments(code, first, fields.closing(code, first - 1))
                if len(given) != t.count:
                    raise Left("%s is called with %d arguments" % (t.short, len(given)))
                twice = collections.Counter()
                for i, (p, how) in t.places.items():
                    x, y = given[i]
                    var = code[x:y].strip()
                    if var not in variables:
                        if how == "in" and re.fullmatch(r"\{.*\}", var, re.S):
                            values = fields.arguments(code, x + code[x:y].index("{") + 1, x + code[x:y].rindex("}"))
                            full = [text[u:v].strip() for u, v in values]
                            quoted = [packed.plain_text(q, kind) for q, (kind, _) in zip(full, own)]
                            if len(full) != len(own) or not all(said or q and packed.only_value(code[u:v]) and fits(kind, q, code)
                                                                for said, q, (u, v), (kind, _) in zip(quoted, full, values, own)):
                                raise Left("%s does not get a plain value of the right type for each field of %s" % (t.short, name))
                            if any(said and packed.handled_oddly(body, n) for said, (_, n) in zip(quoted, own) for body in bodies[t.short]):
                                raise Left("%s compares or casts a text of %s" % (t.short, name))
                            changes.append((x + code[x:y].index("{"), x + code[x:y].rindex("}") + 1, ", ".join(full)))
                            continue
                        raise Left("%s gets `%s` for a %s" % (t.short, var, name))
                    if variables[var] == "in" and how == "out":
                        raise Left("%s could write into a copy" % t.short)
                    twice[var] += 1
                    at = x + code[x:y].index(var)
                    handed.add(at)
                    changes.append((at, at + len(var), ", ".join("%s__%s" % (var, n) for _, n in own)))
                if any(n > 1 for n in twice.values()):
                    raise Left("%s gets one %s twice" % (t.short, name))
            for var in variables:
                if re.search(r"\b%s__" % var, code):
                    raise Left("the name %s__ is in use" % var)
                for m in re.finditer(r"(?<![\w.])(?<!->)(?<!::)\b%s\b" % re.escape(var), code[b:e]):
                    at = b + m.start()
                    if at in handed or any(x <= at < y for x, y, new in changes if new.startswith(tuple(k + " " for k, _ in own)) and code[x:y].rstrip().endswith(";")):
                        if at not in handed and code[at + len(var):].lstrip()[:1] not in ("=", ";"):
                            raise Left("%s is read while it is made" % var)
                        continue
                    n = re.match(r"\.(%s)\b(?!\s*\()" % NAME, code[at + len(var):])
                    if not n or n.group(1) not in [x for _, x in own]:
                        raise Left("%s is used as a whole, or in another way than field by field" % var)
                    changes.append((at, at + len(var) + 1, var + "__"))
        # the heads and declarations of the functions that take it
        for m in re.finditer(r"\b(%s)\b" % "|".join(map(re.escape, known)), code) if known else ():
            t = known[m.group(1)]
            inside = next(((g, a, b, e) for g, a, b, e in where[f] if b <= m.start() < e), None)
            p = re.match(r"\s*\(", code[m.end():])
            if not p:
                raise Left("%s is named without a call" % t.short)
            if inside:
                continue
            first = m.end() + p.end()
            ps = fields.arguments(code, first, fields.closing(code, first - 1))
            if len(ps) != t.count:
                raise Left("another %s" % t.short)
            for i, (_, how) in t.places.items():
                x, y = ps[i]
                q = re.fullmatch(r"\s*(const\s+)?%s\s*(&)?\s*(%s)?\s*" % (name, NAME), code[x:y])
                if not q or ("out" if q.group(2) and not q.group(1) else "in") != how:
                    raise Left("%s is declared in another way" % t.short)
                fine.add(x + re.search(r"\b%s\b" % name, code[x:y]).start())
                here = q.group(3) or "field"
                changes.append((x, y, " " * (i > 0) + ", ".join("%s %s%s__%s" % (kind, "&" * (how == "out"), here, n) for kind, n in own)))
        rest = [m.start() for m in re.finditer(r"\b%s\b" % name, code) if m.start() not in fine]
        if rest:
            raise Left("a %s is used in another way, line %d" % (name, code.count("\n", 0, rest[0]) + 1))
        flat = sorted(set(changes))
        if any(x[1] > y[0] for x, y in zip(flat, flat[1:])):
            raise Left("a call within a call")
        for x, y, new in reversed(flat):
            text = fields.in_place(text, x, y, new)
        out[f] = text
    return out


def fits(kind, value, seen):
    """Is this value of the field's own type, so that everything calculated with it stays the same?"""
    m = re.fullmatch(r"&(\w+)\[\w+\]", value)
    if m and "*" in kind:  # the address of one of an array
        return bool(re.search(r"\b%s\s+%s\s*\[" % (re.escape(kind.replace("const ", "").split("*")[0].strip()), re.escape(m.group(1))), seen))
    return fields.keeps(kind, value, seen)  # a text in quotes: packed.py asks that nobody compares its address, and takes it apart


def apart(texts, only=None):
    """({file: text}, {struct: why it stays}) with every such struct taken apart. `only`: these structs, if they can be"""
    left = {}
    for name, own in sorted(defined(texts).items()):
        if only is not None and name not in only:
            continue
        try:
            texts = one(name, own, texts)
        except Left as e:
            left[name] = str(e)
        except (ValueError, IndexError, AttributeError) as e:
            left[name] = "cannot be read: %r" % e
    return texts, left


SETTINGS = True  # may the struct have an #if inside? The owner allowed it on 30 December 2026


def with_settings(both):
    """{struct: [the conditions inside it]} of the new structs with an #if between their brackets that the changed functions name"""
    import everybranch
    out = {}
    for f, (_, b) in both.items() if SETTINGS else ():
        seen = seen_as(b)
        for m in re.finditer(r"\bstruct\s+(%s)\s*\{" % NAME, seen):
            first, last = seen.count("\n", 0, m.end()) + 1, seen.count("\n", 0, fields.closing(seen, m.end() - 1)) + 1
            inside = [cs for a, z, cs in everybranch.groups(b) if first <= a and z <= last]
            if inside and not any(re.search(r"\b%s\b" % m.group(1), a) for a, _ in both.values()) and m.group(1) in used(both):
                out[m.group(1)] = out.get(m.group(1), []) + [c for cs in inside for c in cs]
    return out


def says_no_more(name, texts):
    """In this setting, is every .cpp file of the step empty, before and after, and do the headers say no more of this struct than
    `struct Name;`, once? Then nothing is built from the step here: src/core/Frontend.cpp with PS2_MENU, whose class CMenuManager stands in
    the other half of the header. A line that only says that there is a struct compiles in any header, and everyswitch.py builds with PS2_MENU, too."""
    sources = [t for f, ab in texts.items() if not f.endswith(".h") for t in ab]
    if not sources or any(re.sub(r"(?m)^[ \t]*#.*$", "", cppscan.blank(t or "")).strip() for t in sources):
        return False
    lines = [x for f, (_, b) in texts.items() for x in cppscan.blank(b or "").split("\n") if re.search(r"\b%s\b" % name, x)]
    return lines == ["struct %s;" % name]


def of_one_setting(recipe, texts, names, most):
    """[what is wrong] in one way to choose the #if lines. There the struct is a plain one, or nobody uses it. How many fields it has goes
    into `most`: the recipe wants enough of them in one setting, not in all"""
    here = {n for n in names if any(re.search(r"\b%s\b" % n, cppscan.blank(b)) for _, b in texts.values()) and not says_no_more(n, texts)}
    own = defined({f: b for f, (_, b) in texts.items()})
    odd = sorted(here - set(own))
    if odd:
        return ["%s is no plain struct" % odd[0]]
    most += [len(own[n]) for n in here]
    if not here & used(texts):
        return []
    return [p for p in problems(recipe, texts) if not re.search(r" has \d+ fields, the recipe is for \d+ or more$", p) or not re.match(r"(?:%s) has" % "|".join(here), p)]


def without_definitions(both, also=()):
    """The texts without the definitions of the plain structs that a step brings and uses. `also`: names of others that count as such"""
    out, both = {}, without_forward(both)
    new = (set(defined({f: b for f, (_, b) in both.items()})) | set(also)) & used(both)
    new = {n for n in new if not any(re.search(r"\b%s\b" % n, a) for a, _ in both.values())}
    for f, (a, b) in both.items():
        seen = seen_as(b)
        for m in sorted((m for n in new for m in re.finditer(r"\bstruct\s+%s\s*\{" % n, seen)), key=lambda m: -m.start()):
            end = re.compile(r"\s*;").match(seen, fields.closing(seen, m.end() - 1) + 1).end()
            b = fields.in_place(b, *with_its_if(seen, m.start(), end), "")
        out[f] = a, b
    return out


def without_forward(both):
    """The texts without the lines `struct Name;` of a header that name a struct which a .cpp file of the step brings: such a line says
    nothing of the fields (members.py has looked at it)"""
    brought = {m for f, (a, b) in both.items() if f.endswith(".cpp") for m in re.findall(r"\bstruct\s+(\w+)\s*\{", cppscan.blank(b or ""))}
    brought = {n for n in brought if not any(re.search(r"\b%s\b" % n, a or "") for a, _ in both.values())}
    return {f: (a, re.sub(r"(?m)^struct (\w+);[ \t]*(?=\r?$)", lambda m: "" if m.group(1) in brought else m.group(0), b)) if f.endswith(".h") and b else (a, b) for f, (a, b) in both.items()}


def used(both):
    """The structs, new or old, that the changed functions of a step name"""
    out = set()
    for a, b in both.values():
        fs = [collections.Counter(g.text for g in splits.functions(t or "")) for t in (a, b)]
        for g in list((fs[0] - fs[1])) + list((fs[1] - fs[0])):
            out |= set(re.findall(r"\b%s\b" % NAME, cppscan.blank(g)))
    return out


def both_apart(both):
    """({file: (before, after)}, {struct: why it stays}) with the structs that a step uses taken apart, before and after"""
    both = {f: tuple(cppscan.const_first((t or "").replace("\r\n", "\n")) for t in ab) for f, ab in without_forward(both).items()}
    names, stays = used(both), {}
    while True:
        (a, before), (b, left) = [apart({f: ab[i] for f, ab in both.items()}, names) for i in (0, 1)]
        whole = {n for n in set(before) | set(left) if n in names and is_older(n, both)}
        if not whole:
            return {f: (a[f], b[f]) for f in both}, {**left, **stays}
        stays.update({n: left.get(n) or before[n] for n in whole})
        names = names - whole  # it stays whole on both sides, or the two texts would differ for that alone


def is_older(name, both):
    """Did the struct stand there before the step, with the same words? Then the step does not rest on taking it apart: logic.py reads
    `row.start` as a part of `row`."""
    found = [{re.sub(r"\s+", " ", x[m.start():fields.closing(cppscan.blank(x), m.end() - 1)]) for ab in both.values() for x in [ab[i]]
              for m in re.finditer(r"\bstruct\s+%s\s*\{" % name, cppscan.blank(x))} for i in (0, 1)]
    return bool(found[0]) and found[0] == found[1]


def kinds(texts, names):
    """{struct: {"in", "out"}} how functions take it"""
    out = collections.defaultdict(set)
    for f, text in texts.items():
        seen = seen_as(text)
        for name in names:
            if re.search(r"\b%s\b" % name, seen):
                for t in takers(name, seen, spans(text, seen)).values():
                    out[name] |= {how for _, how in t.places.values()}
    return out


def without_odd(texts, own, both):
    """The structs without the older ones that this file can't read, such as one that an untouched function returns: the step doesn't rest on
    taking those apart, and both_apart() leaves them whole on both sides. If nothing new is left then, all of them stay, and kinds() says why not."""
    left = {}
    for n in own:
        try:
            kinds(texts, [n])
        except (Left, ValueError, IndexError):
            if is_older(n, both):
                continue
        left[n] = own[n]
    return left if any(not is_older(n, both) for n in left) else own


def problems(recipe, both):
    """[why the struct of this step is not what the recipe allows]"""
    both = {f: tuple(cppscan.const_first((t or "").replace("\r\n", "\n")) for t in ab) for f, ab in without_forward(both).items()}
    after = {f: b for f, (_, b) in both.items()}
    own = {n: x for n, x in defined(after).items() if n in used(both)}
    try:
        how = kinds(after, without_odd(after, own, both))
    except (Left, ValueError, IndexError) as e:
        return [str(e)]
    want = "out" if recipe == RESULTS else "in"
    mine = [n for n in own if want in how[n]]
    if not mine:
        return ["no plain struct of this file goes %s" % ("as `Name &` to a function that writes its fields" if recipe == RESULTS else "to a function by value or as `const Name &`")]
    mine = [n for n in mine if not is_older(n, both)] or mine  # what an older struct is, was judged when it came
    out = ["%s has %d fields, the recipe is for %d or more" % (n, len(own[n]), LEAST) for n in mine if len(own[n]) < LEAST]
    if recipe == VALUES:
        out += ["%s is written by a function, too: that is Recipe R" % n for n in mine if "out" in how[n]]
    out += ["%s stands in %s, not in a .cpp file" % (n, f) for n in mine for f, b in after.items() if f.endswith(".h") and re.search(r"\bstruct\s+%s\s*\{" % n, cppscan.blank(b))]
    left = both_apart(both)[1]
    fresh = [n for n in mine if n not in left or not is_older(n, both)]
    return out + ["%s: %s" % (n, left[n]) for n in fresh or mine if n in left]


def main(argv):
    import trial
    if not argv or argv[0] not in RECIPES:
        print(__doc__)
        return 2
    tip = argv[1] if len(argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = problems(argv[0], {f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)})
    print("\n".join("REFUSED, " + p for p in found) or "every field is a variable of its own for logic.py")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
