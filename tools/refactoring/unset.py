#!/usr/bin/env python
"""Variables that may be read before they are set, and declarations that do nothing.

    python tools/refactoring/unset.py [COMMIT] [FILE...]      # lists such functions; default: all files at HEAD

A variable that is read before it is set holds what the stack holds there. That changes with the
compiled code around it, so runs that all pass prove little. In such a function (`functions`) a
step needs identical code. The compiler's warnings C4700, C4701 and C4703 find them, but not
where the variable is passed on by reference first: those that are known are in KNOWN.

`idle` finds declarations without a value (`float x;`, `CVector pos;`) for which the compiler
makes no code: not even a constructor that does anything. They cannot be executed, so the check
for replayed lines (replayed.py) has nothing to ask of them. This is read from an unoptimised
build of the file and its line numbers, not from the text.
"""

import collections
import concurrent.futures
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

KNOWN = {
    # `target` is only set when the shot goes somewhere: MakePedsJumpAtShot and DoBulletImpact read it always
    "CWeapon::FireInstantHit",
}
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
