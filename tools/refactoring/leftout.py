#!/usr/bin/env python
"""Changed lines that the played build leaves out by an #if.

    python tools/refactoring/leftout.py COMMIT...            # which changed lines of these steps are left out?
    python tools/refactoring/leftout.py --check COMMIT       # Windows: is the table right for every file of this commit?
    python tools/refactoring/leftout.py --write COMMIT       # Windows: make the table again

No game runs such a line, and playing by hand does not get there either. So replayed lines (replayed.py) are no proof for a step that
changes one, or moves it into a new function. Equal machine code is: identical.py and putback.py compile a file with its #ifs turned
round, too. Without it the step may stay as not proven, if everybranch.py finds it the same in every branch (unproven.py). unplayed.py
asks for whole functions, by the coverage map; this asks line by line, and the map is not needed.

`docs/refactoring/played-ifs.csv` says what each condition is in the played build. A row with a file holds only there, where
the file or a header that only it reads decides otherwise. A split-off file has the rows of its original. A
condition that is not in the table counts as left out, and so does its #else.

`docs/refactoring/left-out-waits.csv` names steps that were accepted before there was this rule. The owner has decided on
2026-12-27 that they stay, and the file says how each was compared.
"""

import collections
import concurrent.futures
import csv
import difflib
import functools
import io
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import splits  # noqa: E402

DOCS = os.path.join(guard.REPO, "docs", "refactoring")
TABLE = os.path.join(DOCS, "played-ifs.csv")
WAITS = os.path.join(DOCS, "left-out-waits.csv")
REPAIRS = os.path.join(DOCS, "repairs.csv")  # commit,repairs,file,read
REPAIRED = {"src/audio/AudioLogicVehicle.cpp", "src/audio/AudioLogicVehicleEngine.cpp"}  # rule W, the owner's decision of 2 January 2027
SAID = "is left out of the played build by an #if: no game and nobody who plays gets there"
MARK = "LEFT_OUT_"
DIRECTIVE = re.compile(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif|define|undef)\b(.*)")


def plainly(word, rest):
    """A condition in one way of writing: `defined X` for #ifdef X"""
    name = re.match(r"\s*(\w+)", rest)
    if word in ("ifdef", "ifndef") and name:
        return ("!" if word == "ifndef" else "") + "defined " + name.group(1)
    return " ".join(re.sub(r"\bdefined\s*\(\s*(\w+)\s*\)", r"defined \1", rest).split())


@functools.lru_cache(None)
def table():
    """{(file or "", condition): is it true?}"""
    if not os.path.exists(TABLE):
        return {}
    with open(TABLE, encoding="utf-8", newline="") as f:
        return {(r["file"], r["condition"]): r["played"] == "1" for r in csv.DictReader(f)}


def truth(condition, rel, known, own):
    """True, False or None. `own`: {name: is it defined?} by the lines of the file itself so far."""
    positive = condition[1:] if condition.startswith("!defined") and "&" not in condition and "|" not in condition else condition
    turn = positive != condition
    if positive in ("0", "1"):
        return positive == "1"
    names = re.findall(r"\bdefined (\w+)", positive)
    if not any(n in own for n in names):
        for key in ((rel, positive), ("", positive)):
            if key in known:
                return known[key] != turn
    if not names or re.sub(r"\bdefined \w+|&&|\|\||[!()\s]", "", positive):
        return None
    out = {}
    for n in names:
        out[n] = own[n] if n in own else known.get((rel, "defined " + n), known.get(("", "defined " + n)))
    if None in out.values():
        return None
    text = re.sub(r"\bdefined (\w+)", lambda m: str(out[m.group(1)]), positive).replace("&&", " and ").replace("||", " or ").replace("!", " not ")
    return bool(eval(text.strip(), {"__builtins__": {}})) != turn  # only True, False, and, or, not and brackets are left


def joined(text):
    """The rows without comments; a directive that goes on in the next row stands in its first one."""
    rows = cppscan.blank(text.replace("\r\n", "\n"), True).split("\n")
    for i, l in enumerate(rows):
        n = i
        while re.match(r"\s*#", rows[i]) and rows[i].rstrip().endswith("\\") and n + 1 < len(rows):
            n += 1
            rows[i] = rows[i].rstrip()[:-1] + " " + rows[n].strip()
            rows[n] = ""
    return rows


def lines(rel, text, known=None, every=False):
    """{line that is left out: the conditions that say so}. `every`: also a #define or #undef"""
    known = table() if known is None else known
    rows, own, stack, out = joined(text), {}, [], {}
    for i, l in enumerate(rows):
        m = DIRECTIVE.match(l)
        live = all(s[0] for s in stack)
        if not m or every and not live and m.group(1) in ("define", "undef"):
            if not live and l.strip():
                out[i + 1] = " and ".join(s[2] for s in stack if not s[0])
            continue
        word, rest = m.groups()
        if word.startswith("if"):
            c = plainly(word, rest)
            guards = word == "ifndef" and not stack and rel.endswith(".h") and re.match(r"\s*#\s*define\s+%s\b" % re.escape(c.split()[-1]), next((r for r in rows[i + 1:] if r.strip()), ""))
            now = True if guards else truth(c, rel, known, own)
            stack.append([bool(now), bool(now) or now is None, "#%s%s" % (word, " " + " ".join(rest.split()) + ("" if now is not None else " (not in the table)"))])
        elif word == "endif":
            if stack:
                stack.pop()
        elif word in ("elif", "else") and stack:
            s = stack[-1]
            now = not s[1] and (word == "else" or bool(truth(plainly("if", rest), rel, known, own)))
            s[0], s[1] = now, s[1] or now
            s[2] = "#else of " + s[2].replace("#else of ", "") if word == "else" else "#elif " + " ".join(rest.split())
        elif word in ("define", "undef") and live and re.match(r"\s*\w+", rest):
            own[re.match(r"\s*(\w+)", rest).group(1)] = word == "define"
    return out


@functools.lru_cache(None)
def waiting():
    if not os.path.exists(WAITS):
        return {}
    with open(WAITS, encoding="utf-8", newline="") as f:
        return {r["commit"]: r for r in csv.DictReader(f)}


def repairs():
    """{commit: row}: repairs of a mistake of this campaign in code that only a PS2 build compiles (rule W). Such a step may differ there, but the
    played machine code has to stay the same (unproven.judge() takes no other evidence), and `read` says who has compared it with the code before the mistake."""
    if not os.path.exists(REPAIRS):
        return {}
    with open(REPAIRS, encoding="utf-8", newline="") as f:
        return {r["commit"]: r for r in csv.DictReader(f) if r["repairs"].strip() and r["read"].strip() and set(r["file"].split()) <= REPAIRED}


def is_repair(tip):
    """One of these, and it changes no other file under src"""
    commit = tip and repairs() and (guard.git("rev-parse", "--verify", "--quiet", tip) or "").strip()
    row = commit and repairs().get(commit)
    return bool(row) and set((guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src") or "").split()) == set(row["file"].split())


def repair_problem(commit, cc=None):
    """Why a repair may not stay, or "": the played build has to have the very same machine code before and after it, in each of its files"""
    import identical
    roots, cc = [identical.snapshot(c) for c in (commit + "^", commit)], cc or identical.Compiler()
    for f in repairs()[(guard.git("rev-parse", commit) or "").strip()]["file"].split():
        try:
            found = identical.differences(*[identical.compile_text(cc, f, identical.neutral(identical.preprocess(cc, r, f))) for r in roots])
        except (RuntimeError, identical.Refused) as e:
            found = [str(e)]
        if found:
            return "a repair in code that is left out counts only with the same machine code, and %s has another: %s" % (f, "; ".join(found[:3]))
    return ""


def is_kept(tip):
    """Is this one of the steps that the owner has kept as they are, or a repair?"""
    return bool(tip and waiting()) and (guard.git("rev-parse", "--verify", "--quiet", tip) or "").strip() in waiting() or is_repair(tip)


def between(rel, before, after, known=None):
    """[(line, function or "", condition, is it a line of `before`?)] of the changed lines with code that are left out"""
    pair = [t.replace("\r\n", "\n") for t in (before or "", after or "")]
    if not any("#" in t for t in pair):
        return []
    gone = [lines(rel, t, known) for t in pair]
    if not any(gone):
        return []
    code = [cppscan.blank(t).split("\n") for t in pair]
    functions = [splits.functions(t) for t in pair]
    inside = lambda k, n: next((f.name for f in functions[k] if f.start <= n <= f.end), "")  # noqa: E731
    changed, out = (set(), set()), []
    for op, a, b, c, d in difflib.SequenceMatcher(None, *[[l.strip() for l in t.split("\n")] for t in pair], autojunk=False).get_opcodes():
        if op != "equal":
            changed[0].update(range(a + 1, b + 1))
            changed[1].update(range(c + 1, d + 1))
            continue
        for i in range(a + 1, b + 1):  # it stays where it is, and a new function begins above it
            j = i + c - a
            if (i in gone[0] or j in gone[1]) and (inside(0, i) != inside(1, j) or (i in gone[0]) != (j in gone[1])):
                changed[0].add(i)
                changed[1].add(j)
    for k in (0, 1):
        out += [(n, inside(k, n), gone[k][n], not k) for n in sorted(changed[k]) if n in gone[k] and re.search(r"\w", code[k][n - 1])]
    return out


def of(files, base="HEAD", tip=None):
    """["src/a.cpp:12 F: `#ifdef X` is left out ..."], one for each function and condition; nothing for a step that the owner has kept"""
    import replayed
    if is_kept(tip):
        return []
    out = collections.OrderedDict()
    for f in files:
        if not f.endswith((".cpp", ".h")):
            continue
        before, after = replayed.show(base, f), splits.text_of(f, tip)
        rows = between(f, before, after, of_file(f, splits.root(f, tip))) if "#" in (before or "") + (after or "") else []
        for n, name, condition, _ in rows:
            out.setdefault((f, name, condition), n)
    return ["%s:%d %s: `%s` %s" % (f, n, name or "outside functions", c, SAID) for (f, name, c), n in out.items()]


def of_file(rel, home):
    """The table for this file: a split-off one has the rows of its original."""
    known = table()
    if home == rel or any(f == rel for f, _ in known):
        return known
    return {**known, **{(rel, c): v for (f, c), v in known.items() if f == home}}


def of_commit(commit):
    return of(guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src").split(), commit + "^", commit)


# --- the table, on Windows ---------------------------------------------------

def conditions(text):
    """The conditions of a file, and each name in `defined` alone"""
    out = set()
    for l in joined(text):
        m = DIRECTIVE.match(l)
        if m and m.group(1) in ("ifdef", "ifndef", "if", "elif"):
            c = plainly(m.group(1), m.group(2)).lstrip("!") if m.group(1) in ("ifdef", "ifndef") else plainly("if", m.group(2))
            out |= {c} | {"defined " + n for n in re.findall(r"\bdefined (\w+)", c)}
    return out - {"0", "1"}


def asked(job):
    """(file, {condition: is it true where it first stands in code that is built?}, the lines that the preprocessor keeps)"""
    import identical
    commit, rel, wanted = job
    cc, root = identical.Compiler(), identical.snapshot(commit)
    path = os.path.join(identical.WORK, "tmp", "left_%s.cpp" % identical.worker())
    rows = (identical.read(root, rel) if rel else '#include "common.h"\n').replace("\r\n", "\n").split("\n")
    places, chain = [], []  # [(line before which to ask, condition)]: an #elif is asked before its #if
    if rel:
        for i, l in enumerate(joined("\n".join(rows))):
            m = DIRECTIVE.match(l)
            if m and m.group(1).startswith("if"):
                chain.append(i)
            if m and m.group(1) in ("ifdef", "ifndef", "if", "elif"):
                places += [(chain[-1], c) for c in sorted(conditions("#%s%s\n" % m.groups()))]
            elif m and m.group(1) == "endif":
                chain.pop()
    else:
        places = [(len(rows), c) for c in sorted(wanted)]
    at = collections.defaultdict(str)
    for k, (i, c) in enumerate(places):
        at[i] += "%sASKED_%d\n#if %s\n%sTRUE_%d\n#endif\n" % (MARK, k, c, MARK, k)
    identical.write(path, "\n".join(at[i] + l for i, l in enumerate(rows + [""])))
    try:
        found = {n.decode() for n in re.findall((r"(?m)^%s(\w+)" % MARK).encode(), identical.preprocess(cc, root, rel or "src/core/Game.cpp", path, played=True))}
    finally:
        os.remove(path)
    out = {}
    for k, (_, c) in enumerate(places):
        if "ASKED_%d" % k in found:
            out.setdefault(c, "TRUE_%d" % k in found)
    seen = identical.visible(identical.preprocess(cc, root, rel, played=True), root)[rel.upper()] if rel else set()
    return rel, out, seen


def ask_all(commit):
    commit = guard.git("rev-parse", commit).strip()
    names = [f for f in guard.git("ls-tree", "-r", "--name-only", commit, "src").split() if f.endswith((".cpp", ".h"))]
    texts = {f: guard.git("show", "%s:%s" % (commit, f)) or "" for f in names}
    every = set().union(*[conditions(t) for t in texts.values()])
    jobs = [(commit, "", every)] + [(commit, f, conditions(t)) for f, t in texts.items() if f.endswith(".cpp") and conditions(t)]
    with concurrent.futures.ProcessPoolExecutor(8) as pool:
        answers = list(pool.map(asked, jobs, chunksize=4))
    return texts, answers


def made(answers):
    common = answers[0][1]
    out = {("", c): v for c, v in common.items()}
    out.update({(f, c): v for f, found, _ in answers[1:] for c, v in found.items() if v != common[c]})
    return out


def as_csv(known):
    out = io.StringIO()
    w = csv.writer(out, lineterminator="\n")
    w.writerows([["file", "condition", "played"]] + [[f, c, int(v)] for (f, c), v in sorted(known.items())])
    return out.getvalue()


def wrong(texts, answers, known):
    """[(file, line, what is wrong)]: the table against what the preprocessor keeps of each file"""
    out = []
    for f, _, seen in answers[1:]:
        gone, code = lines(f, texts[f], known), cppscan.blank(texts[f].replace("\r\n", "\n")).split("\n")
        rows = joined(texts[f])
        for n, l in enumerate(code, 1):
            if re.search(r"\w", l) and not re.match(r"\s*#", rows[n - 1]) and rows[n - 1].strip():
                if n in gone and n in seen:
                    out.append((f, n, "is in the build, the table says it is left out: " + gone[n]))
                elif n not in gone and n not in seen:
                    # a macro's arguments go to its first line: only if nothing between these two directives is seen
                    top = max([i for i in range(n) if DIRECTIVE.match(rows[i])] or [-1])
                    end = min([i for i in range(n, len(rows)) if DIRECTIVE.match(rows[i])] or [len(rows)])
                    if not any(i in seen for i in range(top + 2, end + 1)):
                        out.append((f, n, "is not in the build, the table says it is: " + l.strip()[:60]))
    return out


def main(argv):
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return 2
    if argv[0] in ("--check", "--write"):
        texts, answers = ask_all(argv[1] if len(argv) > 1 else "HEAD")
        known = made(answers)
        if argv[0] == "--write":
            with open(TABLE, "w", encoding="utf-8", newline="\n") as f:
                f.write(as_csv(known))
        bad = wrong(texts, answers, known if argv[0] == "--write" else table())
        print("".join("%s:%d %s\n" % b for b in bad[:60]) + "%d conditions, %d rows, %d files, %d lines wrong" % (len(answers[0][1]), len(known), len(answers) - 1, len(bad)))
        return 1 if bad else 0
    for c in argv:
        found = of_commit(c)
        print("%s  %s" % (c, "; ".join(found) or ("kept by the owner" if (guard.git("rev-parse", c) or "").strip() in waiting() else "no changed line is left out")))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
