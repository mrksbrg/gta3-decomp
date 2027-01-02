#!/usr/bin/env python
"""Four relaxed rules: on trial in round 41, and allowed since then for the lanes in SINCE, all four of them, by the owner's decision.

    python tools/refactoring/trial.py                       # do the rules hold in this branch, and how many steps use them?
    python tools/refactoring/trial.py --list BASE..TIP      # its steps: commit, rule, files, gain, undone or not
    python tools/refactoring/step.py --trial return ...     # a step that needs one of the rules

  return        a block with a `return` in it may move into a function, word by word, although the compiled code may
                differ: the helper returns true where the block returned and false at its end, the call reads
                if(Helper(...)) return <constant>; or a bare return. logic.py has to find old and new the same, nobody's
                reading replaces that, and the step is "not proven". In code that the played build leaves out it
                needs `left-out` as well, and logic.py has to find the same in every combination of the #ifs.
  declaration   a split may add one line that declares a function of the original, and constant tables of several
                lines may stand unchanged in both files. The compiled code still has to be the same.
  left-out      code that the played build leaves out may move, and a new helper may stand in an #if that no build
                here compiles, if everybranch.py finds old and new the same in every branch.
  long series   a series with a goal score (series.py open --target 9.0) may have up to 60 steps. It is undone if it
                does not reach that score.

Every such commit says so in a line "Trial: ...". A step without that line is judged by the usual rules, and so is a
commit of a lane, or from a place in the history, for which the rules do not hold. The line stays, so that the results of each rule
can be counted. Structs with a reference field stay refused.
"""

import argparse
import collections
import csv
import functools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

FOREVER = None
SINCE = {  # lane: after which commit the rules hold, and up to which. One line opens them for another lane
    "mac": (("71c33399e2b1ef25fb82cbd9f25801eb68a40095", "778db939c3a6c2468747c132260f5bd92d908d61"),  # the trial, round 41
            ("4d70eee0d8a56a3a85d9a2810ee957401d5a5184", FOREVER)),
    "lap2": (("158ecf1f46062efe2a8fd196798ccd8176e19854", FOREVER),),  # campaign/win-41: its branch has to hold it
    "win": (("592e4ce534d928dc301b4e9bce32700e5caaea45", FOREVER),),  # campaign/win-80, in master since 39be78a61: all lanes since 2026-12-30
    "lap1": (("592e4ce534d928dc301b4e9bce32700e5caaea45", FOREVER),),
}
LONG = 60  # steps of a series with a goal score
RETURN, DECLARATION, LEFT_OUT, SERIES = KINDS = ("return", "declaration", "left-out", "long series")
LINE = "Trial: "
NOW = set()  # the rules that the step in the working tree asks for (step.py --trial)


def kinds_in(message):
    m = re.search(r"(?m)^%s(.*)$" % LINE, message or "")
    return [k.strip() for k in m.group(1).split(",")] if m else []


def comes_after(first, commit):
    return guard.git("merge-base", "--is-ancestor", first, commit) is not None


def lane_problem(lane):
    return "" if lane in SINCE else "the relaxed rules hold for lanes %s only" % " and ".join(sorted(SINCE))


@functools.lru_cache(None)
def about(commit):
    """(its rules, why they do not hold for it or "")"""
    message = guard.git("log", "-1", "--format=%B", commit) or ""
    kinds, lane = kinds_in(message), (re.search(r"(?m)^Lane: (\S+)", message) or ["", ""])[1]
    if not kinds:
        return (), ""
    odd = [k for k in kinds if k not in KINDS]
    why = "there is no such rule: %s" % ", ".join(odd) if odd else lane_problem(lane)
    if not why and not any(comes_after(first, commit) and (last is FOREVER or comes_after(commit, last)) for first, last in SINCE[lane]):
        why = "the rules hold for lane %s only after %s" % (lane, SINCE[lane][-1][0][:10])
    return tuple(kinds), why


def allows(kind, tip=None):
    """May this step use the rule? `tip`: its commit, or None for the working tree"""
    if tip is None:
        return kind in NOW
    kinds, why = about(tip)
    return kind in kinds and not why


def steps(tip="HEAD", lane=None):
    """The lane's steps in this branch that use one of the rules and were not taken back"""
    lane, out = lane or machine.LANE, []
    for first, last in SINCE.get(lane, ()):
        if comes_after(first, tip):
            end = last if last and comes_after(last, tip) else tip
            found = (guard.git("log", "--format=%H", "--grep=^" + LINE, first + ".." + end, "--", "src") or "").split()
            gone = guard.reverted(first + ".." + tip) if found else set()
            out += [c for c in found if c not in gone and c not in out and re.search(r"(?m)^Lane: %s$" % lane, guard.git("log", "-1", "--format=%B", c) or "")]
    return out


def closed():
    """Why step.py takes none of these steps, or "" """
    why = lane_problem(machine.LANE)
    if why:
        return why
    first = SINCE[machine.LANE][-1][0]
    return "" if comes_after(first, "HEAD") else "this branch does not hold %s, after which the rules hold" % first[:10]


# ---------------------------------------------------------------------------
# what a step does

CONSTANT = r"(?:true|false|nil|NULL|-?\d+(?:\.\d*)?[fF]?|[A-Z][A-Z0-9_]+)"
ARGS = r"\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)"


def tokens(code):
    return " ".join(re.findall(r"\w+|[^\w\s]", code))


def before_of(old, now):
    """{function of `now`, by its place there: its old text}. Two functions of one name are told apart by their arguments; one whose
    arguments changed is known by its name only if there is one of that name, before and after."""
    key = lambda f: (f.name, tokens(cppscan.blank(f.text).partition("{")[0].partition("(")[2]))  # noqa: E731
    same, named = {key(f): f for f in old}, collections.Counter(f.name for f in old) + collections.Counter(f.name for f in now)
    alone = {f.name: f for f in old if named[f.name] == 2 and sum(g.name == f.name for g in now) == 1}
    return {i: cppscan.blank((same.get(key(f)) or alone[f.name]).text) for i, f in enumerate(now) if key(f) in same or f.name in alone}


def moved_returns(before, after, known=None):
    """[(new function, why the rule does not cover it or "")] of those that took a `return` along: they have one before their
    end, and the call decides about a `return` of its caller. `known`: the classes of the old version (names.Classes)"""
    earlier, later = cppscan.functions(before), cppscan.functions(after)
    old, was = {f.name for f in earlier}, before_of(earlier, later)
    now = [(f, cppscan.blank(f.text)) for f in later]
    out = []
    for f, code in now:
        if f.name in old or "{" not in code:
            continue
        head, body = code[:code.index("{")], code[code.index("{") + 1:code.rindex("}")]
        if len(re.findall(r"\breturn\b", body)) < 2 and not re.search(r"\breturn\s*;", body):
            continue
        call = r"\bif\s*\(\s*(!?)\s*(?:\w+(?:\.|->|::))*%s\s*(%s)\s*\)\s*\{?\s*return\b([^;]*);" % (re.escape(f.name.split("::")[-1]), ARGS)
        found = [(g.name, was.get(i), m) for i, (g, text) in enumerate(now) if g is not f for m in re.finditer(call, text)]
        if found:
            out.append((f.name, uncovered(head, body, found, known)))
    return out


def leaves(before, after):
    """New functions that took a jump out of their block along: the call decides about a `return` or a `continue` of its caller.
    The rule for that is one for Recipe E; with another recipe only identical code counts."""
    earlier, later = {f.name for f in cppscan.functions(before)}, [(f.name, cppscan.blank(f.text)) for f in cppscan.functions(after)]
    out = []
    for name, code in later:
        if name in earlier or len(re.findall(r"\breturn\b", code)) < 2:
            continue
        call = r"\bif\s*\(\s*!?\s*(?:\w+(?:\.|->|::))*%s\s*(%s)\s*\)\s*\{?\s*(?:return|continue)\b" % (re.escape(name.split("::")[-1]), ARGS)
        if any(n != name and re.search(call, text) for n, text in later):
            out.append(name)
    return out


WORD = r"(?<![\w.])(?<!: : )(?<!- > )(?<!\. )%s\b"  # in tokens(): a name that stands alone, not a member of something; one after `case X :` does


KEYWORDS = "if else for while switch case default return sizeof int bool char short long float double void int8 int16 int32 int64 uint8 uint16 uint32 uint64 bool8 wchar unsigned signed const true false nil NULL this new delete".split()


def members(bodies):
    """The names that these class bodies declare, rather too many than too few"""
    out = set()
    for text in bodies:
        last = None
        while last != text:  # without what stands inside functions: braces of an enum, a union or a struct stay
            last, text = text, re.sub(r"(\)|\bconst|\belse|\bdo|\boverride)\s*\{[^{}]*\}", r"\1;", re.sub(r"=\s*\{[^{}]*\}", "= 0", text))
        last = None
        while last != text:  # without the parameters, whose names and types are no members
            last, text = text, re.sub(r"\((?!\s*(?:\w+::)*\*)(?=[^()\s])[^()]*\)", "()", text)
        out |= set(re.findall(r"([A-Za-z_]\w*)\s*(?=[;,\[(=:)}])", re.sub(r"=[^;,}]*", "=", text)))
    return out.difference(KEYWORDS)


def through(first, block, old, cls, known, own):
    """The block with `x` for `first->x`, or None if that could be something else. In the class `cls`, whose members `known` tells,
    `x` has to be a member and no variable of the old function. No other member may stand alone in the block: there it
    would be another thing of that name. `own`: what the helper declares itself."""
    line = known.above(cls) if known else None
    if not line:
        return None
    is_member = members(known.read(c)[1] for c in line).__contains__
    behind = WORD % re.escape(first) + r" - > (\w+)"
    names = set(re.findall(behind, block))
    alone = {m.group(0) for m in re.finditer(WORD % r"[A-Za-z_]\w*", re.sub(behind, " ", block))}
    if any(not is_member(w) or w in declared(old) for w in names) or any(is_member(w) and w not in own for w in alone - {first}):
        return None
    return re.sub(behind, r"\1", block)


def unqualified(block, old, cls, known, own):
    """The block with `x` for `cls::x`, as the member function wrote it, or None if that could be something else. `x` has to be a
    member of `cls`, and no variable of the old function or of the helper (`own`). A member that still stands alone in the
    block would be another thing of that name there, as the helper is no member."""
    line = known.above(cls) if known else None
    if not line:
        return None
    is_member = members(known.read(c)[1] for c in line).__contains__
    there = r"(?<![\w.])(?<!: : )(?<!- > )(?<!\. )%s : : (\w+)" % re.escape(cls)
    names = set(re.findall(there, block))
    alone = {m.group(0) for m in re.finditer(WORD % r"[A-Za-z_]\w*", re.sub(there, " ", block))}
    if not names or any(not is_member(w) or w in own or w in declared(old) for w in names) or any(is_member(w) and w not in own for w in alone):
        return None
    return re.sub(there, r"\1", block)


STATEMENT = re.compile(r"(?:(?:for|if|while|switch) \( )?(?:(?:const|static|struct|unsigned|register) )*(?!(?:return|else|delete|new|case|goto|throw|do)\b)"
                       r"[A-Za-z_]\w*(?: : : \w+)*(?: < [^;]* >)?(?: (?:const|\*|&(?! &)(?<!& &)))* ([A-Za-z_]\w*)(?= (?:=(?! =)|[,\[:]|\()| *$)")


def declared(code, sure=False):
    """The names that the tokens of a function declare: rather too many, with `a * b` among them, or only the `sure` ones"""
    head, _, body = code.partition("{")
    out = set(re.findall(r"([A-Za-z_]\w*)(?: \[[^\]]*\])*(?: = [^,)]*)? (?=[,)])", head))
    for part in re.split(r"[;{}]", body):
        m = STATEMENT.match(part.strip())
        if m and not (sure and re.search(r"[*&]", m.group(0)) and not re.match(r" =", part.strip()[m.end():])):
            out.add(m.group(1))
            out |= set() if sure else set(re.findall(r", (?:[*&] )*([A-Za-z_]\w*)", part))
    return out


AWAY = True  # a block with a `return` in code that the played build leaves out, if the step is left-out as well. The owner's decision of 1 January 2027
OWN_VARIABLES = True  # may the block bring variables that only it needs? The owner's decision of 2026-12-30
NUMBER = r"(?:(?:unsigned|signed) )?(?:float|double|bool|char|short|int|long|u?int(?:8|16|32|64)|bool8)"
OWN = re.compile(r"(%s) (\w+(?: , \w+)*) ; " % NUMBER)


def unset_reads(code, names):
    """[those of `names` that these tokens may read before they have set them]. Set means: by a plain assignment that stands for
    itself, in this block or in one around it. What cannot be told counts as read."""
    t, scopes, odd, i = code.split(), [set()], [], 0
    if set(t) & {"goto", "case", "default"}:
        return sorted(names)
    pending = None  # a name whose assignment has not ended
    while i < len(t):
        w = t[i]
        if w == "{":
            scopes.append(set())
        elif w == "}":
            if len(scopes) > 1:
                scopes.pop()
            else:
                scopes = [set()]  # we leave the block in which we began; what it has set may not be set on another way to here
        elif w == ";" and pending:
            scopes[-1].add(pending)
            pending = None
        elif w in names and not any(w in s for s in scopes) and not (i and t[i - 1] in (".", ">") and (t[i - 1] == "." or t[i - 2:i - 1] == ["-"])):
            alone = i == 0 or t[i - 1] in (";", "{", "}")
            if alone and t[i + 1:i + 2] == ["="] and t[i + 2:i + 3] != ["="] and not pending:
                pending = w
            else:
                odd.append(w)
        i += 1
    return sorted(set(odd))


def own_variables(block, was, now):
    """(the block without the declarations of its own variables, why they may not be its own or ""). `was`: the old function, `now`: the
    new one behind the call and the text before it. A variable is the block's own if the block always sets it before it reads it, and
    if nobody reads after the call what the block has set."""
    names, rest = [], block + " "
    while OWN.match(rest):
        m = OWN.match(rest)
        kind, some = m.groups()
        for n in some.split(" , "):
            names.append(n)
            its = re.findall(r"(?<!\w)(%s) (?:[^;(){}]*? , )?%s (?=[;,=])" % (NUMBER, n), was)
            typed = [w for w in re.findall(r"(?:^|[;{}(,] )(?:const |static )*([A-Za-z_]\w*) (?:[*&] )?%s (?=[;,=()\[])" % n, was) if w not in ("return", "else")]  # another one of this name
            if its != [kind] or any(w not in kind.split() for w in typed):
                return block, "`%s %s` is not declared once in the old function" % (kind, n)
            if re.search(r"(?<!& )& %s\b" % n, was) or re.search(r"& \w+ = %s\b" % n, was):
                return block, "somebody has the address of %s" % n
        rest = rest[m.end():]
    if not names:
        return block, ""
    if len(set(names)) != len(names) or set(names) & declared("{ " + rest):
        return block, "a variable twice"
    odd = unset_reads(rest, set(names))
    if odd:
        return block, "the block may read %s before it sets it" % odd[0]
    before, behind = now
    depth, opened = 0, []
    for m in re.finditer(r"[{}]|\b(?:for|while|do)\b", before):
        if m.group() == "{":
            depth += 1
        elif m.group() == "}":
            depth -= 1
            opened = [d for d in opened if d < depth]
        else:
            opened.append(depth)
    if opened and any(re.search(WORD % n, before + " " + behind) for n in names):
        return block, "the call may stand in a loop, and the old function goes on using " + ", ".join(names)
    odd = unset_reads(behind, set(names))
    return (block, "the function may still need %s after the call" % odd[0]) if odd else (rest.strip(), "")


def unbracketed(text):
    """`return(0);` as `return 0;`: brackets around one constant say nothing"""
    return re.sub(r"\breturn\s*\(\s*(%s)\s*\)\s*;" % CONSTANT, r"return \1;", text)


def uncovered(head, body, calls, known=None):
    """The block has to move word by word, with one constant for every `return` in it. A static helper of a member function may
    write `p->m_x` for its `m_x`, p being a pointer to the same class that it gets for `this`: through(). It may write `CClass::x`
    for a static member `x`: unqualified(). `calls`: caller, its old text, the call."""
    body = unbracketed(body)
    values = [v.strip() for v in re.findall(r"\breturn\b([^;]*);", body)]
    if len(calls) != 1:
        return "it is called %d times: only a block that moves has one call" % len(calls)
    caller, was, m = calls[0]
    value = unbracketed("return %s;" % m.group(3))[6:-1].strip()
    if m.group(1) or not re.match(r"\s*(static\s+)?bool\b", head) or not re.search(r"\breturn\s+false\s*;\s*$", body) or set(values[:-1]) != {"true"}:
        return "it has to return true where the block returned and false at its end, and the call reads if(Helper(...)) return <constant>;"
    if value and not re.match(CONSTANT + "$", value):
        return "the call returns `%s`, which is no constant" % value
    if was is None:
        return "%s, which calls it, is new" % caller
    was = unbracketed(was)
    block = tokens(re.sub(r"\breturn\s+true\s*;", "return %s;" % value, body[:body.rindex("return")]))
    if OWN_VARIABLES and OWN.match(block + " ") and " " + block + " " not in " " + tokens(was) + " ":
        block, why = own_variables(block, tokens(was), (tokens(m.string[:m.start()]), tokens(m.string[m.end():])))
        if why:
            return "its own variables: " + why
    given, taken = m.group(2)[1:-1].split(","), re.findall(r"(\w+)\s*(?=,|$)", head[head.index("(") + 1:head.rindex(")")])
    if len(given) == len(taken) and given[0].strip() == "this" and "this" not in block.split():  # a static helper gets the object as its first parameter
        there, cls = tokens(was), caller.split("::")[-2:-1]
        if known and cls and re.search(r"\(\s*%s\s*\*\s*(?:const\s+)?%s\s*[,)]" % (cls[0], re.escape(taken[0])), head) and " " + re.sub(r"\b%s\b" % re.escape(taken[0]), "this", block) + " " not in " " + there + " ":
            own = set(taken) | declared("{ " + block, sure=True)
            short = through(taken[0], block, there, cls[0], known, own)
            if short is not None and " " + re.sub(r"\b%s\b" % re.escape(taken[0]), "this", short) + " " in " " + re.sub(WORD % "this" + " - > ", "", there) + " ":
                return ""
        block = re.sub(r"\b%s\b" % re.escape(taken[0]), "this", block)
    if (" " + block + " ") not in " " + tokens(was) + " ":
        cls = caller.split("::")[-2:-1]
        if cls and "this" not in block.split() and re.match(r"\s*static\b", head) and "::" not in head[:head.index("(")]:  # no member: it has to name the class
            short = unqualified(block, tokens(was), cls[0], known, set(taken) | declared("{ " + block, sure=True))
            if short is not None and " " + short + " " in " " + tokens(was) + " ":
                return ""
        return "its block does not stand in the old %s word by word, with `return%s;` at the same places" % (caller, " " + value if value else "")
    return ""


TABLE = re.compile(r"^(?:static )?const \w[\w ]*[ *]\w+[ \t]*(?:\[[^\]\n]*\])+[ \t]*=[ \t]*\n?\{\n.*?^\};", re.M | re.S)


def joined(text):
    """The text with each constant table outside a function in one line, so that it is moved or repeated as a whole. The lines keep their numbers."""
    return TABLE.sub(lambda m: " ".join(cppscan.blank(m.group(0), True).split()) + "\n" * m.group(0).count("\n"), text)


def repeated(old, parts):
    """The tables that stand in more than one file of a split"""
    name = lambda t: re.search(r"(\w+)[ \t]*\[", t).group(1)  # noqa: E731
    n = collections.Counter(name(m.group(0)) for t in parts for m in TABLE.finditer(t))
    return sorted(k for k in n if n[k] > 1 and any(name(m.group(0)) == k for m in TABLE.finditer(old)))


def files_of(base, tip):
    return guard.git("diff", "--name-only", "--no-renames", base, *([tip] if tip else []), "--", "src").split() if tip else guard.changed_files()


def texts(f, base, tip):
    import splits
    return (guard.git("show", "%s:%s" % (base, f)) or "").replace("\r\n", "\n"), (splits.text_of(f, tip) or "").replace("\r\n", "\n")


def helper_inside(f, base, tip):
    """Does the file get a function inside an #if of its own?"""
    import wrapped
    try:
        return f.endswith((".cpp", ".c")) and bool(wrapped.found(*texts(f, base, tip)))
    except wrapped.Refused:
        return True


def same_everywhere(files, base="HEAD", tip=None, recipe="E"):
    """Why code that the played build leaves out may not change like this, or "" """
    import everybranch
    return "; ".join(everybranch.check(files, base, tip, recipe)[0][:3])


def returns_problem(files, base="HEAD", tip=None):
    """Why a step with the rule "return" may not stay, or "". What logic.py cannot confirm stays refused."""
    import everybranch
    import identical
    import leftout
    import logic
    import names
    import samewords
    pairs = {f: texts(f, base, tip) for f in files}
    took = [(n, why) for f, p in pairs.items() if f.endswith((".cpp", ".c")) and p[0] for n, why in moved_returns(*p, known=names.classes((guard.git("rev-parse", base) or base).strip()))]
    if not took:
        return "no block with a return moves here: leave out --trial return"
    odd = ["%s: %s" % x for x in took if x[1]]
    if odd:
        return "; ".join(odd)
    away = leftout.of(files, base, tip) or [f for f in files if identical.other_home(f, tip)]
    if away:
        if not AWAY or not allows(LEFT_OUT, tip):
            return "the rule about blocks with a return needs --trial left-out as well for code that the played build leaves out: " + "; ".join(away[:3])
        odd = everybranch.by_logic({f: p for f, p in pairs.items() if f.endswith((".cpp", ".c", ".h"))}, base, tip)  # no compiler and no game sees it: each combination has to be found the same
        return "logic.py does not find old and new the same: " + "; ".join(odd[:3]) if odd else ""
    odd = everybranch.by_logic_alone(files, base, tip, logic.check(files, base, tip))
    if not odd and samewords.has_settings(files, base, tip):
        odd = everybranch.by_logic({f: p for f, p in pairs.items() if f.endswith((".cpp", ".c", ".h"))}, base, tip)
    return "logic.py does not find old and new the same: " + "; ".join(odd[:3]) if odd else ""


def problem(kinds, files, base="HEAD", tip=None, recipe="E"):
    """Why the step may not use these rules, or "" """
    import leftout
    import splits
    import unplayed
    if RETURN in kinds:
        why = returns_problem(files, base, tip) if recipe == "E" else "the rule about blocks with a return is not for Recipe %s" % recipe
        if why:
            return why
    if DECLARATION in kinds:
        if recipe != "S":
            return "only a split may add a declaration or repeat a table"
        new = [f for f in files if guard.git("cat-file", "-e", "%s:%s" % (base, f)) is None]
        old = [f for f in files if f not in new and f.endswith((".cpp", ".c"))]
        why = splits.recheck(tip) if tip else splits.check_split(files)[0]
        if why:
            return why
        if not splits.DECLARED and not (old and repeated(texts(old[0], base, tip)[0], [texts(f, base, tip)[1] for f in old + new if f.endswith((".cpp", ".c"))])):
            return "it adds no declaration and repeats no table: leave out --trial declaration"
    if LEFT_OUT in kinds:
        import identical
        if not leftout.of(files, base, tip) and not unplayed.of(files, base, tip) and not any(identical.other_home(f, tip) or helper_inside(f, base, tip) for f in files):
            return "it changes nothing that the played build leaves out: leave out --trial left-out"
        return same_everywhere(files, base, tip, recipe)
    return ""


def of_commit(commit):
    """What a round has against a commit that says "Trial:", or "" """
    kinds, why = about(commit)
    if not kinds:
        return ""
    if why:
        return "a relaxed rule that does not hold here: " + why
    recipe = (re.search(r"(?m)^Recipe: (\S+)", guard.git("log", "-1", "--format=%B", commit)) or ["", "E"])[1]
    import splits
    with splits.reading(commit):
        return problem(kinds, files_of(commit + "^", commit), commit + "^", commit, recipe)


def table(span):
    base, _, tip = span.partition("..")
    gone, out = guard.reverted(span), []
    for c in (guard.git("log", "--reverse", "--format=%H", "--grep=^" + LINE, span, "--", "src") or "").split():
        text = guard.git("log", "-1", "--format=%B", c)
        field = lambda n: (re.search(r"(?m)^%s: (.*)" % n, text) or ["", ""])[1]  # noqa: E731
        out.append([c, field("Trial"), field("Recipe"), " ".join(files_of(c + "^", c)), field("Code-Health"), "undone" if c in gone else "kept"])
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--list", metavar="BASE..TIP")
    a = p.parse_args()
    if a.list:
        w = csv.writer(sys.stdout, lineterminator="\n")
        w.writerows([["commit", "rule", "recipe", "files", "score", "result"]] + table(a.list))
        return 0
    why = closed()
    print(why or "the relaxed rules hold for lane %s after %s; %d steps use them" % (machine.LANE, SINCE[machine.LANE][-1][0][:10], len(steps())))
    return 1 if why else 0


if __name__ == "__main__":
    sys.exit(main())
