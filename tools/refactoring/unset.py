#!/usr/bin/env python
"""Variables that may be read before they are set, and declarations that do nothing.

    python tools/refactoring/unset.py [COMMIT] [FILE...]      # lists such functions; default: all files at HEAD

A variable that is read before it is set holds what the stack holds there. That changes with the
compiled code around it, so runs that all pass prove little. In such a function (`functions`) a
step needs identical code. The compiler's warnings C4700, C4701 and C4703 find them, but not
where the variable is passed on by reference first: those that are known are in KNOWN.

Handing such a variable to a function, or returning it, is a fault of its own, even if the function
does not look at it: another compiler may take it that this never happens and drop the code for that
case. `handed_over` finds where a step begins to do so. The compiled code of the Windows build does
not show it: SetEnterCar was identical there, and crashed at every boat when built with clang.

`checked` knows the exceptions: variables of which a person has read that every path that reads them
has set them (docs/refactoring/checked-variables.csv). They count only where the new function has
nothing to do with them and the code is the same with it put back (putback.py), or the step rests on
replayed lines (`checked_lines`). A new function may get such a variable by value if, with the
function written out at its call, everything that decides whether it is set and every place that
reads it is what it was (`still_decided`), and the variable was read there before in every case (`handed_over`).

`idle` finds declarations without a value (`float x;`, `CVector pos;`) for which the compiler
makes no code: not even a constructor that does anything. They cannot be executed, so the check
for replayed lines (replayed.py) has nothing to ask of them. This is read from an unoptimised
build of the file and its line numbers, not from the text.
"""

import collections
import concurrent.futures
import csv
import functools
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import covmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import setitself  # noqa: E402
import splits  # noqa: E402

KNOWN = {
    # `target` is only set when the shot goes somewhere: MakePedsJumpAtShot and DoBulletImpact read it always
    "CWeapon::FireInstantHit": "target",
}
CHECKED = "docs/refactoring/checked-variables.csv"  # file,function,variable,commit,reason
WARNINGS = "/w14700 /w14701 /w14703"
NO_VALUE = re.compile(r"(?![^;]*(?<!:):(?!:))(?!(?:static|extern|typedef|return|goto|delete|throw|using|break|continue|else|case|default)\b)(?:(?:const|unsigned|signed|struct|volatile)\s+)*"
                      r"[A-Za-z_][\w:<>]*(?:\s*\*+\s*|\s+)[A-Za-z_]\w*(?:\[[^\]=]*\])*(?:\s*,\s*\**\w+(?:\[[^\]=]*\])*)*\s*;$")


def variables(line):
    """The names that a declaration without values declares, or []."""
    if not NO_VALUE.match(line):
        return []
    return [re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", p).group(1) for p in line.rstrip("; \t").split(",")]


def compiled(cc, root, rel, more, want_object):
    """(the compiler's messages, the object file) with line numbers of the source."""
    text = identical.preprocess(cc, root, rel)
    base = os.path.join(identical.WORK, "tmp", "unset_%s" % identical.worker())
    with open(base + ".ii", "wb") as f:
        f.write(text)
    try:
        p = subprocess.run('"%s" /nologo /c %s %s /Fo"%s.obj" %s"%s.ii"' % (cc.exe, cc.options(rel), more, base, identical.language(rel), base),
                           cwd=os.path.join(root, "build"), env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        said = p.stdout.decode("mbcs", "replace")
        if p.returncode:
            raise RuntimeError("the compiler failed: " + said[-400:])
        with open(base + ".obj", "rb") as f:
            return said, f.read() if want_object else b""
    finally:
        for ext in (".ii", ".obj"):
            if os.path.exists(base + ext):
                os.remove(base + ext)


@functools.lru_cache(None)
def warned(cc, root, rel):
    """{function: [variable]} for which the compiler warns that they may be read before they are set. A header does not always
    compile alone (ModelIndices.h), and nothing warns of an inline function that nobody calls: there it is every variable
    that is declared without a value and does not set itself (setitself.py)."""
    if rel.endswith(".h"):
        text = identical.read(root, rel)
        code = cppscan.blank(text)
        found = {f.name: sorted({v for l in cppscan.blank(f.text).split("\n") for part in re.findall(r"[^;{}]*;", l)
                                 for v in setitself.without(part.strip(), variables(part.strip()), code)}) for f in cppscan.functions(text)}
        return {k: v for k, v in found.items() if v}
    said, _ = compiled(cc, root, rel, WARNINGS, False)
    fs, out = cppscan.functions(identical.read(root, rel)), collections.defaultdict(set)
    for m in re.finditer(r"(?m)^(.*?)\((\d+)(?:,\d+)?\)\s*: warning C470[013]: [^']*'(\w+)'", said):
        if m.group(1).replace("\\", "/").lower().endswith(rel.lower()):
            f = next((f for f in fs if f.start <= int(m.group(2)) <= f.end), None)
            out[f.name if f else "?"].add(m.group(3))
    return {k: sorted(v) for k, v in out.items()}


def functions(cc, root, rel):
    """{function: why} of a file's functions that may read a variable before it is set."""
    out = {f: "%s may be read before it is set" % ", ".join("`%s`" % v for v in vs) for f, vs in warned(cc, root, rel).items()}
    for f in cppscan.functions(identical.read(root, rel)):
        if f.name in KNOWN:
            out[f.name] = "it is known to read a variable that is not always set"
    return out


def about(row, rel):
    """Can this row of the list be about a function in the file `rel`? A member function is the same one in whatever file it stands,
    also in one that another lane has split off and this copy does not know yet. What decides is the text, which is compared with
    what was read. Another function may have a namesake, so its row counts for the file and the splits of it."""
    return "::" in row["function"] or splits.root(row["file"]) == splits.root(rel)


def listed(rel, function, name):
    return any((r["function"], r["variable"]) == (function, name) and about(r, rel) for r in list_of_checked())


def touching(text, name):
    """The lines of a function that name the variable, without comments and spacing."""
    return [" ".join(l.split()) for l in cppscan.blank(text).split("\n") if re.search(r"\b%s\b" % re.escape(name), l)]


@functools.lru_cache(None)
def list_of_checked():
    path = os.path.join(machine.REPO, CHECKED)
    if not os.path.exists(path):
        return []
    with open(path, encoding="utf-8", newline="") as f:
        return [r for r in csv.DictReader(f) if r["reason"].strip()]


def was_checked(rel, function, name, texts):
    """Is the variable on the list, and are the lines that name it still those that were read, in each of `texts`?"""
    for r in list_of_checked():
        if (r["function"], r["variable"]) != (function, name) or not about(r, rel) or r.get("scope") == "helpers":
            continue
        then = [f.text for f in cppscan.functions((guard.git("show", "%s:%s" % (r["commit"], r["file"])) or "").replace("\r\n", "\n")) if f.name == function]
        if len(then) == 1 and touching(then[0], name) and all(touching(t, name) == touching(then[0], name) for t in texts):
            return True
    return False


def _parameters(function):
    import reach
    return reach.parameters(function)


def handed(gs, caller, name, fresh):
    """The new functions that this function (of the file's functions `gs`) gives the variable, alone, as an argument"""
    text = cppscan.blank([g for g in gs if g.name == caller][0].text)
    return [g for g in fresh if g.name != caller and re.search(r"\b%s\s*\((?:[^;]*,)?\s*%s\s*[,)]" % (re.escape(g.name.split("::")[-1]), re.escape(name)), text)]


def used_after(text, start, end, name):
    """Is the variable named after the statement text[start:end], or is that in a loop?"""
    def loop(t):
        """Does this text end with the head of a loop?"""
        t = t.rstrip()
        if t.endswith(")"):
            depth = 0
            for i in range(len(t) - 1, -1, -1):
                depth += (t[i] == ")") - (t[i] == "(")
                if not depth:
                    return bool(re.search(r"\b(for|while)\s*$", t[:i])) or loop(t[:i].rstrip()[:-2] if re.search(r"\bif\s*$", t[:i]) else "")
        return bool(re.search(r"\bdo$", t))
    if re.search(r"\b%s\b" % re.escape(name), text[end:]) or loop(text[:start]):
        return True
    depth = 0
    for i in range(start - 1, -1, -1):
        depth += (text[i] == "}") - (text[i] == "{")
        if depth < 0:
            if loop(text[:i]):
                return True
            depth = 0
    return False


def written_out(gs, caller, name, fresh):
    """The file's functions with each new helper that gets the variable back in the place of its call, and without the helper.
    None if it cannot be told: the call has to be a statement of its own that gives plain names, and the helper one
    that leaves nowhere but at its end, sets none of its parameters and has no other variable of this name."""
    for _ in range(len(fresh) + 1):
        helpers = handed(gs, caller, name, fresh)
        if not helpers:
            return gs
        h, short = helpers[0], helpers[0].name.split("::")[-1]
        body = cppscan.blank(h.text)
        head, inner = body[body.index("(") + 1:body.index("{")], body[body.index("{"):body.rindex("}") + 1]
        params = [p.split("=")[0] for p in head[:head.rindex(")")].split(",")]
        if head.count("(") or not all(re.search(r"[\w*&]\s*[\s*&]\w+\s*$", p) for p in params) or re.search(r"\breturn\b|\bgoto\b|\bstatic\b|^[ \t]*#", inner, re.M):
            return None
        own = [re.findall(r"\w+", p)[-1] for p in params]
        if any(re.search(r"(?<![\w.>])%s\s*([-+*/|&^]?=(?!=)|<<=|>>=|\+\+|--)|(\+\+|--)\s*%s\b|(?<!&)&\s*%s\b" % (p, p, p), inner) for p in own):
            return None
        mine = [g for g in gs if g.name == caller][0]
        text = cppscan.blank(mine.text)
        calls = list(re.finditer(r"(?<=[;{}):])(\s*)(?:this\s*->\s*)?%s\s*\(([^();]*)\)\s*;" % re.escape(short), text))
        if len(calls) != 1 or sum(len(re.findall(r"\b%s\s*\(" % re.escape(short), cppscan.blank(g.text))) for g in gs if g.name != h.name) != 1 or re.search(r"\b%s\s*\(" % re.escape(short), inner):
            return None
        given = [a.strip() for a in calls[0].group(2).split(",")]
        if len(given) != len(own) or not all(re.fullmatch(r"[A-Za-z_]\w*", a) for a in given) or name in re.findall(r"\w+", inner) and (name not in own or given[own.index(name)] != name):
            return None
        if name in given and "&" not in params[given.index(name)] and used_after(text, calls[0].start(), calls[0].end(), name):
            takers = {g.name.split("::")[-1]: g for g in gs}
            if any(t != "return" for t in by_value(h.text, own[given.index(name)], takers) if t not in takers or "&" in " ".join(_parameters(takers[t]))):
                return None  # a function that takes it by reference would set the helper's copy now
        names = dict(zip(own, given))
        inner = re.sub(r"(?<![\w.])(?<!->)(?<!::)[A-Za-z_]\w*", lambda m: names.get(m.group(), m.group()), inner)
        text = text[:calls[0].start()] + calls[0].group(1) + inner + text[calls[0].end():]
        gs = [g._replace(text=text) if g is mine else g for g in gs if g is not h]
    return None


def still_decided(fs, gs, function, name, fresh):
    """A step hands a variable of the list to a new function: is all that decides whether it is set, and every place that reads it,
    the same as before the step, with the helper written out? (gs so written out, or None)"""
    out = written_out(gs, function, name, fresh)
    was = skeleton(fs, function, name, function)
    return out if out is not None and was and skeleton(out, function, name, function) == was else None


def checked(cc, old, new, rel, function, fs, gs):
    """Is each variable that this function may read before it is set on the list, and has no new function of the step
    anything to do with it: it does not name it, and the statement that calls it does not either? Or it gets the variable
    where nothing else changes (still_decided()); whether it may get it there is the question of handed_over()."""
    was, now = ([x for x in xs if x.name == function] for xs in (fs, gs))
    names = set(warned(cc, old, rel).get(function, ())) | set(warned(cc, new, rel).get(function, ()))
    if function in KNOWN or not names or len(was) != 1 or len(now) != 1:
        return False
    text, helpers = cppscan.blank(now[0].text), [g for g in gs if g.name not in {f.name for f in fs}]
    text = text[text.find("{") + 1:]
    calls = [s for s in re.split(r"[;{}]", text) if any(re.search(r"\b%s\s*\(" % re.escape(g.name.split("::")[-1]), s) for g in helpers)]
    for v in names:
        word = re.compile(r"\b%s\b" % re.escape(v))
        if handed(gs, function, v, helpers):
            put_back = still_decided(fs, gs, function, v, helpers)
            if put_back is None or not listed(rel, function, v) or re.search(r"(?<!&)&\s*(\w+\s*=[^;]*)?\b%s\b" % re.escape(v), text):
                return False
            continue
        if any(word.search(cppscan.blank(g.text)) for g in helpers) or any(word.search(s) for s in calls):
            return False
        if re.search(r"(?<!&)&\s*(\w+\s*=[^;]*)?\b%s\b" % re.escape(v), text):
            return False  # it has another name, too
        if not was_checked(rel, function, v, [was[0].text, now[0].text]):
            return False
    return bool(helpers)


def home_of(body, name, code):
    """The block that declares the variable without a value. None if there is not just one, or if the function names a variable of this name
    anywhere else than in blocks that begin with a declaration of their own, `int mi = ...;`, such as other cases of a long switch. `code`: the function without comments."""
    word = re.compile(r"\b%s\b" % re.escape(name))
    rows = code.split("\n")
    own = lambda n: len(word.findall("\n".join(rows[n.first:n.last + 1]) if n.kind == "off" else n.text))  # noqa: E731  # lines under an #if count where they stand
    said = lambda n: sum(map(own, n.walk()))  # noqa: E731
    plain = lambda n: " ".join(n.text.split())  # noqa: E731
    homes = [n for n in body.walk() if n.kind == "block" and any(p.kind == "simple" and name in variables(plain(p)) for p in n.parts)]
    if len(homes) != 1:
        return None

    def elsewhere(n):
        """How often it is named outside such blocks"""
        if n is homes[0]:
            return 0
        if n.kind == "block":
            first = next((p for p in n.parts if said(p)), None)
            if first is not None and first.kind == "simple" and re.match(r"(?!return\b|delete\b|goto\b|throw\b)(?:(?:const|unsigned|signed|struct)\s+)*[A-Za-z_][\w:]*(?:\s*[*&]+\s*|\s+)%s\s*=(?!=)" % re.escape(name), plain(first)):
                return 0
        return own(n) + sum(map(elsewhere, n.parts))
    return None if elsewhere(body) or said(body) != len(word.findall(code)) else homes[0]


def only_others(function, name):
    """Does the function name only variables of this name that have a value from the start?"""
    import replayed
    code = cppscan.blank(function.text)
    try:
        body = replayed.Parser(function.text, 0).body()
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return False
    return home_of(replayed.Node("block", 0, 0, [body, replayed.Node("block", 0, 0, [replayed.Node("simple", 0, 0, text="int %s;" % name)])]),
                   name, code + " " + name) is not None


TWINS = re.compile(r"(?m)^[ \t]*#[ \t]*if.*\n([ \t]*(for|while|if|switch)\b.*)\{[ \t]*\n[ \t]*#[ \t]*else.*\n[ \t]*(\2\b.*)\{[ \t]*\n[ \t]*#[ \t]*endif.*$")
BARE_MACRO = re.compile(r"(?m)^([ \t]*[A-Z][A-Z0-9]*_[A-Z0-9_]*)[ \t]*$(?=\s*\})")


def readable(text):
    """(the text of a function as the parser can read it, the heads that differ), with every line where it was. Two things end its
    reading: both ways of an #if open the same block with a head of their own (`for(...; a; i++){` and `for(...; b; i++){`), then
    one head says both; and a macro without a semicolon right before a closing bracket."""
    heads = []

    def both(m):
        one, other = m.group(1).rstrip(), m.group(3).rstrip()
        if not all(h.endswith(")") and h.count("(") == h.count(")") and "{" not in h and "}" not in h for h in (one, other)):
            return m.group(0)
        heads.append(one + other)
        return "\n%s or %s) {" % (one[:-1], other) + "\n" * (m.group(0).count("\n") - 1)
    text = TWINS.sub(both, cppscan.blank(text, True))
    return BARE_MACRO.sub(lambda m: m.group(1) + ";", text), heads


def skeleton(fs, function, name, top, tail=None, seen=(), block=False):
    """All that decides whether the variable is set where `function` (of the file's functions `fs`) reads it: its lines, the
    heads and labels around them, and what can leave the function or the block in between. For a function that is not
    `top`, the place where its only caller calls it is a part of it, up to `top`. None if it cannot be told.
    `block`: only of the block that declares the variable, such as one case of a long switch. Nothing around it can
    set the variable or read it, but it may be what the reason on the list speaks of: so the list has to say it. The block may
    be in a new function without parameters, with the whole of its declaration, and other blocks may have a variable of this name of their own."""
    import replayed
    mine = [f for f in fs if f.name == function]
    if len(mine) != 1 or function in seen or len(seen) > 4:
        return None
    if block and function != top and _parameters(mine[0]):
        return None  # a name in the block may be another thing there
    whole, heads = readable(mine[0].text)
    lines, word = whole.split("\n"), re.compile(r"\b%s\b" % re.escape(name))
    if not block and any(re.match(r"\s*#", l) for l in mine[0].text.split("\n")) and word.search("\n".join(
            heads + [l for a, b in replayed.Parser(whole, 0).off for l in lines[a:b + 1]])):
        return None  # under an #if inside the function
    called = re.compile(r"(?:this\s*->\s*)?%s\s*\([^;]*\)\s*;" % re.escape(tail[0])) if tail else None
    found = []

    def text(n):
        return " ".join(cppscan.blank("\n".join(lines[n.first:n.last + 1])).split()) if n.kind in ("label", "off", "quiet") else " ".join(n.text.split())

    def matters(n):
        return any(word.search(m.text) or tail and re.search(r"\b%s\s*\(" % re.escape(tail[0]), m.text) for m in n.walk())

    def all_of_it(n):
        return (n.kind, text(n)) + tuple(all_of_it(p) for p in n.parts)

    def walk(parts):
        out = []
        for i, n in enumerate(parts):
            if tail and n.kind == "simple" and called.fullmatch(text(n)):
                found.append(n)
                given = [a.strip() for a in text(n)[text(n).index("(") + 1:text(n).rindex(")")].split(",")]
                if given == [""]:
                    given = []
                if len(given) != len(tail[2]) or not all(re.fullmatch(r"\w+", a) for a in given):
                    raise replayed.Unreadable("something is worked out for the helper")
                out += renamed(tail[1], dict(zip(tail[2], given)))
            elif n.kind == "block":
                out += walk(n.parts)
            elif n.kind == "label":
                out.append(("label", text(n)))
            elif matters(n):
                out.append((n.kind, text(n)) + tuple(tuple(walk([p])) for p in n.parts))
            elif n.leaves():
                out.append(all_of_it(n))
        return out
    try:
        body = replayed.Parser(whole, 0).body()
        if block:
            body = home_of(body, name, cppscan.blank(mine[0].text))
            if body is None or any(n.kind == "off" and re.search(r"\b%s\b" % re.escape(name), "\n".join(lines[n.first:n.last + 1])) for n in body.walk()):
                return None
        for n in body.walk():  # an #if with plain statements only, none of which leaves the block, decides nothing
            if n.kind == "off" and re.match(r"\s*#", lines[n.first]) and not re.search(r"\b(return|goto|throw|break|continue|case|default|exit|abort|longjmp)\b|\w\s*:(?!:)", text(n)):
                n.kind = "quiet"
        here = renamed(walk([body]), {})
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return None
    if tail and (len(found) != 1 or word.search(cppscan.blank(mine[0].text))):
        return None
    if block:  # also of a new function that got the block: how the block is left after the last line with the variable says nothing about it
        while here and here[-1][0] == "simple" and not word.search(here[-1][1]):
            here = here[:-1]
        return here
    if function == top:
        return here
    short = function.split("::")[-1]
    callers = [f for f in fs if f.name != function and re.search(r"\b%s\b" % re.escape(short), cppscan.blank(f.text))]
    if len(callers) != 1 or len(re.findall(r"\b%s\b" % re.escape(short), cppscan.blank(callers[0].text))) != 1:
        return None
    if here and here[-1] in (("simple", "return ;"), ("simple", "return;")):
        here = here[:-1]
    if any(re.match(r"return\b", m[1]) for m in flat(here)):
        return None  # it leaves only the helper now
    code = cppscan.blank(mine[0].text)
    head = code[code.index("(") + 1:code[:code.index("{")].rindex(")")]
    names = [re.findall(r"\w+", p)[-1] for p in head.split(",")] if head.strip() not in ("", "void") else []
    if any(re.search(r"(?<![\w.>])%s\s*([-+*/|&^]?=(?!=)|\+\+|--)|(\+\+|--)\s*%s\b" % (p, p), code) for p in names):
        return None  # a parameter does not stay what the call gave
    return skeleton(fs, callers[0].name, name, top, (short, here, names), seen + (function,))


def renamed(nodes, names):
    """The nodes with a helper's parameters replaced by what its call gives, and without `this->`."""
    def text(t):
        t = re.sub(r"(?<![\w.>])(?<!::)[A-Za-z_]\w*", lambda m: names.get(m.group(0), m.group(0)), t)
        return re.sub(r"\bthis\s*->\s*", "", t)
    return [(n[0], text(n[1])) + tuple(tuple(renamed(p, names)) if p and not isinstance(p[0], str) else renamed([p], names)[0] if p else p for p in n[2:]) for n in nodes]


def flat(nodes):
    for n in nodes:
        if n and isinstance(n[0], str):
            yield n
            for p in n[2:]:
                yield from flat(p if p and not isinstance(p[0], str) else [p])


def as_it_was_read(rel, function, name, versions):
    """Is the variable on the list, and is its skeleton() in each of `versions`, (functions of the file, the one that has the
    variable), one that a person has read? A step that changes a condition around the variable needs an entry of its own for the
    version it makes: the list may have several commits for one variable. The list's column `scope` says `block` if the reason
    needs no more than the block that declares the variable."""
    left = list(versions)
    for r in list_of_checked():
        if r["variable"] != name or not about(r, rel) or not left or r.get("scope") == "helpers":  # that one is for read_with_helpers()
            continue
        then = cppscan.functions((guard.git("show", "%s:%s" % (r["commit"], r["file"])) or "").replace("\r\n", "\n"))
        block = r.get("scope") == "block"
        read = skeleton(then, r["function"], name, r["function"], block=block)
        if read:
            left = [(fs, f) for fs, f in left if skeleton(fs, f, name, r["function"], block=block) != read]
    return bool(versions) and not left


def read_with_helpers(rel, function, name, gs, fresh):
    """Has a person read this function together with the new helpers that get the variable by reference, and are all these texts still
    the ones that were read, letter for letter? The list's column `scope` says `helpers` for such an entry, and its commit has the
    texts. A helper that gets the variable by value is not for this: that reads it, whatever the helper does (begins_to_hand())."""
    def texts(functions):
        mine = [f for f in functions if f.name == function]
        return [mine[0].text] + sorted(f.text for f in functions if f.name in names) if len(mine) == 1 else None
    word = re.compile(r"\b%s\b" % re.escape(name))
    names = {g.name for g in fresh if g.name != function and word.search(cppscan.blank(g.text))} | {g.name for g in handed(gs, function, name, fresh)}
    now = texts(gs)
    if not names or not now or len(now) != len(names) + 1:
        return False
    for g in fresh:
        head = cppscan.blank(g.text).split("{")[0]
        if g.name in names and word.search(head) and not re.search(r"&\s*%s\s*[,)]" % re.escape(name), head):
            return False
    for r in list_of_checked():
        if r["variable"] == name and r["function"] == function and r.get("scope") == "helpers" and about(r, rel):
            if texts(cppscan.functions((guard.git("show", "%s:%s" % (r["commit"], r["file"])) or "").replace("\r\n", "\n"))) == now:
                return True
    return False


CAST = True  # may the address go through a cast into the call, `Read(file, (char*)&header, n)`? Rule V, the owner's decision of 2 January 2027


def has_another_name(body, name):
    """May the function reach the variable by another name too? Not if its address only goes into calls, `Find(&node)` or `Find({ &node, 5 })`:
    then nothing in this function names what has it, and the call itself is a part of what was read."""
    if re.search(r"(?<!&)&\s*\w+\s*=[^;]*\b%s\b" % re.escape(name), body):
        return True  # a reference
    if CAST:  # in a call, `(char*)&a` is the same address as `&a`. A cast after anything but ( or , stays a reason to refuse
        body = re.sub(r"([(,]\s*)\((?:const\s+)?[A-Za-z_]\w*\s*\*\s*\)\s*(?=&\s*%s\s*[,)])" % re.escape(name), r"\1", body)
    address = r"(?<!&)&\s*%s\b" % re.escape(name)
    for s in re.split(r";", body):
        for m in re.finditer(address, s):
            before = s[:m.start()].rstrip()
            if before[-1:] not in ("(", ",", "{") or not re.match(r"\s*[,)}]", s[m.end():]):
                return True
            depth, call = 0, None
            for i in range(len(before) - 1, -1, -1):  # out of the braces, to the bracket of the call
                if before[i] in ")}":
                    depth += 1
                elif before[i] in "({" and depth:
                    depth -= 1
                elif before[i] == "(":
                    call = before[:i]
                    break
                elif before[i] == "{" and not re.search(r"[(,{]\s*$", before[:i]):
                    return True  # `Place place = { &node }`, or no call at all
            if call is None or re.search(r"(?:^|[{}:)])\s*(?:const\s+)?[A-Za-z_][\w:<>]*[\s*&]+\w+\s*$|[=,]\s*$|\bnew\s+[\w:]+\s*$", call):
                return True  # `Place place(&node)`
            if not re.search(r"\w\s*$", call):
                return True
            if re.search(r"(?<![=!<>])=(?!=)|\breturn\b", re.split(r"[{}]", call)[-1]):
                return True  # what comes out of the call may be the address
    return False


IN_WINMAIN = True  # rule I: steps in WinMain without identical code
MAY_STAY_UNSET = {("src/skel/win/win.cpp", "WinMain"): {"message"}}


def loops_around(text, name):
    """[(a line that names the variable, the heads of all loops and conditions around it, what its statement began with before)] of a function. Both ways of an #if are read: two
    loop heads before one `{` count as one head with both."""
    out, heads, since = [], [], ""
    for l in cppscan.blank(text).split("\n"):
        if re.search(r"\b%s\b" % re.escape(name), l):
            out.append((" ".join(l.split()), tuple(heads), " ".join(since.split(";")[-1].split())))
        if re.match(r"\s*#", l):
            since += " " + " ".join(l.split()) + " ;" if not re.search(r"\b(if|for|while|else|do|switch)\b[^;{}]*$", since) else " " + " ".join(l.split())
            continue
        for part in re.split(r"([;{}])", l):
            if part == "{":
                heads.append(" ".join(re.split(r"[;]", since)[-1].split()))
                since = ""
            elif part == "}":
                heads = heads[:-1]
                since = ""
            else:
                since += " " + part if part != ";" else ";"
    return out


def stays_unset(rel, function, names, fs, gs, tip=None, same=None):
    """Rule I: a variable that a path of WinMain leaves unset, and the value it returns then, may stay as it is: nothing is proven to be set. The lines
    that name the variable, with the loops and conditions around them, have to be the same, no new function may name it, the list has to have the
    variable, and the step has to say the same in every branch (everybranch.py)."""
    import splits
    may = MAY_STAY_UNSET.get((splits.root(rel), function))
    if not IN_WINMAIN or not may or not names or not set(names) <= may:
        return False
    a, b = [[f for f in x if f.name == function] for x in (fs, gs)]
    if len(a) != 1 or len(b) != 1:
        return False
    for v in names:
        old, new = loops_around(a[0].text, v), loops_around(b[0].text, v)
        if not old or old != new or not was_checked(rel, function, v, [a[0].text, b[0].text]):
            return False
    if same is None:
        import trial
        same = lambda: not trial.same_everywhere([rel], tip + "^" if tip else "HEAD", tip)  # noqa: E731
    return same()


def checked_lines(cc, old, new, rel, function, fs, gs, tip=None):
    """The same question as checked() for a step that rests on replayed lines, where the machine code may differ. Each variable
    has to be in one function only, before and after the step: the old one, or a new one that got the whole block with
    its declaration. All that decides whether it is set has to be as it was read."""
    here = "\n".join(cppscan.blank(f.text) for f in list(fs) + list(gs) if f.name == function)
    if function in KNOWN or not any(about(r, rel) and re.search(r"\b%s\b" % re.escape(r["variable"]), here) for r in list_of_checked()):
        return False
    names = set(warned(cc, old, rel).get(function, ())) | set(warned(cc, new, rel).get(function, ()))
    if not names:
        return False
    if stays_unset(rel, function, names, fs, gs, tip):
        return True
    had, has = {f.name for f in fs}, {g.name for g in gs}
    fresh = [g for g in gs if g.name not in had]
    for v in names:
        word = re.compile(r"\b%s\b" % re.escape(v))
        inside = lambda f: bool(word.search(cppscan.blank(f.text)))  # noqa: E731
        if function in had:
            before, now = function, [g for g in gs if g.name == function or g in fresh]
        else:  # a new function: its caller had the variable
            short = function.split("::")[-1]
            callers = [g.name for g in gs if g.name in had and re.search(r"\b%s\s*\(" % re.escape(short), cppscan.blank(g.text))]
            if len(callers) != 1:
                return False
            before, now = callers[0], [g for g in gs if g.name == callers[0] or g in fresh]
        if function in had and read_with_helpers(rel, function, v, gs, fresh) and as_it_was_read(rel, function, v, [(fs, function)]):
            continue
        if function in had and listed(rel, function, v) and [g.name for g in gs].count(function) == 1 and handed(gs, function, v, fresh):
            text = cppscan.blank([g for g in gs if g.name == function][0].text)
            if re.search(r"(?<!&)&\s*(\w+\s*=[^;]*)?\b%s\b" % re.escape(v), text):
                return False
            if still_decided(fs, gs, function, v, fresh) is None and not (as_it_was_read(rel, function, v, [(fs, function)]) and same_program(old, new, rel, tip)):
                return False
            continue
        now = [g for g in now if inside(g) and not only_others(g, v)]
        if len(now) != 1 or before not in has:
            return False
        text = cppscan.blank(now[0].text)
        if has_another_name(text[text.find("{"):], v) or word.search(text[:text.find("{")]):
            return False  # or it comes from outside
        if not as_it_was_read(rel, before, v, [(fs, before), (gs, now[0].name)]):
            return False
    return True


def same_program(old, new, rel, tip=None):
    """Does logic.py find that the file does the same before and after the step, with the fields of new structs as variables of their own? Then
    every place that reads a variable is reached on the same ways, behind the same places that set it. So what a person has read of the old
    text holds for the new one, although other names stand in the conditions."""
    import logic
    texts = [identical.read(root, rel) for root in (old, new)]
    if None in texts:
        return False
    a, b = [t.replace("\r\n", "\n") for t in texts]
    try:
        return a != b and not logic.check([rel], tip=tip, texts_of={rel: (a, b)}, structs=True)
    except (ValueError, IndexError, KeyError, StopIteration):
        return False


def by_value(text, name, takers):
    """How often each function gets the variable by value in this function, "return" included.
    `takers`: {short name: function} of those whose parameters are known."""
    import reach
    text, out = cppscan.blank(text), collections.Counter()
    for m in re.finditer(r"\b(\w+)\s*\(", text[text.find("{"):]):
        if m.group(1) in ("if", "for", "while", "switch", "return", "sizeof", "assert"):
            continue
        for i, piece in enumerate(reach.pieces(text, text.find("{") + m.end())):
            if piece.strip().startswith("{"):  # a struct written in the call: each of its values is copied
                inner = reach.pieces(piece, piece.find("{") + 1)
                out[m.group(1)] += sum(bool(re.match(r"\s*(\([\w\s:*]+\)\s*)?%s\s*$" % re.escape(name), p)) for p in inner)
                continue
            if re.match(r"\s*(\([\w\s:*]+\)\s*)?%s\s*$" % re.escape(name), piece):
                f = takers.get(m.group(1))
                try:
                    if f and "&" in reach.parameters(f)[i]:
                        continue
                except (ValueError, IndexError):
                    pass
                out[m.group(1)] += 1
    out["return"] = len(re.findall(r"\breturn\s*\(?\s*%s\s*\)?\s*;" % re.escape(name), text))
    return out


def without_handing(text, name, own):
    """The text without the variable where a function of the same file gets it: an earlier step may
    have made that call, and then it is the fault and no excuse for the next one."""
    import randoms
    import reach
    for m in reversed(list(re.finditer(r"\b(\w+)\s*\(", text))):
        if m.group(1) in own:
            parts = reach.pieces(text, m.end())
            end = randoms.closing(text, m.end()) - 1
            text = text[:m.end()] + ",".join("" if p.strip() == name else p for p in parts) + text[end:]
    return text


def reads_first(node, name, own=()):
    """Does this statement, or the head of it, read the variable whenever it is reached?
    `own`: the short names of the functions of this file."""
    if node.kind not in ("simple", "if", "switch") or name in variables(" ".join(node.text.split())):
        return False
    first = re.sub(r"&\s*%s\b" % re.escape(name), "", re.split(r"&&|\|\||\?", without_handing(node.text, name, own))[0])
    return bool(re.search(r"(?<![\w.>])%s\b(?!\s*(=(?!=)|\[|\(|(\.\s*\w+\s*)+=(?!=)))" % re.escape(name), first))


def sets(node, name):
    """Is this statement a plain `name = value;`? Whoever runs past it has set the variable."""
    m = re.match(r"\s*%s\s*=(?!=)(.*)$" % re.escape(name), node.text, re.S)
    return node.kind == "simple" and bool(m) and not re.search(r"\b%s\b" % re.escape(name), m.group(1))


def read_before(text, name, takers, own=()):
    """Has every run that comes to one of these calls, or returns, read or set the variable before it?"""
    import replayed
    try:
        tree = replayed.Parser(text, 1).body()
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return False
    calls = re.compile(r"\b(?:%s)\s*\(" % "|".join(map(re.escape, takers)) if takers else r"(?!)")
    if len(calls.findall(text[text.find("{"):])) != sum(len(calls.findall(n.text)) for n in tree.walk()):
        return False  # a call under an #if
    hands = re.compile("|".join([r"\b%s\s*\([^;]*\b%s\b" % (re.escape(t), re.escape(name)) for t in takers] + [r"^return\s*\(?\s*%s\b" % re.escape(name)]))

    def go(node, read):
        """Is every place in it fine, if the variable was read before (or not)?"""
        if hands.search(node.text) and not read:
            return False
        if node.kind == "block":
            for p in node.parts:
                if p.kind == "label" or p.kind == "simple" and name in variables(" ".join(p.text.split())):
                    read = False  # a jump may come here, or another variable of this name begins
                if not go(p, read):
                    return False
                read = read or sets(p, name) or reads_first(p, name, own) and not hands.search(p.text)
            return True
        return all(go(p, read or reads_first(node, name, own)) for p in node.parts)
    return go(tree, False)


def read_at_once(function, place, own=()):
    """Does the function read the parameter at this place whenever it is called, before anything can leave it?"""
    import reach
    import replayed
    try:
        name = re.findall(r"\w+", reach.pieces(function.text, function.text.index("(") + 1)[place])[-1]
        body = replayed.Parser(function.text, 1).body()
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return False
    for n in body.parts:
        if n.kind != "label" and reads_first(n, name, own):
            return True
        if n.kind == "label" or n.leaves():
            return False
    return False


def always_read(text, name, own=()):
    """Does every run that comes to the variable's declaration also read it later in this function?
    Then a run that did not set it was at fault before."""
    import replayed
    try:
        tree = replayed.Parser(text, 1).body()
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return False
    for block in tree.walk():
        if block.kind != "block":
            continue
        declared = False
        for n in block.parts:
            if not declared:
                declared = n.kind == "simple" and name in variables(" ".join(n.text.split()))
                continue
            if n.kind == "label":
                break
            if reads_first(n, name, own):
                return True
            if n.leaves():
                break
    return False


def read_there_before(fs, gs, function, name, takers, own=()):
    """Do these new functions read the variable as soon as they get it, where the code before read it just so (still_decided())?
    Then to hand it over when it is not set is no other fault than to read it there was."""
    import reach
    fresh = [g for g in gs if g.name not in {f.name for f in fs}]
    mine = [g for g in gs if g.name == function]
    if len(mine) != 1 or not takers or not {t.name for t in takers} <= {g.name for g in fresh} or still_decided(fs, gs, function, name, fresh) is None:
        return False
    text = cppscan.blank(mine[0].text)
    for t in takers:
        call = re.search(r"\b%s\s*\(" % re.escape(t.name.split("::")[-1]), text)
        given = reach.pieces(text, call.end())
        if given.count(name) != 1 or not read_at_once(t, given.index(name), own):
            return False
    return True


REPAIR = "Set it first, hand it over by reference, or leave the condition that reads it where it was"


def handed_over(cc, old, new, rel):
    """[why] for the variables that may be unset where a step begins to hand them to a function by
    value, or to return them, and which the function before did not read in every case."""
    a, b = (identical.read(root, rel) for root in (old, new))
    if a is None or b is None or not cc.compiles(rel):
        return []
    return ["%s. %s" % (says, REPAIR) for _, _, says in begins_to_hand(a, b, rel, lambda: warned(cc, new, rel))]


def of_commit(commit):
    """handed_over() for all files of a commit: a round asks it of each, whatever its proof is, identical code included."""
    files = [f for f in (guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src") or "").split() if f.endswith((".cpp", ".h"))]
    if not files:
        return ""
    cc = compiler()
    cc.learn([], commit)
    old, new = identical.snapshot(commit + "^"), identical.snapshot(commit)
    return "; ".join(why for f in files for why in handed_over(cc, old, new, f))


def begins_to_hand(a, b, rel, asked=None):
    """[(function, variable, what it does)] from the texts of a file before and after. `asked`: a function for what warned() gives; without
    it every variable that is declared without a value counts, so a person has to read them."""
    out = []
    fs, gs = cppscan.functions(a), cppscan.functions(b)
    same = {(f.name, f.text) for f in fs}
    changed = [g for g in gs if (g.name, g.text) not in same]
    takers, before = {g.name.split("::")[-1]: g for g in gs}, {f.name: f for f in fs}
    own = {f.name.split("::")[-1] for f in fs + gs}
    unsure = None  # asking the compiler takes a second or two, and few steps need it
    gone = [f for f in fs if (f.name, f.text) not in {(g.name, g.text) for g in gs}]
    for g in changed:
        for v in sorted({v for l in cppscan.blank(g.text).split("\n") for v in variables(l.strip())}):
            origins = [before[g.name]] if g.name in before else [f for f in gone if re.search(r"\b%s\b" % re.escape(v), f.text)]
            was = sum((by_value(f.text, v, {}) for f in origins), collections.Counter())
            more = by_value(g.text, v, takers) - was
            if more and not (origins and all(always_read(f.text, v, own) for f in origins)) and not read_before(g.text, v, set(more) - {"return"}, own):
                if g.name in before and "return" not in more and all(t in takers for t in more) and read_there_before(fs, gs, g.name, v, [takers[t] for t in more], own):
                    continue
                if asked:
                    unsure = asked() if unsure is None else unsure
                    if v not in unsure.get(g.name, ()) and KNOWN.get(g.name) != v:
                        continue
                out.append((g.name, v, "%s %s: `%s` may be unset where %s, and the code before did not read it in every case"
                            % (rel, g.name, v, "it is returned" if set(more) == {"return"} else "%s() gets it" % sorted(set(more) - {"return"})[0])))
    return out


def has_rule(commit):
    """Was this rule there when the commit was made? None means the working tree."""
    return commit is None or "def handed_over" in (guard.git("show", commit + ":tools/refactoring/unset.py") or "")


@functools.lru_cache(None)
def compiler():
    return identical.Compiler()


def code_of(cc, root, rel):
    """{function: its compiled code, with everything it refers to}, as the game's build makes it. None of a header."""
    if rel.endswith(".h"):
        return {}
    text = identical.neutral(identical.preprocess(cc, root, rel))
    out = collections.defaultdict(list)
    for name, piece in identical.compile_text(cc, rel, text, identical.pieces).items():
        if piece.what == "code":
            out[covmap.short_name(name) or name].append(piece.value)
    return dict(out)


# ---------------------------------------------------------------------------
# line numbers of an object file

def places(b):
    """{(file in small letters, line): [(section, first byte, end)]} from the CodeView lines of an object file."""
    sections, symbols = identical.parse(b)
    strings, sums, tables = b"", {}, []
    for number, (name, _, data, relocations) in enumerate(sections, 1):
        if name != ".debug$S" or isinstance(data, int):
            continue
        at = 4
        while at + 8 <= len(data):
            kind, size = struct.unpack_from("<II", data, at)
            body = data[at + 8:at + 8 + size]
            if kind == 0xF3:
                strings = body
            elif kind == 0xF4:
                k = 0
                while k + 6 <= len(body):
                    sums[k] = struct.unpack_from("<I", body, k)[0]
                    k += (6 + body[k + 4] + 3) & ~3
            elif kind == 0xF2:
                target = next((symbols[i].section for a, i, _ in relocations if a == at + 8), None)
                tables.append((target, body))
            at = (at + 8 + size + 3) & ~3
    out = collections.defaultdict(list)
    for section, body in tables:
        start, _, _, total = struct.unpack_from("<IHHI", body, 0)
        found, at = [], 12
        while at + 12 <= len(body):
            file, n, size = struct.unpack_from("<III", body, at)
            for k in range(n):
                offset, bits = struct.unpack_from("<II", body, at + 12 + 8 * k)
                found.append((offset, file, bits & 0xFFFFFF))
            at += size
        found.sort()
        for (offset, file, line), end in zip(found, [f[0] for f in found[1:]] + [total]):
            name = strings[sums[file]:strings.index(b"\0", sums[file])].decode("mbcs", "replace").replace("\\", "/").lower()
            if end > offset:
                out[name, line].append((section, start + offset, start + end))
    return out


HARMLESS = re.compile(r"nop|ret|(sub|add) rsp,\w+|mov qword ptr \[rsp\+\w+\],rcx|(mov|lea) r\w+,(qword ptr )?\[r\w+(\+\w+)?\]|mov r\w+,r\w+|lea r\w+,\[[^\]]+\]|add r[a-z]x,\w+|npad \w+")


def empty(code, name, seen=()):
    """Does this function of an unoptimised build do nothing, like the constructor `CVector(void) {}`?"""
    if name not in code or name in seen or not re.match(r"\?\?0", name):  # ??0: a constructor
        return False
    return harmless(code, [l for _, l in code[name]], seen + (name,))


def harmless(code, lines, seen=()):
    for l in lines:
        m = re.match(r"(?:call|jmp) (\S+)$", l)
        if not (empty(code, m.group(1), seen) if m else HARMLESS.fullmatch(l)):
            return False
    return True


def disassembled(cc, b):
    """({linker name: [(offset, instruction)]}, {section: linker name})"""
    path = os.path.join(identical.WORK, "tmp", "unset_%s.obj" % identical.worker())
    with open(path, "wb") as f:
        f.write(b)
    try:
        p = subprocess.run([os.path.join(os.path.dirname(cc.exe), "dumpbin.exe"), "/nologo", "/disasm:nobytes", path], env=cc.env,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    finally:
        os.remove(path)
    out, now = {}, None
    for line in p.stdout.decode("mbcs", "replace").replace("\r", "").split("\n"):
        m = re.match(r"([^\s:$].*):$", line)
        if m:
            now = out.setdefault(m.group(1).split(" ")[0], [])
        m = re.match(r"\s+([0-9A-F]{8,16}): +(.*)$", line)
        if m and now is not None:
            now.append((int(m.group(1), 16), re.sub(r"\s+", " ", m.group(2)).strip()))
    sections, symbols = identical.parse(b)
    names = {}
    for s in symbols.values():
        if s.section > 0 and s.name in out and not s.value:
            names.setdefault(s.section, s.name)
    return out, names


@functools.lru_cache(None)
def unoptimised(cc, root, rel):
    # /Od /Ob0: every constructor that is written or generated is called, even an empty one
    b = compiled(cc, root, rel, "/Od /Ob0 /Z7 /Gy", True)[1]
    where = collections.defaultdict(list)
    for (name, line), found in places(b).items():
        if name.endswith("/" + rel.lower()):
            where[line] += found
    return (where,) + disassembled(cc, b)


def idle(cc, root, rel, line):
    """Does the declaration in this line do nothing at all, and is the code around it compiled?"""
    where, code, names = unoptimised(cc, root, rel)
    f = next((f for f in cppscan.functions(identical.read(root, rel)) if f.start <= line <= f.end), None)
    if not f or not any(n in where for n in range(f.start, f.end + 1)):
        return False  # not in this build
    return all(section in names and harmless(code, [l for at, l in code[names[section]] if start <= at < end])
               for section, start, end in where.get(line, ()))


def main():
    a = sys.argv[1:]
    commit = a.pop(0) if a and not a[0].startswith("src/") else "HEAD"
    cc, root = identical.Compiler(), identical.snapshot(commit)
    files = a or [f for f in guard.git("ls-tree", "-r", "--name-only", commit, "--", "src").split() if f.endswith(".cpp") and cc.compiles(f)]

    def one(f):
        try:
            return f, functions(cc, root, f)
        except RuntimeError as e:
            return f, {"?": str(e)[:200]}
    with concurrent.futures.ThreadPoolExecutor(max(2, machine.GAMES)) as pool:
        for f, found in pool.map(one, files):
            for name, why in sorted(found.items()):
                print("%s %s: %s" % (f, name, why))


if __name__ == "__main__":
    main()
