#!/usr/bin/env python
"""A local variable with a constant start value goes with the only block that uses it into a helper (Recipe E).

    bool forward = false;            void Fight(){ ... if(near) Step(this); ... }
    ...                         ->   static void Step(CPed *ped){ bool forward = false; ... }
    if(near){ ...forward... }

logic.py compares what the function does in order, and now the value is set later. That changes nothing if all of
this holds; without() takes the start value out of both versions of the text then, so that logic.py compares the rest:

  * the value is a literal or a CVector of literals, and the variable is neither static nor volatile, nor an array
  * the helper declares it with the same type and value, outside of any condition or loop, before its first use
  * the old function has it nowhere but in the block: it names it as often as the helper, and the new one never does
  * the block is in the same loops as the old declaration, so each turn starts with the value; no goto in any of them
  * nobody keeps its address: no `&x`, no reference to it, and of a function that may set it every body in src/ is
    found and does not take its address either
  * the helper is new and named at one place only, in that function. If it stands for equal copies, one in each of some
    functions, all of this has to hold in each of them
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
DECLARED = re.compile(r"(?P<type>(?:(?:const|unsigned|signed|struct|static|volatile)\s+)*[A-Za-z_][\w:]*(?:\s*\*+\s*|\s+))(?P<name>[A-Za-z_]\w*)\s*"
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
                kind = " ".join(m.group("type").replace("*", " * ").split())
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


def bodies(name, tip=None):
    """The code of all functions of that name in src/, also of those inside a class, or [] if one of them cannot be read."""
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
            depth, e = 0, m.end() - 1
            while e < len(code):
                depth += (code[e] == "{") - (code[e] == "}")
                e += 1
                if not depth:
                    break
            if depth or "\n#" in code[m.start():e]:
                return []
            out.append(code[m.start():e])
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
    if any(re.search(r"\bgoto\b", c) for c in (was, now)):
        return set()
    old, loops, head, out = starts(f), loops_around_call(g, short), code[:code.index("{")].count("\n"), set()
    for x in set(old) & set(new):
        a, b = old[x], new[x]
        first = next(i for i, l in enumerate(code.split("\n")) if i > head and re.search(word(x), l))
        if (a.type, a.value) == (b.type, b.value) and b.loops == 0 and at_top(h, x) and first == b.line and loops == a.loops and \
                named(now, x) == 0 and named(was, x) == named(body(code), x) and named(code, x) == named(body(code), x):
            out.add(x)
    return out


def at_top(h, name):
    """Is the declaration a statement of its own of the helper's outermost block?"""
    return any(m and m.group("name") == name for m in (DECLARED.fullmatch(p.text.strip()) for p in tree(h).parts if p.kind == "simple"))


def without(before, after, values, rel="", find=lambda name: []):
    """Both versions of a file without the start values of the variables in found()."""
    if not before or not after:
        return before, after
    a, b = before.split("\n"), after.split("\n")
    for pairs, h, x in found(before, after, values, rel, find):
        for lines, fn in [(a, f) for f, _ in pairs] + [(b, h)]:
            s = starts(fn)[x]
            i = fn.start - 1 + s.line
            new = re.sub(r"(%s)\s*(?:=[^;]*|\([^;]*\))\s*;" % word(x), r"\1;", lines[i], 1)
            if new == lines[i]:
                return before, after  # over several lines
            lines[i] = new
    return "\n".join(a), "\n".join(b)
