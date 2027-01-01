"""May a step put a new helper inside an #if of its own?

A helper taken out of an #if block has to stand inside the same #if, or the other setting no longer
compiles. So new #if ... #endif lines outside functions are allowed in a .cpp file when

  - they enclose nothing but new static functions, new methods whose name the file did not have in any place (members.py asks that
    the header declares such a method under exactly the same #if, and that src/ and vendor/ have no such name), blank lines, comments and other such #ifs: no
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

FIELDS = True  # rule K, the owner's decision of 1 January 2027: a new function inside an #if may also rest on the check of Recipe V or R

DIRECTIVE = re.compile(r"\s*#\s*(\w+)")


METHOD = re.compile(r"\s*(?!static\b)(?:const\s+)?\w+[\s*&]+\w+::\w+\s*\([^{};=]*\)\s*(?:const\s*)?\{")


class Refused(Exception):
    pass


def is_new(f, known, before):
    """A new static function, or a new method: `void\\nCMenuManager::DrawRow(...) {`, no constructor, operator or template"""
    if f.name in known:
        return False
    if "::" not in f.name:
        return bool(re.match(r"\s*(inline\s+)?static\b", f.text))
    return bool(METHOD.match(cppscan.blank(f.text))) and not re.search(r"\b%s\b" % re.escape(f.name.split("::")[-1]), before)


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
                    s[1] = s[1] and is_new(f, known, before)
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
        used = [n for n, l in enumerate(text, 1) if not f.start <= n <= f.end and re.search(r"\b%s\b" % re.escape(f.name.split("::")[-1]), l)]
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
    """Are the new #if lines all that the normal build does not see of the step, and does it compile the
    helpers? Then the step is like any other in code that is switched on, and a setting that cannot be
    compiled here (another platform's) does not count against it. `seen`: lines of both texts."""
    import identical
    there = found(*texts)
    if not there or any(not seen[1] & set(range(f.start, f.end + 1)) for g in there for f in g[2]):
        return False
    own = {n for g in there for n in g[:2]}
    return not identical.first_change(identical.unseen(texts[0], seen[0]), [(n, t) for n, t in identical.unseen(texts[1], seen[1]) if n not in own])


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


def under_zero(text, line):
    """Does this #if, or one around it, hold for no build at all: `#if 0`?"""
    rows = cppscan.blank(text, True).split("\n")
    stack = []
    for l in rows[:line]:
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b\s*(.*?)\s*$", l)
        if m and m.group(1) == "endif":
            stack = stack[:-1]
        elif m and m.group(1) in ("else", "elif"):
            stack = stack[:-1] + [False]
        elif m:
            stack.append(m.group(1) == "if" and m.group(2) == "0")
    return any(stack)


def needs_the_rule(files, texts_of=None):
    """A file of src/skel/glfw to which the working tree brings a function under an #if, or any file that gets one under `#if 0`, or "". No build on
    Windows has RW_GL3, and none anywhere has the second, so the round can compile no setting of it, and takes the step only with the rule about
    left-out code: step.py --trial left-out."""
    import guard
    for f in files:
        if f.endswith((".cpp", ".c")):
            texts = [(t or "").replace("\r\n", "\n") for t in (texts_of or guard.before_after)(f)]
            try:
                if all(texts) and any(f.startswith("src/skel/glfw/") or under_zero(texts[1], line) for line, _, _ in found(*texts)):
                    return f
            except Refused:
                if f.startswith("src/skel/glfw/"):
                    return f  # in_files() says why
    return ""


def in_files(files):
    """The same for the working tree against HEAD: (why not, or "", is there such a helper?)."""
    import guard
    import identical
    import machine
    there = False
    for f in files:
        texts = [(t or "").replace("\r\n", "\n") for t in guard.before_after(f)] if f.endswith((".cpp", ".c")) else [""]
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


def fields_everywhere(recipe, files, base, tip):
    """[why a step of Recipe V or R may not be the same in some setting] (rule K). own.py follows every field through the functions of every #if
    branch. Outside functions only the new struct and new functions may have come, in every branch: asked here once more, whatever own.py asks"""
    import guard
    import own
    import samewords
    import taken
    import trial
    both = {f: tuple((t or "").replace("\r\n", "\n") for t in trial.texts(f, base, tip)) for f in files}
    if any(not f.endswith((".cpp", ".c", ".h")) or not all(ab) for f, ab in both.items()):
        return ["a file is new, gone or of another kind"]
    return own.problems(recipe, files, base, tip) or samewords.outside(taken.without_definitions(both))


def excused(commit):
    """May this helper stay although no build here compiles it? In the trial, if every branch says the same as before, or with a recipe whose
    own check has compared every branch, such as a command table with rows under an #if"""
    import guard
    import own
    import trial
    recipe = re.search(r"(?m)^Recipe: (\S+)", guard.git("log", "-1", "--format=%B", commit) or "")
    if recipe and recipe.group(1) in own.RECIPES:
        return not own.problems(recipe.group(1), trial.files_of(commit + "^", commit), commit + "^", commit)
    if FIELDS and recipe and recipe.group(1) in own.ALSO:
        return not fields_everywhere(recipe.group(1), trial.files_of(commit + "^", commit), commit + "^", commit)
    return trial.allows(trial.LEFT_OUT, commit) and not trial.same_everywhere(trial.files_of(commit + "^", commit), commit + "^", commit, recipe.group(1) if recipe else "E")


def excused_now(files, base="HEAD"):
    """The same for the working tree, when step.py runs with the rule for left-out code"""
    import trial
    return trial.allows(trial.LEFT_OUT) and not trial.same_everywhere(files, base)


def in_commit(cc, commit):
    """The same for a commit: gate.py asks it for each, whatever its proof."""
    import guard
    import identical
    if not re.search(r"(?m)^\+[ \t]*#[ \t]*if", guard.git("show", "--format=", "-U0", commit, "--", "src/*.cpp", "src/*.c") or ""):
        return ""
    cc.learn([], commit)
    for f in guard.git("diff", "--name-only", commit + "^", commit, "--", "src").split():
        texts = [(guard.git("show", "%s:%s" % (c, f)) or "").replace("\r\n", "\n") for c in (commit + "^", commit)]
        if f.endswith((".cpp", ".c")) and all(texts):
            try:
                there = found(*texts)
            except Refused:
                continue  # not a helper of this kind, or refused by the other checks
            why = compare(cc, identical.snapshot(commit + "^"), identical.snapshot(commit), f, texts) if there else ""
            if why and not excused(commit):
                return "%s: %s" % (f, why)
    return ""
