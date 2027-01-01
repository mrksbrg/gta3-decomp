#!/usr/bin/env python
"""Is a step the same in every branch of its #ifs, also in those that the played build leaves out?

    python tools/refactoring/everybranch.py COMMIT...

No game runs a line that the played build leaves out, and nobody who plays gets there. Equal machine code is the best proof
(identical.py and putback.py turn the #ifs round). Where the compiler does not find it, or cannot build the other branch at all
(GTA_PS2), the owner allows such a step as not proven, if one of these finds old and new the same with nothing left out:

  * Recipe A: argmap.py, every argument is in its old place. It reads the whole text, with all branches
  * Recipes T, J, W and O: their own checks (own.py), word for word. They read the whole text, too
  * Recipes V and R: own.py, every field followed as a variable of its own, once for every combination of the conditions, `#if 0` among them
  * the others: samewords.py, every word is the old one in the old order. An #if is a word for it, so nothing can go from one branch to another
  * or logic.py, once for every combination of the conditions around and in the changed functions: each text without the lines that this
    combination leaves out. Nothing may have changed outside functions, and no function may be gone

  * a pure move, Recipe S: splits.py, every function word for word under the same #ifs, and moved_whole(): what the compiler would
    otherwise answer for, that each name in both files still means what it meant

If none of them can read the step, it is refused.
unproven.py asks this for lines, functions and files that the played build leaves out.
"""

import collections
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import leftout  # noqa: E402
import splits  # noqa: E402
import trial  # noqa: E402

SAYS = "the same in every #if branch, also in those that the played build leaves out"
MOST = 256  # combinations; CMenuManager::Draw has 8 conditions
NEVER = "CODE_THAT_NO_BUILD_USES"  # see never_built()
FIELDS_SUFFICE = True  # a step of Recipe V or R with an #if: own.py has followed every field in every branch, samewords.py is not asked (the owner, 2026-12-30)


def atoms(condition):
    """The names of a condition that is made of `defined X` alone, or else the condition itself: it is true or false as a whole."""
    positive = condition[1:] if condition.startswith("!defined") and "&" not in condition and "|" not in condition else condition
    names = re.findall(r"\bdefined \w+", positive)
    return set(names) if names and not re.sub(r"\bdefined \w+|&&|\|\||[!()\s]", "", positive) else {positive}


def never_built(text):
    """The text with a name for the 0 of each `#if 0`, so that by_logic() reads the code under it, too, as if somebody switched it on"""
    return re.sub(r"(?m)^([ \t]*#[ \t]*)if[ \t]+0(?=[ \t]*(?://.*|/\*.*)?\r?$)", r"\1ifdef " + NEVER, text)


def groups(text):
    """[(first line, last line, the conditions of this #if and its #elifs)]"""
    out, stack = [], []
    for n, l in enumerate(leftout.joined(text), 1):
        m = leftout.DIRECTIVE.match(l)
        if not m or m.group(1) in ("define", "undef"):
            continue
        word, rest = m.groups()
        if word == "endif":
            if stack:
                a, cs = stack.pop()
                out.append((a, n, cs))
        elif word == "else":
            pass
        elif word == "elif":
            if stack:
                stack[-1][1].append(leftout.plainly("if", rest))
        else:
            stack.append((n, [leftout.plainly(word, rest)]))
    return out


def changed(pair):
    """For the old and the new text: the functions that are not in the other one word for word"""
    fs = [splits.functions(t) for t in pair]
    texts = [collections.Counter((f.name, f.text) for f in x) for x in fs]
    return [[f for f in fs[k] if texts[k][f.name, f.text] != texts[1 - k][f.name, f.text]] for k in (0, 1)]


def conditions(pair):
    """What decides about the changed functions: the atoms of every #if around them or in them"""
    out = set()
    for text, fs in zip(pair, changed(pair)):
        for a, b, cs in groups(text):
            if any(a <= f.end and f.start <= b for f in fs):
                for c in cs:
                    out |= atoms(c) - {"0", "1"}
    return out


def resolved(rel, text, known):
    """The text as one build sees it: no comments, no #if, and nothing that this build leaves out. The lines keep their numbers."""
    rows, away = cppscan.blank(text, True).split("\n"), leftout.lines(rel, text, known, every=True)
    out, n = list(rows), 0
    while n < len(rows):
        first, m = n, leftout.DIRECTIVE.match(rows[n])
        while re.match(r"\s*#", rows[first]) and rows[n].rstrip().endswith("\\") and n + 1 < len(rows):
            n += 1
        if first + 1 in away or m and m.group(1) not in ("define", "undef"):
            out[first:n + 1] = [""] * (n + 1 - first)
        n += 1
    return "\n".join(out)


def builds(names, table):
    """A table like leftout.table() for each combination of these atoms"""
    word = lambda a: a[len("defined "):] if a.startswith("defined ") else a  # noqa: E731
    asked = {word(a) for a in names}
    rest = {(f, c): v for (f, c), v in table.items() if c not in names and not any(re.search(r"\bdefined %s\b" % re.escape(w), c) for w in asked)}
    names = sorted(names)
    for values in itertools.product((False, True), repeat=len(names)):
        yield {**rest, **{("", n): v for n, v in zip(names, values)}}


def by_logic(both, base, tip, around=None, also=(), first=None):
    """[what is not the same in some combination]; `both`: {file: (before, after)}. `around`: the same without what may be new outside
    the functions, such as the struct of Recipe V. `also`: conditions that decide besides those of the functions. `first`: what else has
    to hold for the texts of each combination, as a function that gives [what does not]"""
    import logic
    import samewords
    out = samewords.outside(around or both)
    if out and COPIES:
        out = samewords.outside({f: (without_copies(*ab), ab[1]) if f.endswith(".cpp") else ab for f, ab in (around or both).items()})
    if out:
        return out
    names = set(also).union(*[conditions(t) for t in both.values()])
    if 2 ** len(names) > MOST:
        return ["%d conditions, %s: more than %d combinations" % (len(names), ", ".join(sorted(names)), MOST)]
    with logic.steady():
        return in_all_builds(both, names, base, tip, around is not None, first)


def one_of(g):
    """(type of the result, types of the parameters, body) of a static function, its parameters numbered, or None if it may not stand for a twin:
    one with a static variable of its own keeps a value that the twin does not have."""
    import argmap
    t = [w for w, _ in argmap.words(g.text)]
    if t[:1] != ["static"] or "(" not in t or "static" in t[1:] or "#" in "".join(w[:1] for w in t):
        return None
    first = t.index("(")
    last = argmap.closing(t, first)
    if t[last + 1:last + 2] != ["{"] or "::" in t[:first]:
        return None
    try:
        given = [argmap.parameter(x) for x in argmap.pieces(t[first + 1:last])] if t[first + 1:last] not in ([], ["void"]) else []
    except argmap.Refused:
        return None
    if any(not x or not x[1] or x[1][:1] == "?" for x in given):
        return None
    number = {n: "parameter %d" % i for i, (_, n) in enumerate(given)}
    body = [number.get(w, w) if t[last + i] not in (".", "->", "::") else w for i, w in enumerate(t[last + 1:])]
    return tuple(w for w in t[1:first - 1] if w != "inline"), tuple(k for k, _ in given), tuple(body)


def with_the_twin(was, now):
    """The old text of a file in which a static function that is gone gets the name of its twin: one of the new text with the same types and,
    but for the names of the parameters, the same words. If the old text has the twin, too, there it has to be the same as well, and the copy goes."""
    old, new = splits.functions(was), splits.functions(now)
    count = [collections.Counter(f.name for f in x) for x in (old, new)]
    for g in [g for g in old if count[0][g.name] == 1 and not count[1][g.name]]:
        mine = one_of(g)
        same = [h for h in new if mine and count[1][h.name] == 1 and count[0][h.name] < 2 and one_of(h) == mine
                and all(one_of(o) == mine for o in old if o.name == h.name)]
        code = cppscan.blank(was)
        used = list(re.finditer(r"\b%s\b" % re.escape(g.name), code))
        rows = code.split("\n")
        if len(same) != 1 or len(code) != len(was) or any(not re.match(r"\s*\(", code[m.end():]) or re.search(r"(?:\.|->|::|&)\s*$", code[:m.start()]) for m in used) \
                or any(re.search(r"\b%s\b" % re.escape(g.name), l) for l in rows if l.lstrip().startswith("#") or l.endswith("\\")) \
                or not count[0][same[0].name] and re.search(r"\b%s\b" % re.escape(same[0].name), code):
            continue
        for m in reversed(used):
            was = was[:m.start()] + same[0].name + was[m.end():]
        if count[0][same[0].name]:
            rows = was.split("\n")
            rows[g.start - 1:g.end] = [""] * (g.end - g.start + 1)
            was = "\n".join(rows)
        return with_the_twin(was, now)
    return was


COPIES = True  # may an #if go with the copy that was all it held? Since 1 January 2027, by the owner's decision


def without_copies(was, now):
    """The old text without the #if lines around a static helper that the step takes away, if nothing but this helper stood between them and its twin
    stays. Only for by_logic(), which asks in every combination whether each call still finds the same helper: there is nothing left that the
    condition decides about. An #if with an #else, or with anything else inside, stays and has to stay in the new text, too."""
    if not was or not now:
        return was
    was = was.replace("\r\n", "\n")
    old, new = splits.functions(was), splits.functions(now.replace("\r\n", "\n"))
    count = [collections.Counter(f.name for f in x) for x in (old, new)]
    rows, code = was.split("\n"), cppscan.blank(was).split("\n")
    for g in old:
        mine = one_of(g)
        if count[0][g.name] != 1 or count[1][g.name] or not mine or len([h for h in new if count[1][h.name] == 1 and one_of(h) == mine]) != 1:
            continue
        up, down = g.start - 2, g.end  # from 0: the lines in front of it and behind it
        while up >= 0 and not code[up].strip():
            up -= 1
        while down < len(code) and not code[down].strip():
            down += 1
        if up >= 0 and down < len(code) and re.match(r"\s*#\s*if", code[up]) and re.match(r"\s*#\s*endif\b", code[down]) and not code[up].rstrip().endswith("\\"):
            rows[up] = rows[down] = ""
    return "\n".join(rows)


def without_twins(was, now):
    """Both texts without two equal static helpers of which the step takes one away: the one that goes, and the one that stays and may have to
    stand further up for that, under fewer #ifs. Only for a step that by_logic() has compared in every combination: there each call has found
    its helper."""
    old, new = splits.functions(was), splits.functions(now)
    count = [collections.Counter(f.name for f in x) for x in (old, new)]
    names = set()
    for g in [g for g in old if count[0][g.name] == 1 and not count[1][g.name]]:
        same = [h.name for h in new if one_of(g) and count[1][h.name] == 1 and count[0][h.name] == 1 and one_of(h) == one_of(g) and all(one_of(o) == one_of(g) for o in old if o.name == h.name)]
        names |= {g.name, same[0]} if len(same) == 1 else set()
    out = []
    for text, functions in ((was, old), (now, new)):
        rows = text.split("\n")
        for f in functions:
            if f.name in names:
                rows[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
        out.append("\n".join(rows))
    return tuple(out)


def in_all_builds(both, names, base, tip, structs, first):
    import logic
    done = set()
    for known in builds(names, leftout.table()):
        texts = {f: tuple(resolved(f, t, known) for t in pair) for f, pair in both.items()}
        key = tuple(sorted(texts.items()))
        if key in done:
            continue
        done.add(key)
        texts = {f: (with_the_twin(*pair) if f.endswith(".cpp") else pair[0], pair[1]) for f, pair in texts.items()}
        count = [collections.Counter(f.name for pair in texts.values() for f in splits.functions(pair[k])) for k in (0, 1)]
        gone = sorted((count[0] - count[1]).elements())
        odd = ["%s is gone" % n for n in gone] or first and first(texts) or logic.check(list(both), base, tip, texts_of=texts, structs=structs)
        if odd:
            return ["with %s: %s" % (", ".join("%s %s" % (n, "true" if known["", n] else "false") for n in sorted(names)) or "no condition", x) for x in odd[:4]]
    return []


def by_logic_alone(files, base, tip, odd):
    """What logic.py has against a step, `odd`, if it only cannot read a function in which the branches of an #if share a bracket: then
    each combination is compared by itself. A difference that it has found stays, and so does all else."""
    import samewords
    if odd and all("cannot be read" in x for x in odd) and samewords.has_settings(files, base, tip):
        return by_logic({f: ab for f, ab in samewords.texts_of(files, base, tip).items() if f.endswith((".cpp", ".c", ".h"))}, base, tip)
    return odd


MOVES = False  # may a pure move of such lines rest on by_move()? Off until the owner has decided


def uses(text):
    """The names in the code of a text, those in its macros too, without comments and strings"""
    return set(splits.IDENTIFIER.findall(cppscan.blank(text)))


def as_extern(item):
    """[(name, type)] of a declaration without its value, or None"""
    its = splits.variables(item.text)
    table = re.match(r"(const \w+ ?\*+) ?(\w+) ?((?:\[[^\]]*\] ?)+)(?:=.*)?;$", re.sub(r"^(extern|static) ", "", splits.squeeze(item.text))) if its is None else None
    if table:  # const char *aNames[][MAX] = { ... };
        return [(table.group(2), "%s@%s" % (table.group(1).replace(" *", "*"), table.group(3).replace(" ", "")))]
    made = re.match(r"(\w+) (\w+) ?\(([^;{}]*)\) ?;$", splits.bare(item.text))  # CVector vecOffset(0.0f, 1.0f, 0.0f);
    return [(made.group(2), made.group(1) + " @")] if its is None and made and made.group(3).strip() and splits.VALUE.match(made.group(3)) else None if its is None else [(n, how) for n, how, _ in its]


def moved_whole(old, parts, header, declared=lambda name, includes: False, anew=()):
    """[what could mean something else after a split, where no compiler looks]. `old`: the original before it, `parts`: {file: text} of
    all .cpp files after it, `header`: the text of the split's new header, or "". `declared`: does one of these #includes declare the
    name? `anew`: the functions that splits.new_prototypes() lets a new line declare. splits.py has compared the functions, their
    #ifs and the types in the header."""
    was = splits.items(old)
    mine = splits.items(splits.without_guard(header)[0] or header) if header else []
    shared = set().union(*[i.names for i in mine]) if mine else set()
    key = lambda i: (i.kind, splits.bare(i.text), i.cond)  # noqa: E731
    everywhere = ("include", "undef", "pragma")  # they hold for all that follows, so each file needs all of them
    known = lambda i: i.kind != "pragma" or not re.match(r"# ?pragma (region|endregion|mark)\b", i.text)  # those only fold the text  # noqa: E731
    was = [i for i in was if known(i)]
    place, out = {}, []
    for n, i in enumerate(was):
        place.setdefault(key(i), []).append(n)
    last_include = max([n for n, i in enumerate(was) if i.kind == "include"], default=-1)
    first = [key(i) for i in was[:last_include] if i.kind == "define"]  # a header may ask for them
    homes = {n: [i for i in was if n in i.names] for i in was for n in i.names}
    for f, text in sorted(parts.items()):
        now, name, last = [i for i in splits.items(text) if known(i)], os.path.basename(f), -1
        own = [i for i in now if key(i) not in place and i.kind != "endif"]
        for i in own:
            if i.kind == "include" and header or i.kind in splits.IFS or i.kind == "other" and i.names & set(anew):
                continue  # the split's own header, or a line that is compared; the conditions stand with each line in them
            its = as_extern(i) if i.text.startswith("extern") else None
            if not its or any(not any(o.kind == "other" and o.cond == i.cond and x in (as_extern(o) or []) for o in was) for x in its):
                out.append("%s: this line is not in the original: %s" % (name, splits.squeeze(i.text)[:90]))
        # an #undef of the original's own macro says nothing to a file that never names it
        named = lambda i: re.sub(r"\W", "", i.text.split("undef")[-1])  # noqa: E731
        mentions = uses("\n".join(i.text for i in now if i.kind != "undef"))
        idle = {n for n, i in enumerate(was) if i.kind == "undef" and n > last_include and named(i) not in mentions
                and any(o.kind == "define" and named(i) in o.names for o in was[:n])}
        want = [key(i) for n, i in enumerate(was) if i.kind in everywhere and not (n in idle and key(i) not in [key(o) for o in now])]
        have = [key(i) for i in now if i.kind in everywhere and key(i) in place]
        if want != have:
            lost = [k[1] for k in want if k not in have]
            out.append("%s: it needs every #include, #undef and #pragma of the original in the same order%s" % (name, ", also " + lost[0] if lost else ""))
        gone = [k for k in first if k not in {key(i) for i in now}]
        if gone:
            out.append("%s: a header that it includes may ask for %s" % (name, gone[0][1][:60]))
        for i in now:
            if key(i) in place and i.kind not in splits.IFS:
                later = [n for n in place[key(i)] if n > last]
                if not later:
                    out.append("%s: %s stands in another order than in the original" % (name, splits.squeeze(i.text)[:60]))
                    break
                last = later[0]
        there = {n: [key(i) for i in now if n in i.names] for i in now for n in i.names}
        externs = {n for i in own if i.text.startswith("extern") for n, _ in as_extern(i) or []}
        includes = [i.text for i in now if i.kind == "include"]
        asked = set().union(*[splits.IDENTIFIER.findall(i.text) for i in now if i.kind in splits.IFS])
        first_use = lambda n: [min(place.get(key(i), [len(was)])) for i in now if i.kind == "function" and n not in i.names and n in uses(i.text)]  # noqa: E731
        for n in sorted((uses(text) | asked) & set(homes) - shared - externs):
            if there.get(n) == [key(i) for i in homes[n]]:
                continue
            if n not in there and n not in asked and all(i.kind == "function" for i in homes[n]) and first_use(n) and \
                    max(first_use(n)) < min(was.index(i) for i in homes[n]) and not any(n in uses(i.text) for i in now if i.kind != "function"):
                continue  # all that uses it here stood above it in the original, too, and meant what a header declares
            if all(i.kind == "function" and not splits.is_static(i.text) for i in homes[n]) and (n in there or declared(n, includes)):
                continue
            out.append("%s: %s is not declared as it is in the original" % (name, n))
    return out


def in_headers(tip):
    """Does one of these #include lines name a header of the game that declares this function?"""
    def declared(name, includes):
        for f, t in splits.grep(name, tip).items():
            if f.endswith(".h") and any(re.search(r'[</"]%s[">]' % re.escape(os.path.basename(f)), i) for i in includes) \
                    and any(name in i.names for i in splits.items(splits.without_guard(t)[0] or t)):
                return True
        return False
    return declared


def by_move(files, base, tip):
    """[what is wrong with a pure move, in any #if branch]"""
    show = lambda f: (guard.git("show", "%s:%s" % (base, f)) or "").replace("\r\n", "\n")  # noqa: E731
    new = [f for f in files if guard.git("cat-file", "-e", "%s:%s" % (base, f)) is None]
    old = [f for f in files if f not in new and f.endswith((".cpp", ".c"))]
    if len(old) != 1 or not new or len(old + new) != len(files):
        return ["a move goes from one .cpp file to new files, and changes no other"]
    now = {f: splits.text_of(f, tip).replace("\r\n", "\n") for f in old + new}
    problem = splits.split_problem(old[0], show(old[0]), now[old[0]], {f: now[f] for f in new}, tip)
    if problem:
        return [problem]
    return moved_whole(show(old[0]), {f: t for f, t in now.items() if not f.endswith(".h")}, "".join(t for f, t in now.items() if f.endswith(".h")), in_headers(tip), tuple(splits.DECLARED))


def check(files, base="HEAD", tip=None, recipe="E"):
    """-> ([why it is not known to be the same], "which check says so")"""
    import argmap
    import own
    import samewords
    files = [f for f in files if f.endswith((".cpp", ".c", ".h"))]
    if recipe == "S":
        bad = by_move(files, base, tip) if MOVES or trial.allows(trial.LEFT_OUT, tip) else ["a split needs the same machine code in the lines that the played build leaves out"]
        return bad, "" if bad else "splits.py"
    if recipe == "A":
        bad, _ = argmap.check(files, base, tip)
        return bad, "" if bad else "argmap.py"
    if recipe in own.RECIPES or recipe in own.ALSO and FIELDS_SUFFICE:
        bad = own.problems(recipe, files, base, tip)
        return bad, "" if bad else own.RECIPES.get(recipe, "taken.py and logic.py")
    both = {f: tuple(t.replace("\r\n", "\n") for t in ab) for f, ab in samewords.texts_of(files, base, tip).items()}
    words = samewords.compare(both) + samewords.outside(both)
    if not words:
        return [], "samewords.py"
    odd = by_logic(both, base, tip)
    return ["not the same words: " + w for w in words[:3]] + ["nor the same logic: " + x for x in odd] if odd else [], "" if odd else "logic.py"


def main(argv):
    import identical
    if not argv or argv[0].startswith("-"):
        print(__doc__)
        return 2
    bad = 0
    for c in argv:
        recipe = re.search(r"(?m)^Recipe: (\S+)", identical.message(c))
        no, how = check(guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split(), c + "^", c, recipe.group(1) if recipe else "E")
        bad += bool(no)
        print("%s  %s" % (c[:10], "NOT KNOWN TO BE THE SAME" if no else "%s (%s)" % (SAYS, how)))
        print("".join("    %s\n" % x for x in no[:10]), end="")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
