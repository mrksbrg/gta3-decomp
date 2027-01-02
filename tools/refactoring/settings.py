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
  - Where the code differs, the compiler may only have filled a new helper in differently. If the normal build has the
    very same code, it is enough that logic.py finds the text that this combination compiles the same at every place
    with the helpers filled in, and that each of them gets plain variables of just the types that it takes, and
    returns one of just its own type: the normal build may never read what only the hidden lines use. The commit names such a combination. Not for putback.py.
  - Code that no combination compiles (`#if 0`) has to stay in the same order.
  - GTA_VERSION is set to one version for each way the conditions in these functions can turn out,
    the one closest to the version of the normal build.

Refused without a comparison: a changed header, a change of a preprocessor line that is no
condition (#define), a changed line outside functions, and a switch that config.h does not decide.

guard.py is not affected: it still wants every constant and directive under the same conditions.
"""

import collections
import concurrent.futures
import contextlib
import difflib
import functools
import itertools
import os
import re
import shutil
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import wrapped  # noqa: E402

MOST = 64  # combinations of one file; 32 refused a helper inside an #if of a function with 6 switches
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


def always(texts, conditions, config, on):
    """Those of the conditions that hold in every build made here: only `defined`s joined by ||, one of them
    given by the project and not by config.h, as `defined RW_D3D9 || defined RWLIBS` around a whole file.
    Turned off, the file would be empty; that says nothing about a step. With an #else or #elif it is asked."""
    out = set()
    for c in conditions:
        terms = [re.match(r"defined\s*(\(?)\s*(\w+)\s*(\)?)$", t.strip()) for t in c.split("||")]
        if all(t and bool(t.group(1)) == bool(t.group(3)) for t in terms) and any(
                t.group(2) in on and not re.search(r"(?m)^[ \t/]*#[ \t]*(define|undef)[ \t]+%s\b" % t.group(2), config) for t in terms):
            out.add(c)
    for text in texts:
        stack = []
        for l in cppscan.blank(text, True).split("\n"):
            m = CONDITION.match(l)
            word = m.group(1) if m else ""
            if word.startswith("if"):
                stack.append({"ifdef": "defined(%s)", "ifndef": "!defined(%s)"}.get(word, "%s") % m.group(2).strip())
            elif word in ("elif", "else") and stack:
                out.discard(stack[-1])
            elif word == "endif" and stack:
                stack.pop()
            elif re.match(r"\s*#\s*(define|undef)\b", l):
                out = {c for c in out if l.split("#", 1)[1].split()[1].split("(")[0] not in names(c)[0]}
    return out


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


FREE, ASKED, NUMBER, BY_ONE = {}, collections.Counter(), itertools.count(), threading.Lock()


@contextlib.contextmanager
def copies_kept(roots, rel):
    """Meanwhile take() may hand out a copy of these roots again: the settings of one question differ in config.h only, and thousands of links take long on a slow disk."""
    keys = [(r, rel) for r in roots]
    with BY_ONE:
        ASKED.update(keys)
    try:
        yield
    finally:
        with BY_ONE:
            ASKED.subtract(keys)
            old = [d for k in set(keys) if not ASKED[k] for d in FREE.pop(k, [])]
        for d in old:
            shutil.rmtree(d, ignore_errors=True)


def take(root, rel, config):
    """A copy for one setting alone: one that is free, with this config.h, or a new one"""
    with BY_ONE:
        there = FREE[root, rel].pop() if FREE.get((root, rel)) else None
    if there is None:
        return copy_of(root, "k%d" % next(NUMBER), rel, config)
    identical.write(os.path.join(there, "src", "core", "config.h"), config)
    return there


def give_back(root, rel, there):
    with BY_ONE:
        keep = ASKED[root, rel] > 0
        if keep:
            FREE.setdefault((root, rel), []).append(there)
    if not keep:
        shutil.rmtree(there, ignore_errors=True)


def compiled_here(text, seen):
    """A file's text as one setting compiles it: of the lines in functions only those in `seen`, on the same places."""
    rows = text.split("\n")
    plain = cppscan.blank(text, True).split("\n")
    for f in cppscan.functions(text):
        for n in range(f.start, f.end + 1):
            if n not in seen and plain[n - 1].strip():
                rows[n - 1] = ""
    return "\n".join(rows)


TYPE = r"((?:(?:const|unsigned|signed|struct|class|enum)[ \t\n]+)*[A-Za-z_][\w:]*(?:\s*<[^<>;{}]*>)?)(\s[\s*&]*|[*&][\s*&]*)"


def parameters(text):
    """[(type without const and &, name, is it a reference?)] of a function's text; the type is None if it cannot be read."""
    code = cppscan.blank(text)
    head = code[code.index("(") + 1:code[:code.index("{")].rindex(")")].strip()
    out = []
    for p in head.split(",") if head not in ("", "void") else []:
        m = re.match(r"\s*%s(\w+)\s*(?:=.*)?$" % TYPE, p, re.S)
        out.append((kind_of(m), m.group(3), "&" in m.group(2)) if m else (None, "", False))
    return out


def kind_of(m):
    return " ".join(w for w in (m.group(1) + " " + m.group(2).replace("*", " * ").replace("&", " ")).split() if w != "const")


def type_of(text, name):
    """The type with which a function's text declares this variable or parameter, or None if it is not clear."""
    code = re.sub(r"(?m)^[ \t]*#.*$", "", cppscan.blank(text))
    found = {kind for kind, x, _ in parameters(code) if x == name}
    for m in re.finditer(r"(?:[;{}]|\bfor\s*\()\s*(?=%s([^;{}]*))" % TYPE, code):
        if m.group(1).split()[0] in ("return", "delete", "new", "else", "case", "goto", "typedef", "static", "extern", "using"):
            if re.search(r"\b%s\b" % re.escape(name), m.group(3)) and m.group(1).split()[0] in ("static", "extern", "typedef", "using"):
                return None
            continue
        depth, names, start = 0, [], 0
        for k, c in enumerate(m.group(3) + ","):  # `CVector a, *b = f(x, y), c`
            depth += (c in "([") - (c in ")]")
            if c == "," and not depth:
                names.append(m.group(3)[start:k])
                start = k + 1
        for k, x in enumerate(names):
            one = re.match(r"\s*([*&\s]*)(\w+)\s*(\[|=(?!=)|\(|$)", x)
            if one and one.group(2) == name:
                stars = m.group(2) if not k else one.group(1)
                found.add(None if one.group(3) == "[" else " ".join(w for w in (m.group(1) + " " + stars.replace("*", " * ").replace("&", " ")).split() if w != "const"))
    return found.pop() if len(found) == 1 else None


def head_of(text):
    code = cppscan.blank(text)
    return " ".join(code[:code.index("{")].split())


def converted(h, short):
    """What a new function returns that is not certainly of its own type already, or None."""
    code = cppscan.blank(h.text)
    m = re.match(r"\s*(?:(?:static|inline)\s+)*%s(?:\w+::)*%s\s*\(" % (TYPE, re.escape(short)), code)
    kind = kind_of(m) if m and "&" not in m.group(2) else None
    for x in re.findall(r"\breturn\b([^;]*);", code):
        x = x.strip()
        flat = x
        while re.search(r"\([^()]*\)", flat):
            flat = re.sub(r"\([^()]*\)", " ", flat)
        truth = kind == "bool" and "_cast" not in x and (
            x in ("true", "false") or re.search(r"[<>]|==|!=|&&|\|\|", flat) and not re.search(r"<<|>>|\?|\^|,|(?<!&)&(?!&)|(?<!\|)\|(?!\|)|(?<![=!<>])=(?!=)", flat.replace("->", ".")))
        if x and not truth and not (kind and re.match(r"[A-Za-z_]\w*$", x) and type_of(h.text, x) == kind):
            return x
    return None


def plain_arguments(before, after):
    """Why the calls of the new functions of a file, and of those with other parameters, do more than to hand
    over variables as they are, or ""."""
    had, fs = {head_of(f.text) for f in cppscan.functions(before)}, cppscan.functions(after)
    for h in (f for f in fs if head_of(f.text) not in had):
        short, code = h.name.split("::")[-1], cppscan.blank(h.text)
        kinds, odd = parameters(code), converted(h, short)
        if odd is not None:
            return "%s returns `%s`, and that is not certainly of its type" % (short, odd)
        for g in fs:
            body = cppscan.blank(g.text)
            for m in re.finditer(r"\b%s\s*\(([^()]*)(.)" % re.escape(short), body[body.index("{"):]) if g is not h else ():
                given = [x.strip() for x in m.group(1).split(",")] if m.group(1).strip() else []
                if m.group(2) != ")" or len(given) != len(kinds):
                    return "%s gets something else than plain variables in %s" % (short, g.name)
                for x, (kind, name, reference) in zip(given, kinds):
                    if x == "this" and not reference and "::" in g.name and kind == g.name.split("::")[-2] + " *":
                        continue
                    if not re.match(r"[A-Za-z_]\w*$", x) or not kind or type_of(g.text, x) != kind:
                        return "%s takes %s as `%s`, and that is not certainly the type of `%s` in %s" % (short, name, kind or "?", x, g.name)
    return ""


def same_text(rel, texts, seen, tip=None):
    """Why the text that one setting compiles is not certainly the same with the new helpers filled in, or ""."""
    import logic
    there = tuple(compiled_here(t, s) for t, s in zip(texts, seen))
    try:
        why = plain_arguments(*there)
    except (ValueError, IndexError):
        why = "the parameters of a new function cannot be read"
    odd = [] if why else logic.compared([rel], "HEAD", tip, {rel: there})
    return why or "; ".join(odd[:2])


def never_compiled(cc, roots, rel, texts, setting, on, config, number, helpers):
    """What compare() returns, for a setting that does not even compile before the step (GTA_PS2 has its own assembler):
    nothing can break there if the compiler gets the same text as before, or if the helper stands in it. Otherwise None.
    config.h refuses some settings with an #error. Those lines are left out of the copies, so that the text can be seen."""
    made, raws = [], []
    config = [re.sub(r"(?m)^[ \t]*#[ \t]*error\b[^\n]*", "", c) for c in config]
    wanted = {s for s, state in setting.items() if s != VERSION and state}
    try:
        for side, root in enumerate(roots):
            made.append(take(root, rel, configured(config[side], setting, on)))
            raws.append(identical.preprocess(cc, made[side], rel))
            if wanted ^ switched_on(cc, made[side], rel, texts[side], set(setting) - {VERSION}):
                return None
        seen = [identical.visible(raw, d)[rel.upper()] for raw, d in zip(raws, made)]
        same = identical.neutral(raws[0]).split() == identical.neutral(raws[1]).split()
        return seen if same or any(n in seen[1] for n in helpers) else None
    except (RuntimeError, KeyError):
        return None
    finally:
        for root, d in zip(roots, made):
            give_back(root, rel, d)


def compare(cc, roots, rel, texts, setting, on, normal, number, helpers=(), by_text=None):
    """One setting: ({lines seen before}, {lines seen after}). `normal`: those of the normal build.
    `helpers`: lines of new functions (wrapped.py). Where one of them is compiled, the code need not be the same.
    `by_text`: (lines of both texts) -> same_text(), if other code may still pass with it."""
    config = [identical.read(r, "src/core/config.h") for r in roots]
    says = label(setting, on)
    made, seen, objects = [], [], []
    try:
        for side, root in enumerate(roots):
            made.append(take(root, rel, configured(config[side], setting, on)))
            try:
                raw = identical.preprocess(cc, made[side], rel)
                objects.append(identical.compile_text(cc, rel, identical.neutral(raw)))
            except RuntimeError as e:
                as_text = None if side else never_compiled(cc, roots, rel, texts, setting, on, config, "%s_text" % number, helpers)
                if as_text:
                    return as_text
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
            why = by_text(seen, says) if by_text else ""
            if why or not by_text:
                raise identical.Refused("not the same code in %s with %s: %s%s" % (rel, says, "; ".join(diff[:4]), "; nor by its text: " + why if why else ""))
        for f in identical.new_functions(*texts):
            if any(n in seen[1] and n not in normal[1] for n in range(f.start, f.end + 1)):
                try:
                    identical.probe(cc, made[1], rel, texts[1], f, {rel: objects[1]})
                except identical.Refused as e:
                    raise identical.Refused("with %s: %s" % (says, e))
        return seen
    finally:
        for root, d in zip(roots, made):
            give_back(root, rel, d)


def check(cc, old, new, rel, texts, normal, moved=False, how=compare, same_code=False, tip=None):
    """(why it is refused, or "", what was compared) for one file. `old`, `new`: folders with src/,
    `texts`: the file before and after, `normal`: the lines of both that the normal build sees,
    `moved`: these lines did not change, they are only in another function; see NOT_COMPARED.
    With cc.strict (putback.py) nothing is left for a person to read: every combination has to compile before and
    after, and some setting has to compile each line that is new or in a new function. `same_code`: the normal build
    has the very same code before and after, so that a setting with other code may pass with same_text(). `tip`: the commit."""
    dropped, strict, read = [], getattr(cc, "strict", False), []
    moved = moved and not strict
    if same_code and not strict:
        def by_text(seen, says):
            why = same_text(rel, texts, seen, tip)
            if not why:
                read.append(says)
            return why
        how = functools.partial(how, by_text=by_text)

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
        fixed = always(texts, conditions, config, on)
        conditions = [c for c in conditions if c not in fixed]
        settings = combinations(conditions, config, on, moved, MOST_PUT_BACK if strict else MOST) if conditions else []
        for s in settings if not moved else ():
            configured(config, s, on)  # refuse before anything is compiled
        seen = [set(normal[0]), set(normal[1])]
        with copies_kept((old, new), rel), concurrent.futures.ThreadPoolExecutor(max(1, machine.JOBS // 2)) as pool:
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
        result = "the same with %d other settings of %s" % (len(settings) - len(dropped) - len(read), ", ".join(sorted(used)))
        if read:
            result += "; %s: other code with %s, but the same text with the new functions filled in" % (rel, "; ".join(sorted(read)[:8]) + (" and %d more" % (len(read) - 8) if len(read) > 8 else ""))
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
