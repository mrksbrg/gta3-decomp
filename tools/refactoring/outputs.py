#!/usr/bin/env python
"""Counts what the new helpers of a step give back, and the values in which their calls differ.

    python tools/refactoring/outputs.py [COMMIT...]        # default: the working tree against HEAD

Recipe E, point 4: a new helper has at most two outputs, of a step of Recipe E or D three (the owner, 30 December 2026). An output is a returned value, or a
variable of the caller that the helper gets by a reference or a pointer that is not const, that it
writes to, and that the caller can read afterwards, also in the next turn of a loop. A buffer that
is handed over to be filled is one output. Changing an object through the pointer to it
(`car->m_fMass = 1.0f`) is none, unless the object is a variable of the caller (`&pos`).

Recipe D: the copies differ in at most one value. If the calls of the new helper differ in more,
it is Recipe M.

Recipe M: a function that is new, or that got more arguments, takes at most four, as in Recipe A.

This reads text, as copies.py does. It is a rule for readable code; whether the step keeps the
behaviour is the business of the other checks.
"""

import collections
import functools
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import copies  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import reach  # noqa: E402

LIMIT = 2
WIDER = {"E": 3, "D": 3}  # what a path leaves unset stays refused: unset.handed_over(), replayed.py, and a round asks both of every commit
ARGUMENTS = 4


def gives_back(function):
    """Does it return a value?"""
    head = re.sub(r"(?m)^[ \t]*#.*$", "", cppscan.blank(function.text).split("{")[0])
    name = function.name.split("::")[-1]
    before = re.split(r"(?:\w+\s*::\s*)*\b%s\s*\(" % re.escape(name), head)[0]
    words = [w for w in re.findall(r"\w+|\*", before) if w not in ("static", "inline", "const")]
    return bool(words) and words != ["void"]


def by_place(function):
    """[(position, name, is it a pointer)] of the parameters through which it can write."""
    out = []
    try:
        parameters = reach.parameters(function)
    except (ValueError, IndexError):
        return out
    for i, p in enumerate(parameters):
        p = p.split("=")[0]
        m = re.search(r"(\w+)\s*((?:\[[^\]]*\]\s*)*)$", p)
        if m and re.search(r"[&*]|\[", p) and not (re.match(r"\s*const\b", p) and not re.search(r"\*\s*&", p)):
            out.append((i, m.group(1), "&" not in p))
    return out


@functools.lru_cache(maxsize=None)
def only_read():
    """{function: the positions at which every declaration in a header takes a pointer to const}"""
    good, bad = collections.defaultdict(set), collections.defaultdict(set)
    for path in glob.glob(os.path.join(machine.REPO, "src", "**", "*.h"), recursive=True):
        with open(path, encoding="utf-8", errors="replace") as f:
            text = cppscan.blank(f.read())
        for m in re.finditer(r"[\w*&>]\s+[*&]*(?:\w+::)*(\w+)\s*\((?=[^()]*\*)", text):
            for i, p in enumerate(reach.pieces(text, m.end()) if m.group(1) not in copies.WORDS else ()):
                (good if re.match(r"\s*const\b[^*]*\*[^*&]*$", p) else bad)[m.group(1)].add(i)
    return {f: at - bad[f] for f, at in good.items()}


def without_readers(body, name):
    """The body without `&name` where a function only reads through it."""
    out, at = [], 0
    for m in re.finditer(r"(?<=[(,])\s*&\s*%s\s*(?=[,)])" % re.escape(name), body):
        if copies.passed(body, body.index("&", m.start()), only_read()):
            out.append(body[at:m.start()] + " 0")
            at = m.end()
    return "".join(out) + body[at:]


def written(body, name, pointer, whole, refs):
    """Does the body write to what the parameter refers to? `whole`: a member of it counts, too."""
    body = without_readers(cppscan.blank(body), name)
    if not pointer:
        return bool(copies.changes(body, name, refs))
    n = re.escape(name)
    set_ = r"\s*(?:\+\+|--|%s)" % copies.SET
    ways = [r"(?<![\w.>])%s\s*\[[^\]]*\]%s" % (n, set_), r"(?:^|[;{}(,=]|\belse\b)\s*(?:\+\+|--)?\*\s*(?:%s\b(?:\+\+)?|\(\s*%s\b[^)]*\))%s" % (n, n, set_),
            r"(?:\+\+|--)\s*\*\s*%s\b" % n, r"\(\s*\*\s*%s\s*\)\s*(?:\.\s*\w+)?%s" % (n, set_)]
    if whole:
        ways += [r"(?<![\w.>])%s\s*->\s*\w+(?:\s*\.\s*\w+|\s*\[[^\]]*\])*%s" % (n, set_), r"(?<![\w.>])%s\s*->\s*(?!%s\s*\()\w+\s*\(" % (n, copies.READS)]
    return any(re.search(w, body) for w in ways)


def calls(after, before=""):
    """(caller, match, its arguments, helper) of the calls of the functions that are new."""
    before, after = before.replace("\r\n", "\n"), after.replace("\r\n", "\n")
    had = {f.name for f in cppscan.functions(before)}
    gs = cppscan.functions(after)
    new = {g.name.split("::")[-1]: g for g in gs if g.name not in had}
    if not new:
        return
    for g in gs:
        text = cppscan.blank(g.text)
        for m in re.finditer(r"\b(%s)\s*\(" % "|".join(map(re.escape, new)), text):
            if m.start() > text.find("{"):
                yield g, text, m, [a.strip() for a in reach.pieces(text, m.end())], new[m.group(1)]


def outputs(before, after):
    """{helper: the outputs of the call with the most}"""
    out, refs = {}, copies.by_reference()
    for g, text, m, given, h in calls(after, before):
        found = ["the returned value"] if gives_back(h) else []
        body = h.text[h.text.find("{"):]
        for i, name, pointer in by_place(h):
            v = given[i] if i < len(given) else ""
            whole = v.startswith("&")
            v = v.lstrip("&* ")
            root = re.match(r"[A-Za-z_]\w*", v)
            if not root or not written(body, name, pointer, whole, refs):
                continue
            root = root.group(0)
            end = copies.statement_end(text, m.start())
            if not copies.is_local(text, root) or any(copies.use(root).search(p) and (root != v or copies.reads(p, v) and copies.old_value_read(p, v)) for p in copies.paths_after(text, m, end)):
                found.append(v)
        if len(found) > len(out.get(h.name, ())) or h.name not in out:
            out[h.name] = found
    return out


def differing(before, after):
    """{helper: the parameters for which its calls give different values}"""
    seen = collections.defaultdict(list)
    for _, _, _, given, h in calls(after, before):
        seen[h.name].append((h, [re.sub(r"\s+", "", a) for a in given]))
    out = {}
    for name, them in seen.items():
        h = them[0][0]
        n = min(len(g) for _, g in them)
        names = [(re.findall(r"\w+", p.split("=")[0]) or ["?"])[-1] for p in reach.parameters(h)]
        out[name] = [names[i] for i in range(min(n, len(names))) if len({g[i] for _, g in them}) > 1]
    return out


def too_many(before, after):
    """[(function, its number of arguments)] of those that have more than four now, and more than before"""
    def count(text):
        out = collections.defaultdict(list)
        for f in cppscan.functions(text.replace("\r\n", "\n")):
            try:
                out[f.name].append(len([p for p in reach.parameters(f) if p.strip() not in ("", "void")]))
            except (ValueError, IndexError):
                pass
        return out
    had = count(before)
    return sorted((f, max(n)) for f, n in count(after).items() if max(n) > max([ARGUMENTS] + had.get(f, [])))


def problems(before, after, recipe):
    """[what the recipe does not allow]"""
    out = ["%s gives back %d values (%s): at most %d, Recipe E, point 4. What the caller does not need can be a variable of the helper" % (h, len(o), ", ".join(o), WIDER.get(recipe, LIMIT))
           for h, o in sorted(outputs(before, after).items()) if len(o) > WIDER.get(recipe, LIMIT)]
    if recipe == "D":
        out += ["the calls of %s differ in %d values (%s): Recipe D allows one, use Recipe M" % (h, len(d), ", ".join(d))
                for h, d in sorted(differing(before, after).items()) if len(d) > 1]
    if recipe in ("M", "C"):
        out += ["%s takes %d arguments: at most %d, Recipe %s" % (f, n, ARGUMENTS, recipe) for f, n in too_many(before, after)]
    return out


def main():
    bad = 0
    for c in sys.argv[1:] or [None]:
        files = guard.git("diff", "--name-only", "--diff-filter=M", c + "^", c, "--", "src").split() if c else guard.changed_files()
        recipe = (re.findall(r"(?m)^Recipe: (\w+)", guard.git("show", "-s", "--format=%B", c)) or [""])[0] if c else ""
        for f in files:
            pair = [guard.git("show", "%s:%s" % (r, f)) or "" for r in (c + "^", c)] if c else guard.before_after(f)
            for p in problems(pair[0], pair[1], recipe):
                bad = 1
                print("%s%s: %s" % (c[:10] + " " if c else "", f, p))
    return bad


if __name__ == "__main__":
    sys.exit(main())
