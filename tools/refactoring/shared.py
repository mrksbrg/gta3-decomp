#!/usr/bin/env python
"""Recipe H: share a helper that a split has copied.

    python tools/refactoring/shared.py [COMMIT]          # default: the working tree

One copy loses its `static`, the others are deleted, and every file that had one includes a small header with
the declaration. That is the same program only if all copies were the same function, so it is checked that

  - the copies are the same token by token, under the same #if, without a static variable, and the one that
    stays keeps its text but for the word `static`;
  - what they use means the same in every file: nothing that a file declares or defines for itself, but another
    helper shared in the same step; the same #defines before the #includes; and the same machine code of every
    copy, compiled without optimisation, which depends on every type, macro and declaration that is used;
  - nothing else in the program has the name;
  - nothing else changes: the rest of each file is what it was, and compiles, without optimisation, to the same code;
  - a run executes the helper through every file that calls it. One that no run executes is judged under its callers,
    if only helpers shared in the same step call it: one of them has to run through that file. The other lines, and other calls, need no run: the
    compiled code shows that they do the same.
"""

import collections
import concurrent.futures
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import copied  # noqa: E402
import covmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import randoms  # noqa: E402
import replayed  # noqa: E402
import splits  # noqa: E402

RECIPE = "H"
EVIDENCE = "Evidence: a shared helper, "  # in the commit message
INCLUDE = re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]*"([^"]+)"[ \t]*$')
WORD = r"(?<![\w.:>])%s\b"


def is_one(message):
    return "\nRecipe: %s\n" % RECIPE in message


def cut(text, functions):
    """The text with these functions blanked, and with the declarations that announce them."""
    lines = text.split("\n")
    for f in functions:
        for n in range(f.start - 1, f.end):
            lines[n] = ""
    plain = cppscan.blank("\n".join(lines), True)
    for f in functions:
        plain = re.sub(r"(?m)^[ \t]*static\b[^;{}#]*\b%s\s*\([^;{}]*\)\s*;" % re.escape(f.name),
                       lambda m: "\n" * m.group(0).count("\n"), plain)
    return plain


def head(function):
    """The tokens of a function's declaration, without `static`."""
    t = copied.tokens(cppscan.blank(function.text, True).split("{", 1)[0])
    return t[1:] if t[:1] == ("static",) else t


def in_text(before, after, header, old_header=""):
    """-> (problems, {key: (the file that keeps it, {file: its copy before})}). `before`, `after`: {file: text}."""
    inner = splits.without_guard(header)[0]
    if inner is None:
        return ["the header needs #pragma once, or an include guard around all of it"], {}
    known = cppscan.blank(splits.without_guard(old_header)[0] or "", True) if old_header else ""
    plain = cppscan.blank(inner, True)
    if "#" in plain or "{" in plain:
        return ["the header may hold only declarations of the shared helpers"], {}
    told = [copied.tokens(d) for d in plain.split(";") if d.strip()]
    earlier = [copied.tokens(d) for d in known.split(";") if d.strip()]
    if [d for d in told if d in earlier] != earlier:
        return ["the header has lost a declaration"], {}
    told = [d for d in told if d not in earlier]
    old, new = [{f: copied.helpers(t) for f, t in side.items()} for side in (before, after)]
    free = {f: {copied.key(g): g for g in cppscan.functions(t)} for f, t in after.items()}
    was_free = {f: {copied.key(g) for g in cppscan.functions(t)} - set(old[f]) for f, t in before.items()}
    shared, problems = {}, []
    for k in sorted({k for f in old for k in old[f] if k not in new[f]}):
        there = {f: old[f][k] for f in old if k in old[f]}
        keeps = [f for f in there if k in free[f]]
        if len(there) < 2 or len(keeps) != 1:
            problems.append("%s: %d of %d copies are left without `static`, it has to be one of several" % (k[0], len(keeps), len(there)))
            continue
        shared[k] = keeps[0], there
    if not shared and not problems:
        problems.append("no helper is shared")
    if problems:
        return problems, {}
    names = {k[0] for k in shared}
    if sorted(head(there[keep]) for keep, there in shared.values()) != sorted(told):
        problems.append("the header has to declare each shared helper once, as it is defined, and nothing else")
    for k, (keep, there) in sorted(shared.items()):
        texts = {f: copied.tokens(g.text) for f, g in there.items()}
        if len(set(texts.values())) > 1:
            problems.append("%s: its copies are not the same: %s" % (k[0], "  |  ".join(", ".join(x) for x in copied.same_groups(there))))
            continue
        if copied.tokens(free[keep][k].text) != texts[keep][1:]:
            problems.append("%s: the shared function is not the text of the copies without `static`" % k[0])
        if "static" in texts[keep][1:]:
            problems.append("%s has a static variable: every copy had its own" % k[0])
        if "=" in head(there[keep]):
            problems.append("%s has a default argument, which only one declaration may have" % k[0])
        if any(splits.around(before[f]).get(g.start) for f, g in there.items()):
            problems.append("%s stands under an #if" % k[0])
        used = splits.used_names(there[keep].text)
        for f in there:
            own = set()
            for i in splits.items(before[f]):
                if i.kind != "function" or re.match(r"static\b|inline\b", i.text):
                    own |= i.names if i.kind != "include" else set()
            clash = sorted((own - names - splits.RESERVED - {k[0]}) & used)
            if clash:
                problems.append("%s uses what %s declares for itself: %s" % (k[0], os.path.basename(f), ", ".join(clash[:4])))
    if set(f for _, there in shared.values() for f in there) != set(before):
        problems.append("a file without a copy of the helper changes, too: %s" % ", ".join(sorted(set(before) - {f for _, t in shared.values() for f in t})))
    return problems, shared


def rest(before, after, shared, header_name):
    """Is the rest of every file what it was, but for one #include of the header?"""
    problems, first = [], {}
    for f in sorted(before):
        mine = [there[f] for keep, there in shared.values() if f in there]
        keys = {k for k, (keep, there) in shared.items() if keep == f}
        kept = [g for g in cppscan.functions(after[f]) if copied.key(g) in keys]
        a, b = cut(before[f], mine), cut(after[f], kept)
        old, new = [[m for m in INCLUDE.finditer(t) if m.group(1) == header_name] for t in (a, b)]
        if len(new) != 1:
            problems.append("%s has to include %s once" % (os.path.basename(f), header_name))
            continue
        if not old:
            m, its = new[0], splits.items(after[f])
            at = next(n for n, i in enumerate(its) if i.kind == "include" and '"%s"' % header_name in i.text)
            code = next((n for n, i in enumerate(its) if i.kind in ("function", "type", "other", "define")), len(its))
            if its[at].cond or at > code and its[code].kind != "define" or any(i.kind == "include" for i in its[at + 1:code]):
                problems.append("%s has to include %s after its other #includes, before all code and under no #if" % (os.path.basename(f), header_name))
            b = b[:m.start()] + b[m.end():]
        if copied.tokens(a) != copied.tokens(b):
            problems.append("%s: something else changes, too" % os.path.basename(f))
        its = splits.items(before[f])
        last = max([n for n, i in enumerate(its) if i.kind == "include"] + [0])
        first[f] = [i.text for i in its[:last] if i.kind in ("define", "undef")]
    if len({tuple(v) for v in first.values()}) > 1:
        problems.append("the files have other #defines before their #includes, so the headers may say something else")
    return problems


def elsewhere(names, files, find):
    """Uses of the name in any other file of the program. `find`: name -> {file: text}"""
    out = []
    for n in sorted(names):
        for f, t in sorted(find(n).items()):
            if f not in files and re.search(WORD % re.escape(n), cppscan.blank(t)):
                out.append("%s: %s has something of that name, too" % (n, f))
    return out


def by_name(name, value):
    """The value of a function's piece, where what refers to the function itself does so by its name: the unwind
    data names the section of a public function, but the symbol of a static one."""
    def own(t):
        return (name, t[1]) if isinstance(t[0], tuple) and t[0][1:2] == (name,) and t[0][0].startswith(".text") else t
    return {k: (flags, data, tuple((a, kind, own(t)) for a, kind, t in moved)) for k, (flags, data, moved) in value.items()}


def compiled(before, after, shared):
    """Differences of the unoptimised code. `before`, `after`: {file: identical.pieces()}"""
    import identical
    names, problems, seen = {k[0] for k in shared}, [], collections.defaultdict(list)
    for f in sorted(before):
        for n in sorted(set(before[f]) | set(after[f])):
            a, b, short = before[f].get(n), after[f].get(n), covmap.short_name(n)
            readable = identical.readable(("", n))
            if short in names and (a or b).what == "code":
                seen[n].append((f, a, b))
            elif a is None or b is None:
                if not (a or b).anywhere:
                    problems.append("%s %s in %s" % (readable, "is new" if a is None else "is gone", os.path.basename(f)))
            elif a != b:
                problems.append("%s differs in %s" % (readable, os.path.basename(f)))
    if {covmap.short_name(n) for n in seen} != names:
        problems.append("the compiler left no code of %s" % ", ".join(sorted(names - {covmap.short_name(n) for n in seen})))
    for n, rows in sorted(seen.items()):
        readable = identical.readable(("", n))
        old, new = [a for _, a, _ in rows if a], [b for _, _, b in rows if b]
        if len(new) != 1 or new[0].static or not all(a.static for a in old):
            problems.append("%s is not one shared function after the step" % readable)
        elif any(by_name(n, a.value) != by_name(n, new[0].value) for a in old):
            problems.append("%s means something else in one of the files" % readable)
    return problems


def callers(before, shared, name, f):
    """The shared helpers that call `name` in file f, or None if anything else there mentions it. The text counts,
    so under every #if. What other files say is seen by elsewhere()."""
    out, plain = set(), before[f]
    for k, (_, there) in shared.items():
        if f in there:
            if k[0] != name and re.search(WORD % re.escape(name), cppscan.blank(there[f].text)):
                out.add(k)
    left = cut(plain, [there[f] for _, there in shared.values() if f in there])
    return None if re.search(WORD % re.escape(name), left) else out


def executed(before, shared, known):
    """-> ([(file, line, why)] of the copies that no run is known to execute, the number of lines and calls looked at,
    and how many of them no run executes). `known`: file -> {line: replayed.Known} of the text before. A copy is static,
    so what runs it came through its file. The other lines need no run once compiled() has found that all copies
    and all callers are the same code."""
    out, count, without, ran, called = [], 0, 0, set(), set()
    for k, (keep, there) in sorted(shared.items()):
        rows = {f: sorted(replayed.code_lines(g, f)) for f, g in there.items()}
        for f, r in sorted(rows.items()):
            if re.search(WORD % re.escape(k[0]), cut(before[f], [there[f]])):
                called.add((k, f))
            if any(known(f).get(n, replayed.NOTHING).runs for n in r):
                ran.add((k, f))
        for i, n in enumerate(rows[keep]):
            count += 1
            # the copies are one function: a run may execute the line in any of them, if they are laid out the same
            if not any(known(f).get(r[i], replayed.NOTHING).runs for f, r in rows.items() if len(r) == len(rows[keep])):
                without += 1

    def stands(k, f, seen=()):
        """Does a run reach it through this file, or a shared helper above it, if only shared helpers call it?"""
        if (k, f) in ran:
            return True
        above = callers(before, shared, k[0], f)
        return bool(above) and any(stands(c, f, seen + (k,)) for c in above if c not in seen)
    for k, f in sorted(called):
        if not stands(k, f):
            out.append((f, shared[k][1][f].start, "no run executes %s through this file" % k[0]))
    names = "|".join(sorted(re.escape(k[0]) for k in shared))
    for f in sorted(before):
        mine = [there[f] for _, there in shared.values() if f in there]
        for n, l in enumerate(cut(cppscan.blank(before[f]), mine).split("\n"), 1):
            if re.search(r"\b(?:%s)\b" % names, l):
                count += 1
                if not known(f).get(n, replayed.NOTHING).runs:
                    without += 1
    return out, count, without


def check(files, base="HEAD", tip=None, replay=True):
    """-> (problems, note). `replay`: also ask the coverage maps."""
    base = guard.git("rev-parse", base).strip()
    show = lambda c, f: replayed.clean(guard.git("show", "%s:%s" % (c, f)))  # noqa: E731
    headers, units = [f for f in files if f.endswith(".h")], [f for f in files if f.endswith((".cpp", ".c"))]
    if len(headers) != 1 or len(units) < 2 or len(units) + 1 != len(files) or len({os.path.dirname(f) for f in files}) != 1:
        return ["this recipe changes files of one folder that have a copy, and one small header"], ""
    before, after = {f: show(base, f) for f in units}, {f: replayed.clean(splits.text_of(f, tip)) for f in units}
    if not all(before.values()) or not all(after.values()):
        return ["a file is new or gone"], ""
    if len({splits.root(f, tip) for f in units}) != 1:
        return ["the files do not come from one split"], ""
    problems, shared = in_text(before, after, replayed.clean(splits.text_of(headers[0], tip)), show(base, headers[0]))
    if problems:
        return problems, ""
    name = os.path.basename(headers[0])
    problems = rest(before, after, shared, name) + elsewhere({k[0] for k in shared}, set(files), lambda n: splits.grep(n, tip))
    if not show(base, headers[0]):
        problems += ["there is another file with the name %s: %s" % (name, f) for f in (guard.git("ls-tree", "-r", "--name-only", tip or base) or "").split()
                     if os.path.basename(f).lower() == name.lower() and f != headers[0]]
    for f in units:
        if randoms.in_change(before[f], after[f]):
            problems.append("%s: a function that changes has two random calls in one expression" % f)
    note = ", ".join(sorted(k[0] for k in shared))
    if problems:
        return problems, note
    roots = replayed.folders(base, tip)()
    if roots:
        import identical
        cc, old, new = roots
        with concurrent.futures.ThreadPoolExecutor(machine.JOBS) as pool:
            job = lambda x: identical.compile_text(cc, x[1], identical.neutral(identical.preprocess(cc, x[0], x[1])), identical.pieces, " /Od")  # noqa: E731
            both = list(pool.map(job, [(root, f) for root in (old, new) for f in units]))
        problems += compiled(dict(zip(units, both)), dict(zip(units, both[len(units):])), shared)
        note += "" if problems else ", the same code without optimisation"
    else:
        note += ", the comparison of the compiled code is pending"
    if replay and not problems:
        out, count, without = executed(before, shared, lambda f: replayed.state(f, base))
        problems += ["%s:%d: %s" % x for x in out]
        if without and not roots:  # nothing stands for them
            problems.append("no run executes %d of %d lines and calls, and here is no compiler to compare them" % (without, count))
        note += "" if problems else ", runs execute it through every file and %s %d lines and calls" % (
            "%d of" % (count - without) if without else "all", count)
    return problems, note


def main():
    c = sys.argv[1] if len(sys.argv) > 1 else None
    files = guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split() if c else guard.changed_files()
    problems, note = check(files, *((c + "^", c) if c else ()))
    print("\n".join("  " + p for p in problems) if problems else "ok: " + note)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
