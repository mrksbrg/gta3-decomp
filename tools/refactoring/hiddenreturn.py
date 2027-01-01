#!/usr/bin/env python3
"""Writes out the calls of macros that hide a jump, for the comparison of a step.

    #define LINE(text) \\
        do { \\
            if(counter == row){ \\
                Show(text); \\
                return 0; \\
            } counter++; \\
        } while(0)

logic.py sees `LINE("A");` as one call, and the `return` in it not at all. With the switch on, logic.py
compares both versions with the text of such a macro in place of its calls, as the compiler reads them.
Nothing in src/ is changed, and all other rules stay as they are. It is only for macros

  - with parameters, and `return`, `goto`, `break` or `continue` in their text,
  - that the file itself defines, under no #if inside the file's own code, and not again before `#undef`,
  - whose definition the step leaves as it is (logic.other_macros() refuses it otherwise).

A file with such a macro in which one call cannot be read is refused, not skipped.
"""
import re

import cppscan

ON = True  # rule H, the owner's decision of 1 January 2027

DEFINE = re.compile(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)\(([^()]*)\)((?:.*\\\n)*.*)$")
JUMP = re.compile(r"\b(?:return|goto|break|continue)\b")
WORD = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|##|#|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|\s+|.', re.S)


class Refused(Exception):
    pass


def arguments(seen, at):
    """([(start, end)] of the arguments, place behind the closing bracket). `seen` has neither comments nor strings."""
    deep, start, out = 0, at + 1, []
    for i in range(at, len(seen)):
        c = seen[i]
        if c == "(":
            deep += 1
        elif c == ")":
            deep -= 1
            if not deep:
                return out + [(start, i)], i + 1
        elif c == "," and deep == 1:
            out.append((start, i))
            start = i + 1
    raise Refused("a call of a macro has no end")


def filled(body, names, given):
    """The text of the macro with the arguments in it, as the compiler does it: `#` makes a string, `##` joins."""
    words = [w for w in WORD.findall(body) if not w.isspace() or w]
    out, i = [], 0
    while i < len(words):
        w = words[i]
        if w == "##":
            while out and out[-1].isspace():
                out.pop()
            i += 1
            while i < len(words) and words[i].isspace():
                i += 1
            if not out or i >= len(words) or words[i] in ("#", "##"):
                raise Refused("`##` with nothing to join")
            out.append(given.get(words[i], words[i]))
        elif w == "#":
            raise Refused("a macro that hides a jump makes a string of an argument")
        else:
            out.append(given.get(w, w))
        i += 1
    return "".join(out)


def macros(text):
    """[(name, parameters, body, start of its range, end)] of the macros with a hidden jump"""
    seen, out = cppscan.blank(text, True), []
    for m in DEFINE.finditer(seen):
        if not JUMP.search(cppscan.blank(m.group(3))):
            continue
        name, names = m.group(1), [p.strip() for p in m.group(2).split(",")] if m.group(2).strip() else []
        if any(not re.match(r"[A-Za-z_]\w*$", p) for p in names) or len(set(names)) != len(names):
            raise Refused("the macro %s has parameters that cannot be read" % name)
        rest = re.compile(r"(?m)^[ \t]*#[ \t]*(undef|define)[ \t]+%s\b" % name).search(seen, m.end())
        if rest and rest.group(1) == "define":
            raise Refused("the macro %s is defined again" % name)
        lines = [re.match(r"[ \t]*#[ \t]*(if|endif)", l) for l in seen[:m.start()].split("\n")]
        opened = []
        for n, l in enumerate(lines):
            if l and l.group(1) == "if":
                opened.append(n)
            elif l and opened:
                opened.pop()
        inside = [f for f in cppscan.functions(text) if f.start <= seen.count("\n", 0, m.start()) + 1 <= f.end]
        if any(n + 1 >= f.start for n in opened for f in inside):
            raise Refused("the macro %s stands under an #if in a function" % name)
        out.append((name, names, " ".join(m.group(3).replace("\\\n", " ").split()), m.end(), rest.start() if rest else len(text)))
    return out


def written_out(text):
    """The text with the calls of such macros written out. All lines keep their numbers."""
    if not text or "#" not in text:
        return text
    text = text.replace("\r\n", "\n")
    found = macros(text)
    for name, names, body, _, _ in found:
        if any(re.search(r"\b%s\b" % other[0], body) for other in found):
            raise Refused("the macro %s uses a macro that hides a jump" % name)
    at = []
    seen = cppscan.blank(text)
    for name, names, body, start, end in found:
        for m in re.compile(r"\b%s\b" % name).finditer(seen, start, end):
            row = seen[seen.rfind("\n", 0, m.start()) + 1:m.start()]
            if re.match(r"[ \t]*#", row):
                raise Refused("the macro %s stands in a line with #" % name)
            bracket = re.compile(r"\s*\(").match(seen, m.end())
            if not bracket:
                raise Refused("the macro %s stands without a call" % name)
            places, behind = arguments(seen, bracket.end() - 1)
            call = text[m.start():behind]
            if re.search(r"(?m)^[ \t]*#", seen[m.start():behind]):
                raise Refused("an #if in a call of the macro %s" % name)
            if any(re.search(r"\b%s\b" % o[0], seen[bracket.end():behind]) for o in found):
                raise Refused("such a macro in a call of the macro %s" % name)
            values = [" ".join(cppscan.blank(text, True)[a:b].split("\n")).strip() for a, b in places]
            if not names and values == [""]:
                values = []
            if len(values) != len(names):
                raise Refused("a call of the macro %s has %d arguments" % (name, len(values)))
            new = filled(body, names, dict(zip(names, values)))
            at.append((m.start(), behind, new + "\n" * call.count("\n")))
    for a, b, new in sorted(at, reverse=True):
        text = text[:a] + new + text[b:]
    return text
