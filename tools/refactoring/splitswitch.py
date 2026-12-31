#!/usr/bin/env python
"""Does a switch that was split over several functions still do the same for every value?

    python tools/refactoring/splitswitch.py [COMMIT]      # the working tree, or a commit

The check of Recipe X, in force since 29 December 2026 by the owner's decision. The new form: some cases stay, and `default:` hands the value on to a new static function with the other cases:

    switch(option) {                                        static bool
    case A: ...; break;                                     DoOtherOption(CMenuManager *menu, int option)
    default: return DoOtherOption(this, option);            { switch(option) { case B: ...; break; default: <the old default> } return false; }
    }
    return false;

The texts only, so it works on every computer. Outside the function and its new helpers nothing may have changed, whatever the #if lines there say.
Inside, for each way to choose the #if lines:

  - all cases, those that stay and those that went, are the old ones, word for word. Cases that run on into each other stay together, in their order;
  - no value has two cases, the old `default` stands in the last function, and what stood in front of the switch still does;
  - behind the switch: either `default: return Helper(...);` and the helper ends with the same single return as the function, or
    `default: Helper(...); break;`, and then no case that went returns, unless nothing follows the switch;
  - the value is a plain name or a field, so it can be looked at twice, or a call without arguments, such as `car->GetModelIndex()`, of a function
    that sets nothing and calls nothing: nothing happens between the two looks. No case leaves with `continue` or `goto`;
  - the new function may also be a member of the same class, declared by one line in its header, if members.py takes that line as it does for Recipe E.
    Then the cases have to stand there exactly as they did, and nothing is given as `this`;
  - a helper is given variables under their own name and type, and `this`. A variable is handed on by reference if the cases that went could change it and
    somebody sees that (a `static` one always), or if it may have no value yet. `menu->m_x` is the old `m_x` only if m_x is a member of the class and no variable has that name.

Whatever this tool cannot read, it refuses.
"""
import functools
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import early  # noqa: E402
import logic  # noqa: E402
import members  # noqa: E402
import names  # noqa: E402
import rowtable  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402
from rowtable import statement_end, top_level  # noqa: E402

RECIPE = "X"
JUMPS = ("break", "return")
ASSIGN = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "++", "--", "<<", ">>"}
NO_TYPE = {"return", "else", "delete", "new", "case", "goto", "throw", "sizeof"}


# ---------------------------------------------------------------------------
# the file around the function

def spans(text):
    """[(name, first line, behind the last line)] of the functions, counted from 0"""
    return [(f.name, f.start - 1, f.end) for f in cppscan.functions(text)]


def surrounding(text, line):
    """The #if lines that are open at this line"""
    open_ = []
    for l in cppscan.blank(text, True).split("\n")[:line]:
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)", l)
        if m and m.group(1) == "endif":
            open_.pop()
        elif m and m.group(1) in ("else", "elif"):
            open_[-1] += " / " + l.strip()
        elif m:
            open_.append(l.strip())
    return open_


def changed(old, new):
    """(name, old text, new text, {helper: text}) of the one function that has changed"""
    a, b = old.split("\n"), new.split("\n")
    was, now = spans(old), spans(new)
    seen = [n for n, _, _ in was]
    extra = [s for s in now if s[0] not in seen]
    kept = [s for s in now if s[0] in seen]
    if [n for n, _, _ in kept] != seen:
        raise Refused("other functions than before, or in another order")
    if not extra:
        raise Refused("no new function")
    if len({n for n, _, _ in extra}) != len(extra):
        raise Refused("two new functions with one name")
    differ = [(s, t) for s, t in zip(was, kept) if a[s[1]:s[2]] != b[t[1]:t[2]]]
    if len(differ) != 1:
        raise Refused("%d functions have changed, not one" % len(differ))
    s, t = differ[0]
    rest_old = a[:s[1]] + ["<the function>"] + a[s[2]:]
    rest_new, at = [], 0
    for n, first, end in sorted(extra + [t], key=lambda x: x[1]):
        rest_new += b[at:first] + (["<the function>"] if (n, first, end) == t else [])
        at = end
        if (n, first, end) != t and (first > t[1] or surrounding(new, first) != surrounding(new, t[1])):
            raise Refused("%s does not stand in front of the function, under the same #if lines" % n)
    rest_new += b[at:]
    if [l.strip() for l in rest_old if l.strip()] != [l.strip() for l in rest_new if l.strip()]:
        raise Refused("something else in the file has changed")
    if any(re.search(r"\b%s\b" % re.escape(n.split("::")[-1]), cppscan.blank(old, True)) for n, _, _ in extra):
        raise Refused("the name of a new function was there already")
    return s[0], "\n".join(a[s[1]:s[2]]), "\n".join(b[t[1]:t[2]]), {n: "\n".join(b[first:end]) for n, first, end in extra}


# ---------------------------------------------------------------------------
# the cases

def ends(s):
    """Does this statement always leave the switch?"""
    return s[0] in JUMPS or (s[0] == "{" and bool(rowtable.statements(s[1:-1])) and ends(rowtable.statements(s[1:-1])[-1]))


def chunks(inside):
    """[(labels, tokens)]: cases that belong together, because one runs on into the next. None is the label of `default`"""
    out, labels, t, i = [], [], [], 0
    while i < len(inside):
        if inside[i] in ("case", "default"):
            to = inside.index(":", i)
            labels.append(" ".join(inside[i + 1:to]) if inside[i] == "case" else None)
            t += inside[i:to + 1]
            i = to + 1
            continue
        if not labels:
            raise Refused("a statement without a label")
        end = statement_end(inside, i)
        t += inside[i:end]
        if ends(inside[i:end]):
            out.append((labels, t))
            labels, t = [], []
            if inside[i] != "break" and inside[end:end + 2] == ["break", ";"]:
                end += 2  # nothing reaches it
        i = end
    if labels:
        out.append((labels, t + ["break", ";"]))
    if any(w in ("continue", "goto") for _, x in out for w in x):
        raise Refused("a case is left with `continue` or `goto`")
    return out


def read_switch(body, where):
    """(tokens in front, selector, chunks, tokens behind)"""
    at = top_level(body, ("switch",))
    if at is None:
        raise Refused("%s: no switch that stands by itself" % where)
    close = closing(body, at + 1)
    if body[close + 1] != "{":
        raise Refused("%s: a switch without brackets" % where)
    end = closing(body, close + 1)
    return body[:at], body[at + 2:close], chunks(body[close + 2:end]), body[end + 1:]


def of_default(found):
    """(the chunks without the one of `default`, that one or None if it does nothing)"""
    rest = [c for c in found if None not in c[0]]
    own = [c for c in found if None in c[0]]
    if len(own) > 1:
        raise Refused("`default` twice")
    return rest, own[0] if own and own[0][1] != ["default", ":", "break", ";"] else None


def labels_of(found):
    seen = [l for c in found for l in c[0] if l is not None]
    if len(set(seen)) != len(seen):
        raise Refused("a value has two cases")
    return seen


# ---------------------------------------------------------------------------
# the variables

def parameters(head):
    """{name: type tokens} of the parameters of a function head"""
    at = len(head) - 1 - head[::-1].index("(") if head.count("(") == 1 else head.index("(")
    out, part, depth = {}, [], 0
    for w in head[at + 1:closing(head, at)] + [","]:
        depth += (w in "([{<") - (w in ")]}>")
        if w == "," and not depth:
            if part and part != ["void"]:
                if "=" in part or "[" in part or not re.match(r"[A-Za-z_]\w*$", part[-1]) or len(part) < 2:
                    raise Refused("a parameter that can't be read: " + " ".join(part))
                out[part[-1]] = part[:-1]
            part = []
        else:
            part.append(w)
    return out


def locals_of(before):
    """{name: (type tokens, has it a value)} of the variables that are declared in front of the switch, at its own depth"""
    out = {}
    for s in rowtable.statements(before):
        m = re.match(r"((?:const |static |unsigned |struct )*[A-Za-z_]\w*(?: :: \w+)*(?: const)?(?: [*&])*) ([A-Za-z_]\w*) (;|=|,|\(|\[|\{)", " ".join(s))
        if not m or m.group(1).split()[0] in NO_TYPE or s[0] in ("if", "for", "while", "do", "switch", "{"):
            continue
        kind = m.group(1).split()
        if m.group(3) == "[":
            out[m.group(2)] = (None, False)
            continue
        out[m.group(2)] = (kind, m.group(3) in "=({")
        i = depth = 0
        while i < len(s):  # int a, b = 2;
            depth += (s[i] in "([{") - (s[i] in ")]}")
            if s[i] == "," and not depth:
                j = i + 1
                stars = []
                while s[j] in "*&":
                    stars.append(s[j])
                    j += 1
                base = [w for w in kind if w not in ("*", "&")]
                out[s[j]] = (base + stars if s[j + 1] in (";", "=", ",") else None, s[j + 1] == "=")
            i += 1
    return out


def plain(kind):
    return [w for w in kind if w not in ("&", "const", "static")]


def argument(t, i):
    """(the function, the number of the argument from 0) of the call whose argument begins at i; (None, 0) if it is no call"""
    depth = k = 0
    while i:
        i -= 1
        depth += (t[i] in ")]}") - (t[i] in "([{")
        if depth < 0:
            return (t[i - 1], k) if t[i] == "(" and i and re.match(r"[A-Za-z_]", t[i - 1]) else (None, 0)
        k += t[i] == "," and not depth
    return None, 0


def written(t, name, only_reads=lambda function, k: False):
    """Could these tokens change the variable? A call that is given it could, unless `only_reads` knows that the function takes no reference"""
    for i, w in enumerate(t):
        if w != name or (i and t[i - 1] in (".", "->", "::")):
            continue
        last, following = t[i - 1] if i else "", t[i + 1] if i + 1 < len(t) else ""
        if following in ASSIGN or following == "[" or following == "." or last in ("++", "--", "&"):
            return True
        if last in ("(", ",") and following in (")", ","):
            called, k = argument(t, i)
            if called is None or not only_reads(called, k):
                return True
    return False


def as_old(t, pointer, member, own):
    """The tokens of a helper as they stood in the member function"""
    out, i = [], 0
    while i < len(t):
        w, last = t[i], t[i - 1] if i else ""
        free = last not in (".", "->", "::")
        if free and pointer and w == pointer:
            if t[i + 1:i + 2] == ["->"]:
                if t[i + 2] not in member or t[i + 2] in own:
                    raise Refused("%s->%s: no member, or a variable of the function has that name" % (pointer, t[i + 2]))
                out.append(t[i + 2])
                i += 3
                continue
            out.append("this")
        else:
            if free and w in member and w not in own and t[i + 1:i + 2] != ["::"]:
                raise Refused("%s is a member and stands without its object in a new function" % w)
            out.append(w)
        i += 1
    return out


def is_const_type(t, i):
    """Is this word the type in `const CVector &x`, and not the variable in `float * const x`?"""
    return t[i - 1] == "const" and t[i - 2:i - 1] not in (["*"], ["&"]) and i + 1 < len(t) and re.match(r"([A-Za-z_]\w*|&|\*|::|<)$", t[i + 1]) is not None


def enumerators(bodies):
    """The names of the values of the enums in these class bodies, outside of all functions and inner classes"""
    out = set()
    for text in bodies:
        flat = re.sub(r"(?m)^[ \t]*#.*$", "", text)
        for m in re.finditer(r"\benum\b(?:\s+(?:class|struct)\b)?[^;{}()]*\{([^{}]*)\}", flat):
            if not re.match(r"enum\s+(class|struct)\b", m.group(0)) and flat[:m.start()].count("{") == flat[:m.start()].count("}"):
                out |= {w.group(1) for w in (re.match(r"\s*([A-Za-z_]\w*)", part) for part in m.group(1).split(",")) if w}
    return out


def without_class(t, own_class, member, own, old, enums=frozenset()):
    """The tokens of a helper, with `CCarCtrl::Steer(...)` as a member function of CCarCtrl writes it: `Steer(...)`. Without an object
    that compiles only for a static member. A name that the old function itself writes with the class stays as it is, and so
    does one that stands there as anything else than a call: it could be a variable that hides the member. `CMenuManager::LANGUAGE_FRENCH`
    is the value of an enum of the class (`enums`), if the old function declares nothing of that name."""
    written = {old[i + 2] for i in range(len(old) - 2) if own_class and old[i:i + 2] == own_class + ["::"]}
    values = set(enums) - written - own - trial.declared(" ".join(old))
    kept = set(written)
    for last, w, following in zip([""] + old, old, old[1:] + [""]):
        if last not in (".", "->", "::") and (following != "(" or last in ("*", "&", ">") or re.match(r"[A-Za-z_]", last) and last not in ("return", "else")):
            kept.add(w)
    out, i = [], 0
    while i < len(t):
        if own_class and t[i:i + 2] == own_class + ["::"] and (i == 0 or t[i - 1] not in (".", "->", "::", "&")) and \
                t[i + 2] in member and t[i + 2] not in own and t[i + 2] not in kept and t[i + 3:i + 4] == ["("]:
            out.append((t[i + 2],))  # as_old() asks for an object in front of a bare member; this one needs none
            i += 3
            continue
        if own_class and t[i:i + 2] == own_class + ["::"] and t[i - 1:i] not in (["."], ["->"], ["::"], ["&"]) and t[i + 2] in values and t[i + 3:i + 4] not in (["::"], ["("]):
            out.append((t[i + 2],))
            i += 3
            continue
        out.append(t[i])
        i += 1
    return out


# ---------------------------------------------------------------------------
# one way to choose the #if lines

def can_look_twice(selector, pure):
    """A plain name or a field, or a call without arguments of a function that only reads (`pure`)"""
    path = selector[:-2] if selector[-2:] == ["(", ")"] else selector
    if not re.match(r"[A-Za-z_]", selector[0]) or any(w in ("(", ")") or w in ASSIGN for w in path):
        return False
    return path is selector or re.match(r"[A-Za-z_]\w*(?: (?:\.|->) [A-Za-z_]\w*)*$", " ".join(path)) is not None and pure(path[-1])


def compare(name, old, new, helpers, member, only_reads=lambda function, k: False, enums=frozenset(), pure=lambda function: False):
    """The number of cases that went; Refused if a value does something else"""
    a, b = split(cppscan.blank(old, True)), split(cppscan.blank(new, True))
    texts = {n: split(cppscan.blank(t, True)) for n, t in helpers.items()}
    head = a[:a.index("{")]
    if head != b[:b.index("{")]:
        raise Refused("the function has another head")
    before, selector, was, after = read_switch(commandtable.body_of(a), name)
    front, chosen_by, here, behind = read_switch(commandtable.body_of(b), name)
    if front != before or chosen_by != selector or behind != after:
        raise Refused("something else in the function has changed")
    if not can_look_twice(selector, pure):
        raise Refused("the value is no plain name or field, and no call that only reads")
    given, own = parameters(head), locals_of(before)
    kinds = {n: (k, True) for n, k in given.items()}
    if set(kinds) & set(own):
        raise Refused("a variable hides a parameter")
    kinds.update(own)
    kind = [w for w in head[:head.index("(")] if w not in ("static", "inline")]
    own_class = [head[head.index("(") - 3]] if head[head.index("(") - 2] == "::" else []
    if "::" in kind:
        kind = kind[:kind.index("::") - 1]
    else:
        kind = kind[:-1]
    # words in front of the switch that could be variables this tool did not see
    unseen = {before[i] for i in range(1, len(before)) if re.match(r"[A-Za-z_]\w*$", before[i]) and re.match(r"([A-Za-z_]\w*|\*|&|>)$", before[i - 1]) and before[i - 1] not in NO_TYPE and before[i - 1] not in ("*", "&") and not is_const_type(before, i)}
    unseen -= set(kinds)

    total, went, left, pointer_before = [], 0, dict(texts), None
    copied = {}  # variables whose changes somebody sees: the first helper that gets only a copy
    rest, last = of_default(here)
    total += rest
    while True:
        if last is None or last[0] != [None]:
            raise Refused("`default` does not call a new function")
        t = last[1][2:]
        returns = t[0] == "return"
        t = t[1:] if returns else t
        called = t[0] if t[0] in left or not own_class else own_class[0] + "::" + t[0]
        if called not in left:
            break
        inside = "::" in called  # a new member function of the same class
        text = left.pop(called)
        close = closing(t, 1)
        if t[1] != "(" or t[close + 1:] != ([";"] if returns else [";", "break", ";"]):
            raise Refused("`default` does more than to call %s" % called)
        args, part = [], []
        for w in t[2:close] + [","]:
            if w == ",":
                args.append(part)
                part = []
            else:
                part.append(w)
        top = text[:text.index("{")]
        if inside:
            if top[:top.index("(")] != kind + own_class + ["::", t[0]] or top[closing(top, top.index("(")) + 1:] != head[closing(head, head.index("(")) + 1:]:
                raise Refused("%s gives back another type than the function, or only one of them is const" % called)
        elif top[0] != "static" or [w for w in top[1:top.index("(")] if w != "inline"][:-1] != kind:
            raise Refused("%s is not static, or gives back another type" % called)
        takes = parameters(top)
        if len(takes) != len(args) or any(len(x) != 1 for x in args):
            raise Refused("%s is given something else than variables" % called)
        body, pointer, refs, values = commandtable.body_of(text), None, set(), set()
        for (n, k), (x,) in zip(takes.items(), args):
            if inside and (x == "this" or x == pointer_before):
                raise Refused("%s is a member function and has its object already" % called)
            if x == "this" or (went and x == pointer_before):
                if [w for w in k if w != "const"] != (own_class + ["*"]) or n in kinds or n in unseen:
                    raise Refused("%s: `this` arrives as something else" % called)
                pointer = n
                continue
            if x != n or n not in kinds or kinds[n][0] is None or plain(k) != plain(kinds[n][0]):
                raise Refused("%s: %s arrives under another name or type, or is no variable of the function" % (called, x))
            (refs if "&" in k else values).add(n)
        words = {w for i, w in enumerate(body) if not i or body[i - 1] not in (".", "->", "::")}
        missing = words & (set(kinds) | unseen) - refs - values - trial.declared("{ " + " ".join(body) + " }", sure=True)
        if missing:
            raise Refused("%s: %s is a variable of the function and is not handed on" % (called, sorted(missing)[0]))
        hidden = set(kinds) | unseen | set(trial.declared("{ " + " ".join(body) + " }", sure=True))
        if not inside:  # in a member function every word means what it meant
            body = [w[0] if isinstance(w, tuple) else w for w in as_old(without_class(body, own_class, member, hidden, a, enums), pointer, member, set(kinds))]
        first, by, found, tail = read_switch(body, called)
        if first or by != selector:
            raise Refused("%s begins with something else, or looks at another value" % called)
        moved = [w for _, c in found for w in c]
        if returns:
            single = after and after[0] == "return" and len(rowtable.statements(after)) == 1
            if tail != after or not (single or not after and kind != ["void"]):
                raise Refused("%s does not end with the same return as the function" % called)
        else:
            if tail:
                raise Refused("something stands behind the switch of %s" % called)
            if "return" in moved and after:
                raise Refused("a case of %s returns, but the function goes on behind the switch" % called)
            if kind != ["void"]:
                raise Refused("%s gives back something that nobody takes" % called)
        for n in values:
            reference = "&" in kinds[n][0] or "static" in kinds[n][0]  # what it gets here is seen later
            if not kinds[n][1]:
                raise Refused("%s: %s may have no value yet, so hand it on by reference" % (called, n))
            if reference or n in after:
                copied.setdefault(n, called)
            if any(moved[i] == n and moved[i - 1] == "&" and moved[i - 2] in ("(", ",", "=") for i in range(2, len(moved))):
                raise Refused("%s: the address of %s is taken" % (called, n))
        for n, where in copied.items():  # also a copy that an earlier helper got: what a later one writes never comes back through it
            if written(moved, n, only_reads):
                raise Refused("%s: %s could change here or further on and somebody sees it, so hand it on by reference" % (where, n))
        pointer_before = pointer
        rest, last = of_default(found)
        total += rest
        went += sum(len(c[0]) for c in rest)
        onward = last[1][3 if last[1][2] == "return" else 2] if last else ""
        if onward not in left and (own_class + [""])[0] + "::" + onward not in left:
            break
    if left:
        raise Refused("nothing calls %s" % sorted(left)[0])
    if not went:
        raise Refused("no case has gone")
    stay, otherwise = of_default(was)
    labels_of(total)
    if last != otherwise:
        raise Refused("something else happens for every other value")
    mine, old_ones = sorted(" ".join(c[1]) for c in total), sorted(" ".join(c[1]) for c in stay)
    if mine != old_ones:
        lost = [x for x in old_ones if x not in mine] or [x for x in mine if x not in old_ones] or ["a case twice"]
        raise Refused("a case is not the old one: " + lost[0][:160])
    return went


STATICS = True  # may a `static int x = 0;` of the old function go along with the cases that use it? Since 31 December 2026, by the owner's decision
KEPT = re.compile(r"(?m)^\t+static ((?:BOOL|bool|bool8|float|int|u?int(?:8|16|32))) (\w+) = (-?[\w.]+);[ \t]*\n")


def without_statics(old, new):
    """Both texts without the static variables that went along. One has its first value before the program starts and keeps what it gets,
    wherever it stands. So it may go if its declaration has the same words in the one new function, right at its start, if nothing
    that stays behind names it, and if nothing else in the two functions has its name. From then on it is read like a variable of the file."""
    was, now = [{f.name: f for f in cppscan.functions(t)} for t in (old, new)]
    for name, f in was.items():
        for m in KEPT.finditer(f.text):
            line, kept = m.group(0), m.group(2)
            if name not in now or line in now[name].text:
                continue
            word = r"\b%s\b" % kept
            homes = [g for n, g in now.items() if n not in was and line in g.text]
            if not re.match(r"-?[\d.]+f?$|[A-Z][A-Z0-9_]*$|true$|false$", m.group(3)):
                raise Refused("the static variable %s does not begin with a constant" % kept)
            if len(homes) != 1 or re.search(word, cppscan.blank(now[name].text, True)):
                raise Refused("the static variable %s is still used where the switch was, or did not go to one new function" % kept)
            home = homes[0]
            body = home.text[home.text.index("{") + 1:]
            if not re.match(r"(?:\s|\t+static [^;\n]*;)*" + re.escape(line.strip()), body) or len(re.findall(r"\b%s\s*\(" % home.name, cppscan.blank(new, True))) != 2:
                raise Refused("the new function of the static variable %s has it later than at its start, or is called more than once" % kept)
            if any(len(re.findall(r"[\w*&>] +[*&]?%s\s*[=;,\[(]" % kept, cppscan.blank(g.text, True))) != 1 for g in (f, home)):
                raise Refused("something else in the function has the name of the static variable %s" % kept)
            if f.text.count(line) != 1 or home.text.count(line) != 1 or depth_of_ifs(f.text[:m.start()]) or depth_of_ifs(home.text[:home.text.index(line)]):
                raise Refused("the static variable %s stands under an #if" % kept)
            old, new = old.replace(f.text, f.text.replace(line, "")), new.replace(home.text, home.text.replace(line, ""))
            return without_statics(old, new)
    return old, new


def depth_of_ifs(text):
    return len(re.findall(r"(?m)^\s*#\s*if", text)) - len(re.findall(r"(?m)^\s*#\s*endif", text))


def check_texts(old, new, member=lambda cls: set(), only_reads=lambda function, k: False, enums=lambda cls: set(), pure=lambda function: False):
    """(the function, how many cases went at most, the number of ways); Refused if a value does something else"""
    if STATICS:
        old, new = without_statics(old, new)
    name, a, b, helpers = changed(old, new)
    every = "\n".join([b] + list(helpers.values()))
    for t in (a, every):
        for l in t.split("\n"):
            if re.match(r"\s*#\s*(?!ifdef|ifndef|if|elif|else|endif)\w", l):
                raise Refused("another line than #if stands in the function: " + l.strip())
    found = commandtable.conditions(a)
    if set(found) != set(commandtable.conditions(every)):
        raise Refused("other #if conditions than before")
    if len(found) > commandtable.MOST:
        raise Refused("more than %d different #if conditions" % commandtable.MOST)
    names_, values_ = [ask(name.split("::")[0].strip()) if "::" in name else set() for ask in (member, enums)]
    most = ways = 0
    for values in itertools.product((False, True), repeat=len(found)):
        truth = dict(zip(found, values))
        most = max(most, compare(name, commandtable.chosen(a, truth), commandtable.chosen(b, truth), {n: commandtable.chosen(t, truth) for n, t in helpers.items()}, names_, only_reads, values_, pure))
        ways += 1
    return name, most, ways


def twice(cls, base):
    """The bodies of a class without a base class that several headers define, each for its own build. All their members together: the
    compiler sees to it that `menu->x` is one of the right class"""
    out = []
    for where in guard.git("grep", "-l", "-w", "class " + cls, base, "--", "src/*.h").split():
        text = cppscan.blank(guard.git("show", where), True)
        for m in re.finditer(r"\bclass\s+%s\s*([:{])" % cls, text):
            if m.group(1) == ":":
                raise Refused("the class %s can't be read" % cls)
            depth = 0
            for i in range(m.end() - 1, len(text)):
                depth += (text[i] == "{") - (text[i] == "}")
                if not depth:
                    out.append(text[m.end():i])
                    break
    if not out:
        raise Refused("the class %s can't be read" % cls)
    return out


def check(both, base, tip=None):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}"""
    known, out = names.classes(guard.git("rev-parse", base).strip()), []
    try:  # a header may get the declaration of the one new member function
        headers = {m.header for m in members.of(sorted(both), base, tip)}
    except members.Refused as e:
        return [(sorted(both)[0], str(e), "")]
    source = early.Source(guard.git("rev-parse", base).strip(), [])

    def bodies(cls):
        line = known.above(cls)
        return [known.read(c)[1] for c in line] if line else twice(cls, base)

    def member(cls):
        return trial.members(bodies(cls))

    def enums(cls):  # those of the class itself: a class below could hide one of a class above
        return enumerators(bodies(cls)[:1] if known.above(cls) else twice(cls, base))
    for f, (a, b) in sorted(both.items()):
        a, b = (a or "").replace("\r\n", "\n"), (b or "").replace("\r\n", "\n")
        if a == b or f in headers:
            continue
        try:
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only .cpp files that were there may change")
            name, went, ways = check_texts(a, b, member, functools.lru_cache(None)(lambda function, k: logic.takes_a_value(function, k, base)), enums, source.only_reads)
            out.append((f, "", "%s: %d cases went, the same words for every value with each of %d ways to choose the #if lines" % (name, went, ways)))
        except (Refused, ValueError, IndexError, StopIteration, KeyError, AttributeError, UnboundLocalError) as e:
            out.append((f, str(e) if isinstance(e, Refused) else "can't be read: %r" % e, ""))
    return out


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip) if f.startswith("src/")}, base, tip)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if not found or any(why for _, why, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
