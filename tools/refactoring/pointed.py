"""Recipe A: a struct that holds the address of what the function got as a reference.

    before   static void Draw(CVector &pos, float &size, ...)     { size = pos.x; }          Draw(p, a.size, ...);
    after    struct Spot { CVector *pos; float *size; ... };
             static void Draw(const Spot &spot, ...)              { *spot.size = spot.pos->x; }   Draw({ &p, &a.size, ... });
    read as  struct Spot { CVector &pos; float &size; ... };      with `spot.size = spot.pos.x`   and  Draw({ p, a.size, ... })

as_references() writes the third text, which argmap.py compares with the first as it always does: also that each field has exactly
the type that the parameter had, so a const stays. A pointer does what the reference did if nothing but the following happens to it:

  * the struct only stores, has no constructor, and its pointers stand one to a line. No file outside the step uses it;
  * functions get it as `const S &`. They only follow the pointer, `p.x->y`, `(*p.x)`, or `*p.x` where nothing behind it binds
    tighter, or hand it on in the braces of such a struct. So no function keeps it, moves it or compares it;
  * in the arguments of a macro it stands in brackets, `(*p.x)`: a macro may put anything behind it;
  * each call writes the struct in braces there and then, so that it ends with the call, and the address is that of a variable, a field
    or an element, `&a.b[i]->c`. What a function returns has no address here: it may be a temporary;
  * no class of src/ has an operator& of its own.

Anything else is refused.
"""
import re

import cppscan
import fields
import splits

SWITCH = True  # since 1 January 2027, by the owner's decision
NAME = r"[A-Za-z_]\w*"
FIELD = re.compile(r"((?:const[ \t]+)?%s(?:[ \t]*\*)*)([ \t]*)\*([ \t]*)(%s)$" % (NAME, NAME))
BINDS = {".", "->", "[", "(", "++", "--"}  # behind `*p.x` these would take `p.x` first


class Refused(Exception):
    pass


def tokens(text):
    """[(word, start, end)] without comments and strings"""
    return [(m.group(0), m.start(), m.end()) for m in cppscan.TOKEN_RE.finditer(cppscan.blank(text))]


def closing(t, i):
    depth = 0
    for k in range(i, len(t)):
        depth += (t[k][0] in ("(", "[", "{")) - (t[k][0] in (")", "]", "}"))
        if not depth:
            return k
    raise Refused("a bracket stays open")


def parts(t, a, b):
    """[(first, last + 1)] of what the commas between a and b separate"""
    out, depth, start = [], 0, a
    for k in range(a, b):
        depth += (t[k][0] in ("(", "[", "{")) - (t[k][0] in (")", "]", "}"))
        if t[k][0] == "," and not depth:
            out.append((start, k))
            start = k + 1
    return out + [(start, b)] if b > a else []


def asked(old, new):
    """{struct: {field that was a reference}}: of the functions whose parameters change, by the field's name in the struct that takes it, or by its type alone"""
    import argmap
    out = {}
    for f in new:
        was, now = argmap.heads(old.get(f) or ""), argmap.heads(new[f])
        for name, head in now.items():
            if not head or name not in was or not was[name] or was[name] == head or "?" in (was[name][0], head[0]):
                continue
            gone = [x for x in was[name][0] if x not in head[0]]
            for kind, _ in head[0]:
                m = re.fullmatch(r"const (\w+) &", kind)
                if m and (kind, _) not in was[name][0]:
                    out.setdefault(m.group(1), []).extend(gone)
    return out


def structs(text, wanted):
    """{name: [(field, is it read as a reference?)]} of the structs of `wanted` (see asked()) in this text that hold pointers, and the edits
    [(start, end, text)] that make references of them"""
    found, edits, seen = {}, [], cppscan.blank(text)
    for m in re.finditer(r"(?m)^struct\s+(%s)\s*\{" % NAME, seen):
        name, end = m.group(1), fields.closing(seen, m.end() - 1)
        if name not in wanted or "*" not in seen[m.end():end]:
            continue
        if name in found:
            raise Refused("two structs are called %s" % name)
        own, at, mine = [], m.end(), []
        for part in seen[m.end():end].split(";"):
            line = part.strip()
            start = at + len(part) - len(part.lstrip())
            at += len(part) + 1
            if not line:
                continue
            if "#" in line:
                raise Refused("an #if stands between the fields of %s" % name)
            if re.search(r"[(=&:]", line):
                raise Refused("%s does more than to store, or holds a reference" % name)
            p = FIELD.fullmatch(line)
            if "*" in line and not p:
                raise Refused("%s: each pointer needs a line of its own: `%s`" % (name, line))
            names = [p.group(4)] if p else [re.findall(NAME, x)[-1] for x in line.split(",")]
            was = []
            if p:
                flat = lambda x: " ".join(re.findall(r"\w+|\*|&", x))  # noqa: E731
                here = flat(p.group(1))
                named = [flat(k) for k, n in wanted[name] if n == p.group(4)]
                was = [k for k in named or [flat(k) for k, _ in wanted[name]] if k in (here + " &", here + " *")]
            turn = bool(was) and all(k.endswith("&") for k in was)
            own += [(n, turn) for n in names]
            if turn:
                star = start + len(p.group(1)) + len(p.group(2))
                mine.append((star, star + 1, "&"))
        if mine:
            found[name] = own
            edits += mine
    return found, edits


def is_place(t):
    """`a`, `a.b->c[i]`, `*a.b`: something that stands somewhere, and whose address is worked out without a call"""
    w = [x[0] for x in t]
    w = w[1:] if w[:1] == ["*"] else w
    if not w or not re.fullmatch(NAME, w[0]) or w[0] in ("sizeof", "new", "true", "false", "nil"):
        return False
    i = 1
    while i < len(w):
        if w[i] in (".", "->", "::") and i + 1 < len(w) and re.fullmatch(NAME, w[i + 1]):
            i += 2
        elif w[i] == "[":
            end = closing(t, len(t) - len(w) + i) - (len(t) - len(w))
            if any(x in ("(", "++", "--") or x.endswith("=") for x in w[i:end]):
                return False
            i = end + 1
        else:
            return False
    return True


def takers(new, found):
    """({short name: [struct or "" of each parameter]}, {(file, first line, last line): {variable: struct}}) of the functions that get such a struct"""
    asks, inside = {}, {}
    for f, text in new.items():
        for g in splits.functions(text):
            t = tokens(g.text)
            short = g.name.split("::")[-1]
            i = next((k for k in range(len(t) - 1) if t[k][0] == short and t[k + 1][0] == "("), None)
            if i is None:
                continue
            kinds, mine = [], {}
            for a, b in parts(t, i + 2, closing(t, i + 1)):
                w = [x[0] for x in t[a:b]]
                s = next((x for x in w if x in found), "")
                if s and (len(w) != 4 or w[0] != "const" or w[2] != "&"):
                    raise Refused("%s has to get %s as `const %s &`" % (g.name, s, s))
                kinds.append(s)
                if s:
                    mine[w[3]] = s
            if mine:
                if short in asks:
                    raise Refused("two functions called %s get such a struct" % short)
                asks[short] = kinds
                inside[f, g.start, g.end] = mine
    return asks, inside


def macros(texts):
    return {n for t in texts for n in re.findall(r"(?m)^[ \t]*#[ \t]*define[ \t]+(%s)\(" % NAME, t)}


def in_file(f, text, found, asks, inside, macro):
    """The edits of one file: [(start, end, text)]"""
    t, out, done = tokens(text), [], set()
    starts = [0] + [m.end() for m in re.finditer("\n", text)]
    line = lambda at: next((k for k in range(len(starts) - 1, -1, -1) if starts[k] <= at), 0) + 1  # noqa: E731
    spans = [(starts[a - 1], starts[b] if b < len(starts) else len(text), mine) for (g, a, b), mine in inside.items() if g == f]
    points = {s: dict(own) for s, own in found.items()}

    def leaf(i):
        """Does a pointer of such a struct stand at i, `p.x`?"""
        if i + 2 >= len(t) or t[i + 1][0] != "." or i and t[i - 1][0] in (".", "->", "::"):
            return False
        mine = next((m for a, b, m in spans if a <= t[i][1] < b), {})
        return points.get(mine.get(t[i][0]), {}).get(t[i + 2][0], False)

    for i, (w, _, _) in enumerate(t):  # the calls first: what they hand on is no use
        if w not in asks or t[i + 1:i + 2] == [] or t[i + 1][0] != "(":
            continue
        given = parts(t, i + 2, closing(t, i + 1))
        for (a, b), s in zip(given, asks[w]):
            if not s or t[a][0] == "const":
                continue  # its own head, or a declaration
            if b - a == 1:
                continue  # the whole struct is handed on: argmap.py asks whether it may be
            a += t[a][0] == s
            if t[a][0] != "{" or closing(t, a) != b - 1:
                raise Refused("line %d: %s has to be written in braces in the call of %s" % (line(t[i][1]), s, w))
            values = parts(t, a + 1, b - 1)
            if len(values) != len(found[s]):
                raise Refused("line %d: %s needs %d values" % (line(t[i][1]), s, len(found[s])))
            for (x, y), (field, pointer) in zip(values, found[s]):
                if not pointer:
                    continue
                if y - x == 3 and leaf(x):
                    done.add(x)  # the pointer that the caller got itself
                    continue
                if t[x][0] != "&" or not is_place(t[x + 1:y]):
                    raise Refused("line %d: `%s` for %s.%s is not the address of a variable, a field or an element" % (line(t[i][1]), " ".join(z[0] for z in t[x:y]), s, field))
                out.append((t[x][1], t[x][2], ""))
    around = []  # is each open bracket one of a macro's?
    for i, (w, a, b) in enumerate(t):
        if w in ("(", "[", "{"):
            around.append(w == "(" and i > 0 and t[i - 1][0] in macro)
        elif w in (")", "]", "}") and around:
            around.pop()
        if not leaf(i) or i in done:
            continue
        after, front = t[i + 3][0], t[i - 1][0]
        if after == "->":
            out.append((t[i + 3][1], t[i + 3][2], "."))
        elif front == "*" and t[i - 2][0] == "(" and after == ")" and (i < 3 or not re.fullmatch(NAME, t[i - 3][0]) or t[i - 3][0] in ("return", "if", "while", "switch")):
            out += [(t[i - 2][1], t[i - 2][2], ""), (t[i - 1][1], t[i - 1][2], ""), (t[i + 3][1], t[i + 3][2], "")]
        elif front == "*" and after not in BINDS:
            if any(around):
                raise Refused("line %d: `*%s.%s` needs brackets around it in the arguments of a macro" % (line(a), w, t[i + 2][0]))
            out.append((t[i - 1][1], t[i - 1][2], ""))
        else:
            raise Refused("line %d: the pointer %s.%s is used as a value: only what it points to may be" % (line(a), w, t[i + 2][0]))
    return out


def one_side(texts, wanted, macro):
    """One version with references for the pointers, and its structs"""
    found, edits = {}, {}
    for f, t in texts.items():
        mine, edits[f] = structs(t, wanted)
        if set(mine) & set(found):
            raise Refused("two structs are called %s" % sorted(set(mine) & set(found))[0])
        found.update(mine)
    if not found:
        return texts, found
    for f, t in texts.items():
        for m in re.finditer(r"(?m)^[ \t]*#[ \t]*define\b(?:.*\\\n)*.*$", t):
            if any(re.search(r"\b%s\b" % s, m.group(0)) for s in found):
                raise Refused("%s: a struct with pointers stands in a macro" % f)
    asks, inside = takers(texts, found)
    out = {}
    for f, text in texts.items():
        for a, b, x in sorted(edits[f] + in_file(f, text, found, asks, inside, macro), reverse=True):
            text = text[:a] + x + text[b:]
        out[f] = text
    return out, found


def as_references(old, new, others):
    """(old, new) with references for the pointers of the structs that this step fills with what was a reference, or None if there are none. A struct
    that an earlier step has made is read so in both versions. Raises Refused."""
    old, new = ({f: (t or "").replace("\r\n", "\n") for f, t in x.items()} for x in (old, new))
    wanted = asked(old, new)
    macro = macros(list(others.values()) + list(old.values()) + list(new.values()))
    now, found = one_side(new, wanted, macro)
    if not found:
        return None
    if any(re.search(r"\boperator\s*&\s*\(\s*(?:void)?\s*\)", cppscan.blank(t)) for t in list(others.values()) + list(new.values()) if "operator" in t):
        raise Refused("a class of src/ has an operator& of its own")
    for s in found:
        if any(re.search(r"\b%s\b" % s, t) for t in others.values()):
            raise Refused("%s stands in a file that this step leaves alone" % s)
    was, before = one_side(old, wanted, macro)
    if any(before[s] != found[s] for s in before):
        raise Refused("a struct that was there changes its fields")
    return was, now
