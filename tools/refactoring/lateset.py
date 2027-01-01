#!/usr/bin/env python3
"""Recipe R: a field of the result struct that has no start value, because the old variable had none.

    uint8 volume;                            Sound sound;              // no field has a value yet
    if(near) volume = 90; else return;       if(!Choose(near, sound))  // sets sound.volume, or says no
                                                 return;
    Play(volume);                            Play(sound.volume);

`Sound sound;` leaves every field unset, and the compiler doesn't say so where the struct goes to a function by reference.
With the switch on, taken.py reads such a declaration as one of each field without a value, so logic.py compares it with the
old variable: one that had a start value must get it by a statement now. In addition problems() asks here that no path
reads a field before it is set. It walks the graph that logic.py makes of the function, with every function that takes the struct,
or a field of it, filled in at its call, also one of another file if src/ has only one of that name, and for each way to choose the #if lines:

  - only `x.field = ...;` sets a field. Everything else that names it is a read: `x.field++`, `&x.field`, `x.field.x = 1`, an
    argument of a function that isn't filled in, and each field where the struct goes to `const Name &` or `Name`;
  - two paths that meet have set only what both have set. Whether a condition excludes one of them is not asked;
  - a field stands for an old variable that had no start value either (had_a_value()), even if nobody read that value;
  - the fields are numbers, truth values, pointers, or a class whose empty constructor does nothing (taken.sets_nothing()).

What cannot be followed is refused.
"""
import collections
import re

import cppscan
import fields

ON = True  # rule J, the owner's decision of 1 January 2027

Declared = collections.namedtuple("Declared", "file function variable struct")


def simple(kind):
    """May a field of this type stay without a value?"""
    import logic
    import taken
    kind = re.sub(r"\b(?:const|struct|class)\b", " ", kind).split()
    return bool(kind) and (kind[-1].endswith("*") or all(w in logic.NUMBERS for w in kind) or len(kind) == 1 and taken.sets_nothing(kind[0]))


def declared(texts, structs):
    """[Declared] for each `Name x;` in the functions of these texts"""
    import splits
    out = []
    for f, text in texts.items():
        for g in splits.functions(text or ""):
            code = cppscan.blank(g.text)
            for n in structs:
                out += [Declared(f, g, m.group(1), n) for m in re.finditer(r"(?<![\w:])%s\s+([A-Za-z_]\w*)\s*;" % n, code[code.index("{"):])]
    return out


def first_early(graph, names):
    """The first of these variables that some path reads before it has set it, or None"""
    import logic
    at, todo = {id(graph.first): frozenset()}, [graph.first]
    while todo:
        n = todo.pop()
        have, t = at[id(n)], n.t
        if n.kind in ("do", "copy") and t and t[0] in names and (n.kind == "copy" or t[1:2] == ("=",)):
            have = have | {t[0]}
        for m in logic.after(n):
            new = have if id(m) not in at else have & at[id(m)]
            if id(m) not in at or new != at[id(m)]:
                at[id(m)] = new
                todo.append(m)
    seen, todo = set(), [graph.first]
    while todo:
        n = todo.pop(0)
        if id(n) in seen:
            continue
        seen.add(id(n))
        t, have = n.t, at[id(n)]
        sets = n.kind in ("do", "copy") and t and t[0] in names and (n.kind == "copy" or t[1:2] == ("=",))
        for x in t[1:] if sets else t:
            if x in names and x not in have:
                return x
        todo += logic.after(n)
    return None


def had_a_value(was, now, late, structs, text, helpers):
    """Why a field without a start value may stand for an old variable that had one, or "". Of each type, no more fields may be without a
    value than there were variables without one that the step takes away. A field that gets its value right behind the declaration doesn't count."""
    import logic
    if len(was) != 1:
        return "it is not there once before the step"
    try:
        old = logic.read(was[0], was[0].text)
    except (logic.Unreadable, ValueError, StopIteration, IndexError, KeyError) as e:
        return "the old one cannot be read: %s" % e
    name = lambda x: x.split("#")[0]  # noqa: E731
    given = {s[1][0] for s in logic.statements_in(old.body) if s[0] == "do" and s[1] and (getattr(s[1][0], "born", False) or s[1][1:3] == ["=", "construct"])}
    own_ = lambda k: {x for x in k.types if x not in {p[0] for p in k.parameters}}  # noqa: E731
    there = {name(x) for x in own_(now)}.union(*[{name(x) for x in own_(h)} for h in helpers.values()])
    spare = collections.Counter(old.types[x] for x in own_(old) if x not in given | set(old.refs) and name(x) not in there)
    code = cppscan.blank(text)
    for d in late:
        if re.search(r"(?<![\w:])%s\s+%s\s*;" % (d.struct, d.variable), cppscan.blank(was[0].text)):
            continue  # an older step brought it
        first = ["%s__%s" % (d.variable, n) for _, n in structs[d.struct]]
        m = re.search(r"\b%s\s*;" % first[-1], code)
        rest, set_ = code[m.end():] if m else "", set()
        while True:
            m = re.match(r"\s*(\w+)\s*=(?!=)[^;{}]*;", rest)
            if not m or m.group(1) not in first:
                break
            set_.add(m.group(1))
            rest = rest[m.end():]
        for x, (_, n) in zip(first, structs[d.struct]):
            kind = next((t for v, t in now.types.items() if name(v) == x), None)
            if x not in set_:
                if spare[kind] < 1:
                    return "%s.%s has no start value, and no old variable of its type without one is gone" % (d.variable, n)
                spare[kind] -= 1
    return ""


def elsewhere(name, tip):
    """The only function of this name in src/, as logic.py reads it, or None: for one with an #if, or if the name stands for anything else, too"""
    import guard
    import logic
    import splits
    import starts
    files = (guard.git("grep", "-l", "-w", "-F", name, *([tip] if tip else []), "--", "src") or "").split()
    found = []
    for f in [f.split(":", 1)[-1] for f in files]:
        text = (splits.text_of(f, tip) or "").replace("\r\n", "\n")
        found += [g for g in splits.functions(text) if g.name.split("::")[-1] == name]
    if len(found) != 1 or re.search(r"(?m)^[ \t]*#", found[0].text) or len(starts.bodies(name, tip)) != 1:
        return None
    try:
        return logic.read(found[0], found[0].text)
    except (logic.Unreadable, ValueError, StopIteration, IndexError, KeyError):
        return None


def problems(texts, tip=None):
    """[what may be read before it is set]. `texts`: {file: (before, after)} in one way to choose the #if lines. `tip`: the
    commit in which other files are read"""
    import logic
    import names as names_
    import splits
    import taken
    before = {f: a for f, (a, _) in texts.items()}
    after = {f: cppscan.const_first((b or "").replace("\r\n", "\n")) for f, (_, b) in taken.without_forward(texts).items()}
    structs = {n: own for n, own in taken.defined(after).items() if n in taken.used(texts)}
    late = declared(after, structs)
    if not late:
        return []
    for d in late:
        odd = [n for kind, n in structs[d.struct] if not simple(kind)]
        if odd:
            return ["%s.%s has no start value, and its type may do something where it is made" % (d.struct, odd[0])]
        if any(re.search(r"\b%s\b" % d.variable, l) for t in after.values() for l in re.findall(r"(?m)^[ \t]*#(?:.*\\\n)*.*$", cppscan.blank(t))):
            return ["%s, which has no start value, stands in a line with #" % d.variable]
    whole = taken.apart(after, {d.struct for d in late})
    if whole[1]:
        return ["%s: %s" % x for x in sorted(whole[1].items())]
    texts, helpers, found, out = whole[0], {}, collections.Counter(), []
    for f, text in texts.items():
        for g in splits.functions(text):
            code = cppscan.blank(g.text)
            if re.search(r"\w__\w", code[:code.index("{")]):
                short = g.name.split("::")[-1]
                found[short] += 1
                try:
                    helpers[short] = logic.read(g, g.text)
                except (logic.Unreadable, ValueError, StopIteration, IndexError, KeyError) as e:
                    return ["%s cannot be read: %s" % (short, e)]
    asked = set()
    singles = {}  # functions of these files that get a single field, such as `Look(sound.volume)`
    everything = collections.Counter(g.name.split("::")[-1] for t in texts.values() for g in splits.functions(t))
    for f, text in texts.items():
        code = cppscan.blank(text)
        named = {m.group(1) for m in re.finditer(r"\b(\w+)\s*\(", code) if re.search(r"\w__\w", code[m.end():fields.closing(code, m.end() - 1)])}
        asked |= named - logic.KEYWORDS
        for g in splits.functions(text):
            short = g.name.split("::")[-1]
            if short in named and short not in helpers and everything[short] == 1 and g.name not in {d.function.name for d in late}:
                try:
                    singles[short] = logic.read(g, g.text)
                except (logic.Unreadable, ValueError, StopIteration, IndexError, KeyError):
                    pass  # its call counts as a read
    macros = {m.group(1) for t in texts.values() for m in re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)", t)}
    for short in sorted(asked - set(singles) - set(helpers) - macros):
        it = elsewhere(short, tip) if not everything[short] else None
        if it:
            singles[short] = it
    twice = sorted(n for n, k in found.items() if k > 1)
    if twice:
        return ["%s is there twice" % twice[0]]
    for f, name in sorted({(d.file, d.function.name) for d in late}):
        was = [g for g in splits.functions(cppscan.const_first((before.get(f) or "").replace("\r\n", "\n"))) if g.name == name]
        mine = [d for d in late if (d.file, d.function.name) == (f, name)]
        gs = [g for g in splits.functions(texts[f]) if g.name == name and any(re.search(r"\b%s__" % d.variable, g.text) for d in mine)]
        if len(gs) != 1:
            return ["%s is there %d times" % (name, len(gs))]
        try:
            k = logic.read(gs[0], gs[0].text)
            graph = logic.Graph(k, {n: h for n, h in [*singles.items(), *helpers.items()] if h.name != name}, names_.owners(frozenset([name.split("::")[0]] if "::" in name else []), "HEAD", None) if "::" in name else frozenset())
        except (logic.Unreadable, RecursionError, ValueError, StopIteration, IndexError, KeyError) as e:
            return ["%s cannot be followed: %s" % (name, e)]
        odd = had_a_value(was, k, [d for d in late if (d.file, d.function.name) == (f, name)], structs, gs[0].text, helpers)
        if odd:
            return ["%s: %s" % (name, odd)]
        wanted = {"%s__%s" % (d.variable, n): "%s.%s" % (d.variable, n) for d in mine for _, n in structs[d.struct]}
        ids = {x for x in k.types if x.split("#")[0] in wanted}
        bad = first_early(graph, ids)
        if bad:
            out.append("%s: a path reads %s before it is set" % (name, wanted[bad.split("#")[0]]))
    return out
