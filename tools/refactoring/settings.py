"""Is a change identical code under the other settings of its #if switches too?

identical.py compares the compiled code of this build, so it cannot see a change in code that an
#if switches off, or in the order of preprocessor lines. This check lets it look at the other
settings as well. It is asked only for a change that the comparison would otherwise refuse for
that reason, and after the usual proof for the normal setting, never instead of it.

For every changed .cpp file:

  - The switches are all names in the conditions in and around the functions that changed, not only
    those next to a changed line: two blocks that changed places may be on at the same time.
  - The file is compiled before and after with every other combination of them, each set in config.h
    of a copy of src/. The code has to be the same each time. A combination that did not compile
    before the change proves nothing, so the change is refused.
  - A changed function that holds lines which only such a combination compiles has to leave a trace
    in its object file, as in the usual proof.
  - A block that is unchanged, but in another function now (a helper right above its own, so that
    the order of the lines is the same), is compared too. There a combination that did not compile
    before the change is not refused but named in the result and in the commit: a person reads it.
  - So is every other change in a function that holds an #if, if no hidden line changed: the code that
    this build sees may have moved past a block that it does not see.
  - A switch that another line sets back (`#undef` further down in config.h) is refused, since that
    combination was never tried.
  - Code that no combination compiles (`#if 0`) has to stay in the same order.
  - GTA_VERSION is set to one version for each way the conditions in these functions can turn out,
    the one closest to the version of the normal build.

Refused without a comparison: a changed header, a change of a preprocessor line that is no
condition (#define), a changed line outside functions, and a switch that config.h does not decide.

guard.py is not affected: it still wants every constant and directive under the same conditions.
"""

import collections
import concurrent.futures
import difflib
import itertools
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import wrapped  # noqa: E402

MOST = 32  # combinations of one file
MOST_PUT_BACK = 128  # the same for putback.py, which has to show each of them
VERSION = "GTA_VERSION"
VERSIONS = re.compile(r"(?m)^#[ \t]*define[ \t]+(GTA3_\w+)[ \t]+(\d+)")
CONDITION = re.compile(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)")
MARK = "SETTING_IS_ON_"
NOT_COMPARED = "a person has to read what no compiler compared: "


class Unknown(identical.Refused):
    """Not even the code before the step can be compiled like this, so nothing can be compared."""


def groups(text):
    """[(line of the #if, line of its #endif, [conditions])] of a text without comments."""
    out, stack = [], []
    for n, l in enumerate(text.split("\n"), 1):
        m = CONDITION.match(l)
        if not m:
            continue
        word, rest = m.group(1), m.group(2).strip()
        if word.startswith("if"):
            stack.append((n, [{"ifdef": "defined(%s)", "ifndef": "!defined(%s)"}.get(word, "%s") % rest]))
        elif not stack:
            raise identical.Refused("line %d: #%s without an #if" % (n, word))
        elif word == "elif":
            stack[-1][1].append(rest)
        elif word == "endif":
            start, conditions = stack.pop()
            out.append((start, n, conditions))
    if stack:
        raise identical.Refused("line %d: an #if without an #endif" % stack[-1][0])
    return out


def names(condition):
    """(switches that are on or off, names compared by value) of a condition"""
    on = set(re.findall(r"\bdefined\s*\(?\s*(\w+)", condition))
    rest = re.sub(r"\bdefined\s*\(?\s*\w+\s*\)?", " ", condition)
    return on, set(re.findall(r"\b[A-Za-z_]\w*", rest))


def changed_lines(before, after):
    """({line of `before`}, {line of `after`}) of two lists of (line, text)"""
    a, b, old, new = [t for _, t in before], [t for _, t in after], set(), set()
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag != "equal":
            old |= {n for n, _ in before[i1:i2]}
            new |= {n for n, _ in after[j1:j2]}
    return old, new


def outside(text, unseen, changed, other):
    """What this build does not see outside the changed functions, in its order, and between it the names of
    the functions that `other` has too. The same before and after: each of these lines has its place still."""
    both = {f.name for f in cppscan.functions(other)}
    rows = [(n, "line " + t) for n, t in unseen if not any(f.start <= n <= f.end for f in changed)]
    return [t for _, t in sorted(rows + [(f.start, "function " + f.name) for f in cppscan.functions(text) if f.name in both])]


def involved(texts, unseen):
    """The conditions in and around the changed functions. `texts`, `unseen`: before and after,
    the second as identical.unseen() gives it."""
    plain = [cppscan.blank(t, True) for t in texts]
    functions = identical.new_functions(texts[1], texts[0]), identical.new_functions(texts[0], texts[1])
    out = []
    own = wrapped.lines(*texts)  # left out before the comparison, or an older #endif may pass for the new one
    unseen = unseen[0], [(n, t) for n, t in unseen[1] if n not in own]
    if outside(texts[0], unseen[0], functions[0], texts[1]) == outside(texts[1], unseen[1], functions[1], texts[0]):
        # nothing changed there, so an #endif further down cannot be the one that came or went
        unseen = [[(n, t) for n, t in rows if any(f.start <= n <= f.end for f in mine)] for rows, mine in zip(unseen, functions)]
    for text, mine, lines in zip(plain, functions, changed_lines(*unseen)):
        rows = text.split("\n")
        for n in sorted(lines):
            if not any(f.start <= n <= f.end for f in mine):
                raise identical.Refused("line %d is outside the changed functions: %s" % (n, rows[n - 1].strip()))
            if (rows[n - 1].lstrip().startswith("#") and not CONDITION.match(rows[n - 1])) or n > 1 and rows[n - 2].rstrip().endswith("\\"):
                raise identical.Refused("line %d is a preprocessor line, but no condition: %s" % (n, rows[n - 1].strip()))
        for start, end, conditions in groups(text):
            if any(start <= f.end and end >= f.start for f in mine):
                out += conditions
    return sorted(set(out))


def versions(conditions, config):
    """The other values of GTA_VERSION to try: one for each way these conditions can turn out."""
    known = {n: int(v) for n, v in VERSIONS.findall(config)}
    now = re.findall(r"(?m)^#[ \t]*define[ \t]+%s[ \t]+(\w+)" % VERSION, config)
    if len(now) != 1 or now[0] not in known:
        raise identical.Refused("config.h does not say which %s this is" % VERSION)
    tests = []
    for c in conditions:
        if VERSION in names(c)[1]:
            tests += re.findall(r"\b%s\s*(<=|>=|==|!=|<|>)\s*(\w+)" % VERSION, c)
            if len(re.findall(r"\b%s\b" % VERSION, c)) != len(re.findall(r"\b%s\s*(?:<=|>=|==|!=|<|>)\s*GTA3_\w+" % VERSION, c)):
                raise identical.Refused("a comparison of %s that is not understood: %s" % (VERSION, c))
    for _, name in tests:
        if name not in known:
            raise identical.Refused("config.h does not define " + name)
    compare = {"<": int.__lt__, "<=": int.__le__, ">": int.__gt__, ">=": int.__ge__, "==": int.__eq__, "!=": int.__ne__}
    result = lambda v: tuple(compare[op](known[v], known[name]) for op, name in tests)  # noqa: E731
    out = {result(now[0]): now[0]}
    for v in sorted(known, key=lambda v: (abs(known[v] - known[now[0]]), v)):
        out.setdefault(result(v), v)
    return [v for v in out.values() if v != now[0]]


def switched_on(cc, root, rel, text, switches):
    """Which of these are defined at the end of the file in the normal build."""
    ask = "".join("\n#ifdef %s\n%s%s\n#endif" % (s, MARK, s) for s in switches)
    path = os.path.join(identical.WORK, "tmp", "ask_%s_%s" % (identical.worker(), os.path.basename(rel)))
    identical.write(path, text + ask + "\n")
    try:
        found = identical.preprocess(cc, root, rel, path)
    finally:
        os.remove(path)
    return {s for s in switches if marked(s, found)}


def marked(switch, found):
    """Does this preprocessed text have the line of a switch? Not with \\s, which goes on over the end of a
    line: it took minutes for 50,000 empty lines."""
    return bool(re.search(rb"(?m)^[ \t]*%s%s[ \t\r]*$" % (MARK.encode(), switch.encode()), found))


def combinations(conditions, config, on, fewer=False, most=MOST):
    """[{switch: True or False, GTA_VERSION: name}] of every setting but the normal one. `fewer`: if
    there are too many, only those with one difference."""
    switches = sorted(set().union(*[names(c)[0] for c in conditions]))
    values = set().union(*[names(c)[1] for c in conditions])
    odd = sorted(v for v in values if v != VERSION and not v.startswith("GTA3_"))
    if odd:
        raise Unknown("a switch that is compared by its value: " + ", ".join(odd))
    choices = [[(s, s in on), (s, s not in on)] for s in switches]
    if VERSION in values:
        choices.append([(VERSION, None)] + [(VERSION, v) for v in versions(conditions, config)])
    size = 1
    for c in choices:
        size *= len(c)
    if size - 1 > most and fewer and sum(map(len, choices)) - len(choices) <= most:
        normal = {k: v for (k, v), *_ in choices}
        return [dict(normal, **{k: v}) for c in choices for k, v in c[1:]]
    if size - 1 > most:
        raise Unknown("%d combinations of %s: more than %d" % (size - 1, ", ".join(switches), most))
    return [dict(c) for c in itertools.islice(itertools.product(*choices), 1, None)]


def configured(config, setting, on):
    """config.h with this setting. Only what differs from the normal build is touched."""
    import switches
    version = setting.get(VERSION)
    if version:
        config = re.sub(r"(?m)^(#[ \t]*define[ \t]+%s[ \t]+)\w+" % VERSION, r"\g<1>" + version, config)
    differ = sorted(s for s, state in setting.items() if s != VERSION and state != (s in on))
    try:
        return switches.switch(config, [s for s in differ if s in on], [s for s in differ if s not in on])
    except RuntimeError as e:
        raise Unknown(str(e))


def label(setting, on):
    return ", ".join("%s %s" % (s, v if s == VERSION else "on" if v else "off") for s, v in sorted(setting.items())
                     if (v is not None if s == VERSION else v != (s in on)))


def link(a, b):
    """A second name for the file, without copying it: nothing writes to these."""
    try:
        os.link(a, b)
    except OSError:  # another drive
        shutil.copyfile(a, b)


def copy_of(root, name, rel, config):
    """A src/ with everything that one file can include, and another config.h."""
    there = os.path.join(identical.WORK, "tmp", "set_%s_%s" % (identical.worker(), name))
    keep = os.path.basename(rel)

    def leave_out(folder, files):
        return [f for f in files if f.endswith((".cpp", ".c")) and f != keep or f == "config.h"]
    shutil.copytree(os.path.join(root, "src"), os.path.join(there, "src"), ignore=leave_out, copy_function=link)
    identical.write(os.path.join(there, "src", "core", "config.h"), config)
    return there


def compare(cc, roots, rel, texts, setting, on, normal, number, helpers=()):
    """One setting: ({lines seen before}, {lines seen after}). `normal`: those of the normal build.
    `helpers`: lines of new functions (wrapped.py). Where one of them is compiled, the code need not be the same."""
    config = [identical.read(r, "src/core/config.h") for r in roots]
    says = label(setting, on)
    made, seen, objects = [], [], []
    try:
        for side, root in enumerate(roots):
            made.append(copy_of(root, "%d_%d" % (number, side), rel, configured(config[side], setting, on)))
            try:
                raw = identical.preprocess(cc, made[side], rel)
                objects.append(identical.compile_text(cc, rel, identical.neutral(raw)))
            except RuntimeError as e:
                raise (identical.Refused if side else Unknown)("%s does not compile with %s %s the change%s" % (
                    rel, says, "after" if side else "before", ": " + str(e).strip().split("\n")[-1][-200:] if side else ", so that setting proves nothing"))
            wanted = {s for s, state in setting.items() if s != VERSION and state}
            if not side:
                odd = sorted(wanted ^ switched_on(cc, made[side], rel, texts[side], set(setting) - {VERSION}))
                if odd:
                    raise Unknown("%s does not stay as set with %s: another line changes it again" % (", ".join(odd), says))
            seen.append(identical.visible(raw, made[side])[rel.upper()])
        if any(n in seen[1] for n in helpers):
            return seen
        diff = identical.differences(*objects)
        if diff:
            raise identical.Refused("not the same code in %s with %s: %s" % (rel, says, "; ".join(diff[:4])))
        for f in identical.new_functions(*texts):
            if any(n in seen[1] and n not in normal[1] for n in range(f.start, f.end + 1)):
                try:
                    identical.probe(cc, made[1], rel, texts[1], f, {rel: objects[1]})
                except identical.Refused as e:
                    raise identical.Refused("with %s: %s" % (says, e))
        return seen
    finally:
        for d in made:
            shutil.rmtree(d, ignore_errors=True)


def check(cc, old, new, rel, texts, normal, moved=False, how=compare):
    """(why it is refused, or "", what was compared) for one file. `old`, `new`: folders with src/,
    `texts`: the file before and after, `normal`: the lines of both that the normal build sees,
    `moved`: these lines did not change, they are only in another function; see NOT_COMPARED.
    With cc.strict (putback.py) nothing is left for a person to read: every combination has to compile before and
    after, and some setting has to compile each line that is new or in a new function."""
    dropped, strict = [], getattr(cc, "strict", False)
    moved = moved and not strict

    def one(k):
        try:
            return how(cc, (old, new), rel, texts, settings[k], on, normal, k)
        except Unknown:
            if not moved:
                raise
            dropped.append(k)
            return set(), set()
    try:
        if not rel.endswith((".cpp", ".c")):
            raise identical.Refused("a header, which other settings are not compared for")
        conditions = involved(texts, [identical.unseen(t, s) for t, s in zip(texts, normal)])
        config = identical.read(old, "src/core/config.h")
        if config != identical.read(new, "src/core/config.h"):
            raise identical.Refused("config.h changed as well")
        switches = set().union(*[names(c)[0] for c in conditions])
        on = switched_on(cc, old, rel, texts[0], switches)
        settings = combinations(conditions, config, on, moved, MOST_PUT_BACK if strict else MOST)
        for s in settings if not moved else ():
            configured(config, s, on)  # refuse before anything is compiled
        seen = [set(normal[0]), set(normal[1])]
        with concurrent.futures.ThreadPoolExecutor(max(1, machine.JOBS // 2)) as pool:
            for found in pool.map(one, range(len(settings))):
                seen = [a | b for a, b in zip(seen, found)]
        never = [[(n, t) for n, t in identical.unseen(x, s) if not CONDITION.match(t)] for x, s in zip(texts, seen)]
        odd = identical.first_change(*never)
        if odd:
            raise identical.Refused("line %d is compiled with none of these settings: %s" % odd)
        if strict:
            before = {f.name for f in cppscan.functions(texts[0])}
            asked = {n for f in cppscan.functions(texts[1]) if f.name not in before for n in range(f.start, f.end + 1)}
            for n, t in never[1]:
                if n in asked and t.strip():
                    raise identical.Refused("line %d is compiled with none of these settings, so nothing is known of it: %s" % (n, t.strip()))
        used = collections.Counter(s for x in settings for s in x)
        result = "the same with %d other settings of %s" % (len(settings) - len(dropped), ", ".join(sorted(used)))
        if dropped:
            differ = {k: {(s, v) for s, v in settings[k].items() if (v is not None if s == VERSION else v != (s in on))} for k in dropped}
            dropped = [k for k in dropped if not any(differ[o] < differ[k] for o in dropped)]  # X off says it for X off, Y on
            result += "; %s%s with %s" % (NOT_COMPARED, rel, "; ".join(label(settings[k], on) for k in sorted(dropped)[:8]) + (
                " and %d more" % (len(dropped) - 8) if len(dropped) > 8 else ""))
        return "", result
    except Unknown as e:
        return ("", "%s%s, %s" % (NOT_COMPARED, rel, e)) if moved else (str(e), "")
    except identical.Refused as e:
        return str(e), ""
