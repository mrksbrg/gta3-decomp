"""Recipe P: did a condition move into a function of its own word for word, so that nobody can run it differently?

A step of Recipe P whose lines no run executes may rest on putback.py, as Recipes C and E do, if the step

  * adds one function, static or a member, that does nothing but `return CONDITION;`, and calls it at one place
  * finds the condition at just this place of the old file: a condition used at several places stays refused, as the step
    would merge copies of which no run says that they are the same
  * keeps every word of it, and every #if line in and around it, in their order
  * leaves the order of && and ||: what moved is one operand, or several that stood side by side in one chain, so
    `a || b && c` cannot give `a || b` away. Only brackets that change nothing may come or go
  * hands over only what has the same name in the helper, or `this`
  * has no assignment in the condition, no ++ or --, no random number, and no call that sets anything (callorder.py looks
    through all that is called; what it does not know counts as setting something)

All other checks of a step stay: guard, unset variables, logic.py, the order of calls, and the machine code itself.
"""

import re

import callorder
import cppscan
import guard
import reach
import splits

ASSIGNS = re.compile(r"(?:[-+*/%&|^]|<<|>>)?=$|\+\+$|--$")
OPEN, CLOSE = {"(": ")", "[": "]", "{": "}"}, {")", "]", "}"}
LEFT_OF = {"(", "[", "{", "}", ";", ",", "?", ":", "=", "return"}


def tokens(text):
    """The words of a text without comments; an #if line is one word, `this->` none."""
    out, blank = [], cppscan.blank(text.replace("\r\n", "\n"), True)
    for l in blank.split("\n"):
        if l.lstrip().startswith("#"):
            out.append("#" + " ".join(l.strip()[1:].split()))
        else:
            out += [m.group(0) for m in cppscan.TOKEN_RE.finditer(l)]
    k = 0
    while k + 1 < len(out):
        if out[k] == "this" and out[k + 1] == "->":
            del out[k:k + 2]
        else:
            k += 1
    return out


def partner(t, i):
    """The place of the bracket that closes the one at i"""
    depth = 0
    for k in range(i, len(t)):
        depth += (t[k] in OPEN) - (t[k] in CLOSE)
        if not depth:
            return k
    raise ValueError("a bracket stays open")


def chain(t, sign):
    """`t` cut at each `sign` outside all brackets"""
    out, depth = [[]], 0
    for x in t:
        depth += (x in OPEN) - (x in CLOSE)
        if x == sign and not depth:
            out.append([])
        else:
            out[-1].append(x)
    return out


def shape(t):
    """The order in which a condition is evaluated: ("||", ...), ("&&", ...), ("!", x) or the words of one operand. An #if line
    belongs to the operand before or behind which it stands."""
    t = list(t)
    while t and t[0] == "(" and partner(t, 0) == len(t) - 1:
        t = t[1:-1]
    for sign in ("?", ","):
        if len(chain(t, sign)) > 1:
            return tuple(t)
    for sign in ("||", "&&"):
        parts = chain(t, sign)
        if len(parts) > 1:
            out = [sign]
            for p in parts:
                s = shape(p)
                out += s[1:] if s and s[0] == sign else [s]
            return tuple(out)
    if t[:2] == ["!", "("] and partner(t, 1) == len(t) - 1:
        return "!", shape(t[2:-1])
    return tuple(t)


def region(t, a, b):
    """(start, end) of the whole expression around t[a:b]"""
    depth = 0
    while a and not (not depth and t[a - 1] in LEFT_OF):
        depth += (t[a - 1] in CLOSE) - (t[a - 1] in OPEN)
        a -= 1
    depth = 0
    while b < len(t) and not (not depth and (t[b] in CLOSE or t[b] in (";", ",", "?", ":", "{"))):
        depth += (t[b] in OPEN) - (t[b] in CLOSE)
        b += 1
    return a, b


def places(t, part):
    return [i for i in range(len(t) - len(part) + 1) if t[i:i + len(part)] == part]


def why_not(before, after, sets):
    """What stands in the way, or "". `sets`: a function that says what the call (class, name) sets."""
    import replayed
    fs, gs = splits.functions(before), splits.functions(after)
    old, now = {f.name for f in fs}, {g.name for g in gs}
    new = [g for g in gs if g.name not in old]
    if len(new) != 1 or old - now or len(gs) != len(fs) + 1:
        return "not one new function"
    h, short = new[0], new[0].name.split("::")[-1]
    changed = [(f, g) for f, g in zip(fs, [g for g in gs if g is not h]) if f.name != g.name or f.text != g.text]
    if len(changed) != 1 or changed[0][0].name != changed[0][1].name:
        return "not one changed function"
    f, g = changed[0]
    if tokens(after).count(short) != 2 or tokens(g.text).count(short) != 1:
        return "%s is not called at one place only" % short
    text = replayed.as_member(h, [g.text])
    body = tokens(text[text.index("{") + 1:text.rindex("}")])
    word = next((i for i, x in enumerate(body) if not x.startswith("#")), None)
    if word is None or word or body[0] != "return" or body.count(";") != 1 or ";" not in body or body[-1] != ";" or body.count("return") != 1:
        return "%s does more than to return a condition" % h.name
    moved = body[1:-1]
    odd = [x for x in moved if not x.startswith("#") and ASSIGNS.match(x) and x not in ("==", "!=", "<=", ">=")]
    if odd or {"new", "delete", "?", ",", "{", "["} & set(chain_words(moved)):
        return "the condition has `%s`" % (odd or sorted({"new", "delete", "?", ",", "{", "["} & set(chain_words(moved))))[0]
    try:
        cut = tokens(g.text)
        at = cut.index(short)
        a = at - 2 if cut[at - 1] == "::" else at
        end = partner(cut, at + 1)
        given = [" ".join(p) for p in chain(cut[at + 2:end], ",")] if end > at + 2 else []
        names = [re.search(r"(\w+)\s*(?:\[\w*\]\s*)*$", p.split("=")[0]).group(1) for p in reach.parameters(h)]
    except (ValueError, IndexError, AttributeError):
        return "the call cannot be read"
    if len(given) != len(names) or any(x not in (n, "this") for x, n in zip(given, names)):
        return "it is not given the same names: %s for %s" % (", ".join(given), ", ".join(names))
    was, full = tokens(f.text), cut[:a] + ["("] + moved + [")"] + cut[end + 1:]
    x, y = region(full, a, a + len(moved) + 2)
    left, right = x, len(full) - y
    if was[:left] != full[:left] or was[len(was) - right:] != full[y:] or len(was) - right < left:
        return "something else changed, too"
    try:
        if shape(was[left:len(was) - right]) != shape(full[x:y]):
            return "the condition is not the same word for word, or && and || are evaluated in another order"
    except ValueError:
        return "the condition cannot be read"
    while moved[0] == "(" and partner(moved, 0) == len(moved) - 1:
        moved = moved[1:-1]
    here = places(tokens(before), moved)
    if len(here) != 1:
        return "the condition stands at %d places of the file" % len(here)
    for m in callorder.CALL.finditer(cppscan.blank(re.sub(r"(?m)^\s*#.*", "", text[text.index("{") + 1:text.rindex("}")]))):
        if m.group(2) not in callorder.NO_CALL and m.group(2) not in callorder.QUIET:
            found = sorted(sets(m.group(1) or "", m.group(2)))
            if found:
                return "%s() may set %s" % (m.group(2), ", ".join(found[:3]))
    return ""


def chain_words(t):
    """The words of a condition outside of the brackets of a call or an index, with those of plain brackets"""
    out, k = [], 0
    while k < len(t):
        if t[k] == "(" and k and re.match(r"\w|\]|\)|>$", t[k - 1]) and t[k - 1] not in ("return", "sizeof"):
            inside = t[k + 1:partner(t, k)]
            out += [x for x in inside if x in ("new", "delete", "{", "?")]
            k = partner(t, k) + 1
        elif t[k] == "[":
            k = partner(t, k) + 1
        else:
            out.append(t[k])
            k += 1
    return out


def problems(files, base="HEAD", tip=None):
    """[why this step of Recipe P may not rest on putback.py]"""
    units = [f for f in files if f.endswith(".cpp")]
    if len(units) != 1:
        return ["not a step in one .cpp file"]
    f = units[0]
    before, after = [(t or "").replace("\r\n", "\n") for t in (guard.git("show", "%s:%s" % (base, f)), splits.text_of(f, tip))]
    if not before:
        return ["%s is new" % f]
    known = callorder.effects(guard.git("rev-parse", base).strip())
    why = why_not(before, after, lambda owner, name: known.of(owner, name, f)[0])
    return ["%s: %s" % (f, why)] if why else []
