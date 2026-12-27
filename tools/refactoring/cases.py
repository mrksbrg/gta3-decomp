#!/usr/bin/env python
"""Is a new member function one whole case of a big switch, word by word? (Recipe C)

    python tools/refactoring/cases.py COMMIT

In the switch, `case A: ... break;` becomes `case A: DoA(x); break;`, or, if the case has a bare `return;`,
`case A: if(!DoA(x)) return; break;`. If every way through it ends in a `return` with a literal, as
in the script files, it becomes `case A: return DoA(x);`. Then this has to hold:

  - the case ends in `break;` or `return;` on every way, so nothing runs on out of it. The one before it may run on
    into it: from there and by its label the same call is reached at the same place;
  - it uses no variable that is declared in the switch, but outside of it: who comes by the label finds it unset;
  - no `goto`, no label, and no `continue` that belongs to a loop around the switch;
  - the function has the same words. Only a `break;` that leaves the switch is `return true;` there and a
    `return;` is `return false;`; without any `return;` the function is void and that `break;` a bare `return;`.
    Where the case returns literals nothing changes at all: no `break;` may leave the switch, the last statement
    is a `return`, and the function has the type of the old one;
  - with an #if in it, each branch is read by itself, since two of them may open the same bracket. All of them have
    to agree on where the case ends and on what each word becomes;
  - if an #if begins in the old function and ends behind it, or the other way round (Script6.cpp), the new function stands under the
    same #ifs as the case, since with another setting the two functions around that #if are one;
  - at most four parameters, which have the names of the variables they get;
  - nothing else in the old function changed.

Whether it still does the same (a parameter that is a copy, for one) is the business of the other checks.
"""

import functools
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402

MOST = 4
WORD = re.compile(r'''\s+|//[^\n]*|/\*.*?\*/|(\#(?:[^\n\\]|\\.)*|"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'|\.?\d(?:[\w.]|[eEpP][+-])*|\w+|::|->|\+\+|--|<<=?|>>=?|&&|\|\||[-+*/%&|^=!<>]=|.)''', re.S)
CLOSES = {"(": ")", "{": "}", "[": "]"}


LITERAL = re.compile(r"-?(?:\d+|0[xX][0-9a-fA-F]+)|-?(?:\d+\.\d*|\.\d+)f?|true|false|nil|NULL")
VALUE = "value"  # what turned() says of a case that returns literals


class Refused(Exception):
    pass


def valued(t):
    """Does a `return` here give a value back? All of them have to give a literal then."""
    found = [t[k + 1:t.index(";", k)] for k, w in enumerate(t) if w == "return"]
    if any(found) and not all(LITERAL.fullmatch("".join(v)) for v in found):
        raise Refused("the case returns a value that is no literal, or only sometimes")
    return any(found)


def words(text):
    return [re.sub(r"\s+", " ", re.sub(r"/\*.*?\*/|//.*", " ", m.group(1))).strip() if m.group(1)[0] == "#" else m.group(1)
            for m in WORD.finditer(text.replace("\r\n", "\n")) if m.group(1)]


def lines_of(text):
    """The line of each of these words, the first one is 0."""
    text = text.replace("\r\n", "\n")
    return [text.count("\n", 0, m.start()) for m in WORD.finditer(text) if m.group(1)]


AWAY = "#"  # a word in a branch that is not read
BRANCH = re.compile(r"# ?(ifdef|ifndef|if|elif|else|endif)\b")
MOST_VERSIONS = 64


def branches(t, part=False):
    """{the place of an #if, an #elif or #else, or an #endif: (number of the #if, number of the branch that ends here or None)}
    `part`: an #if may begin in front of these words, or end behind them. It is not among them then."""
    out, stack, count = {}, [], 0
    for i, w in enumerate(t):
        m = BRANCH.match(w)
        if not m:
            continue
        if m.group(1).startswith("if"):
            stack.append([count, 0, i])
            out[i], count = (count, None), count + 1
        elif not stack and part and m.group(1) == "endif":
            continue
        elif not stack:
            raise Refused("an #%s without its #if" % m.group(1))
        else:
            out[i] = tuple(stack[-1][:2])
            stack[-1][1] += 1
            if m.group(1) == "endif":
                stack.pop()
    if part:
        for no, ended, _ in stack:
            if ended:  # what stands behind its #else ends the function, and so does what stands in front of it
                raise Refused("an #if with an #else that ends behind the function")
        out = {i: x for i, x in out.items() if x[0] not in {no for no, _, _ in stack}}
    elif stack:
        raise Refused("an #if without its #endif")
    return out


def version(t, at, pick):
    """The words with AWAY for those in other branches than `pick`(number of the #if)."""
    out, stack = [], []
    for i, w in enumerate(t):
        if i in at:
            no, ended = at[i]
            if ended is None:
                stack.append((no, 0))
            elif BRANCH.match(w).group(1) == "endif":
                stack.pop()
            else:
                stack[-1] = no, ended + 1
            out.append(w)
        else:
            out.append(w if all(pick(no) == k for no, k in stack) else AWAY)
    return out


def sizes(t, at):
    """The number of ways to read each #if: its branches, and none of them if it has no #else."""
    n, other = {}, set()
    for i, (no, ended) in at.items():
        n[no] = max(n.get(no, 0), 0 if ended is None else ended + 1)
        if BRANCH.match(t[i]).group(1) == "else":
            other.add(no)
    return {no: k + (no not in other) for no, k in n.items()}


def alike(t, part=False):
    """Versions in which every #if is read at its first branch, every one at its second, and so on."""
    at = branches(t, part)
    n = sizes(t, at)
    return [version(t, at, lambda no: min(k, n[no] - 1)) for k in range(max(n.values(), default=1))]


def every(t):
    """Every version, one for each choice of branches."""
    at = branches(t)
    n = sizes(t, at)
    if functools.reduce(lambda a, b: a * b, n.values(), 1) > MOST_VERSIONS:
        raise Refused("the case has too many #ifs to read every one of their branches")
    return [version(t, at, choice.__getitem__) for choice in itertools.product(*(range(n[no]) for no in sorted(n)))]


def past(t, i):
    """The place after the bracket that closes the one at i."""
    depth = 0
    for k in range(i, len(t)):
        depth += (t[k] in CLOSES) - (t[k] in CLOSES.values())
        if not depth:
            return k + 1
    raise Refused("brackets do not match")


def statement(t, i):
    """The place after the statement that begins at i. A preprocessor line is one of its own."""
    if i >= len(t):
        raise Refused("a statement has no end")
    if t[i][0] == "#":
        return i + 1
    if t[i] == "{":
        return past(t, i)
    if t[i] in ("if", "for", "while", "switch"):
        k = body(t, past(t, i + 1))
        if t[i] == "if":
            after = k
            while after < len(t) and t[after][0] == "#":
                after += 1
            if t[after:after + 1] == ["else"]:
                return body(t, after + 1)
        return k
    if t[i] == "do":
        k = body(t, i + 1)
        return past(t, k + 1) + 1
    while t[i] != ";":
        i = past(t, i) if t[i] in CLOSES else i + 1
        if i >= len(t):
            raise Refused("a statement has no end")
    return i + 1


def body(t, i):
    while i < len(t) and t[i][0] == "#":
        i += 1
    return statement(t, i)


def label(t, i):
    """The place after the `case X:` or `default:` at i, or None."""
    if t[i:i + 2] == ["default", ":"]:
        return i + 2
    return t.index(":", i) + 1 if t[i:i + 1] == ["case"] else None


def groups(t, start):
    """[(first label, first statement, end)] of the cases of the switch whose `{` is at `start`."""
    out, i, end = [], start + 1, past(t, start) - 1
    while i < end:
        first = i
        while i < end and (label(t, i) or t[i][0] == "#" and label(t, next((k for k in range(i, end) if t[k][0] != "#"), end))):
            i = label(t, i) or i + 1
        if i == first and not out and t[i][0] != "#":
            raise Refused("the switch does not begin with a case")
        inside = i
        while i < end and not label(t, i):
            i = statement(t, i)
        out.append((first, inside, i))
    return out


def unwrapped(t):
    """The statements of a case without a pair of brackets around them: `{ ... break; }` and `{ ... } break;`."""
    return [t[k] for k in inner(t)]


def inner(t):
    """The places of those words."""
    if t[:1] == ["{"]:
        k = past(t, 0)
        if k == len(t):
            return list(range(1, len(t) - 1))
        if t[k:] in (["break", ";"], ["return", ";"]):
            return list(range(1, k - 1)) + list(range(k, len(t)))
    return list(range(len(t)))


def leaves(t):
    """Is the last statement of these a `break;` or a `return`, on every way?"""
    t, i, last = unwrapped(t), 0, []
    while i < len(t):
        k = statement(t, i)
        last, i = t[i:k] if t[i] != AWAY else last, k
    if last[:1] == ["{"]:
        return leaves(last[1:-1])
    return last[:1] in (["break"], ["return"])


def turned(t):
    """(the words that the new function has to have, does it return bool?) for the statements of a case."""
    return turned_from(t)[:2]


def turned_from(t):
    """The same, and for each of the new words the place of the one it stands for, `true` for its `break`."""
    places, becomes, gives = None, {}, VALUE if valued(t) else "return" in t
    for v in every(t):
        at = inner(v)
        if places not in (None, at):
            raise Refused("the branches of an #if disagree about the brackets around the case")
        places = at
        for k, w in zip(at, turned_version([v[k] for k in at], gives)):
            if v[k] != AWAY and becomes.setdefault(k, w) != w:
                raise Refused("the branches of an #if disagree about what a `%s` leaves" % t[k])
    out, comes_from = [w for k in places for w in becomes[k]], [k for k in places for _ in becomes[k]]
    if not gives and out[-2:] == ["return", ";"]:
        out = out[:-2]
    return out, gives, comes_from[:len(out)]


def turned_version(t, gives):
    """[the words that each word becomes] for one choice of branches."""
    if "goto" in t or any(re.match(r"[A-Za-z_]\w*$", w) and w != "default" and t[k + 1:k + 2] == [":"] and (not k or t[k - 1] in (";", "{", "}", ":", AWAY) or t[k - 1][0] == "#")
                          for k, w in enumerate(t)):
        raise Refused("the case has a goto or a label")
    out = [[w] for w in t]

    def walk(i, end, mine, turn):
        """`mine`: a `break` here leaves the switch; `turn`: a `continue` here belongs to a loop of the case."""
        while i < end:
            if t[i] in ("for", "while", "switch", "do"):
                k = i + 1 if t[i] == "do" else past(t, i + 1)
                stop = body(t, k)
                walk(k, stop, False, turn or t[i] != "switch")
                if t[i] == "do" and t[stop:stop + 1] == ["while"]:
                    stop = past(t, stop + 1)
                i = stop
                continue
            if t[i] == "continue" and not turn:
                raise Refused("the case has a `continue` of a loop around the switch")
            if t[i] == "break" and mine and gives == VALUE:
                raise Refused("the case returns a value, but a `break;` leaves it, too")
            if t[i] == "break" and mine:
                out[i] = ["return", "true"] if gives else ["return"]
            elif t[i] == "return" and gives != VALUE:
                out[i] = ["return", "false"]
            i += 1
    walk(0, len(t), True, False)
    return out


def parameters(t):
    """The names between the brackets of a definition's head."""
    names, depth = [], 0
    for k, w in enumerate(t):
        depth += (w in "([{<") - (w in ")]}>")
        if w == "=":
            raise Refused("a parameter has a default")
        if (w == "," and not depth) or k == len(t) - 1:
            names.append(t[k - 1] if w == "," else w)
    return [] if names == ["void"] else names


DECLARES = re.compile(r"(?:(?:static|const|register|volatile|unsigned|signed|struct|class|enum) )*(?:\w+ :: )*[A-Za-z_]\w*(?: < [^;()]* >)?(?: const)?(?: [*&])* ([A-Za-z_]\w*) (?:[=;,(\[{]|$)")
NO_TYPE = {"return", "break", "continue", "goto", "delete", "new", "throw", "else", "case", "default"}


def declared_beside(a, brace, start, end):
    """The variables that the switch whose `{` is at `brace` declares outside of brackets, but not in the case at
    start:end. They live on in the cases below, without a value for who comes by a label."""
    out, i, last = set(), brace + 1, past(a, brace) - 1
    while i < last:
        if start <= i < end:
            i = end
            continue
        if a[i] == AWAY:
            i += 1
            continue
        k = label(a, i)
        if k:
            i = k
            continue
        k = statement(a, i)
        if a[i] not in ("{", "if", "for", "while", "do", "switch") and a[i][0] != "#":
            words_ = [w for w in a[i:k] if w != AWAY and w[0] != "#"]
            m = DECLARES.match(" ".join(words_))
            if m and not NO_TYPE & set(words_[:2]):  # with `int a, *b = &c;` c counts, too: the careful side
                out |= {m.group(1)} | {w for w, then in zip(words_, words_[1:]) if re.match(r"[A-Za-z_]\w*$", w) and then in ("=", ";", ",", "[", "(")}
        i = k
    return out


def before_next(v, whole, inside, last):
    """The end of a case without an #if behind it whose first word is the next label: `break; #ifdef A case B: ...`.
    `v` reads one branch, `whole` has the words of all."""
    out = last
    while last > inside and (v[last - 1] == AWAY or v[last - 1][0] == "#"):
        last -= 1
        w = BRANCH.match(whole[last])
        then = next((x for x in whole[last + 1:] if x[0] != "#"), "")
        if w and w.group(1) not in ("else", "elif", "endif") and then in ("case", "default"):
            out = last
    return out


def whole_case(a, start, whole=None):
    """(first label, first statement, end) of the case whose statements begin at `start`."""
    found = None
    for s in [i for i, w in enumerate(a) if w == "switch" and i < start]:
        brace = past(a, s + 1)
        if a[brace:brace + 1] != ["{"] or past(a, brace) <= start:
            continue
        all_of_it = groups(a, brace)
        for first, inside, last in all_of_it:
            if inside == start:
                found = first, inside, last, brace
    if not found:
        raise Refused("the call does not stand for a whole case of a switch")
    first, inside, last, brace = found
    last = before_next(a, whole or a, inside, last)
    lost = sorted(declared_beside(a, brace, inside, last) & set(a[inside:last]))
    if lost:
        raise Refused("the case uses `%s`, which the switch declares outside of it" % "`, `".join(lost))
    return first, inside, last


def kind(t):
    """The words of the type that a definition returns: those before `Class::Name(`."""
    k = t.index("(") - 1
    while t[k - 1:k] == ["::"]:
        k -= 2
    return t[:k]


def ends_in_return(t):
    """Is the last statement of a case a `return`, inside its brackets if it has some?"""
    t, i, last = unwrapped([w for w in t if w != AWAY]), 0, []
    while i < len(t):
        k = statement(t, i)
        last, i = t[i:k], k
    return ends_in_return(last[1:-1]) if last[:1] == ["{"] else last[:1] == ["return"]


def compare(old, new, helper, name, pairs=None):
    """The words of the case labels. `old`, `new`: the function with the switch, `helper`: the new one's text.
    `pairs` gets {line of `helper`: lines of `old` whose words it has}, both from 0."""
    a, b, h = words(old), words(new), words(helper)
    at = [k for k, w in enumerate(b) if w == name]
    if len(at) != 1:
        raise Refused("%s has to be called once" % name)
    k, end = at[0], past(b, at[0] + 1)
    given = b[k + 2:end - 1]
    asks = b[k - 3:k] == ["if", "(", "!"]
    hands = not asks and b[k - 1:k] == ["return"]  # the value on: `return DoA(x);`
    start, stop = (k - 3, end + 1) if asks else (k - hands, end)
    if asks and b[end:end + 3] != [")", "return", ";"] or not asks and b[end:end + 1] != [";"]:
        raise Refused("the call is neither `%s(...);` nor `if(!%s(...)) return;`" % (name, name))
    stop = end + 3 if asks else end + 1
    if not hands:
        if b[stop:stop + 2] != ["break", ";"]:
            raise Refused("no `break;` after the call")
        stop += 2
    if a[:start] != b[:start]:
        raise Refused("something else changed in front of the call")
    places = {whole_case(v, start, a) for v in alike(a, part=True)}
    if len(places) != 1:
        raise Refused("the branches of an #if disagree about where the case ends")
    first, inside, last = places.pop()
    if a[last:] != b[stop:]:
        raise Refused("something else changed behind the call, or the call stands for a part of the case")
    if not all(leaves(v) for v in every(a[inside:last])):
        raise Refused("the case may run on into the next one")
    right, gives, comes_from = turned_from(a[inside:last])
    if (gives == VALUE) != hands:
        raise Refused("the case returns literals, so the call is `return %s(...);`" % name if gives == VALUE else "the case returns no literal on every way")
    if not hands and gives != asks:
        raise Refused("the case has a `return;`, so the call is `if(!%s(...)) return;`" % name if gives else "the case has no `return;`, so the function is void")
    k = h.index("(")
    head_end = past(h, k)
    if hands:
        kinds = [[w for w in kind(t) if w not in ("static", "virtual", "inline")] for t in (a, h)]
        if h[head_end:head_end + 1] != ["{"] or kinds[0] != kinds[1]:
            raise Refused("%s has to return `%s`, as the old function, and not be const" % (name, " ".join(kinds[0])))
        if any(not ends_in_return(v) for v in every(a[inside:last])):
            raise Refused("a way through the case does not end in `return`")
    elif h[head_end:head_end + 1] != ["{"] or ("bool" if gives else "void") not in h[:k]:
        raise Refused("%s has to be %s and not const" % (name, "bool" if gives else "void"))
    named = parameters(h[k + 1:head_end - 1])
    if len(named) > MOST:
        raise Refused("%s has %d parameters, at most %d" % (name, len(named), MOST))
    if given != [w for n in named for w in (n, ",")][:-1]:
        raise Refused("the parameters have to have the names of the variables they get")
    ends = {past(v, head_end) for v in alike(h)}
    if len(ends) != 1:
        raise Refused("the branches of an #if disagree about where %s ends" % name)
    got = h[head_end + 1:ends.pop() - 1]
    if got != right:
        n = next((i for i, (x, y) in enumerate(zip(got + [""], right + [""])) if x != y), min(len(got), len(right)))
        raise Refused("not the words of the case: `%s` instead of `%s`" % (" ".join(got[n:n + 8]), " ".join(right[n:n + 8])))
    if pairs is not None:
        theirs, mine = lines_of(old), lines_of(helper)
        for n, k in enumerate(comes_from):
            pairs.setdefault(mine[head_end + 1 + n], set()).add(theirs[inside + k])
    return " ".join(a[first:inside])


def lines_from(before, after, full):
    """{line of `after`, in the new member function `full`: lines of `before` whose words it has}."""
    found = {}
    look(before, after, full, found)
    return found


def lopsided(text):
    """Does an #if begin in front of this function, or end behind it? With another setting the text around it then belongs to it, too."""
    depth = 0
    for w in words(text):
        m = BRANCH.match(w)
        depth += (m.group(1).startswith("if") - (m.group(1) == "endif")) if m else 0
        if depth < 0:
            return True
    return depth > 0


def look(before, after, full, pairs=None):
    """The labels of the case that the new member function `full` stands for. `before`, `after`: the .cpp file."""
    old = {}
    for f in cppscan.functions(before.replace("\r\n", "\n")):
        old.setdefault(f.name, f)
    now = cppscan.functions(after.replace("\r\n", "\n"))
    name = full.split("::")[-1]
    helper = [f for f in now if f.name == full]
    users = [f for f in now if f.name != full and name in words(f.text)]
    if full in old or len(helper) != 1 or len(users) != 1 or users[0].name not in old:
        raise Refused("%s has to be new and called by one function that was there before" % full)
    if users[0].name.split("::")[:-1] != full.split("::")[:-1]:
        raise Refused("%s is not of the class of %s" % (full, users[0].name))
    if lopsided(users[0].text):
        import enums
        text = after.replace("\r\n", "\n")
        call = users[0].start + lines_of(users[0].text)[words(users[0].text).index(name)]
        if enums.around(text, helper[0].start) != enums.around(text, call):
            raise Refused("an #if begins or ends within %s, so %s has to stand under the same #ifs as the case" % (users[0].name, full))
    here = {}
    said = compare(old[users[0].name].text, users[0].text, helper[0].text, name, here)
    if pairs is not None:
        pairs.update({helper[0].start + n: {old[users[0].name].start + k for k in ks} for n, ks in here.items()})
    return said


def check(files, base="HEAD", tip=None):
    """A sentence about the step. Raises Refused."""
    import members
    try:
        inside = members.of(files, base, tip)
    except members.Refused as e:
        raise Refused(str(e))
    units = [f for f in files if f.endswith(".cpp")]
    if len(inside) != 1 or len(units) != 1 or len(files) != 2:
        raise Refused("Recipe C changes one .cpp file and one line of the class's header")
    import splits
    full = "%s::%s" % (inside[0].cls, inside[0].name)
    return "%s is `%s`, word by word" % (full, look(guard.git("show", "%s:%s" % (base, units[0])), splits.text_of(units[0], tip), full))


def is_one(message):
    return "\nRecipe: C\n" in message


def main():
    bad = 0
    for c in sys.argv[1:]:
        try:
            print("ok  %s  %s" % (c, check(guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split(), c + "^", c)))
        except Refused as e:
            bad = 1
            print("REFUSED  %s  %s" % (c, e))
    return bad


if __name__ == "__main__":
    sys.exit(main())
