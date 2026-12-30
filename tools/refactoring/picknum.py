#!/usr/bin/env python
"""Does `return PickByMode(CURMODE, { a, b, c });` give what the old switch over the mode gave?

    python tools/refactoring/picknum.py [COMMIT]      # the working tree, or a commit

The check of Recipe Q (PLAYBOOK.md), in force since 30 December 2026 by the owner's decision. step.py and every round ask it through own.py.

    switch(CURMODE) { case 0: case 1: return NewState.Circle; case 2: return NewState.Cross; }  return false;
    return PickByMode(CURMODE, { NewState.Circle, NewState.Circle, NewState.Cross });

The new form works out all values, where the old one worked out one. So a value may only be what does nothing and can always be read:

  - `NewState.X` or `OldState.X`, an int16 field of the pad, or a parameter of the function, a plain number by value;
  - `!!` in front of one of these, or `IsJustDown(a, b)` of two of them, with the one known text of that function;
  - `true` or `false`.

Also, for each way to choose the #if lines:

  - what stands in front of the switch stands in front of the call, word for word, and nothing stands behind it but `return 0;` or `return false;`;
  - the cases are 0, 1, 2, ... without a gap, and each number has the words of its case at its place. No `default`;
  - the helper has exactly the known words, with as many places as there are numbers. For any other number it gives 0;
  - the number is CURMODE, with one of its two known meanings, or a parameter that fits into the helper's one;
  - every value fits into the type of the table, and `!!` in front of the call stands only where the function gives a bool.

One function changes, and outside of it nothing but the new helper. Whatever this tool cannot read, it refuses.
"""
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "Q"
PAD = "src/core/Pad.h"
RANGE = {"bool": (0, 1), "uint8": (0, 255), "int8": (-128, 127), "int16": (-2 ** 15, 2 ** 15 - 1), "uint16": (0, 2 ** 16 - 1), "int32": (-2 ** 31, 2 ** 31 - 1)}
KIND = "|".join(RANGE)
HELPER = re.compile(r"static (%s) (\w+) \( (%s) (\w+) , const \1 \( & (\w+) \) \[ (\d+) \] \) \{ return \4 >= 0 && \4 < ARRAY_SIZE \( \5 \) \? \5 \[ \4 \] : 0 ; \}$" % (KIND, KIND))
PRESSED = "static bool IsJustDown ( int16 now , int16 before ) { return ! ! ( now && ! before ) ; }"
MODES = {"( IsAffectedByController ? Mode : 0 )", "( Mode )"}
STATES = ("NewState", "OldState")


def words(text):
    """The tokens without comments; `!!` always as two of them, however they are cut"""
    return [x for w in split(cppscan.blank(text, True)) for x in (list(w) if w == "!!" else [w])]


def parts(t):
    out, depth = [[]], 0
    for w in t:
        depth += (w in ("(", "[", "{")) - (w in (")", "]", "}"))
        if w == "," and not depth:
            out.append([])
        else:
            out[-1].append(w)
    return out


def parameters(head):
    """{name: type or None} of the head of a function"""
    at = head.index("(")
    given = [p for p in parts(head[at + 1:closing(head, at)]) if p and p != ["void"]]
    return {p[-1]: p[0] if len(p) == 2 and p[0] in RANGE else None for p in given}


def old_values(t):
    """(the words in front, what is asked, {number: its value}) of the function with the switch"""
    if t.count("switch") != 1:
        raise Refused("not one switch")
    at = t.index("switch")
    close = closing(t, at + 1)
    if t[close + 1] != "{":
        raise Refused("a switch without brackets")
    end = closing(t, close + 1)
    if t[end + 1:] not in (["return", "0", ";", "}"], ["return", "false", ";", "}"]):
        raise Refused("behind the switch stands something else than `return 0;` or `return false;`")
    if t[:at].count("{") != t[:at].count("}") + 1 or t[at - 1] not in ("{", "}", ";"):
        raise Refused("the switch stands in a block or behind a condition")
    body, k, waiting, values = t[close + 2:end], 0, [], {}
    while k < len(body):
        if body[k] == "case":
            if not re.match(r"\d+$", body[k + 1]) or body[k + 2] != ":":
                raise Refused("a case that is no plain number")
            waiting.append(int(body[k + 1]))
            k += 3
            continue
        inside = body[k] == "{"
        stop = closing(body, k) if inside else len(body)
        k += inside
        if not waiting or body[k] != "return":
            raise Refused("a case that is more than a return, or a `default`")
        s = body.index(";", k, stop)
        value, k = body[k + 1:s], s + 1
        if body[k:k + 2] == ["break", ";"] and k < stop:
            k += 2
        if inside:
            if k != stop:
                raise Refused("something stands behind the return of a case")
            k += 1
            if body[k:k + 2] == ["break", ";"]:
                k += 2
        for n in waiting:
            if n in values:
                raise Refused("a number twice")
            values[n] = value
        waiting = []
    if waiting:
        raise Refused("a case without a value")
    if sorted(values) != list(range(len(values))) or len(values) < 2:
        raise Refused("the numbers do not go from 0 upwards without a gap")
    return t[:at], t[at + 2:close], values


def new_values(t, helper):
    """(the words in front, what is asked, [values], does `!!` stand in front of the call?)"""
    if t.count(helper) != 1:
        raise Refused("not one call of %s" % helper)
    at = t.index(helper)
    twice = t[at - 2:at] == ["!", "!"]
    front = at - 2 * twice
    close = closing(t, at + 1) if t[at + 1] == "(" else -1
    if t[front - 1] != "return" or t[close + 1:] != [";", "}"]:
        raise Refused("the call is not all that the last line gives back")
    given = parts(t[at + 2:close])
    if len(given) != 2 or given[1][:1] != ["{"] or closing(given[1], 0) != len(given[1]) - 1:
        raise Refused("the call has not a number and the values in braces")
    return t[:front - 1], given[0], parts(given[1][1:-1]), twice


def kind_of(v, given, fields):
    """The type of a value that may be read although its number is not the one; Refused for all others"""
    plain = lambda x: given.get(x[0]) if len(x) == 1 else "int16" if len(x) == 3 and x[0] in STATES and x[1] == "." and x[2] in fields else None  # noqa: E731
    if v in (["true"], ["false"]) or v[:2] == ["!", "!"] and plain(v[2:]):
        return "bool"
    if v[:2] == ["IsJustDown", "("] and closing(v, 1) == len(v) - 1:
        two = parts(v[2:-1])
        if len(two) == 2 and all(plain(x) and fits(plain(x), "int16") for x in two):
            return "bool"
    elif plain(v):
        return plain(v)
    raise Refused("`%s` is no value that can be read for every number" % " ".join(v))


def fits(kind, into):
    return RANGE[into][0] <= RANGE[kind][0] and RANGE[kind][1] <= RANGE[into][1]


def compare(old, new, helper, fields, mode="int16"):
    """The number of values of one function, with one way to choose the #if lines"""
    h = HELPER.match(" ".join(words(helper)))
    if not h:
        raise Refused("the helper does not have the known words")
    table, name, takes, one, other, size = h.groups()
    if one == other or name in (one, other):
        raise Refused("two things of the helper have one name")
    a, b = words(old), words(new)
    front, asked, values = old_values(a)
    same, number, given, twice = new_values(b, name)
    if front != same:
        raise Refused("something in front of the switch has changed")
    if asked != number:
        raise Refused("another number is asked")
    if len(given) != len(values) or len(values) != int(size):
        raise Refused("%d values and %s places for %d numbers" % (len(given), size, len(values)))
    odd = [n for n in sorted(values) if given[n] != values[n]]
    if odd:
        raise Refused("%d gave `%s`, now `%s`" % (odd[0], " ".join(values[odd[0]]), " ".join(given[odd[0]])))
    head = front[:front.index("{")]
    own = parameters(head)
    known = {"CURMODE", "Mode", "IsAffectedByController", "IsJustDown", "ARRAY_SIZE", name, *STATES}
    if set(own) & known or trial.declared("{ " + " ".join(front[len(head) + 1:]) + " }") & (known | set(own)):
        raise Refused("a variable of the function hides a name that the values use")
    asks = mode if asked == ["CURMODE"] else own.get(asked[0]) if len(asked) == 1 else None
    if not asks or not fits(asks, takes):
        raise Refused("the number is neither CURMODE nor a parameter that fits into the helper")
    at = head.index("(")
    of_class = head[at - 3] if head[at - 2] == "::" else ""
    if of_class != "CPad" and any(w in STATES or w == "CURMODE" for v in given + [asked] for w in v):
        raise Refused("NewState, OldState and Mode are known in CPad only")
    kinds = [kind_of(v, own, fields) for v in given]
    for v, k in zip(given, kinds):
        if not fits(k, table):
            raise Refused("`%s` is of type %s and does not fit into a table of %s" % (" ".join(v), k, table))
    gives = [w for w in head[:at - (3 if of_class else 1)] if w not in ("static", "inline")]
    if len(gives) != 1 or gives[0] not in RANGE:
        raise Refused("the function gives back no plain number")
    if twice and gives != ["bool"] and set(kinds) != {"bool"}:
        raise Refused("`!!` changes the number that the function gives back")
    return len(given)


def in_pad(text):
    """The int16 fields of CControllerState, if NewState, OldState and Mode are what this tool takes them for"""
    seen = cppscan.blank(text or "", True)
    m = re.search(r"\bclass\s+CControllerState\s*\{(.*?)\n\};", seen, re.S)
    if not m or not re.search(r"\bCControllerState\s+NewState\s*;", seen) or not re.search(r"\bCControllerState\s+OldState\s*;", seen) or not re.search(r"\bint16\s+Mode\s*;", seen):
        raise Refused("%s is not as this tool knows it" % PAD)
    return {n.strip() for k in re.finditer(r"(?m)^\s*int16\s+([\w\s,]+);", m.group(1)) for n in k.group(1).split(",")}


def around(text, names):
    """The words of the file without these functions, with each #-line as one of them"""
    rows = cppscan.blank(text, True).split("\n")
    for f in cppscan.functions(text):
        if f.name in names:
            rows[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
    return [w for l in rows for w in (["#" + " ".join(split(l.strip()[1:]))] if l.lstrip().startswith("#") else split(l))]


def compare_files(old, new, fields):
    """(name of the function, number of values, ways to choose the #if lines)"""
    was, now = [{}, {}]
    for text, into in (old, was), (new, now):
        for f in cppscan.functions(text):
            if f.name in into:
                into[f.name] = None  # twice: not to be told apart
            else:
                into[f.name] = f.text
    changed = [n for n in was if n in now and was[n] != now[n]]
    if [n for n in was if n not in now] or len(changed) != 1 or not was[changed[0]] or not now[changed[0]]:
        raise Refused("not one function has changed")
    called = [n for n in now if now[n] and "::" not in n and re.search(r"\b%s\s*\(" % n, now[changed[0]]) and HELPER.match(" ".join(words(now[n])))]
    if len(called) != 1 or [n for n in now if n not in was and n != called[0]]:
        raise Refused("there is not one helper with the known words, or there is another new function")
    helper = called[0]
    if was.get(helper, now[helper]) != now[helper]:
        raise Refused("the helper has changed")
    if around(old, {changed[0]}) != around(new, {changed[0]} | ({helper} - set(was))):
        raise Refused("something else in the file has changed")
    if helper not in was and re.search(r"\b%s\b" % helper, cppscan.blank(old)):
        raise Refused("the old text has the name %s already" % helper)
    rows = cppscan.blank(new, True).split("\n")
    places = {f.name: f for f in cppscan.functions(new)}
    if places[helper].start > places[changed[0]].start or sum(bool(re.match(r"\s*#\s*if", l)) - bool(re.match(r"\s*#\s*endif", l)) for l in rows[:places[helper].start - 1]):
        raise Refused("the helper stands behind the function or under an #if")
    modes = [" ".join(split(m.group(1))) for m in re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+CURMODE\b(.*)$", cppscan.blank(new, True))]
    if any(m not in MODES for m in modes) or not modes and "CURMODE" in words(was[changed[0]]):
        raise Refused("CURMODE has another meaning")
    if "IsJustDown" in words(now[changed[0]]) and " ".join(words(now.get("IsJustDown") or "")) != PRESSED:
        raise Refused("IsJustDown does not have the known words")
    a, b = was[changed[0]], now[changed[0]]
    found = commandtable.conditions(a)
    if set(commandtable.conditions(b)) - set(found) or len(found) > commandtable.MOST or re.search(r"(?m)^\s*#\s*(?!ifdef|ifndef|if|elif|else|endif)\w", a + "\n" + b):
        raise Refused("other lines with a # than before, or too many")
    ways = [dict(zip(found, v)) for v in itertools.product((False, True), repeat=len(found))]
    count = [compare(commandtable.chosen(a, w), commandtable.chosen(b, w), now[helper], fields) for w in ways]
    return changed[0], max(count), len(ways)


def check(both, pad):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}. `pad`: the text of Pad.h"""
    out = []
    for f, (a, b) in sorted(both.items()):
        a, b = (a or "").replace("\r\n", "\n"), (b or "").replace("\r\n", "\n")
        try:
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only a .cpp file that was there may change")
            name, count, ways = compare_files(a, b, in_pad(pad))
            out.append((f, "", "%s: %d values, each the words of its number, with each of %d ways to choose the #if lines" % (name, count, ways)))
        except (Refused, ValueError, IndexError, KeyError, AttributeError) as e:
            out.append((f, str(e) if isinstance(e, Refused) else "can't be read: %r" % e, ""))
    return out if len(out) == 1 else out + [("the step", "one file at a time", "")]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)}, guard.git("show", "%s:%s" % (base, PAD)))
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
