#!/usr/bin/env python
"""Variables that may be read before they are set, and declarations that do nothing.

    python tools/refactoring/unset.py [COMMIT] [FILE...]      # lists such functions; default: all files at HEAD

A variable that is read before it is set holds what the stack holds there. That changes with the
compiled code around it, so runs that all pass prove little. In such a function (`functions`) a
step needs identical code. The compiler's warnings C4700, C4701 and C4703 find them, but not
where the variable is passed on by reference first: those that are known are in KNOWN.

Handing such a variable to a function, or returning it, is a fault of its own, even if the function
does not look at it: another compiler may take it that this never happens and drop the code for that
case. `handed_over` finds where a step begins to do so. The compiled code of the Windows build does
not show it: SetEnterCar was identical there, and crashed at every boat when built with clang.

`checked` knows the exceptions: variables of which a person has read that every path that reads them
has set them (docs/refactoring/checked-variables.csv). They count only where the new function has
nothing to do with them and the code is the same with it put back (putback.py).

`idle` finds declarations without a value (`float x;`, `CVector pos;`) for which the compiler
makes no code: not even a constructor that does anything. They cannot be executed, so the check
for replayed lines (replayed.py) has nothing to ask of them. This is read from an unoptimised
build of the file and its line numbers, not from the text.
"""

import collections
import concurrent.futures
import csv
import functools
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import covmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import splits  # noqa: E402

KNOWN = {
    # `target` is only set when the shot goes somewhere: MakePedsJumpAtShot and DoBulletImpact read it always
    "CWeapon::FireInstantHit",
}
CHECKED = "docs/refactoring/checked-variables.csv"  # file,function,variable,commit,reason
WARNINGS = "/w14700 /w14701 /w14703"
NO_VALUE = re.compile(r"(?![^;]*(?<!:):(?!:))(?!(?:static|extern|typedef|return|goto|delete|throw|using|break|continue|else|case|default)\b)(?:(?:const|unsigned|signed|struct|volatile)\s+)*"
                      r"[A-Za-z_][\w:<>]*(?:\s*\*+\s*|\s+)[A-Za-z_]\w*(?:\[[^\]=]*\])*(?:\s*,\s*\**\w+(?:\[[^\]=]*\])*)*\s*;$")


def variables(line):
    """The names that a declaration without values declares, or []."""
    if not NO_VALUE.match(line):
        return []
    return [re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", p).group(1) for p in line.rstrip("; \t").split(",")]


def compiled(cc, root, rel, more, want_object):
    """(the compiler's messages, the object file) with line numbers of the source."""
    text = identical.preprocess(cc, root, rel)
    base = os.path.join(identical.WORK, "tmp", "unset_%s" % identical.worker())
    with open(base + ".ii", "wb") as f:
        f.write(text)
    try:
        p = subprocess.run('"%s" /nologo /c %s %s /Fo"%s.obj" %s"%s.ii"' % (cc.exe, cc.options(rel), more, base, identical.language(rel), base),
                           cwd=os.path.join(root, "build"), env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        said = p.stdout.decode("mbcs", "replace")
        if p.returncode:
            raise RuntimeError("the compiler failed: " + said[-400:])
        with open(base + ".obj", "rb") as f:
            return said, f.read() if want_object else b""
    finally:
        for ext in (".ii", ".obj"):
            if os.path.exists(base + ext):
                os.remove(base + ext)


@functools.lru_cache(None)
def warned(cc, root, rel):
    """{function: [variable]} for which the compiler warns that they may be read before they are set."""
    said, _ = compiled(cc, root, rel, WARNINGS, False)
    fs, out = cppscan.functions(identical.read(root, rel)), collections.defaultdict(set)
    for m in re.finditer(r"(?m)^(.*?)\((\d+)(?:,\d+)?\)\s*: warning C470[013]: [^']*'(\w+)'", said):
        if m.group(1).replace("\\", "/").lower().endswith(rel.lower()):
            f = next((f for f in fs if f.start <= int(m.group(2)) <= f.end), None)
            out[f.name if f else "?"].add(m.group(3))
    return {k: sorted(v) for k, v in out.items()}


def functions(cc, root, rel):
    """{function: why} of a file's functions that may read a variable before it is set."""
    out = {f: "%s may be read before it is set" % ", ".join("`%s`" % v for v in vs) for f, vs in warned(cc, root, rel).items()}
    for f in cppscan.functions(identical.read(root, rel)):
        if f.name in KNOWN:
            out[f.name] = "it is known to read a variable that is not always set"
    return out


def touching(text, name):
    """The lines of a function that name the variable, without comments and spacing."""
    return [" ".join(l.split()) for l in cppscan.blank(text).split("\n") if re.search(r"\b%s\b" % re.escape(name), l)]


@functools.lru_cache(None)
def list_of_checked():
    path = os.path.join(machine.REPO, CHECKED)
    if not os.path.exists(path):
        return []
    with open(path, encoding="utf-8", newline="") as f:
        return [r for r in csv.DictReader(f) if r["reason"].strip()]


def was_checked(rel, function, name, texts):
    """Is the variable on the list, and are the lines that name it still those that were read, in each of `texts`?"""
    for r in list_of_checked():
        if (r["function"], r["variable"]) != (function, name) or splits.root(r["file"]) != splits.root(rel):
            continue
        then = [f.text for f in cppscan.functions((guard.git("show", "%s:%s" % (r["commit"], r["file"])) or "").replace("\r\n", "\n")) if f.name == function]
        if len(then) == 1 and touching(then[0], name) and all(touching(t, name) == touching(then[0], name) for t in texts):
            return True
    return False


def checked(cc, old, new, rel, function, fs, gs):
    """Is each variable that this function may read before it is set on the list, and has no new function of the step
    anything to do with it: it does not name it, and the statement that calls it does not either?"""
    was, now = ([x for x in xs if x.name == function] for xs in (fs, gs))
    names = set(warned(cc, old, rel).get(function, ())) | set(warned(cc, new, rel).get(function, ()))
    if function in KNOWN or not names or len(was) != 1 or len(now) != 1:
        return False
    text, helpers = cppscan.blank(now[0].text), [g for g in gs if g.name not in {f.name for f in fs}]
    text = text[text.find("{") + 1:]
    calls = [s for s in re.split(r"[;{}]", text) if any(re.search(r"\b%s\s*\(" % re.escape(g.name.split("::")[-1]), s) for g in helpers)]
    for v in names:
        word = re.compile(r"\b%s\b" % re.escape(v))
        if any(word.search(cppscan.blank(g.text)) for g in helpers) or any(word.search(s) for s in calls):
            return False
        if re.search(r"(?<!&)&\s*(\w+\s*=[^;]*)?\b%s\b" % re.escape(v), text):
            return False  # it has another name, too
        if not was_checked(rel, function, v, [was[0].text, now[0].text]):
            return False
    return bool(helpers)


def by_value(text, name, takers):
    """How often each function gets the variable by value in this function, "return" included.
    `takers`: {short name: function} of those whose parameters are known."""
    import reach
    text, out = cppscan.blank(text), collections.Counter()
    for m in re.finditer(r"\b(\w+)\s*\(", text[text.find("{"):]):
        if m.group(1) in ("if", "for", "while", "switch", "return", "sizeof", "assert"):
            continue
        for i, piece in enumerate(reach.pieces(text, text.find("{") + m.end())):
            if re.match(r"\s*(\([\w\s:*]+\)\s*)?%s\s*$" % re.escape(name), piece):
                f = takers.get(m.group(1))
                try:
                    if f and "&" in reach.parameters(f)[i]:
                        continue
                except (ValueError, IndexError):
                    pass
                out[m.group(1)] += 1
    out["return"] = len(re.findall(r"\breturn\s*\(?\s*%s\s*\)?\s*;" % re.escape(name), text))
    return out


def without_handing(text, name, own):
    """The text without the variable where a function of the same file gets it: an earlier step may
    have made that call, and then it is the fault and no excuse for the next one."""
    import randoms
    import reach
    for m in reversed(list(re.finditer(r"\b(\w+)\s*\(", text))):
        if m.group(1) in own:
            parts = reach.pieces(text, m.end())
            end = randoms.closing(text, m.end()) - 1
            text = text[:m.end()] + ",".join("" if p.strip() == name else p for p in parts) + text[end:]
    return text


def reads_first(node, name, own=()):
    """Does this statement, or the head of it, read the variable whenever it is reached?
    `own`: the short names of the functions of this file."""
    if node.kind not in ("simple", "if", "switch") or name in variables(" ".join(node.text.split())):
        return False
    first = re.sub(r"&\s*%s\b" % re.escape(name), "", re.split(r"&&|\|\||\?", without_handing(node.text, name, own))[0])
    return bool(re.search(r"(?<![\w.>])%s\b(?!\s*(=(?!=)|\[|\())" % re.escape(name), first))


def read_before(text, name, takers, own=()):
    """Has every run that comes to one of these calls, or returns, read the variable before it?"""
    import replayed
    try:
        tree = replayed.Parser(text, 1).body()
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return False
    hands = re.compile("|".join([r"\b%s\s*\([^;]*\b%s\b" % (re.escape(t), re.escape(name)) for t in takers] + [r"^return\s*\(?\s*%s\b" % re.escape(name)]))

    def go(node, read):
        """Is every place in it fine, if the variable was read before (or not)?"""
        if hands.search(node.text) and not read:
            return False
        if node.kind == "block":
            for p in node.parts:
                if p.kind == "label":
                    read = False
                if not go(p, read):
                    return False
                read = read or reads_first(p, name, own) and not hands.search(p.text)
            return True
        return all(go(p, read or reads_first(node, name, own)) for p in node.parts)
    return go(tree, False)


def always_read(text, name, own=()):
    """Does every run that comes to the variable's declaration also read it later in this function?
    Then a run that did not set it was at fault before."""
    import replayed
    try:
        tree = replayed.Parser(text, 1).body()
    except (replayed.Unreadable, ValueError, StopIteration, IndexError):
        return False
    for block in tree.walk():
        if block.kind != "block":
            continue
        declared = False
        for n in block.parts:
            if not declared:
                declared = n.kind == "simple" and name in variables(" ".join(n.text.split()))
                continue
            if n.kind == "label":
                break
            if reads_first(n, name, own):
                return True
            if n.leaves():
                break
    return False


def handed_over(cc, old, new, rel):
    """[why] for the variables that may be unset where a step begins to hand them to a function by
    value, or to return them, and which the function before did not read in every case."""
    a, b = (identical.read(root, rel) for root in (old, new))
    if a is None or b is None or not cc.compiles(rel):
        return []
    fs, gs = cppscan.functions(a), cppscan.functions(b)
    same = {(f.name, f.text) for f in fs}
    changed = [g for g in gs if (g.name, g.text) not in same]
    takers, before, out = {g.name.split("::")[-1]: g for g in gs}, {f.name: f for f in fs}, []
    own = {f.name.split("::")[-1] for f in fs + gs}
    unsure = None  # asking the compiler takes a second or two, and few steps need it
    gone = [f for f in fs if (f.name, f.text) not in {(g.name, g.text) for g in gs}]
    for g in changed:
        for v in sorted({v for l in cppscan.blank(g.text).split("\n") for v in variables(l.strip())}):
            origins = [before[g.name]] if g.name in before else [f for f in gone if re.search(r"\b%s\b" % re.escape(v), f.text)]
            was = sum((by_value(f.text, v, {}) for f in origins), collections.Counter())
            more = by_value(g.text, v, takers) - was
            if more and not (origins and all(always_read(f.text, v, own) for f in origins)) and not read_before(g.text, v, set(more) - {"return"}, own):
                unsure = warned(cc, new, rel) if unsure is None else unsure
                if v not in unsure.get(g.name, ()):
                    continue
                out.append("%s %s: `%s` may be unset where %s, and the code before did not read it in every case. "
                           "Set it first, hand it over by reference, or leave the condition that reads it where it was"
                           % (rel, g.name, v, "it is returned" if set(more) == {"return"} else "%s() gets it" % sorted(set(more) - {"return"})[0]))
    return out


def has_rule(commit):
    """Was this rule there when the commit was made? None means the working tree."""
    return commit is None or "def handed_over" in (guard.git("show", commit + ":tools/refactoring/unset.py") or "")


@functools.lru_cache(None)
def compiler():
    return identical.Compiler()


def code_of(cc, root, rel):
    """{function: its compiled code, with everything it refers to}, as the game's build makes it."""
    text = identical.neutral(identical.preprocess(cc, root, rel))
    out = collections.defaultdict(list)
    for name, piece in identical.compile_text(cc, rel, text, identical.pieces).items():
        if piece.what == "code":
            out[covmap.short_name(name) or name].append(piece.value)
    return dict(out)


# ---------------------------------------------------------------------------
# line numbers of an object file

def places(b):
    """{(file in small letters, line): [(section, first byte, end)]} from the CodeView lines of an object file."""
    sections, symbols = identical.parse(b)
    strings, sums, tables = b"", {}, []
    for number, (name, _, data, relocations) in enumerate(sections, 1):
        if name != ".debug$S" or isinstance(data, int):
            continue
        at = 4
        while at + 8 <= len(data):
            kind, size = struct.unpack_from("<II", data, at)
            body = data[at + 8:at + 8 + size]
            if kind == 0xF3:
                strings = body
            elif kind == 0xF4:
                k = 0
                while k + 6 <= len(body):
                    sums[k] = struct.unpack_from("<I", body, k)[0]
                    k += (6 + body[k + 4] + 3) & ~3
            elif kind == 0xF2:
                target = next((symbols[i].section for a, i, _ in relocations if a == at + 8), None)
                tables.append((target, body))
            at = (at + 8 + size + 3) & ~3
    out = collections.defaultdict(list)
    for section, body in tables:
        start, _, _, total = struct.unpack_from("<IHHI", body, 0)
        found, at = [], 12
        while at + 12 <= len(body):
            file, n, size = struct.unpack_from("<III", body, at)
            for k in range(n):
                offset, bits = struct.unpack_from("<II", body, at + 12 + 8 * k)
                found.append((offset, file, bits & 0xFFFFFF))
            at += size
        found.sort()
        for (offset, file, line), end in zip(found, [f[0] for f in found[1:]] + [total]):
            name = strings[sums[file]:strings.index(b"\0", sums[file])].decode("mbcs", "replace").replace("\\", "/").lower()
            if end > offset:
                out[name, line].append((section, start + offset, start + end))
    return out


HARMLESS = re.compile(r"nop|ret|(sub|add) rsp,\w+|mov qword ptr \[rsp\+\w+\],rcx|(mov|lea) r\w+,(qword ptr )?\[r\w+(\+\w+)?\]|mov r\w+,r\w+|lea r\w+,\[[^\]]+\]|add r[a-z]x,\w+|npad \w+")


def empty(code, name, seen=()):
    """Does this function of an unoptimised build do nothing, like the constructor `CVector(void) {}`?"""
    if name not in code or name in seen or not re.match(r"\?\?0", name):  # ??0: a constructor
        return False
    return harmless(code, [l for _, l in code[name]], seen + (name,))


def harmless(code, lines, seen=()):
    for l in lines:
        m = re.match(r"(?:call|jmp) (\S+)$", l)
        if not (empty(code, m.group(1), seen) if m else HARMLESS.fullmatch(l)):
            return False
    return True


def disassembled(cc, b):
    """({linker name: [(offset, instruction)]}, {section: linker name})"""
    path = os.path.join(identical.WORK, "tmp", "unset_%s.obj" % identical.worker())
    with open(path, "wb") as f:
        f.write(b)
    try:
        p = subprocess.run([os.path.join(os.path.dirname(cc.exe), "dumpbin.exe"), "/nologo", "/disasm:nobytes", path], env=cc.env,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    finally:
        os.remove(path)
    out, now = {}, None
    for line in p.stdout.decode("mbcs", "replace").replace("\r", "").split("\n"):
        m = re.match(r"([^\s:$].*):$", line)
        if m:
            now = out.setdefault(m.group(1).split(" ")[0], [])
        m = re.match(r"\s+([0-9A-F]{8,16}): +(.*)$", line)
        if m and now is not None:
            now.append((int(m.group(1), 16), re.sub(r"\s+", " ", m.group(2)).strip()))
    sections, symbols = identical.parse(b)
    names = {}
    for s in symbols.values():
        if s.section > 0 and s.name in out and not s.value:
            names.setdefault(s.section, s.name)
    return out, names


@functools.lru_cache(None)
def unoptimised(cc, root, rel):
    # /Od /Ob0: every constructor that is written or generated is called, even an empty one
    b = compiled(cc, root, rel, "/Od /Ob0 /Z7 /Gy", True)[1]
    where = collections.defaultdict(list)
    for (name, line), found in places(b).items():
        if name.endswith("/" + rel.lower()):
            where[line] += found
    return (where,) + disassembled(cc, b)


def idle(cc, root, rel, line):
    """Does the declaration in this line do nothing at all, and is the code around it compiled?"""
    where, code, names = unoptimised(cc, root, rel)
    f = next((f for f in cppscan.functions(identical.read(root, rel)) if f.start <= line <= f.end), None)
    if not f or not any(n in where for n in range(f.start, f.end + 1)):
        return False  # not in this build
    return all(section in names and harmless(code, [l for at, l in code[names[section]] if start <= at < end])
               for section, start, end in where.get(line, ()))


def main():
    a = sys.argv[1:]
    commit = a.pop(0) if a and not a[0].startswith("src/") else "HEAD"
    cc, root = identical.Compiler(), identical.snapshot(commit)
    files = a or [f for f in guard.git("ls-tree", "-r", "--name-only", commit, "--", "src").split() if f.endswith(".cpp") and cc.compiles(f)]

    def one(f):
        try:
            return f, functions(cc, root, f)
        except RuntimeError as e:
            return f, {"?": str(e)[:200]}
    with concurrent.futures.ThreadPoolExecutor(max(2, machine.GAMES)) as pool:
        for f, found in pool.map(one, files):
            for name, why in sorted(found.items()):
                print("%s %s: %s" % (f, name, why))


if __name__ == "__main__":
    main()
