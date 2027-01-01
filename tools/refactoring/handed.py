#!/usr/bin/env python
"""May functions that differ only in the one function they call share their body, which gets that function handed in?

    python tools/refactoring/handed.py [COMMIT]     # the working tree, or a commit

The check of Recipe CC, on since 1 January 2027 by the owner's decision. While ON is False, check() refuses everything.

    static bool AnyOutside(CEntity *e) { for(...) if(IsOutside(e, i)) return true; return false; }
    static bool AnyInside(CEntity *e)  { for(...) if(IsInside(e, i)) return true; return false; }

    static bool AnySphere(CEntity *e, bool (*test)(CEntity*, int)) { for(...) if(test(e, i)) return true; return false; }
    static bool AnyOutside(CEntity *e) { return AnySphere(e, IsOutside); }
    static bool AnyInside(CEntity *e)  { return AnySphere(e, IsInside); }

The new body is read once for each old function: with the parameters and the handed-in function that the call gives, it is word for word the
old body. Each parameter has the type of the variable that it gets, each old function gives its own parameters only, each once, and the
handed-in function has exactly the parameters and the result that the new one asks for, so every value is converted as before.

Refused: a `static` variable in the body, which the functions would share; an #if in one of them, or around only some of them; a name that
means a member in the old class and something else outside it; a function that exists twice, is a macro, or is used in another way than
to call it; a change anywhere else. Whatever this tool cannot read, it refuses."""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argmap  # noqa: E402
import callorder  # noqa: E402
import cppscan  # noqa: E402
import oneof  # noqa: E402
import splits  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

ON = True  # since 1 January 2027, by the owner's decision
RECIPE = "CC"
NAME = r"[A-Za-z_]\w*"
LEAST = 2


def commas(t):
    """The parts between the commas that stand in no bracket"""
    out, depth = [[]], 0
    for x in t:
        depth += (x in ("(", "{", "[")) - (x in (")", "}", "]"))
        if x == "," and not depth:
            out.append([])
        else:
            out[-1].append(x)
    return [] if out in ([[]], [["void"]]) else out


def parted(text, name):
    """(words in front of the parameters, [words of each parameter], words of the body) of a function"""
    t = split(cppscan.blank(text, True))
    short = name.split("::")[-1]
    i = next((k for k in range(len(t) - 1) if t[k] == short and t[k + 1] == "("), None)
    if i is None:
        raise Refused("%s can't be read" % name)
    end = closing(t, i + 1)
    if t[end + 1] != "{" or t[-1] != "}":
        raise Refused("%s can't be read" % name)
    return t[:i], commas(t[i + 2:end]), t[end + 1:]


def named(p):
    """(type, name) of the words of a parameter"""
    try:
        kind, name = argmap.parameter(p)
    except argmap.Refused as e:
        raise Refused(str(e))
    return argmap.like(kind), name


def result(front, name):
    """The type that a function gives back, without `static` and its class"""
    front = [x for x in front if x not in ("static", "inline")]
    while len(front) > 1 and front[-1] == "::":
        front = front[:-2]
    return argmap.like(" ".join(front))


def stacks(text):
    """{line: the #if lines around it}"""
    out, now = {}, []
    for n, l in enumerate(cppscan.blank(text, True).split("\n"), 1):
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b", l)
        if m and m.group(1).startswith("if"):
            now = now + [" ".join(l.split())]
        elif m and m.group(1) == "endif":
            now = now[:-1]
        elif m:
            now = now[:-1] + [(now[-1] if now else "") + " | " + " ".join(l.split())]
        out[n] = tuple(now)
    return out


def class_bodies(cls, src):
    """The bodies of a class and of all it is made from"""
    out, todo, seen = [], [cls], set()
    while todo:
        c = todo.pop()
        if c in seen:
            continue
        seen.add(c)
        found = 0
        for f, t in src.items():
            if c not in t:
                continue
            code = cppscan.blank(t)
            for m in re.finditer(r"\b(?:class|struct)\s+%s\b([^;{}()]*)\{" % re.escape(c), code):
                found += 1
                depth, i = 0, m.end() - 1
                while i < len(code):
                    depth += (code[i] == "{") - (code[i] == "}")
                    if not depth:
                        break
                    i += 1
                out.append(code[m.end():i])
                todo += [x for x in re.findall(NAME, m.group(1)) if x not in ("public", "private", "protected", "virtual", "final")]
        if not found:
            raise Refused("the class %s is not to be found" % c)
    return out


def in_the_open(t, i):
    """Does the word at i stand for itself, and not for a part of something?"""
    return not i or t[i - 1] not in (".", "->", "::")


def without_class(t, cls, inside):
    """The words without `cls ::` in front of a member"""
    out, i = [], 0
    while i < len(t):
        if t[i] == cls and in_the_open(t, i) and t[i + 1:i + 2] == ["::"] and i + 2 < len(t) and t[i + 2] in inside:
            i += 2
            out.append(t[i])
        else:
            out.append(t[i])
        i += 1
    return out


def handed_in(p):
    """(result, [types], name) of a parameter `bool (*test)(CEntity *, int)`, or None"""
    if "(" not in p:
        return None
    i = p.index("(")
    if p[i + 1:i + 2] != ["*"] or not re.fullmatch(NAME, p[i + 2]) or p[i + 3:i + 5] != [")", "("] or closing(p, i + 4) != len(p) - 1:
        raise Refused("a parameter is no plain function")
    return argmap.like(" ".join(p[:i])), [named(x)[0] for x in commas(p[i + 5:-1])], p[i + 2]


def function_called(name, cls, text, src):
    """(result, [types]) of the one function of this name"""
    short = name.split("::")[-1]
    found = [(f, g) for f, t in src.items() if short in t and f.endswith((".cpp", ".h")) for g in splits.functions(t) if g.name.split("::")[-1] == short]
    if len(found) != 1:
        raise Refused("there is not one function called %s" % short)
    g = found[0][1]
    owner = g.name.rpartition("::")[0]
    if "::" in name and name != g.name or "::" not in name and owner and owner != cls:
        raise Refused("%s is not %s" % (name, g.name))
    if owner and sum(len(re.findall(r"\b%s\s*\(" % short, b)) for b in class_bodies(owner, src)) != 1:
        raise Refused("%s has more than one %s" % (owner, short))
    if any(re.search(r"(?m)^[ \t]*#[ \t]*define[ \t]+%s\b" % short, t) for t in src.values() if short in t):
        raise Refused("%s is a macro" % short)
    front, given, _ = parted(g.text, g.name)
    return g, result(front, g.name), [named(p)[0] for p in given]


def compare(was, now, helper, src, text):
    """Is the old function the new one with what its call gives? -> the name of the function that it hands in"""
    front, given, body = parted(was.text, was.name)
    if parted(now.text, now.name)[:2] != (front, given):
        raise Refused("the head of %s has changed" % was.name)
    cls = was.name.rpartition("::")[0]
    call = parted(now.text, now.name)[2][1:-1]
    hfront, hgiven, hbody = parted(helper.text, helper.name)
    back = result(front, was.name)
    if result(hfront, helper.name) != back:
        raise Refused("%s gives back something else than %s" % (helper.name, was.name))
    call = call[1:] if call[:1] == ["return"] and back != ["void"] else call if back == ["void"] else []
    if call[:2] != [helper.name, "("] or call[-2:] != [")", ";"] or closing(call, 1) != len(call) - 2:
        raise Refused("%s does more than to call %s" % (was.name, helper.name))
    values = commas(call[2:-2])
    if len(values) != len(hgiven):
        raise Refused("%s gives %d arguments to %s" % (was.name, len(values), helper.name))
    own = {n: k for k, n in map(named, given)}
    put, handed = {}, None
    for p, v in zip(hgiven, values):
        kind = handed_in(p)
        if kind:
            if handed or not re.fullmatch(r"%s(?:::%s)?" % (NAME, NAME), "".join(v)) or v[0] in own:
                raise Refused("%s hands in more than one plain function" % was.name)
            handed = "".join(v)
            g, gives, takes = function_called(handed, cls, text, src)
            if (gives, takes) != kind[:2]:
                raise Refused("%s has other parameters, or another result, than %s asks for" % (handed, helper.name))
            if g.name in (was.name, helper.name):
                raise Refused("%s calls itself" % g.name)
            name = kind[2]
            put[name] = v
            uses = [i for i, x in enumerate(hbody) if x == name and in_the_open(hbody, i)]
            if not uses or any(hbody[i + 1] != "(" for i in uses):
                raise Refused("%s does more with %s than to call it" % (helper.name, name))
            continue
        kind, name = named(p)
        if len(v) != 1 or not name:
            raise Refused("%s gives more than a variable: `%s`" % (was.name, " ".join(v)))
        mine = argmap.like(cls + " *") if v == ["this"] and cls else own.get(v[0])
        if mine is None or mine != kind:
            raise Refused("`%s` of %s has not the type of %s in %s" % (v[0], was.name, name, helper.name))
        put[name] = v
    if not handed:
        raise Refused("%s hands in no function" % was.name)
    if len({tuple(v) for v in put.values()}) != len(put) or len(put) != len(hgiven):
        raise Refused("%s gives one variable twice" % was.name)
    if "static" in hbody or "#" in hbody or "#" in body:
        raise Refused("a static variable, or a line with a #, in the body")
    fixed = {x for v in put.values() for x in v} | set(own)
    for i, x in enumerate(hbody):
        if x in fixed and x not in put and in_the_open(hbody, i):
            raise Refused("`%s` in %s is another thing than in %s" % (x, helper.name, was.name))
    now_words = [y for i, x in enumerate(hbody) for y in (split("".join(put[x])) if x in put and in_the_open(hbody, i) else [x])]
    if cls:
        inside = {x for b in class_bodies(cls, src) for x in re.findall(NAME, b)}
        alone = [x for i, x in enumerate(hbody) if x in inside and x not in put and in_the_open(hbody, i) and re.fullmatch(NAME, x) and x not in argmap.PLAIN
                 and not (x == cls and hbody[i + 1:i + 2] == ["::"]) and x not in KEYWORDS and not TYPE.match(x) and not declared(hbody, x)]
        if alone:
            raise Refused("`%s` may be a member of %s in the old function, and something else in %s" % (alone[0], cls, helper.name))
        body, now_words = without_class(body, cls, inside), without_class(now_words, cls, inside)
    if body != now_words:
        k = next((i for i, (a, b) in enumerate(zip(body, now_words)) if a != b), min(len(body), len(now_words)))
        raise Refused("%s did `%s`, and now `%s`" % (was.name, " ".join(body[max(0, k - 3):k + 5]), " ".join(now_words[max(0, k - 3):k + 5])))
    return handed


KEYWORDS = {"if", "else", "for", "while", "do", "switch", "case", "default", "return", "break", "continue", "sizeof", "this", "new", "delete", "auto"}
TYPE = re.compile(r"(?:C[A-Z]\w*|Rw\w+|Rp\w+|[us]?int\d+|uint\d+|e[A-Z]\w*)$")


def declared(t, name):
    """Does this body declare a variable of this name? A type, or a `*` behind a type, stands in front of it, and =, ; or , behind it"""
    return any(x == name and i > 1 and (re.fullmatch(r"\w+", t[i - 1]) and t[i - 1] not in KEYWORDS or t[i - 1] in ("*", "&") and re.fullmatch(NAME, t[i - 2]) and t[i - 2] not in KEYWORDS and (i < 3 or t[i - 3] in (";", "{", "}", "const") or t[i - 4:i - 2] == ["for", "("]))
               and t[i + 1] in ("=", ";", ",", "[", "(") for i, x in enumerate(t))


def check_texts(old, new, src):
    """(the new function, [(old function, what it hands in)])"""
    a, b = splits.functions(old), splits.functions(new)
    if any(n > 1 for x in (a, b) for n in collections.Counter(f.name for f in x).values()):
        twice = {f.name for x in (a, b) for f in x if sum(g.name == f.name for g in x) > 1}
    else:
        twice = set()
    was, now = {f.name: f for f in a}, {f.name: f for f in b}
    fresh = [n for n in now if n not in was]
    changed = [n for n in was if n in now and was[n].text != now[n].text]
    if len(fresh) != 1 or set(was) - set(now) or len(a) + 1 != len(b):
        raise Refused("not one function is new, or one is gone")
    if len(changed) < LEAST or set(changed + fresh) & twice:
        raise Refused("fewer than %d functions hand something in, or there are two of one name" % LEAST)
    helper = now[fresh[0]]
    if "::" in helper.name or not helper.text.split()[0] == "static":
        raise Refused("%s has to be a static function" % helper.name)
    if any(re.search(r"\b%s\b" % helper.name, t) for t in src.values() if t is not new and t != new):
        raise Refused("the name %s is used elsewhere" % helper.name)

    def rest(text, functions, names, gone):
        lines = text.split("\n")
        for f in functions:
            if f.name in names:
                lines[f.start - 1:f.end] = ["@"] + [""] * (f.end - f.start)
            elif f.name in gone:
                lines[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
        return oneof.words("\n".join(lines) + "\n")
    if rest(old, a, changed, ()) != rest(new, b, changed, fresh):
        raise Refused("something else in the file has changed")
    above = stacks(new)
    mine = [helper] + [now[n] for n in changed]
    if len({above[f.start] for f in mine}) != 1:
        raise Refused("the functions stand under different #ifs")
    first, last = min(f.start for f in mine), max(f.end for f in mine)
    if any(re.match(r"\s*#\s*(define|undef|include|pragma)\b", l) for l in new.split("\n")[first - 1:last]):
        raise Refused("a #define, #undef, #pragma or #include stands between the functions")
    if len(re.findall(r"\b%s\b" % helper.name, cppscan.blank(new, True))) != len(changed) + 1:
        raise Refused("%s is used elsewhere" % helper.name)
    found = [(n, compare(was[n], now[n], helper, src, new)) for n in changed]
    if len({h for _, h in found}) != len(found):
        raise Refused("two functions hand in the same: Recipe D")
    return helper.name, found


def check(both, src):
    """[(file, problem or "", what was compared)] of a step, {file: (before, after)}. `src`: {file: text} of src/ after the step"""
    out = []
    for f, (a, b) in sorted(both.items()):
        try:
            if not ON:
                raise Refused("this recipe is off")
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only a .cpp file that was there may change")
            a, b = a.replace("\r\n", "\n"), b.replace("\r\n", "\n")
            name, found = check_texts(a, b, {**{k: (t or "").replace("\r\n", "\n") for k, t in src.items()}, f: b})
            out.append((f, "", "%s: with the handed-in function put back it is word for word %s" % (name, ", ".join("%s (%s)" % x for x in found))))
        except (Refused, argmap.Refused, ValueError, IndexError, KeyError, AttributeError) as e:
            out.append((f, str(e) if isinstance(e, (Refused, argmap.Refused)) else "can't be read: %r" % e, ""))
    return out if len(out) == 1 else out + [("the step", "one file at a time", "")]


def sources(tip):
    """{file: text} of src/"""
    return dict(callorder.src_texts(tip or "HEAD"))


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip)}, sources(tip))
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
