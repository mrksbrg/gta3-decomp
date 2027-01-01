"""Recipe A read backwards: a function whose arguments a step has packed into a struct gets them back.

    before   static void Draw(float x, float y, uint8 a);              Draw(p.x, p.y + 1.0f, 255);
    after    static void Draw(const CVector2D &pos, uint8 a);          Draw(CVector2D(p.x, p.y + 1.0f), 255);
    read as  static void Draw(float x, float y, uint8 a);              Draw(p.x, p.y + 1.0f, 255);

logic.py then compares the third text with the first. Two arguments that changed places, in one call or in the
function, are still changed places there. unpacked() does this for a function if nothing is left open:

  - it stood in the files of the step once and still does, and with the fields of the struct written out it has
    the parameters it had, each with exactly its old type, so a value is converted where and as it was;
  - the struct is CVector2D, or a new one with plain fields, and with no function besides one constructor that
    puts each of its parameters into one field;
  - the function only reads single fields of it (or gets it by value: then it may change them, as it could its
    own arguments);
  - every call writes the struct there and then, `CName(a, b)` or `{ a, b }`. Its values, and the other arguments
    of the call, change nothing and call nothing but functions that only calculate, and plain getters, `GetForward().x`,
    whose whole body returns a member (plain_getter()): then the order in which they
    are worked out, which C++ leaves open, does not matter. One other argument may call anything, as in
    `IsOutside(pPed->GetPosition(), CVector2D(x, y))`, if the packed values are numbers and variables of the calling
    function that nobody else can reach: see untouchable().

Another function may have the same last name, such as cDMAudio::ReportCollision and cAudioManager::ReportCollision: see owner().

A function that is passed on by name, a macro with a call, a default argument: the text stays as it is, and logic.py
says that it cannot follow it. The compiler finds the callers that the step forgot.
"""

import collections
import functools
import re

import cppscan
import fields
import splits

NAME = r"[A-Za-z_]\w*"
REFERENCES = False  # only while argmap.py compares a text that pointed.py has written: no struct of src/ may hold a reference
VECTOR = ([("float", "x"), ("float", "y")], [0, 1])  # CVector2D(float x, float y) : x(x), y(y) {}
CALCULATE = {"Abs", "Min", "Max", "Sin", "Cos", "Sqrt", "SQR", "Floor", "Pow", "DEGTORAD", "RADTODEG", "clamp", "float", "double", "int", "bool", "int8", "int16", "int32",
             "uint8", "uint16", "uint32", "SCREEN_SCALE_X", "SCREEN_SCALE_Y", "SCREEN_STRETCH_X", "SCREEN_STRETCH_Y", "SCREEN_SCALE_FROM_RIGHT",
             "SCREEN_SCALE_FROM_BOTTOM", "SCREEN_STRETCH_FROM_RIGHT", "SCREEN_STRETCH_FROM_BOTTOM", "SCREEN_SCALE_AR"}


@functools.lru_cache(None)
def plain_getter(name, above=()):
    """Do all functions of this name in src/ take no arguments and only return a member, a reference to one, or what such a function returns?"""
    if name in above:
        return True  # CPlaceable::GetForward returns m_matrix.GetForward(): all of this name are being looked at already
    if len(above) > 3 or name in CALCULATE:
        return False
    found = without_body = 0
    for f, text in splits.grep(name).items():
        seen = cppscan.blank(text or "")
        for m in re.finditer(r"(?:^|[\w&*>]\s+|[&*]|::)%s\s*\(" % re.escape(name), seen, re.M):
            if re.search(r"\b(?:return|else|case)\s+$", seen[:m.end() - len(re.search(r"%s\s*\($" % re.escape(name), m.group()).group())]):
                continue  # a call
            rest = seen[fields.closing(seen, m.end() - 1) + 1:]
            inside = seen[m.end():fields.closing(seen, m.end() - 1)].strip()
            body = re.match(r"\s*(?:const\b)?\s*\{\s*return\s+([^;{}]*);\s*\}", rest)
            if body and inside in ("", "void"):
                if not only_value(body.group(1), above + (name,)):
                    return False
                found += 1
            elif re.match(r"\s*(?:const\b)?\s*\{", rest):
                return False
            elif f.endswith(".h") and re.match(r"\s*(?:const\b)?\s*(?:=\s*0\s*)?;", rest) and re.search(r"(?:^|[\w&*>]\s+|[&*])$", m.group()[:-len(re.search(r"%s\s*\($" % re.escape(name), m.group()).group())] or "\n"):
                if inside not in ("", "void"):
                    return False
                without_body += 1
    return found > 0 and found >= without_body


splits.LOOKED_UP.append(plain_getter)


def only_value(text, above=()):
    """Does working out this argument change nothing, and depend on nothing that another argument could change?
    It may call functions that calculate, and plain getters: `GetForward().x`."""
    if not text.strip() or re.search(r"\+\+|--|(?<![=!<>])=(?!=)|<<=|>>=|[{};\"'?]", text):
        return False
    calls = set(re.findall(r"(%s)\s*\(" % NAME, text))
    got = set(re.findall(r"(%s)\s*\(\s*\)" % NAME, text)) - CALCULATE
    return calls <= CALCULATE | got and all(re.search(r"\b%s\s*\((?!\s*\))" % g, text) is None and plain_getter(g, above) for g in got) and not re.search(r"[\])>]\s*\(", re.sub(r"\(\s*(?:%s)\s*\)\s*\(" % "|".join(sorted(CALCULATE)), "((", text))


TEXT_KIND = re.compile(r"(?:const|Const) char ?\*")
QUOTED = re.compile(r'\s*"(?:\\.|[^"\\\n])*"\s*')


def plain_text(value, kind):
    """Is this value a text in quotes, for a field through which nothing can be written?"""
    return bool(QUOTED.fullmatch(value) and TEXT_KIND.fullmatch(spaced(kind)))


def handled_oddly(body, name):
    """Does this body (without strings) compare the address of the text that this field or parameter points to, or cast it?
    Two equal texts in quotes may have one address or two."""
    x = r"(?<!\w)%s\b(?!\s*(?:\[|->|\())" % re.escape(name)
    return bool(re.search(r"(?:[=!]=|[<>]=?)\s*(?:\w+\s*\.\s*)?%s|%s\s*(?:[=!]=|[<>]=?)|(?:\)|\bconst_cast\s*<[^>]*>\s*\()\s*(?:\w+\s*\.\s*)?%s" % (x, x, x), body))


PLAIN = r"(?:const\s+)?(?:%s)" % splits.PLAIN


def untouchable(values, seen, at, others):
    """Are these values made of numbers and of plain variables or parameters of the function around the place `at`,
    whose address is not taken, that no reference names and that the arguments `others` do not mention?"""
    words = {w for v in values for w in re.findall(r"(?<![\w.])[A-Za-z_]\w*", v)}
    if any(re.search(r"\.\s*[A-Za-z_]|->|::|\[|(?:^|[(,+*/-])\s*[*&]", v) for v in values):
        return False
    around = [g.text for g in splits.functions(seen) for i in [seen.find(g.text)] if i <= at < i + len(g.text) and seen.count(g.text) == 1]
    if len(around) != 1:
        return False
    for w in words - CALCULATE - {"true", "false"}:
        if len(re.findall(r"(?:[({;,}]|\n)\s*%s\s+(?:\w+(?:\s*=[^;,()]*)?\s*,\s*)*%s\s*(?=[=;,)])" % (PLAIN, w), around[0])) != 1 or \
                re.search(r"(?<!&)&\s*%s\b|&\s*\w+\s*=\s*%s\b|\[[&=][^]]*\]\s*[({]" % (w, w), around[0]) or any(re.search(r"\b%s\b" % w, o) for o in others):
            return False
    return True


def spaced(kind):
    """`Node **` as parameters() writes it: `Node * *`"""
    return re.sub(r"\s*([*&])\s*", r" \1", " ".join(kind.split())).strip()


def struct(text, m):
    """([(type, name)], [the constructor's order]) of the struct that starts at the match m, or None."""
    seen = cppscan.blank(text)
    start = seen.index("{", m.start())
    body = seen[start + 1:fields.closing(seen, start)]
    makers = list(re.finditer(r"\b%s\s*\(([^()]*)\)\s*:((?:\s*%s\s*\(\s*%s\s*\)\s*,?)+)\{\s*\}\s*;?" % (m.group(1), NAME, NAME), body))
    if len(makers) > 1:
        return None
    order = None
    if makers:
        body = body[:makers[0].start()] + body[makers[0].end():]
    # `float x, y;` is `float x; float y;`
    body = re.sub(r"(?<![^;\s])(\s*)(%s)\s+(%s(?:\s*,\s*%s)+)\s*;" % (PLAIN, NAME, NAME), lambda d: d.group(1) + " ".join("%s %s;" % (d.group(2), n.strip()) for n in d.group(3).split(",")), body)
    own = fields.fields_of(re.sub(r"\bpublic\s*:", "", body), REFERENCES)
    if not own or "(" in body or "=" in body or body.split(";")[-1].strip():
        return None
    own = [(spaced(t), n) for t, n in own]
    if makers:
        takes = [re.fullmatch(r"\s*(.*?[\w*\s])\b(%s)\s*" % NAME, p, re.S) for p in makers[0].group(1).split(",")]
        puts = dict(re.findall(r"(%s)\s*\(\s*(%s)\s*\)" % (NAME, NAME), makers[0].group(2)))  # {field: parameter}
        if not all(takes) or len(puts) != len(own) or len(makers[0].group(2).split(",")) != len(own):
            return None
        takes = [(spaced(t.group(1)), t.group(2)) for t in takes]
        order = [next((i for i, (t, n) in enumerate(own) if puts.get(n) == p and t == kind), None) for kind, p in takes]
        if sorted(x for x in order if x is not None) != list(range(len(own))):
            return None
    return own, order


def structs(texts):
    """{name: struct()} of those that these texts define once, that hold their fields and do nothing else"""
    out, found = {}, collections.Counter()
    for t in texts:
        for m in re.finditer(r"\bstruct\s+(%s)\s*\{" % NAME, cppscan.blank(t or "")):
            found[m.group(1)] += 1
            try:
                out[m.group(1)] = struct(t, m)
            except (ValueError, IndexError):
                out[m.group(1)] = None
    return {k: v for k, v in out.items() if v and found[k] == 1}


def heads(seen, short):
    """[(where the arguments start, where they end, is it a definition?)] of a function's heads, not its calls."""
    out = []
    for m in re.finditer(r"(?m)^[ \t]*(?!return\b|else\b)(?:%s[\s*&:<>]+)+?(?:%s::)*%s\s*\(" % (NAME, NAME, re.escape(short)), seen):
        end = fields.closing(seen, m.end() - 1)
        after = re.match(r"\s*(?:const\s*)?([{;])", seen[end + 1:])
        inside = seen[m.end():end].strip()
        if after and (after.group(1) == "{" or inside == "void" or all(re.match(r"\s*(?:const\s+)?[A-Za-z_][\w:]*[\s*&]+\w*\s*$", p) for p in inside.split(","))):
            out.append((m.end(), end, after.group(1) == "{"))
    return out


def parameters(text):
    """[(type, name)] or None"""
    out = []
    for p in text.split(","):
        m = re.fullmatch(r"\s*(.*?[\w*&\s])\b(%s)\s*" % NAME, p, re.S)
        if not m or not m.group(1).strip():
            return None
        out.append((re.sub(r"\s*([*&])\s*", r" \1", " ".join(m.group(1).split())).strip(), m.group(2)))
    return out


def places(old, new, kinds):
    """For each new parameter the numbers of the old ones that it stands for, or None if they do not fit."""
    left, out = list(range(len(old))), [None] * len(new)
    for i, (kind, name) in enumerate(new):
        if packed_type(kind, kinds) is None:
            k = next((j for j in left if old[j] == (kind, name)), None)
            if k is None:
                return None
            left.remove(k)
            out[i] = [k]
    open_ = [(i, f, t, n) for i, (kind, _) in enumerate(new) if out[i] is None for f, (t, n) in enumerate(kinds[packed_type(kind, kinds)][0])]
    named = all(sum(old[j] == (t, n) for j in left) == 1 for _, _, t, n in open_) and len({(t, n) for _, _, t, n in open_}) == len(open_)
    if len(open_) != len(left) or not named and [old[j][0] for j in left] != [t for _, _, t, _ in open_]:
        return None  # neither the names of the fields nor their order says which is which
    for at, (i, _, t, n) in enumerate(open_):
        out[i] = (out[i] or []) + [next(j for j in left if old[j] == (t, n)) if named else left[at]]
    return out


def packed_type(kind, kinds):
    m = re.fullmatch(r"(?:const )?(%s)(?: &)?" % NAME, kind)
    return m.group(1) if m and m.group(1) in kinds and (kind.startswith("const ") or not kind.endswith("&")) else None


def written(text, a, b, name, kinds, full=None):
    """The values of the fields that a call writes at text[a:b], in the order of the fields, or None. `full`: with the strings."""
    own, order = kinds[name]
    m = re.fullmatch(r"\s*(?:(%s)\s*([({])|\{)(.*)[)}]\s*" % re.escape(name), text[a:b], re.S)
    if not m or (order is None) == (m.group(2) == "("):
        return None
    given = [text[i:j] if text[i:j].strip() else (full or text)[i:j] for i, j in fields.arguments(text, a + m.start(3), a + m.end(3))]
    if len(given) != len(own) or fields.closing(text, a + m.start(3) - 1) != a + m.end(3):
        return None
    if order is not None:
        given = [given[order.index(i)] for i in range(len(own))]
    return given if all(only_value(g) or plain_text(g, kind) for g, (kind, _) in zip(given, own)) else None


@functools.lru_cache(None)
def functions_with_places(seen):
    return [(g, seen.find(g.text)) for g in splits.functions(seen) if seen.count(g.text) == 1]


def around(seen, at):
    """The class, or the class of the member function, that the place is in, or ""."""
    for g, i in functions_with_places(seen):
        if i <= at < i + len(g.text) and "::" in g.name:
            return g.name.rsplit("::", 1)[0]
    home = ""
    for m in re.finditer(r"\b(?:class|struct)\s+(%s)\b[^;{}()]*\{" % NAME, seen[:at]):
        if fields.closing(seen, m.end() - 1) > at:
            home = m.group(1)
    return home


def owner(seen, at, is_head, classes, find):
    """The class of the function whose last name stands at this place: "" for none, None if that is not certain. `classes`:
    those of all functions of this name that the step's files have, `find`: name -> {file: text} for those that say it."""
    said = re.search(r"((?:%s\s*::\s*)+)$" % NAME, seen[:at])
    if said:
        return re.sub(r"\s+", "", said.group(1))[:-2]
    if is_head:
        return around(seen, at)
    through = re.search(r"(?<![\w.>)\]])(%s)\s*\.\s*$" % NAME, seen[:at])
    if through:  # of a global object
        types = {m.group(1) for t in find(through.group(1)).values() for m in re.finditer(r"\bextern\s+(%s)\s+%s\s*;" % (NAME, through.group(1)), cppscan.blank(t))}
        again = re.search(r"(?<!\bextern )\b(?!(?:return|else|extern)\b)%s[\s*&]+%s\s*[;=,)({\[]" % (NAME, through.group(1)), seen)
        return types.pop() if len(types) == 1 and not again else None
    if re.search(r"(?:\.|->)\s*$", seen[:at]):
        return None
    here = around(seen, at)
    return here if here in classes else "" if classes == {""} else None


def function(texts, name, kinds, find=lambda n: {}):
    """{file: text} with the arguments of this function back in its heads, its body and its calls, or None. Another
    function may have the same last name, if each place says which of the two it is, by its class or by the number of arguments."""
    short, out = name.split("::")[-1], {}
    mine = name.rpartition("::")[0]
    same = {(g.name, side) for t in texts.values() for side in (0, 1) for g in splits.functions(t[side] or "") if g.name.split("::")[-1] == short}
    classes, alone = {n.rpartition("::")[0] for n, _ in same}, len({n for n, _ in same}) == 1
    was, now = [[(f, g) for f, t in texts.items() for g in splits.functions(t[side] or "") if g.name == name] for side in (0, 1)]
    if len(was) != 1 or len(now) != 1:
        return None
    counts = {len(parameters(h) or []) if h.strip() not in ("", "void") else 0 for t in texts.values() for h in others_heads(cppscan.blank(t[1] or ""), short, mine)}
    texts_of_head = []
    for _, g in (was[0], now[0]):
        seen = cppscan.blank(g.text)
        at = re.search(r"\b%s\s*\(" % re.escape(short), seen).end()
        texts_of_head.append(seen[at:fields.closing(seen, at - 1)])
    old, new = (parameters(t) for t in texts_of_head)
    if not old or not new or not any(packed_type(k, kinds) for k, _ in new):
        return None
    stands = places(old, new, kinds)
    if stands is None:
        return None
    home, body = now[0]
    texts_given = set()  # fields that get a text in quotes
    for f, (_, text) in texts.items():
        seen, full, changes, done = cppscan.blank(text or ""), cppscan.blank(text or "", True), [], []
        for start, end, definition in heads(seen, short):
            if owner(seen, re.search(r"%s\s*\($" % re.escape(short), seen[:start]).start(), True, classes, find) != mine:
                done.append((start, end))
                continue
            head = seen[start:end]
            if definition or [k for k, _ in parameters(head) or []] == [k for k, _ in new]:  # a prototype may use other names
                changes.append((start, end, ", ".join("%s %s" % p for p in old)))
            else:  # a prototype may leave the names out
                kinds_only = [re.sub(r"\s*([*&])\s*", r" \1", " ".join(p.split())).strip() for p in head.split(",")]
                if kinds_only != [k for k, _ in new]:
                    return None
                changes.append((start, end, ", ".join(k for k, _ in old)))
            done.append((start, end))
        for m in re.finditer(r"\b%s\b" % re.escape(short), seen):
            p = re.match(r"\s*\(", seen[m.end():])
            if p and m.end() + p.end() in [s for s, _ in done]:
                continue
            line = seen[seen.rfind("\n", 0, m.start()) + 1:m.start()]
            if not p or line.lstrip().startswith("#") or re.search(r"\\\s*$", seen[m.end():].split("\n", 1)[0]):
                return None  # its address, or a macro
            first = m.end() + p.end()
            last = fields.closing(seen, first - 1)
            args = fields.arguments(seen, first, last)
            whose = owner(seen, m.start(), False, classes, find)
            if whose is None and not alone:
                if len(args) == len(new) and len(new) not in counts:
                    whose = mine
                elif len(args) != len(new) and len(args) in counts:
                    whose = "another"
                else:
                    return None
            if whose is not None and whose != mine:
                continue
            if len(args) != len(new):
                return None
            values, plain, others = [None] * len(old), [], []
            for (a, b), (kind, _), to in zip(args, new, stands):
                t = packed_type(kind, kinds)
                got = written(seen, a, b, t, kinds, full) if t else [seen[a:b] if seen[a:b].strip() else full[a:b]]
                if got is None:
                    return None
                if t:
                    plain += [g for g in got if not QUOTED.fullmatch(g)]
                    texts_given |= {n for g, (_, n) in zip(got, kinds[t][0]) if QUOTED.fullmatch(g)}
                elif not only_value(got[0]) and not plain_text(got[0], kind):
                    others.append(got[0])
                for k, v in zip(to, got):
                    values[k] = " ".join(v.split())
            if len(others) > 1 or others and (re.search(r"[;{}]", others[0]) or not untouchable(plain, seen, m.start(), others)):
                return None
            changes.append((first, last, ", ".join(values)))
        if f == home:
            start = (text or "").index(body.text)
            if text.count(body.text) != 1:
                return None
            first = seen.index("{", next(e for s, e, d in heads(seen, short) if d and start <= s < start + len(body.text)))
            last = fields.closing(seen, first)
            inside = seen[first:last]
            for (kind, p), to in zip(new, stands):
                t = packed_type(kind, kinds)
                if not t:
                    continue
                names = [n for _, n in kinds[t][0]]
                for k in to:  # an old name that now means something else
                    rest = re.sub(r"(?<![\w.>])(?:%s)\s*\.\s*\w+" % "|".join(re.escape(n) for x, n in new if packed_type(x, kinds)), "", inside)
                    if re.search(r"(?<![\w.>])%s\b(?!\s*::)" % re.escape(old[k][1]), rest):
                        return None
                for r in re.finditer(r"(?<![\w.>])%s\b" % re.escape(p), inside):
                    n = re.match(r"\s*\.\s*(\w+)\b(?!\s*\()", inside[r.end():])
                    if not n or n.group(1) not in names or re.search(r"(?<!&)&\s*$", inside[:r.start()]):
                        return None
                    changes.append((first + r.start(), first + r.end() + n.end(), old[to[names.index(n.group(1))]][1]))
        flat = sorted(changes)
        if any(a[1] > b[0] for a, b in zip(flat, flat[1:])):
            return None  # a call within a call
        for start, end, x in reversed(flat):
            text = fields.in_place(text, start, end, x)
        out[f] = text
    inner = cppscan.blank(body.text)
    if any(handled_oddly(inner[inner.index("{"):], n) for n in texts_given):
        return None
    return out


def others_heads(seen, short, mine):
    """The parameters of the functions with this last name that are not of the class `mine`."""
    for start, end, _ in heads(seen, short):
        if owner(seen, re.search(r"%s\s*\($" % re.escape(short), seen[:start]).start(), True, (), None) != mine:
            yield seen[start:end]


def unpacked(texts, find=lambda n: {}):
    """{file: (before, after)} -> the same, with the arguments back in every function where that is certain."""
    kinds, all_before = {}, "\n".join(cppscan.blank(b or "") for b, _ in texts.values())
    if any(re.search(r"\bCVector2D\b", a or "") for _, a in texts.values()):
        kinds["CVector2D"] = VECTOR
    found = collections.Counter()
    for _, after in texts.values():
        for m in re.finditer(r"\bstruct\s+(%s)\s*\{" % NAME, cppscan.blank(after or "")):
            if not re.search(r"\b%s\b" % m.group(1), all_before):
                found[m.group(1)] += 1
                try:
                    it = struct(after, m)
                except (ValueError, IndexError):
                    it = None
                if it and found[m.group(1)] == 1:
                    kinds[m.group(1)] = it
                else:
                    kinds.pop(m.group(1), None)
    if not kinds:
        return texts
    word = re.compile(r"\b(?:%s)\b" % "|".join(kinds))
    names = sorted({g.name for _, a in texts.values() for g in splits.functions(a or "") if word.search(cppscan.blank(g.text).split("{")[0])})
    for name in names:
        try:
            got = function(texts, name, kinds, find)
        except (ValueError, IndexError, StopIteration, AttributeError):
            got = None
        if got:
            texts = {f: (b, got.get(f, a)) for f, (b, a) in texts.items()}
    return texts
