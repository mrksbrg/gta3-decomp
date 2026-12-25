"""May a step put a new helper inside an #if of its own?

A helper taken out of an #if block has to stand inside the same #if, or the other setting no longer
compiles. So new #if ... #endif lines outside functions are allowed in a .cpp file when

  - they enclose nothing but new static functions, blank lines, comments and other such #ifs: no
    function that was there before, no declaration, no #define, #include, #elif or #else,
  - every place that uses a helper, at least one, stands under the same conditions as the helper
    itself, token by token and in the same order, the ones further out included.

The usual proof is for the build that is played. In addition the file is compiled before and after
under the other settings of the switches in and around the changed functions (settings.py). With
identical code as proof, the code has to be the same under each of them, and so it has for a helper
that the normal build does not compile, since no run can vouch for it. With another proof the code has
to be the same wherever the helper is switched off, and to compile wherever it is on.
Only a Windows computer can do that: a step made elsewhere is compared by gate.py before its replay.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import enums  # noqa: E402

DIRECTIVE = re.compile(r"\s*#\s*(\w+)")


class Refused(Exception):
    pass


def found(before, after):
    """[(line of #if, line of #endif, [helpers])] of the new #ifs that hold only new helpers. Raises
    Refused if such a helper is used under other conditions. Any other new #if is not in the list, so
    that the usual checks refuse it."""
    if "#" not in after:
        return []
    rows, functions = cppscan.blank(after, True).split("\n"), cppscan.functions(after)
    known = {f.name for f in cppscan.functions(before)}
    owner = {n: f for f in functions for n in range(f.start, f.end + 1)}
    stack, out = [], []  # of [line, fine, helpers]
    for n, l in enumerate(rows, 1):
        if n in owner:
            f = owner[n]
            for s in stack:
                if f not in s[2]:
                    s[2].append(f)
                    s[1] = s[1] and f.name not in known and "::" not in f.name and bool(re.match(r"\s*(inline\s+)?static\b", f.text))
            continue
        if not l.strip():
            continue
        m = DIRECTIVE.match(l)
        word = m.group(1) if m else ""
        if word in ("if", "ifdef", "ifndef"):
            stack.append([n, not l.rstrip().endswith("\\"), []])
        elif word == "endif" and stack:
            start, fine, inside = stack.pop()
            if fine and inside:
                out.append((start, n, inside))
            elif stack:
                stack[-1][1] = False
        else:
            for s in stack:
                s[1] = False
    text = cppscan.blank(after).split("\n")
    for f in {f for g in out for f in g[2]}:
        here = enums.around(after, f.start)
        used = [n for n, l in enumerate(text, 1) if not f.start <= n <= f.end and re.search(r"\b%s\b" % re.escape(f.name), l)]
        if not used:
            raise Refused("line %d: nothing uses %s" % (f.start, f.name))
        for n in used:
            if enums.around(after, n) != here:
                raise Refused("line %d uses %s under other #if conditions than line %d defines it" % (n, f.name, f.start))
    return sorted(out, key=lambda g: g[0])


def without(before, after):
    """The text `after` with those #if and #endif lines left empty."""
    rows = after.split("\n")
    for start, end, _ in found(before, after):
        rows[start - 1] = rows[end - 1] = ""
    return "\n".join(rows)


def lines(before, after):
    """The numbers of these #if and #endif lines."""
    return {n for g in found(before, after) for n in g[:2]}


def only_these(texts, seen):
    """Does the step only take code into helpers that the normal build compiles, with every line that it does not
    see at the same place as before? Then the step is like any other in code that is switched on, and a setting
    that cannot be compiled here (another platform's) does not count against it: it is named, and a person reads
    it. `seen`: lines of both texts."""
    import identical
    there = found(*texts)
    if any(not seen[1] & set(range(f.start, f.end + 1)) for g in there for f in g[2]):
        return False
    own = {n for g in there for n in g[:2]}
    old, new = identical.unseen(texts[0], seen[0]), [(n, t) for n, t in identical.unseen(texts[1], seen[1]) if n not in own]
    return bool(there) and not identical.first_change(old, new) or same_at_the_call(texts, seen, own)


JUMP = re.compile(r"(return\b.*|continue|break);$")


def same_at_the_call(texts, seen, own=()):
    """The same with each new helper put back where it is called. The old #if may stay around the call, and what
    moved may pass other #ifs. Then every line that the normal build does not see has to come in the same order,
    and between the same lines of code that it does see. Only new static helpers that are used once; without any
    helper the texts are compared as they are. `own`: lines of the new text to leave out."""
    known = {f.name for f in cppscan.functions(texts[0])}
    plain, place = cppscan.blank(texts[1]).split("\n"), {}
    for f in cppscan.functions(texts[1]):
        if f.name in known:
            continue
        used = [n for n, l in enumerate(plain, 1) if not f.start <= n <= f.end and re.search(r"\b%s\b" % re.escape(f.name), l)]
        if len(used) != 1 or "::" in f.name or not re.match(r"\s*(inline\s+)?static\b", f.text) or not seen[1] & set(range(f.start, f.end + 1)):
            return False
        place[f] = used[0]

    def where(n, depth=0):
        f = next((f for f in place if f.start <= n <= f.end), None)
        return where(place[f], depth + 1) + (n,) if f and depth <= len(place) else (n,)

    def blocks(text, lines, helpers, leave_out):
        """[(line that is not seen, the line of code before it, the one after it)]"""
        rows = {n: re.sub(r"\s+", " ", l).strip() for n, l in enumerate(cppscan.blank(text, True).split("\n"), 1) if l.strip() and n not in leave_out}
        for f, call in helpers.items():
            head = next(n for n in range(f.start, f.end + 1) if plain[n - 1].rstrip().endswith("{"))
            for n in list(range(f.start, head + 1)) + [f.end, call]:
                rows.pop(n, None)
        order = sorted(rows, key=where if helpers else None)
        out, before, waiting = [], "", []
        for n in order:
            if n not in lines:
                waiting.append((rows[n], before))
                continue
            before = "a jump" if JUMP.match(rows[n]) else rows[n]
            out += [w + (before,) for w in waiting]
            waiting = []
        return out + [w + ("",) for w in waiting]
    return blocks(texts[0], seen[0], {}, ()) == blocks(texts[1], seen[1], place, own)


def compare(cc, old, new, rel, texts):
    """Why the other settings do not allow this step, or "". For a step without identical code."""
    import identical
    import settings
    try:
        inside = [f for g in found(*texts) for f in g[2]]
        if not inside:
            return ""
        normal = [identical.visible(identical.preprocess(cc, r, rel), r)[rel.upper()] for r in (old, new)]
        # no run can vouch for a helper that the normal build leaves out: the same code everywhere
        helpers = {n for f in inside for n in range(f.start, f.end + 1) if normal[1] & set(range(f.start, f.end + 1))}
        return settings.check(cc, old, new, rel, texts, normal, only_these(texts, normal), how=lambda *a: settings.compare(*a, helpers=helpers))[0]
    except (Refused, identical.Refused) as e:
        return str(e)


def in_files(files):
    """The same for the working tree against HEAD: (why not, or "", is there such a helper?)."""
    import guard
    import identical
    import machine
    there = False
    for f in files:
        texts = [(t or "").replace("\r\n", "\n") for t in guard.before_after(f)] if f.endswith(".cpp") else [""]
        try:
            if not all(texts) or not found(*texts):
                continue
        except Refused as e:
            return "%s: %s" % (f, e), True
        there = True
        why = compare(identical.Compiler(), identical.snapshot("HEAD"), machine.REPO, f, texts) if machine.WINDOWS else ""
        if why:
            return "%s: %s" % (f, why), True
    return "", there


def in_commit(cc, commit):
    """The same for a commit: gate.py asks it for each, whatever its proof."""
    import guard
    import identical
    if not re.search(r"(?m)^\+[ \t]*#[ \t]*if", guard.git("show", "--format=", "-U0", commit, "--", "src/*.cpp") or ""):
        return ""
    cc.learn([], commit)
    for f in guard.git("diff", "--name-only", commit + "^", commit, "--", "src").split():
        texts = [(guard.git("show", "%s:%s" % (c, f)) or "").replace("\r\n", "\n") for c in (commit + "^", commit)]
        if f.endswith(".cpp") and all(texts):
            try:
                there = found(*texts)
            except Refused:
                continue  # not a helper of this kind, or refused by the other checks
            why = compare(cc, identical.snapshot(commit + "^"), identical.snapshot(commit), f, texts) if there else ""
            if why:
                return "%s: %s" % (f, why)
    return ""
