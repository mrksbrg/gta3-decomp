#!/usr/bin/env python
"""Is `if (IsOneOf(x, A, B, C)) { ... } else switch (x) { ... }` the same as the old switch with the labels A, B and C?

    python tools/refactoring/groupfirst.py [COMMIT]     # the working tree, or a commit

The check of Recipe AA, on since 31 December 2026 by the owner's decision. While ON is False, check() refuses everything.

For each label, and for "no label fits", the check writes down which statements run from the place of the switch to the end of the
function, in the old and in the new code, with every way to choose the #if lines. All these lists have to be the same, word for word. So
the group may stand in the `if`, the rest in a switch, in an `else` or behind the `if`, and `if (!IsOneOf(...)) return;` is read as well.

Refused: a case that runs on into the next one, a `break` or a label in the middle of a case, a goto, a value that is more than a name or a
field of one (it is read twice now), a change anywhere else in the file but the line #include "OneOf.h".
Whatever this tool cannot read, it refuses."""
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import cppscan  # noqa: E402
import oneof  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

ON = True  # since 31 December 2026, by the owner's decision
RECIPE = "AA"
FILES = {"src/control/CarCtrlChooseModel.cpp", "src/core/ControllerTextKeyboard.cpp", "src/skel/events.cpp",
         "src/peds/PlayerProcessStates.cpp", "src/peds/PedSetEntityObjective.cpp", "src/core/CameraCutscene.cpp"}  # only here does the switch go away
MORE = True  # three more files: rule U, the owner's decision of 2 January 2027
if MORE:
    FILES |= {"src/audio/AudioLogicScriptOneShot.cpp", "src/core/CameraTrainNodes.cpp", "src/renderer/SpecialFXLights.cpp"}
LEAVE = {"return", "break", "continue", "goto", "throw"}
DEFAULT = ("default",)
PLACE = re.compile(r"\w+(?: (?:\.|->) \w+)*$")
PLAIN = re.compile(r"\w+(?: (?:\.|->|::) \w+| \[ [^][;]* \])* (?:[-+*/%&|^]?=|\(|\+\+|--)(?= )")
LABEL = re.compile(r"(?:- )?\w+(?: :: \w+)*$|'(?:\\.|[^'\\])'$")


def arguments(t):
    """The parts between the commas that stand in no bracket"""
    out, depth = [[]], 0
    for x in t:
        depth += (x in "({[") - (x in ")}]") if len(x) == 1 else 0
        if x == "," and not depth:
            out.append([])
        else:
            out[-1].append(x)
    return [tuple(a) for a in out]


def until_it_leaves(t):
    """The statements up to and with the first at the top level that leaves, and does it leave?"""
    depth = start = 0
    for i, x in enumerate(t):
        depth += (x in "({[") - (x in ")}]") if len(x) == 1 else 0
        if not depth and x in (";", "}"):
            if t[start] in LEAVE:
                return t[:i + 1], True
            start = i + 1
    return t, False


def unwrapped(t):
    """(the tokens without the brackets around all of them, were there any)"""
    inside = bool(t) and t[0] == "{" and closing(t, 0) == len(t) - 1
    return (unwrapped(t[1:-1])[0] if inside else t), inside


def declares(t):
    """May these statements declare something at their top level? Then their brackets count."""
    depth = start = 0
    for i, x in enumerate(t):
        depth += (x in "({[") - (x in ")}]") if len(x) == 1 else 0
        if not depth and x in (";", "}"):
            if t[start] not in LEAVE | {"if", "for", "while", "do", "else", "switch"} and not PLAIN.match(" ".join(t[start:i + 1])):
                return True
            start = i + 1
    return False


def as_it_stands(t, i, j, leaves):
    """A case that a step leaves where it is, word for word: it may run on into the next one, if that is the same one as before, and
    may end early in the middle. (its words, the labels of the next case if it can run on into it, "as it stands")"""
    if set(t[i:j]) & {"case", "default", "goto"}:
        raise Refused("a label or a goto in the middle of a case")
    labels, k = [], j
    while not leaves and k < len(t) and t[k] in ("case", "default"):
        labels.append(tuple(t[k + 1:t.index(":", k)]) if t[k] == "case" else DEFAULT)
        k = t.index(":", k) + 1
    return t[i:j], tuple(labels), "as it stands"


def cases(t, stays=lambda labels: False):
    """{label: (its statements without the last break, do they leave the function or the loop, had they brackets that count)}
    `stays` says of the labels of a case whether the step leaves it as it stands: then as_it_stands() reads what is refused otherwise."""
    out, labels, i = {}, [], 0
    while i < len(t):
        while i < len(t) and t[i] in ("case", "default"):
            j = t.index(":", i)
            labels.append(tuple(t[i + 1:j]) if t[i] == "case" else DEFAULT)
            i = j + 1
        if not labels:
            raise Refused("something in front of the first case")
        j, depth = i, 0
        while j < len(t) and (depth or t[j] not in ("case", "default")):
            depth += (t[j] in "({[") - (t[j] in ")}]") if len(t[j]) == 1 else 0
            j += 1
        body, had = unwrapped(t[i:j])
        if had is False and body[-2:] == ["break", ";"]:  # { ... } break;
            body, had = unwrapped(body[:-2])
            body = body + ["break", ";"]
        part, leaves = until_it_leaves(body)
        if part != body and body[len(part):] == ["break", ";"]:  # `return x; break;`
            body = part
        if part != body:
            raise Refused("a case with lines that never run")
        runs_on = not leaves and j < len(t) and not re.match(r"(?:(?:case [^:]*(?: :: [^:]+)*|default) : )+break ;$", " ".join(t[j:]))  # into a last `default: break;`
        inner = body[:-2] if body[-2:] == ["break", ";"] and leaves else body
        if stays(labels) and (runs_on or "break" in inner):
            for l in labels:
                if l in out:
                    raise Refused("%s twice" % " ".join(l))
                out[l] = as_it_stands(t, i, j, leaves)
            labels, i = [], j
            continue
        if runs_on:
            raise Refused("a case runs on into the next one")
        if body[-2:] == ["break", ";"] and leaves:
            body, leaves = body[:-2], False
        if set(body) & {"break", "case", "default", "goto"}:
            raise Refused("a break, a label or a goto in the middle of a case")
        had = had and declares(body)
        for l in labels:
            if l in out:
                raise Refused("%s twice" % " ".join(l))
            out[l] = (body, leaves, had)
        labels, i = [], j
    if labels:
        raise Refused("a label without a statement")
    return out


def switch_at(t, i, stays=lambda labels: False):
    """(what it asks for, its cases, the place behind it)"""
    if t[i] != "switch":
        raise Refused("there is no switch")
    a = closing(t, i + 1)
    if t[a + 1] != "{":
        raise Refused("a switch without brackets")
    end = closing(t, a + 1)
    return t[i + 2:a], cases(t[a + 2:end], stays), end + 1


def block_at(t, i):
    """(the statements in brackets, or the one plain statement, that stand here, the place behind them)"""
    if t[i] == "{":
        end = closing(t, i)
        return unwrapped(t[i:end + 1])[0], end + 1
    if t[i] in ("if", "for", "while", "do", "switch", "else", "case", "default"):
        raise Refused("a block without brackets")
    end = t.index(";", i)
    return t[i:end + 1], end + 1


def parted(rest):
    """What stands behind, up to the end of the block, and from there on"""
    depth = 0
    for i, x in enumerate(rest):
        depth += (x in "({[") - (x in ")}]") if len(x) == 1 else 0
        if depth < 0:
            return rest[:i], rest[i:]
    raise Refused("the function has no end")


def ways(found, rest, label):
    """What runs for this label: its statements, and what stands behind if they do not leave"""
    body, leaves, had = found.get(label, found.get(DEFAULT, ([], False, False)))
    inner = parted(rest)[0]
    if leaves:
        return until_it_leaves(body)[0]
    return until_it_leaves((["{"] + body + ["}"] if had and inner and body else body) + inner)[0]


def compare(old, new):
    """How many labels are asked for first"""
    at = [i for i, x in enumerate(new) if x == oneof.NAME and (new[i - 2:i] == ["if", "("] or new[i - 3:i] == ["if", "(", "!"])]
    at = [i for i in at if old[:new.index("if", i - 3)] == new[:new.index("if", i - 3)] and old[new.index("if", i - 3):][:1] == ["switch"]]
    if len(at) != 1:
        raise Refused("there is not one `if (IsOneOf(...))` at the place of a switch")
    k = at[0]
    turned, first = new[k - 1] == "!", new.index("if", k - 3)
    if first and new[first - 1] not in (";", "{", "}"):
        raise Refused("the switch does not stand by itself")
    end = closing(new, k + 1)
    if new[end + 1] != ")":
        raise Refused("the question has a second part")
    value, *labels = arguments(new[k + 2:end])
    if not PLACE.match(" ".join(value)) or not all(LABEL.match(" ".join(l)) for l in labels) or len(set(labels)) != len(labels):
        raise Refused("the value is no plain name, or the labels are not different constants")
    asked, was, behind = switch_at(old, first)
    if tuple(asked) != value:
        raise Refused("the old switch asked for another value")
    rest_was = old[behind:]
    block, i = block_at(new, end + 2)
    if "break" in block:
        raise Refused("a break without its switch")
    if turned:
        if not until_it_leaves(block)[1] or new[i] == "else":
            raise Refused("it goes on where no label fits")
        now = {l: ([], False, False) for l in labels}
        now[DEFAULT] = (block, True, False)
    else:
        now = {}
        if new[i] == "else" and new[i + 1] == "switch":
            asked, now, i = switch_at(new, i + 1)
            if tuple(asked) != value:
                raise Refused("the new switch asks for another value")
        elif new[i] == "else":
            other, i = block_at(new, i + 1)
            if "break" in other:
                raise Refused("a break without its switch")
            now[DEFAULT] = (other, until_it_leaves(other)[1], bool(other) and was.get(DEFAULT, ([], False, False))[2])
        if set(now) & set(labels):
            raise Refused("a label twice")
        now.update({l: (block, until_it_leaves(block)[1], was.get(l, ([], False, False))[2]) for l in labels})
    rest_now = new[i:]
    if "goto" in old + new or parted(rest_was)[1] != parted(rest_now)[1]:
        raise Refused("a goto, or another end")
    if (set(was) ^ set(now)) - {DEFAULT}:
        if not set(now) <= set(was) | {DEFAULT} or (set(was) - set(now)) - {l for l in was if ways(was, rest_was, l) == ways(was, rest_was, DEFAULT)}:
            raise Refused("other labels: " + ", ".join(" ".join(l) for l in sorted(set(was) ^ set(now))[:4]))
    for l in set(was) | set(now) | {DEFAULT}:
        if ways(was, rest_was, l) != ways(now, rest_now, l):
            raise Refused("other statements for " + " ".join(l))
    return len(labels)


def around(text, function):
    lines = text.split("\n")
    return oneof.words(oneof.INCLUDE.sub("", "\n".join(lines[:function.start - 1] + ["@"] + lines[function.end:]) + "\n"))


def check_texts(old, new):
    """(name of the function, labels, ways to choose the #if lines)"""
    was, now = [{f.name: f for f in cppscan.functions(t)} for t in (old, new)]
    changed = [n for n in was if n in now and was[n].text != now[n].text]
    if len(changed) != 1 or list(was) != list(now):
        raise Refused("not one function has changed")
    name = changed[0]
    if around(old, was[name]) != around(new, now[name]):
        raise Refused("something else in the file has changed")
    a, b = [cppscan.blank(f[name].text, True) for f in (was, now)]
    if re.search(r"(?m)^\s*#\s*(?!ifdef|ifndef|if|elif|else|endif)\w", a + "\n" + b):
        raise Refused("a line with a # that is no #if")
    found = commandtable.conditions(a)
    if commandtable.conditions(b) != found or len(found) > commandtable.MOST:
        raise Refused("other #if lines than before, or too many")
    every = [dict(zip(found, v)) for v in itertools.product((False, True), repeat=len(found))]
    count = [compare(split(commandtable.chosen(a, w)), split(commandtable.chosen(b, w))) for w in every]
    return name, max(count), len(every)


def check(both):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}"""
    out = []
    for f, (a, b) in sorted(both.items()):
        try:
            if not ON:
                raise Refused("this recipe is off")
            if f == oneof.HELPER and not a and (b or "").replace("\r\n", "\n") == oneof.HELPER_TEXT:
                continue
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only a .cpp file that was there may change")
            if f not in FILES:
                raise Refused("this recipe is for %s only" % ", ".join(sorted(FILES)))
            name, count, every = check_texts(a.replace("\r\n", "\n"), b.replace("\r\n", "\n"))
            out.append((f, "", "%s: %d labels asked for first, every label runs the same statements, with each of %d ways to choose the #if lines" % (name, count, every)))
        except (Refused, ValueError, IndexError, KeyError, AttributeError) as e:
            out.append((f, str(e) if isinstance(e, Refused) else "can't be read: %r" % e, ""))
    return out if len(out) == 1 else out + [("the step", "one file at a time", "")]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)})
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
