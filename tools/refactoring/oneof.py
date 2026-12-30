#!/usr/bin/env python
"""Is IsOneOf(x, A, B, C) the same as the old x == A || x == B || x == C?

    python tools/refactoring/oneof.py [COMMIT]      # the working tree, or a commit

The check of Recipe O (playbook.md). step.py and every round ask it through own.py. Every new call is written out again:

    IsOneOf(x, A, B, C)      ( x == A || x == B || x == C )
    ! IsOneOf(x, A, B, C)    ( x != A && x != B && x != C ), and !( x == A || ... ) in the old text is written like this, too

Then the whole file has to have its old words in the old order, the lines of every #if included. Only brackets around such a chain may
come or go, and only where they change nothing: never beside an operator that binds as tightly as the chain or tighter. So a chain that
had an && beside it without brackets of its own does not pass.

The call reads x and all the constants once, before it compares; the old chain read them one by one and stopped at the first that fits.
That is no difference if reading them does nothing, so x may be made of names, numbers, `.`, `->`, `[ ]` and `::` only, and A, B, C of
names, whole numbers, `::` and a sign: no call, no change, no field behind a pointer. A name that is a macro has to stand for one word or
have brackets around it, or it would mean something else as an argument. The helper has exactly the text below.

Whatever this tool cannot read, it refuses.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "O"
LEAST = 3  # constants
NAME = "IsOneOf"
HELPER = "src/core/OneOf.h"
HELPER_TEXT = """#pragma once

// Is the value one of these? For what would be a long chain of == and ||.
template<typename T, typename First>
inline bool
IsOneOf(const T &value, const First &first)
{
	return value == first;
}

template<typename T, typename First, typename... Others>
inline bool
IsOneOf(const T &value, const First &first, const Others &... others)
{
	return value == first || IsOneOf(value, others...);
}
"""
INCLUDE = re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]*"OneOf.h"[ \t]*\n')
WORD = re.compile(r"[A-Za-z_]\w*$")
KEYWORDS = set("return case sizeof new delete throw else do goto operator".split())
WHOLE = re.compile(r"(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*$|'(?:\\.|[^'\\])'$")
# what may stand beside a chain whose brackets go: nothing here binds as tightly as the operator of the chain
LEFT = {"(", "return", "=", ",", "{", ";", "?", ":", "||"}
RIGHT = {")", ";", ",", "}", "?", ":", "||"}


def words(text):
    """The tokens of a file without comments; a line that begins with # is one token"""
    out, lines, n = [], cppscan.blank(text, True).split("\n"), 0
    code = []
    while n < len(lines):
        if re.match(r"\s*#", lines[n]):
            whole = lines[n]
            while whole.rstrip().endswith("\\") and n + 1 < len(lines):
                n += 1
                whole = whole.rstrip()[:-1] + " " + lines[n]
            out += split("\n".join(code))
            code = []
            out.append("#" + " ".join(split(whole.strip()[1:])))
        else:
            code.append(lines[n])
        n += 1
    return out + split("\n".join(code))


def parts(t):
    """The tokens between two brackets, cut at the commas that stand in no brackets of their own"""
    out, depth = [[]], 0
    for w in t:
        depth += (w in "({[") - (w in ")}]") if len(w) == 1 else 0
        if w == "," and not depth:
            out.append([])
        else:
            out[-1].append(w)
    return out


def value(t):
    """Raises Refused if reading this twice, or once, could make a difference"""
    odd = [w for w in t if not (WORD.match(w) and w not in KEYWORDS or WHOLE.match(w) or w in (".", "->", "[", "]", "::"))]
    if not t or odd or not WORD.match(t[0]) and t[0] != "::":
        raise Refused("the value is more than a variable or a field: " + " ".join(t[:12]))


def constant(t):
    inner = t[1:] if t[:1] == ["-"] else t
    names, colons = inner[0::2], inner[1::2]
    if len(inner) == 1 and WHOLE.match(inner[0]) or names and len(names) == len(colons) + 1 and set(colons) <= {"::"} and all(WORD.match(w) and w not in KEYWORDS for w in names):
        return
    raise Refused("no plain constant: " + " ".join(t[:12]))


def written_out(t):
    """(the tokens with every call written out, the names in the calls, the number of calls)"""
    out, names, calls, i = [], set(), 0, 0
    while i < len(t):
        if t[i].startswith("#") and re.search(r"\b%s\b" % NAME, t[i]):
            raise Refused("%s in a macro or an #if" % NAME)
        if t[i] != NAME:
            out.append(t[i])
            i += 1
            continue
        if t[i + 1:i + 2] != ["("] or out and out[-1] in ("::", ".", "->", "&"):
            raise Refused("%s is not called" % NAME)
        end = closing(t, i + 1)
        first, *others = parts(t[i + 2:end])
        value(first)
        if len(others) < LEAST:
            raise Refused("only %d constants, the recipe is for %d or more" % (len(others), LEAST))
        for o in others:
            constant(o)
        if len({" ".join(o) for o in others}) != len(others):
            raise Refused("a constant twice")
        names |= {w for w in t[i + 2:end] if WORD.match(w)}
        turned = bool(out) and out[-1] == "!"
        if turned:
            out.pop()
        chain = []
        for o in others:
            chain += ([("&&" if turned else "||")] if chain else []) + first + ["!=" if turned else "=="] + o
        out += ["("] + chain + [")"]
        calls += 1
        i = end + 1
    return out, names, calls


def operators(t):
    """The operators that stand between the parts of an expression, outside of all brackets in it"""
    out, depth = [], 0
    for w in t:
        if w in ("(", "[", "{"):
            depth += 1
        elif w in (")", "]", "}"):
            depth -= 1
        elif not depth and (w in (",", "?", ":", ";", "&&", "||") or re.match(r"[-+*/%&|^]?=$", w) or w.startswith("#")):
            out.append(w)
    return out


def turned(t):
    """!( a == b || c == d ) as ( a != b && c != d ), where all parts are comparisons of plain names"""
    out, i = [], 0
    while i < len(t):
        if t[i] == "!" and t[i + 1:i + 2] == ["("]:
            end = closing(t, i + 1)
            inside = t[i + 2:end]
            if inside.count("==") == inside.count("||") + 1 > 1 and all(w in ("==", "||", ".", "->", "[", "]", "::", "-") or WORD.match(w) or WHOLE.match(w) for w in inside) \
                    and all(p.count("==") == 1 for p in cut(inside, "||")):
                out += ["("] + [{"==": "!=", "||": "&&"}.get(w, w) for w in inside] + [")"]
                i = end + 1
                continue
        out.append(t[i])
        i += 1
    return out


def cut(t, by):
    out = [[]]
    for w in t:
        if w == by:
            out.append([])
        else:
            out[-1].append(w)
    return out


def beside(t, gone, at, step):
    """All words that may stand beside this place, whichever #if lines are chosen; "" for the end of the file"""
    enter, leave = ("#if", "#endif") if step > 0 else ("#endif", "#if")
    out, i = set(), at

    def onwards(i):
        i += step
        while i in gone:
            i += step
        return i, t[i] if 0 <= i < len(t) else ""
    while True:
        i, w = onwards(i)
        if not w.startswith("#"):
            return out | {w}
        inside = w.startswith(enter)  # a whole group stands here. Otherwise we are in a branch, and leave it
        if inside or w.startswith("#el"):
            depth = 1
            while depth:
                j, w = onwards(i)
                if not w:
                    return out | {""}
                if inside and t[i].startswith("#") and not w.startswith("#"):
                    out.add(w)  # at the edge of one of its branches
                depth += w.startswith(enter) - w.startswith(leave)
                i = j


def plain(t):
    """Without the brackets around a chain of || or of && that change nothing"""
    t, i = list(t), 0
    pairs, stack = [], []
    for i, w in enumerate(t):
        if w == "(":
            stack.append(i)
        elif w == ")":
            if not stack:
                raise Refused("brackets that don't match")
            pairs.append((stack.pop(), i))
    gone = set()
    for a, b in sorted(pairs, key=lambda p: p[0] - p[1]):  # from the outside to the inside
        kinds = set(operators(t[a + 1:b]))
        if kinds != {"||"} and kinds != {"&&"}:
            continue
        also = {"&&"} if kinds == {"&&"} else set()
        # `f (a || b)`, `if (a || b)`: these brackets belong to the word in front of them
        if beside(t, gone, a, -1) <= LEFT | also and beside(t, gone, b, 1) <= RIGHT | also:
            gone |= {a, b}
    return plain([w for i, w in enumerate(t) if i not in gone]) if gone else t  # again: ((a || b)) has lost only the inner ones


def loose_macros(names, tip=None):
    """The names that are macros and stand for more than one word, without brackets around it"""
    if not names:
        return []
    said = guard.git("grep", "-hE", r"^[ \t]*#[ \t]*define[ \t]+(%s)([ \t(]|$)" % "|".join(sorted(names)), *([tip] if tip else []), "--", "src") or ""
    out = []
    for l in cppscan.blank(said, True).split("\n"):
        m = re.match(r"\s*#\s*define\s+(\w+)(\(?)(.*)", l)
        if not m:
            continue
        t = split(m.group(3))
        whole = len(t) == 1 or t[:1] == ["-"] and len(t) == 2 or t[:1] == ["("] and closing(t, 0) == len(t) - 1
        if m.group(2) or not whole:
            out.append(m.group(1))
    return sorted(set(out))


def compare(old, new):
    """(the names in the calls, the number of new calls); Refused if the texts are not the same"""
    if INCLUDE.search(new) and not INCLUDE.search(old):
        new = INCLUDE.sub("", new, 1)
    a, _, before = written_out(words(old))
    b, names, calls = written_out(words(new))
    if calls <= before:
        raise Refused("no new call of %s" % NAME)
    a, b = plain(turned(a)), plain(turned(b))
    if a != b:
        n = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
        raise Refused("not the old words: `%s` was `%s`" % (" ".join(b[max(n - 4, 0):n + 8]), " ".join(a[max(n - 4, 0):n + 8])))
    return names, calls - before


def check(both, tip=None):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}"""
    out, some = [], False
    for f, (a, b) in sorted(both.items()):
        a, b = (a or "").replace("\r\n", "\n"), (b or "").replace("\r\n", "\n")
        if f == HELPER:
            out.append((f, "" if b == HELPER_TEXT else "not the text that oneof.py knows", "the helper is as expected"))
            continue
        try:
            if not a or not b:
                raise Refused("only files that were there may change")
            names, calls = compare(a, b)
            bad = loose_macros(names, tip)
            if bad:
                raise Refused("a macro without brackets around it: " + ", ".join(bad))
            some = True
            out.append((f, "", "%d chain%s, written out again the file has its old words in the old order, in every #if branch" % (calls, "s" * (calls != 1))))
        except (Refused, ValueError, IndexError) as e:
            out.append((f, str(e) if isinstance(e, Refused) else "can't be read: %r" % e, ""))
    return out if some or any(w for _, w, _ in out) else out + [("the step", "no chain has changed", "")]


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)}, tip)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
