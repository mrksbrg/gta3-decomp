#!/usr/bin/env python
"""A local variable with a constant start value goes with the only block that uses it into a helper (Recipe E).

    bool forward = false;            void Fight(){ ... if(near) Step(this); ... }
    ...                         ->   static void Step(CPed *ped){ bool forward = false; ... }
    if(near){ ...forward... }

logic.py compares what the function does in order, and now the value is set later. That changes nothing if all of
this holds; without() takes the start value out of both versions of the text then, so that logic.py compares the rest:

  * the value is a literal or a CVector of literals, and the variable is neither static nor volatile, nor an array; it may be the
    last one of a list, if the others before it have no value and no star
  * the helper declares it with the same type and value, outside of any condition or loop, before its first use
  * the old function has it nowhere but in the block: it names it as often as the helper, and the new one never does
  * the block is in the same loops as the old declaration, so each turn starts with the value; no goto in the helper, and
    in the functions only down to a label of their outermost block, so that nothing runs twice and no branch is entered
  * nobody keeps its address: no `&x`, no reference to it, and of a function that may set it every body in src/ is
    found and does not take its address either
  * the helper is new and named at one place only, in that function. If it stands for equal copies, one in each of some
    functions, all of this has to hold in each of them

The value may also go into several helpers, or one that is called at several places of the function, or stay for some of
the places that use the variable (several()), if each of the blocks that moved can be the only one that runs: it and
every other place that names the variable are in different branches of the same if, or in different cases of the same switch
without a fall-through between them. Each helper has to meet all conditions above by itself.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import splits  # noqa: E402

NUMBER = r"-?(?:0[xX][0-9a-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)[uUlLfF]*"
LITERAL = r"(?:%s|true|false|TRUE|FALSE|nil|NULL|nullptr)" % NUMBER
VECTOR = r"CVector(?:2D)?"
TRIPLE = r"\(\s*%s(?:\s*,\s*%s){1,2}\s*\)" % (NUMBER, NUMBER)
DECLARED = re.compile(r"(?P<type>(?:(?:const|unsigned|signed|struct|static|volatile)\s+)*[A-Za-z_][\w:]*(?:\s*\*+\s*|\s+(?P<more>(?:[A-Za-z_]\w*\s*,\s*)*)))(?P<name>[A-Za-z_]\w*)\s*"
                      r"(?P<value>=\s*(?:%s|%s\s*%s)|%s)\s*;" % (LITERAL, VECTOR, TRIPLE, TRIPLE))

Start = collections.namedtuple("Start", "type name value loops line")


def word(name):
    return r"(?<![\w.])(?<!->)%s\b" % re.escape(name)


def named(text, name):
    return len(re.findall(word(name), text))


def body(code):
    return code[code.index("{"):]


def tree(f):
    import replayed
    return replayed.Parser(f.text, 0).body()


def compiled(fs, rel):
    """The functions without what this build does not compile, on the same lines."""
    import replayed
    return [f._replace(text=replayed.compiled_text(f.text, rel)) for f in fs]


def starts(f):
    """{name: Start} of the variables with a constant start value that a function declares once."""
    found = collections.defaultdict(list)

    def walk(n, loops):
        if n.kind == "simple":
            m = DECLARED.fullmatch(n.text.strip())
            if m:
                kind = m.group("type")[:len(m.group("type")) - len(m.group("more") or "")]  # `bool a, b = false;` declares b as `bool b = false;` does
                kind = " ".join(kind.replace("*", " * ").split())
                if not re.search(r"\b(static|volatile|return|goto|delete|case)\b", kind) and (m.group("value")[0] == "=" or re.fullmatch(VECTOR, kind.replace("const ", ""))):
                    found[m.group("name")].append((Start(kind, m.group("name"), "".join(m.group("value").lstrip("=").replace(kind, "").split()), loops, n.first)))
        for p in n.parts:
            walk(p, loops + (n.kind == "loop"))
    walk(tree(f), 0)
    return {k: v[0] for k, v in found.items() if len(v) == 1}


def loops_around_call(f, short):
    """How many loops are around the only place that names `short`, or None."""
    found = []

    def walk(n, loops):
        if n.kind in ("off", "label") and re.search(r"\b%s\b" % re.escape(short), "\n".join(cppscan.blank(f.text).split("\n")[n.first:n.last + 1])):
            found.append(None)
        elif re.search(r"\b%s\b" % re.escape(short), n.text):
            found.append(loops + (n.kind == "loop"))
        for p in n.parts:
            walk(p, loops + (n.kind == "loop"))
    walk(tree(f), 0)
    return found[0] if len(found) == 1 else None


def parameters(code):
    head = code[code.index("(") + 1:code[:code.index("{")].rindex(")")]
    return [p.strip() for p in head.split(",")] if head.strip() not in ("", "void") else []


def level(code):
    """The code with all branches of its #ifs one after the other, or "" if a branch opens or closes a bracket for what
    follows it, or anything else than an #if is in there: then nobody knows where the function ends."""
    depth, around, out = 0, [], []
    for l in code.split("\n"):
        m = re.match(r"[ \t]*#[ \t]*(\w*)", l)
        if not m:
            depth += sum(l.count(c) for c in "{(") - sum(l.count(c) for c in "})")
        elif m.group(1) in ("if", "ifdef", "ifndef"):
            around.append(depth)
        elif m.group(1) not in ("else", "elif", "endif") or not around or around[-1] != depth:
            return ""
        elif m.group(1) == "endif":
            around.pop()
        if around and depth < around[-1]:
            return ""
        out.append("" if m else l)
    return "" if around or depth else "\n".join(out)


def bodies(name, tip=None, least=0):
    """The code of all functions of that name in src/, also of those inside a class, or [] if one of them cannot be read.
    An #if is no hindrance: what any of its branches does counts. Those with fewer than `least` parameters are left out."""
    import guard
    files = (guard.git("grep", "-l", "-E", r"(^|[^[:alnum:]_])%s[[:space:]]*\(" % name, *([tip] if tip else []), "--", "src") or "").split()
    out = []
    for f in files:
        f = f.split(":", 1)[-1]
        text = guard.git("show", "%s:%s" % (tip, f)) if tip else open(os.path.join(guard.REPO, f), encoding="utf-8", errors="surrogateescape", newline="").read()
        text = (text or "").replace("\r\n", "\n")
        code = cppscan.blank(text)
        if re.search(r"#[ \t]*define[ \t]+%s\b" % name, code):
            return []
        for m in re.finditer(r"(?<![\w.>])%s\s*\((?:[^;{}()]|\([^;{}()]*\))*\)\s*(?:const\b\s*)?(?::[^;{}]*)?\{" % name, code):
            before = code[max(0, code.rfind("\n", 0, m.start())):m.start()]
            if re.search(r"\b(if|while|for|switch)\s*\(", before):
                continue  # a call in a condition
            if len(parameters(code[m.start():m.end()])) < least:
                continue  # it is not the one that is called
            depth, e = 0, m.end() - 1
            while e < len(code):
                depth += (code[e] == "{") - (code[e] == "}")
                e += 1
                if not depth:
                    break
            whole = level(code[m.start():e])
            if depth or not whole:
                return []
            out.append(whole)
    return out


def keeps_address(code, name, others, values, seen=(), find=lambda name: []):
    """May this code keep the address of its variable `name`? `others`: {short name: [code of the file's functions]},
    `values(function, place)`: does no function of that name take that argument by a reference that is not const?
    `find(function)`: bodies()."""
    if re.search(r"(?<!&)&\s*\(*\s*%s" % word(name), code) or re.search(r"&\s*\w+\s*(?:=|\(|\{)\s*%s" % word(name), code) or re.search(r"\[[&=\w\s,]*\]\s*(?:\([^)]*\))?\s*\{", code):
        return True
    for m in re.finditer(r"\b(\w+)\s*\(", code):
        if m.group(1) in ("if", "for", "while", "switch", "return", "sizeof"):
            continue
        depth, e, cuts = 0, m.end() - 1, [m.end()]
        while e < len(code):
            depth += (code[e] in "([{") - (code[e] in ")]}")
            if not depth:
                break
            if code[e] == "," and depth == 1:
                cuts.append(e + 1)
            e += 1
        for k, at in enumerate(cuts):
            given = code[at:(cuts[k + 1] - 1 if k + 1 < len(cuts) else e)].strip().strip("()").strip()
            if given != name and not re.fullmatch(r"\(?\s*\w+[\s*]*\)?\s*%s" % re.escape(name), given) and not re.fullmatch(r"%s\s*\.\s*\w+" % re.escape(name), given):
                continue  # a value that is worked out from it
            here, near = others.get(m.group(1), []), others
            if len(here) != 1:
                if values(m.group(1), k):
                    continue
                here, near = find(m.group(1)), {}  # another file does not see the static functions of this one
            takes = [x for x in here if len(parameters(x)) > k]
            if m.group(1) in seen or not takes:
                return True
            for x in takes:
                p = parameters(x)[k]
                inner = re.findall(r"\w+", p.split("=")[0])
                if "&" in p and (not inner or keeps_address(body(x), inner[-1], near, values, seen + (m.group(1),), find)):
                    return True
    return False


def found(before, after, values, rel="", find=lambda name: []):
    """[([(old function, new function)], helper, name)] for which all of the above holds."""
    import replayed
    fs, gs = (compiled(splits.functions(t), rel) for t in (before, after))
    had = {f.name for f in fs}
    alone = {n for n, k in collections.Counter(g.name for g in gs).items() if k == 1} & {n for n, k in collections.Counter(f.name for f in fs).items() if k == 1}
    text, out = cppscan.blank(after), []
    others = collections.defaultdict(list)
    for g in gs:
        others[g.name.split("::")[-1]].append(cppscan.blank(g.text))
    for h in gs:
        short, code = h.name.split("::")[-1], cppscan.blank(h.text)
        if h.name in had or "{" not in code or sum(g.name == h.name for g in gs) != 1 or not DECLARED.search(body(code)):
            continue
        users = [g for g in gs if g.name in alone and g.name != h.name and re.search(r"\b%s\s*\(" % re.escape(short), body(cppscan.blank(g.text)))]
        if not users or len(re.findall(r"\b%s\b" % re.escape(short), text)) != 1 + len(users):
            continue  # the definition and one call in each
        if re.search(r"\bgoto\b", code) or "&" in code[:code.index("(")]:
            continue
        pairs = [(next(x for x in fs if x.name == g.name), g) for g in users]
        try:
            new, wanted = starts(h), None
            for f, g in pairs:
                good = moved(f, g, h, new, short)
                wanted = good if wanted is None else wanted & good
        except (replayed.Unreadable, ValueError, StopIteration, IndexError):
            continue  # what cannot be read stays as it is, and logic.py finds the difference
        out += [(pairs, h, x) for x in sorted(wanted) if not keeps_address(body(code), x, dict(others), values, find=find)]
    return out


def moved(f, g, h, new, short):
    """The names whose start value goes from the old function `f` into the helper `h` that the new one, `g`, calls."""
    code, now, was = cppscan.blank(h.text), cppscan.blank(g.text), body(cppscan.blank(f.text))
    if any(jumps(x) for x in (f, g)):
        return set()
    old, loops, head, out = starts(f), loops_around_call(g, short), code[:code.index("{")].count("\n"), set()
    for x in set(old) & set(new):
        a, b = old[x], new[x]
        first = next(i for i, l in enumerate(code.split("\n")) if i > head and re.search(word(x), l))
        if (a.type, a.value) == (b.type, b.value) and b.loops == 0 and at_top(h, x) and first == b.line and loops == a.loops and \
                named(now, x) == 0 and named(was, x) == named(body(code), x) and named(code, x) == named(body(code), x):
            out.add(x)
    return out


def jumps(f):
    """Is there a goto that may run something again or enter a branch: up, or to a label that is not in the outermost block?"""
    code = cppscan.blank(f.text)
    labels = {p.text: p.first for p in tree(f).parts if p.kind == "label"}
    return any(labels.get(m.group(1), -1) <= code.count("\n", 0, m.start()) for m in re.finditer(r"\bgoto\s+(\w+)", code))


def leaves(n):
    """Does nothing after this statement run, up to the end of the switch around it?"""
    if n.kind == "block":
        return bool(n.parts) and leaves(n.parts[-1])
    return n.kind == "simple" and bool(re.match(r"(break|return|continue)\b", n.text.strip()))


def places(f, names):
    """[(the way there, loops around it, the name)] for each time the code of `f` has one of the `names`; the way is one
    (which part, is only one of the parts run?) for each node around it. What is under an #if is not found."""
    out = []

    def walk(n, way, loops, cases):
        for m in names:
            out.extend([(way, loops + (n.kind == "loop"), m)] * named(n.text, m))
        arm = 0
        for i, p in enumerate(n.parts):
            if cases and i and p.kind == "label" and leaves(n.parts[i - 1]):
                arm += 1
            step = ((i, True),) if n.kind == "if" else ((arm, True), (i, False)) if cases else ((i, False),)
            walk(p, way + step, loops + (n.kind == "loop"), n.kind == "switch")
    walk(tree(f), (), 0, False)
    return out


def exclusive(a, b):
    """Can only one of two places run, in one turn of the loops around both?"""
    for x, y in zip(a, b):
        if x != y:
            return x[1] and y[1]
    return False


def several(fs, gs, values, find=lambda name: []):
    """[(old function, new function, [helper], name, does the new function still declare it?)], see above."""
    import replayed
    had, out = {f.name for f in fs}, []
    once = lambda xs: {n for n, k in collections.Counter(x.name for x in xs).items() if k == 1}  # noqa: E731
    everything = [cppscan.blank(g.text) for g in gs]
    others = collections.defaultdict(list)
    for g, code in zip(gs, everything):
        others[g.name.split("::")[-1]].append(code)
    fresh = {h.name.split("::")[-1]: h for h in gs if h.name not in had and h.name in once(gs) and DECLARED.search(cppscan.blank(h.text))}
    for g in gs:
        if g.name not in once(gs) & once(fs):
            continue
        now = cppscan.blank(g.text)
        mine = {n: h for n, h in fresh.items() if re.search(r"\b%s\s*\(" % re.escape(n), body(now))}
        if not mine:
            continue
        f = next(x for x in fs if x.name == g.name)
        try:
            if jumps(f) or jumps(g):
                continue
            old, still, inside = starts(f), starts(g), {n: starts(h) for n, h in mine.items()}
            for x in sorted(old):
                here = {n: h for n, h in mine.items() if x in inside[n]}
                if all(all_right(h, x, old[x], inside[n], others, values, find) for n, h in here.items()) and here and \
                        fits(f, g, x, old[x], still.get(x), here, everything):
                    out.append((f, g, [here[n] for n in sorted(here)], x, named(now, x) > 0))
        except (replayed.Unreadable, ValueError, StopIteration, IndexError):
            continue
    return out


def all_right(h, x, old, new, others, values, find):
    """Does the helper start with the variable, as the old function did, and keep its address nowhere?"""
    code = cppscan.blank(h.text)
    head = code[:code.index("{")].count("\n")
    first = next(i for i, l in enumerate(code.split("\n")) if i > head and re.search(word(x), l))
    return (old.type, old.value) == (new[x].type, new[x].value) and new[x].loops == 0 and at_top(h, x) and first == new[x].line and \
        named(code, x) == named(body(code), x) and not re.search(r"\bgoto\b", code) and "&" not in code[:code.index("(")] and \
        not keeps_address(body(code), x, dict(others), values, find=find)


def fits(f, g, x, old, still, here, everything):
    """Is each call of the helpers `here` in `g` the only place of its branch that has to do with `x`, and are they, with the
    places that stay, all that the old function had?"""
    now, was = cppscan.blank(g.text), cppscan.blank(f.text)
    calls = places(g, sorted(here))
    if any(sum(len(re.findall(r"\b%s\b" % re.escape(n), c)) for c in everything) != 1 + sum(m == n for _, _, m in calls) for n in here):
        return False  # named somewhere else, too
    stay = places(g, [x])
    if len(stay) != named(now, x) or len(places(f, [x])) != named(was, x) or stay and (not still or (still.type, still.value, still.loops) != (old.type, old.value, old.loops)):
        return False
    if stay:
        stay = stay[1:]  # the declaration, which comes first
        if now.split("\n")[still.line].strip() != next(l for l in now.split("\n") if re.search(word(x), l)).strip():
            return False
    if named(was, x) - 1 != sum(named(body(cppscan.blank(here[n].text)), x) - 1 for _, _, n in calls) + len(stay):
        return False
    return all(loops == old.loops for _, loops, _ in calls) and all(
        exclusive(way, other) for i, (way, _, _) in enumerate(calls) for other, _, _ in calls[:i] + stay)


def at_top(h, name):
    """Is the declaration a statement of its own of the helper's outermost block?"""
    return any(m and m.group("name") == name for m in (DECLARED.fullmatch(p.text.strip()) for p in tree(h).parts if p.kind == "simple"))


def without(before, after, values, rel="", find=lambda name: []):
    """Both versions of a file without the start values of the variables in found()."""
    if not before or not after:
        return before, after
    a, b = before.split("\n"), after.split("\n")
    moves = [([f for f, _ in pairs], [h], x) for pairs, h, x in found(before, after, values, rel, find)]
    done = {(f.name, x) for fs, _, x in moves for f in fs}
    for f, g, hs, x, stays in several(*(compiled(splits.functions(t), rel) for t in (before, after)), values, find):
        if (f.name, x) not in done:
            moves.append(([f], hs + [g] * stays, x))
    for fs, gs, x in moves:
        for lines, fn in [(a, f) for f in fs] + [(b, g) for g in gs]:
            s = starts(fn)[x]
            i = fn.start - 1 + s.line
            new = re.sub(r"(%s)\s*(?:=[^;]*|\([^;]*\))\s*;" % word(x), r"\1;", lines[i], 1)
            if new == lines[i]:
                return before, after  # over several lines
            lines[i] = new
    return "\n".join(a), "\n".join(b)
