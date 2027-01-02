#!/usr/bin/env python
"""Does a change compile to exactly the same game code?

    python tools/refactoring/identical.py                    # the working tree against HEAD
    python tools/refactoring/identical.py --base HEAD~3      # ... against another commit
    python tools/refactoring/identical.py range campaign/win-01..origin/campaign/mac-01
                    # every commit of a range that rests on this evidence, for example those
                    # of a computer without this compiler; lists the ones to revert
    python tools/refactoring/identical.py range --all BASE..TIP      # every src/ commit

It is the evidence for functions that no test protects (PLAYBOOK.md, "Identical code").
Each changed file is compiled before and after with the compiler and flags of this copy's
last build, and everything in the two object files must be equal: machine code, constants,
strings, tables, unwind data, and what every address refers to. For a changed header that
goes for every file of the project. Only addresses, debug information, and the file names
and line numbers inside asserts and traces are left out of it.

The comparison cannot see code that is not compiled, so a change is refused too when

  - it touches a line that an #if switches off in this build, or a preprocessor line, unless the
    code is the same under every other setting of those switches too, or at least the text that
    such a setting compiles, with the new helpers filled in (settings.py),
  - a changed function leaves no trace in the object file: a trap instruction put into it
    changes nothing. That also finds a helper that is only called from dead code,
  - it changes something outside functions that is not a plain declaration.

A split (Recipe S) is compared function by function and variable by variable instead: each must
be there once in the resulting files, with the same code and initial value. See check_split().

It still cannot see a changed statement in a branch that the compiler drops inside a living
function (`if(false)`). The proof holds for this compiler and this build only.

Exit code 0 = identical, 1 = not, 2 = setup error.
"""

import argparse
import collections
import concurrent.futures
import csv
import ctypes
import datetime
import difflib
import glob
import hashlib
import io
import itertools
import os
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import covmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

WORK = machine.cache("identical")
LOG = "docs/refactoring/identical-log/%s.csv"
FIELDS = ["date", "commit", "recipe", "function", "files", "result", "compiler", "flags", "reason"]
TRAILER = "Evidence: identical code"
PENDING = TRAILER + ", pending"


# Files that the played build compiles to nothing. They, and every file split off them, are compared with
# these definitions instead: {file: (taken away, added, folders with headers)}. No replay runs their code, so
# identical optimised code is the only evidence, and in the played build they have to stay empty.
OTHER = {"src/audio/sampman_miles.cpp": (("AUDIO_OAL",), ("AUDIO_MSS",), ("vendor/milessdk/include",)),
         "src/control/Script5Collective.cpp": ((), ("GTA_SCRIPT_COLLECTIVE",), ())}
MADE = "??_"  # what the compiler makes itself for a header of the file, such as the loop that builds an array of objects


def other_home(rel, tip=None, rows=None):
    """The file of OTHER that `rel` is or was split off from, or None."""
    import splits
    return rel if rel in OTHER else splits.nearest(rel, OTHER, tip, rows)


class Refused(Exception):
    """The change is not proven identical; the text says why."""


# ---------------------------------------------------------------------------
# the compiler and flags of the last build

class Compiler:
    """Read from the build's own records, so that it cannot differ from the build."""
    homes = None  # {a file split off one of OTHER: that one}, see learn()

    def __init__(self, tree=machine.REPO):
        logs = os.path.join(tree, "build", "obj", machine.WIN_PLATFORM, "Release", "re3", "re3.tlog")

        def read(name):
            with open(os.path.join(logs, name), encoding="utf-16") as f:
                return f.read().splitlines()
        try:
            lines, reads, link = read("CL.command.1.tlog"), read("CL.read.1.tlog"), " ".join(read("link.command.1.tlog"))
        except OSError:
            raise RuntimeError("no build found in %s: build re3 there first" % tree)
        top = os.path.normpath(tree).upper() + "\\"
        self.flags = {}
        for path, command in zip(lines, lines[1:]):
            if path.startswith("^" + top):
                rel = path[1 + len(top):].replace("\\", "/")
                self.flags[rel] = command[:command.upper().rindex(path[1:].upper())].strip()
        if any(re.search(r"/GL\b", f) for f in self.flags.values()) or "/LTCG" in link.upper():
            raise RuntimeError("this build generates code at link time: object files prove nothing")
        tools = {m.group(0) for m in (re.match(r".*\\MSVC\\[\d.]+", l, re.I) for l in reads) if m}
        kits = {m.group(1) for m in (re.match(r"(.*\\WINDOWS KITS\\10\\INCLUDE\\[\d.]+)\\", l, re.I) for l in reads) if m}
        if len(tools) != 1 or len(kits) != 1:
            raise RuntimeError("the last build used several compilers or SDKs: rebuild (%s %s)" % (tools, kits))
        tools, kit = tools.pop(), kits.pop()
        self.exe = os.path.join(tools, "bin", "Hostx64", "x64", "cl.exe")
        self.env = dict(os.environ, INCLUDE=";".join(
            [os.path.join(tools, "include")] + [os.path.join(kit, d) for d in ("ucrt", "shared", "um", "winrt")]))
        for name in ("CL", "_CL_"):  # these would add flags
            self.env.pop(name, None)
        banner = subprocess.run([self.exe], env=self.env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        self.version = re.search(rb"\d+\.\d+\.\d+(\.\d+)?", banner.stderr).group(0).decode()
        same = {f.upper().replace(top, "") for f in self.flags.values()}
        usual = {f for rel, f in self.flags.items() if rel.endswith(".CPP")}
        self.usual = usual.pop() if len(usual) == 1 else None
        self.hash = hashlib.sha256("\n".join(sorted(same)).encode()).hexdigest()[:12]

    def run(self, args, cwd, priority=0):
        p = subprocess.run('"%s" /nologo %s' % (self.exe, args), cwd=cwd, env=self.env, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, creationflags=priority)
        if p.returncode:
            raise RuntimeError("the compiler failed: " + p.stdout.decode("mbcs", "replace")[-600:])

    def compiles(self, rel):
        """Is it a source file of the build? One that is newer than the last build counts too,
        for example after a split, if all .cpp files have the same flags."""
        return rel.upper() in self.flags or bool(self.usual) and rel.endswith(".cpp")

    def home(self, rel):
        """The file of OTHER whose options this one has, or None. Who has not called learn() gets the splits
        that this checkout has recorded."""
        if self.homes is None and rel not in OTHER:
            self.learn([])
        return rel if rel in OTHER else self.homes.get(rel)

    def learn(self, files, tip=None, original=None):
        """Finds out which files were split off one of OTHER: all recorded splits, and in the check of a new
        split of `original` all its `files`."""
        import splits
        rows = splits.load(tip)
        self.homes = self.homes or {}
        homes = {f: other_home(f, tip, rows) for f in rows}
        if original and (other_home(original, tip) or self.home(original)):
            homes.update((f, other_home(original, tip) or self.home(original)) for f in files)
        self.homes = {f: h for f, h in dict(self.homes, **homes).items() if h}

    def options(self, rel, played=False):
        """`played`: those of the played build, also for a file of OTHER."""
        f = self.flags.get(rel.upper(), self.usual)
        if self.home(rel) and not played:
            away, more, folders = OTHER[self.home(rel)]
            for name in away:
                f, n = re.subn(r"/D ?%s(?=\s|$)" % name, "", f)
                if not n:
                    raise RuntimeError("the build does not define %s: OTHER in identical.py does not fit it" % name)
            f += "".join(" /D %s" % name for name in more) + "".join(' /I"%s"' % os.path.join(machine.REPO, *d.split("/")) for d in folders)
        f = re.sub(r'/F[od]"[^"]*"', "", f)
        f = re.sub(r"(^|\s)/(c|Zi|ZI|Z7|TP|TC|nologo)(?=\s|$)", " ", f)
        return re.sub(r"\.\.\\VENDOR", lambda m: os.path.join(machine.REPO, "vendor"), f, flags=re.I)


# ---------------------------------------------------------------------------
# preprocessing and compiling

# the file and line in these calls move with every step and are no behaviour
STRING = rb'"(?:[^"\\\n]|\\.)*"'
PLACES = [(re.compile(rb"(\bre3_assert\(\s*(?:" + STRING + rb"\s*)+,\s*)" + STRING + rb"\s*,\s*\d+"), rb'\1"",0'),
          (re.compile(rb"(\bre3_trace\(\s*)" + STRING + rb"\s*,\s*\d+"), rb'\1"",0'),
          # librw's RWHERE, handed to every allocation: "file: " "x.cpp" " line: " "12"
          (re.compile(rb'("file: "\s*' + STRING + rb'\s*" line: "\s*)"\d+"'), rb'\1"0"')]


def worker():
    """Two threads may compile the same text at the same time: each has files of its own."""
    return "%d_%d" % (os.getpid(), threading.get_ident())


def language(rel):
    return "/Tc" if rel.endswith(".c") else "/Tp"


def preprocess(cc, root, rel, source=None, played=False):
    """The preprocessed text of root/rel; `source` is another file to read in its place."""
    os.makedirs(os.path.join(WORK, "tmp"), exist_ok=True)
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    path = os.path.join(root, rel.replace("/", "\\"))
    tag = hashlib.sha1((source or path).encode()).hexdigest()[:16]
    out = os.path.join(WORK, "tmp", "%s_%s.i" % (tag, worker()))
    # quotes look in the file's own folder first
    beside = '/I"%s" ' % os.path.dirname(path) if source else ""
    cc.run('/P %s%s /Fi"%s" %s"%s"' % (beside, cc.options(rel, True) if played else cc.options(rel), out, language(rel), source or path), os.path.join(root, "build"))
    with open(out, "rb") as f:
        text = f.read()
    os.remove(out)
    text = re.sub(rb"(?m)^[ \t]+(?=#line \d)", b"", text)  # so it is written for an #include that is moved in
    return without_root(text, root)


def without_root(text, root):
    """__FILE__ of the two versions names two folders: no difference in the code."""
    path = os.path.abspath(root).replace("\\", "\\\\").lower().encode()
    marks = [m.start() for m in re.finditer(re.escape(path), text.lower())]
    for at in reversed(marks):  # not in a #line, which says where the text comes from
        if not text.startswith(b"#line", text.rfind(b"\n", 0, at) + 1):
            text = text[:at] + b"ROOT" + text[at + len(path):]
    return text


def neutral(text):
    """Without line numbers: they only matter to the debugger here."""
    text = re.sub(rb"(?m)^#line [^\n]*\n", b"", text)
    for pattern, new in PLACES:
        text = pattern.sub(new, text)
    return b"\n".join(l.rstrip() for l in text.split(b"\n") if l.strip()) + b"\n"


def compile_text(cc, rel, text, read=None, more="", played=False):
    """Canonical contents of the object file of a neutral text; `read`: contents() or pieces(),
    `more`: further compiler flags."""
    options = cc.options(rel, True) if played else cc.options(rel)
    key = hashlib.sha1(b"\0".join([rel.encode(), cc.version.encode(), (options + more).encode(), text])).hexdigest()
    base = os.path.join(WORK, "tmp", "%s_%s" % (key[:16], worker()))
    os.makedirs(os.path.dirname(base), exist_ok=True)
    with open(base + ".ii", "wb") as f:
        f.write(text)
    try:
        cc.run('/c %s%s /Fo"%s.obj" %s"%s.ii"' % (options, more, base, language(rel), base), WORK)
        with open(base + ".obj", "rb") as f:
            return (read or contents)(f.read())
    finally:
        for ext in (".ii", ".obj"):
            if os.path.exists(base + ext):
                os.remove(base + ext)


# ---------------------------------------------------------------------------
# object files

CODE = 0x20
COMDAT = 0x1000
WRITABLE = 0x80000000
EXTERNAL, STATIC = 2, 3
SCOPE = re.compile(r"@\?(\d|[A-P]+@)\?\?")
Symbol = collections.namedtuple("Symbol", "name value section kind aux")


def parse(b):
    """(sections [(name, flags, data, relocations)], {index: Symbol}) of a COFF object."""
    big = b[:4] == b"\0\0\xff\xff"
    if big:
        count, table, symbols = struct.unpack_from("<III", b, 44)
        at, size = 56, 20
    else:
        count, table, symbols, optional = struct.unpack_from("<2xH4xIIH", b, 0)
        at, size = 20 + optional, 18
    names = table + symbols * size

    def string(offset):
        return b[names + offset:b.index(b"\0", names + offset)].decode("latin-1")
    found, i = {}, 0
    while i < symbols:
        r = b[table + i * size:table + (i + 1) * size]
        name = string(struct.unpack_from("<I", r, 4)[0]) if r[:4] == b"\0\0\0\0" else r[:8].rstrip(b"\0").decode("latin-1")
        value, section = struct.unpack_from("<Ii" if big else "<Ih", r, 8)
        found[i] = Symbol(name, value, section, r[-2], b[table + (i + 1) * size:table + (i + 1 + r[-1]) * size])
        i += 1 + r[-1]
    # The compiler names a lambda by a number that changes with any declaration before it. Here
    # they are numbered in their order in the file. Every one keeps a name of its own, so a
    # lambda with other code, or one used in another's place, still shows.
    lambdas = {}
    for i in found:
        found[i] = found[i]._replace(name=re.sub(r"<lambda_[0-9a-f]{32}>", lambda m: lambdas.setdefault(
            m.group(0), "<lambda_%d>" % (len(lambdas) + 1)), found[i].name))
    # A static variable of a function carries the number of the block it is in, which changes with any
    # block before it. Here those of one name in one function are numbered in their order.
    scopes = collections.defaultdict(set)
    for i in found:
        m = SCOPE.search(found[i].name)
        if m:
            scopes[SCOPE.sub("", found[i].name, 1)].add(m.group(1))
    for i in found:
        m = SCOPE.search(found[i].name)
        if m:
            order = sorted(scopes[SCOPE.sub("", found[i].name, 1)], key=lambda x: (len(x), x) if x[-1] == "@" else (0, x))
            found[i] = found[i]._replace(name=SCOPE.sub(lambda m: "@?%d??" % (order.index(m.group(1)) + 1), found[i].name, 1))
    sections = []
    for k in range(count):
        h = b[at + 40 * k:at + 40 * k + 40]
        length, start, rel, _, n, _, flags = struct.unpack_from("<IIIIHHI", h, 16)
        name = h[:8].rstrip(b"\0").decode("latin-1")
        if name.startswith("/"):
            name = string(int(name[1:]))
        if flags & 0x01000000 and n == 0xffff:
            n = struct.unpack_from("<I", b, rel)[0] - 1
            rel += 10
        data = b[start:start + length] if start else length  # uninitialised data has a size only
        sections.append((name, flags, data, [struct.unpack_from("<IIH", b, rel + 10 * j) for j in range(n)]))
    return sections, found


def contents(b):
    """{key: value} of everything in an object file that can reach the game. Sections are
    named by what they hold and addresses by what they refer to, so the order and the
    compiler's own numbering do not matter."""
    sections, symbols = parse(b)
    big = b[:4] == b"\0\0\xff\xff"

    def plain(name):
        return re.sub(r"\bA0x[0-9a-f]{8}\b", "A0x", name)  # a file's anonymous namespace: made from its path
    comdat, parent, seen = {}, {}, set()
    for s in symbols.values():
        if s.section <= 0 or not sections[s.section - 1][1] & COMDAT:
            continue
        if s.section not in seen:  # the section's own symbol comes first, then the one it is chosen by
            seen.add(s.section)
            low, how, high = struct.unpack_from("<HBxH", s.aux, 12)
            if how == 5:
                parent[s.section] = low + (high << 16 if big else 0)
        elif s.section not in comdat:
            comdat[s.section] = plain(s.name)
    keys, used = {}, collections.Counter()

    def key(n):
        if n not in keys:
            name = sections[n - 1][0]
            k = (name, key(parent[n])) if n in parent else (name, comdat.get(n, ""))
            used[k] += 1
            keys[n] = k + (used[k],)
        return keys[n]
    for n in range(1, len(sections) + 1):
        key(n)

    def target(i):
        s = symbols[i]
        if s.section > 0 and s.kind != EXTERNAL:
            return keys[s.section], s.value
        return plain(s.name), s.kind if s.section > 0 else (s.section, s.value, s.kind)
    out = {}
    for n, (name, flags, data, relocations) in enumerate(sections, 1):
        if name.startswith(".debug") or name == ".chks64":  # .chks64: checksums of the others
            continue
        out[keys[n]] = (flags, data, tuple((a, t, target(i)) for a, i, t in relocations))
    for s in symbols.values():
        if s.kind == EXTERNAL and (s.section > 0 or s.value):
            out[("symbol", plain(s.name))] = (keys.get(s.section, s.section), s.value)
    return out


Piece = collections.namedtuple("Piece", "what value anywhere static")


def pieces(b):
    """{name: Piece} of an object file, to compare one file with the several it was split into.
    A function comes with its unwind data, a variable with its initial value. `what` is "code",
    "data" or "constant"; `anywhere`: the linker takes one of several copies (inline functions,
    strings), so any number is right; `static`: only its own file sees it. Everything is found by
    name: a move changes the offsets in .data, and may turn a static function into a global one."""
    sections, symbols = parse(b)
    big = b[:4] == b"\0\0\xff\xff"

    def plain(name):
        return re.sub(r"\bA0x[0-9a-f]{8}\b", "A0x", name)
    parent, choice, leader = {}, {}, {}
    for s in symbols.values():
        n = s.section
        if n <= 0 or not sections[n - 1][1] & COMDAT:
            continue
        if n not in choice:
            low, choice[n], high = struct.unpack_from("<HBxH", s.aux, 12)
            if choice[n] == 5:
                parent[n] = low + (high << 16 if big else 0)
        elif n not in leader:
            leader[n] = s
    plain_sections = collections.defaultdict(list)  # those that are not cut up by name yet
    for s in symbols.values():
        if s.section > 0 and not sections[s.section - 1][1] & COMDAT and s.kind in (EXTERNAL, STATIC) and not s.name.startswith("$") \
                and not (s.kind == STATIC and s.aux and s.name == sections[s.section - 1][0]):
            plain_sections[s.section].append(s)
    for symbols_here in plain_sections.values():
        symbols_here.sort(key=lambda s: s.value)

    def owner(n):
        while n in parent:
            n = parent[n]
        return n
    keys, used = {}, collections.Counter()

    def key(n):
        if n not in keys:
            k = (sections[n - 1][0],) + ((key(parent[n]),) if n in parent else (plain(leader[n].name),))
            used[k] += 1
            keys[n] = k + (used[k],)
        return keys[n]
    for n in choice:
        key(n)

    def holder(n, value):
        """(the symbol of a plain section that holds this place, the distance)"""
        found = [s for s in plain_sections[n] if s.value <= value]
        if not found:
            raise Refused("a place in %s has no name" % sections[n - 1][0])
        return found[-1], value - found[-1].value

    def target(i, n):
        s = symbols[i]
        if n in parent and s.section == owner(n) and sections[n - 1][0] in (".pdata", ".xdata"):  # unwind data: a static function by its name, another one by a label at its start
            return plain(leader[s.section].name), s.value
        if s.section > 0 and (s.name.startswith("$") or s.name == sections[s.section - 1][0]):
            if s.section in choice:
                return keys[s.section], s.value
            s, distance = holder(s.section, s.value)
            return plain(s.name), distance
        return plain(s.name), 0
    found = collections.defaultdict(dict)
    kind = {}
    for n, (name, flags, data, relocations) in enumerate(sections, 1):
        if name.startswith((".debug", ".drectve")) or name == ".chks64":
            continue
        moved = tuple((a, t, target(i, n)) for a, i, t in relocations)
        if n in choice:
            top = owner(n)
            s = leader[top]
            what = "code" if sections[top - 1][1] & CODE else "data" if sections[top - 1][1] & WRITABLE else "constant"
            if what != "code" and n == top:  # a variable: its value, wherever it is kept
                data, flags = b"" if isinstance(data, int) else data.rstrip(b"\0"), 0
                found[plain(s.name)][()] = (flags, data, moved)
            else:
                found[plain(s.name)][keys[n]] = (flags, data, moved)
            # a static variable of a function is marked "any" too, but it belongs to one file
            kind[plain(s.name)] = what, choice[top] != 1 and not (s.kind == STATIC and what == "data"), s.kind == STATIC
            continue
        size = data if isinstance(data, int) else len(data)
        here = plain_sections[n]
        if size and (not here or here[0].value):
            raise Refused("the beginning of %s has no name" % name)
        ends = [s.value for s in here[1:]] + [size]
        for s, end in zip(here, ends):
            value = b"" if isinstance(data, int) else data[s.value:end]
            value = value if flags & CODE else value.rstrip(b"\0")
            what = "code" if flags & CODE else "data" if flags & WRITABLE else "constant"
            found[plain(s.name)][()] = (0, value, tuple((a - s.value, t, to) for a, t, to in moved if s.value <= a < end))
            kind[plain(s.name)] = what, False, s.kind == STATIC
    return {n: Piece(kind[n][0], v, kind[n][1], kind[n][2]) for n, v in found.items()}


LAMBDA = re.compile(r"<lambda_\w+>")


def strings(value):
    """The strings anywhere in a value of pieces()."""
    if isinstance(value, str):
        yield value
    elif isinstance(value, dict):
        for k, v in value.items():
            yield from strings(k)
            yield from strings(v)
    elif isinstance(value, tuple):
        for v in value:
            yield from strings(v)


def with_names(value, new):
    """The value with every string s replaced by new(s)."""
    if isinstance(value, str):
        return new(value)
    if isinstance(value, dict):
        return {with_names(k, new): with_names(v, new) for k, v in value.items()}
    return tuple(with_names(v, new) for v in value) if isinstance(value, tuple) else value


def in_std(name):
    """Whether a compiled name is that of a function of the namespace std (not one that takes such a type)."""
    out = ctypes.create_string_buffer(65536)
    ctypes.windll.dbghelp.UnDecorateSymbolName(name.encode("latin-1"), out, len(out), 0x1000)  # UNDNAME_NAME_ONLY
    return out.value.startswith(b"std::")


def library_lambdas(found):
    """The pieces of an object, where a lambda of the standard library's own headers is named by its
    code and not by its number in the file: a file that was split off counts from one again. Only
    lambdas that nothing but functions of std:: mentions. One whose code is not there, or is the
    same as another one's, keeps its number, and so do all of the game's own lambdas."""
    users, own = collections.defaultdict(set), collections.defaultdict(list)
    for name, p in found.items():
        for l in set(LAMBDA.findall(name)):
            own[l].append(name)
        for s in itertools.chain([name], strings(p.value)):
            for l in LAMBDA.findall(s):
                users[l].add(name)

    def library(name, l):
        # the lambda's own operator() belongs to no namespace
        return found[name].what == "code" and (name.startswith("??R" + l + "@@") or in_std(name))
    codes = {}
    for l, who in users.items():
        if own[l] and all(library(n, l) for n in who) and any(n.startswith("??R" + l + "@@") for n in own[l]):
            hide = lambda s, l=l: LAMBDA.sub(lambda m: "<this>" if m.group(0) == l else "<other>", s)  # noqa: E731
            text = sorted((hide(n), repr(sorted(with_names(found[n].value, hide).items(), key=repr)), found[n].anywhere, found[n].static) for n in own[l])
            codes[l] = hashlib.sha1(repr(text).encode()).hexdigest()
    count = collections.Counter(codes.values())
    new = lambda s: LAMBDA.sub(lambda m: "<lambda_std_%s>" % codes[m.group(0)] if count[codes.get(m.group(0))] == 1 else m.group(0), s)  # noqa: E731
    return {new(n): p._replace(value=with_names(p.value, new)) for n, p in found.items()}


def split_differences(old, parts, names=(), constants=(), tables=()):
    """['CPed::Wait differs' ...]: what of the object `old` is not once and unchanged in
    `parts` ({file: pieces}). `names`: functions of the original text. `constants`: names of those
    that may be in several files, see splits.may_be_copied(). `tables`: those of header_tables()."""
    out = []
    old, parts = library_lambdas(old), {f: library_lambdas(p) for f, p in parts.items()}
    say = lambda name, what: out.append("%s %s" % (readable(("", name)), what))  # noqa: E731
    for name in sorted(set(old).union(*parts.values())):
        copies = {f: p[name] for f, p in parts.items() if name in p}
        a = old.get(name)
        if a is None:
            p = next(iter(copies.values()))
            # a function that every caller had inlined may get a body of its own. One that is
            # called where it was inlined shows in its caller
            if not p.anywhere and not (p.what == "code" and covmap.short_name(name) in names):
                say(name, "is new in " + ", ".join(sorted(copies)))
            continue
        if not copies:
            if not a.anywhere:
                say(name, "is gone")
            continue
        for f, p in sorted(copies.items()):
            if p.value != a.value or p.what != a.what:
                say(name, "differs in " + f)
        if len(copies) > 1 and name not in tables and not a.anywhere and not (a.what == "constant" or a.what == "code" and all(p.static for p in copies.values())) \
                and not (object_of(name, constants) and a.static and all(p.static for p in copies.values())):
            say(name, "is there %d times: %s" % (len(copies), ", ".join(sorted(copies))))
    return out


def readable(key):
    """The function or variable a key belongs to."""
    while isinstance(key, tuple):
        key = next((k for k in key[1:] if isinstance(k, tuple) or isinstance(k, str) and k), key[0])
    if not key.startswith("?"):
        return key
    m = re.search(r"<lambda_(\d+)>", key)
    if m:
        return "lambda no. %s of the file" % m.group(1)
    m = re.match(r"\?(\w+)@\?\w+\?(\?.*)", key)
    if m:  # a static variable of a function
        return "%s in %s" % (m.group(1), covmap.short_name(m.group(2)) or m.group(2))
    return covmap.short_name(key) or key


def without_members(found, members):
    """The contents of an object without the code of these new member functions. A static helper leaves no code of
    its own when it is filled in everywhere, a member function always does. That code is only there: who calls it
    differs, and shows."""
    names = tuple("?%s@%s@@" % (m.name, m.cls) for m in members)

    def own(k):
        return isinstance(k, tuple) and any(own(x) for x in k) or isinstance(k, str) and bool(names) and k.startswith(names)
    return {k: v for k, v in found.items() if not own(k)}


def differences(a, b):
    """['CPed::Wait differs', 'Helper is new' ...]"""
    out = []
    for k in sorted(set(a) | set(b), key=repr):
        if a.get(k) != b.get(k):
            what = "is new" if k not in a else "is gone" if k not in b else "differs"
            line = "%s %s" % (readable(k), what)
            if line not in out:
                out.append(line)
    return out


# ---------------------------------------------------------------------------
# what the comparison would not see

def visible(text, root):
    """{'src/x.cpp' in capitals: lines that have something left after preprocessing}"""
    top = os.path.normpath(root).upper() + "\\"
    out, name, line = collections.defaultdict(set), None, 0
    for l in text.split(b"\n"):
        m = re.match(rb'#line (\d+)(?: "(.*)")?', l)
        if m:
            line = int(m.group(1))
            if m.group(2):
                p = os.path.normpath(m.group(2).decode("mbcs").replace("\\\\", "\\")).upper()
                name = p[len(top):].replace("\\", "/") if p.startswith(top) else None
        else:
            if name and l.strip():
                out[name].add(line)
            line += 1
    return out


def unseen(text, lines):
    """[(line, text)] of the code that is not in `lines`: switched off, or a preprocessor line."""
    return [(n, re.sub(r"\s+", " ", l).strip()) for n, l in enumerate(cppscan.blank(text, True).split("\n"), 1)
            if l.strip() and n not in lines]


DECLARATION = re.compile(r"\s*[\w:<>*&,\s~()\[\].]+;\s*$")


def one_line_each(lines, inside=()):
    """[(line, text)] of these lines, with a declaration whose brackets go over several lines as one: Train.h,
    ReadAndInterpretTrackFile. `inside`: the lines to leave out. What is no plain declaration stays in its lines."""
    out, n = [], 1
    while n <= len(lines):
        last, whole = n, lines[n - 1]
        while n not in inside and re.match(r"\s*[\w~]", whole) and whole.count("(") > whole.count(")") and last < min(n + 12, len(lines)) and last + 1 not in inside:
            last += 1
            whole += " " + lines[last - 1]
        if last > n and whole.count("(") == whole.count(")") and DECLARATION.match(whole) and whole.count(";") == 1:
            out.append((n, whole))
            n = last + 1
            continue
        if n not in inside:
            out.append((n, lines[n - 1]))
        n += 1
    return out


def outside(text):
    """[(line, text)] of the code outside functions that is no plain declaration."""
    inside = {n for f in cppscan.functions(text) for n in range(f.start, f.end + 1)}
    return [(n, re.sub(r"\s+", " ", l).strip()) for n, l in one_line_each(cppscan.blank(text, True).split("\n"), inside)
            if l.strip() and not DECLARATION.match(l)]


def moved_unseen(before, after, lines):
    """The first (line, text) of switched-off code or of a directive that is in another function than
    before, or None. `lines`: what this build sees of both texts. The order in the file may be the
    same: a block that went into a helper right above its function."""
    def owned(text, seen):
        fs = cppscan.functions(text)
        return [(n, "%s in %s" % (t, next((f.name for f in fs if f.start <= n <= f.end), "no function"))) for n, t in unseen(text, seen)]
    odd = first_change(owned(before, lines[0]), owned(after, lines[1]))
    return odd and (odd[0], odd[1].rsplit(" in ", 1)[0])


def beside_switch(before, after):
    """The first (line, text) of an #if inside a function that changed, or None. The code that is switched
    on may have moved past it (A(); #ifdef X B(); #endif <-> #ifdef X B(); #endif A();): with X off that is
    the same code, and the lines behind the #if have not changed."""
    for old, new in ((before, after), (after, before)):
        rows = cppscan.blank(new, True).split("\n")
        for f in new_functions(old, new):
            for n in range(f.start, f.end + 1):
                if re.match(r"\s*#\s*(if|elif|else|endif)", rows[n - 1]):
                    return n, re.sub(r"\s+", " ", rows[n - 1]).strip()
    return None


def first_change(before, after):
    """The first (line, text) that is not in the same order in both lists, or None."""
    a, b = [t for _, t in before], [t for _, t in after]
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag != "equal":
            return before[i1] if i1 < i2 else after[j1]
    return None


def new_functions(before, after):
    """Functions of `after` that `before` does not have with the same text."""
    def flat(f):
        return f.name, re.sub(r"\s+", " ", cppscan.blank(f.text, True)).strip()
    old = {flat(f) for f in cppscan.functions(before)}
    return [f for f in cppscan.functions(after) if flat(f) not in old]


def with_trap(text, function):
    """The text with a trap instruction as the function's first statement."""
    lines, plain = text.split("\n"), cppscan.blank(text).split("\n")
    for n in range(function.start - 1, function.end):
        if plain[n].rstrip().endswith("{"):
            lines[n] += " __debugbreak();"
            return "\n".join(lines)
    raise Refused("%s: cannot find where it begins" % function.name)


# ---------------------------------------------------------------------------
# the check

def unpack(into, *what):
    """Writes a folder of a commit, whole or not at all, also if two sessions do it at once."""
    data = subprocess.run(["git", "archive", "--format=tar"] + list(what), cwd=machine.REPO, check=True, stdout=subprocess.PIPE).stdout
    new = "%s.tmp%s" % (into, worker())
    with tarfile.open(fileobj=io.BytesIO(data)) as t:
        t.extractall(new)
    put(new, into)


def put(new, into):
    for attempt in range(40):
        try:
            os.replace(new, into)
            return
        except OSError:
            if os.path.isdir(into):  # another session on this folder was faster
                remove(new)
                return
            if attempt == 39:
                remove(new)
                raise
            time.sleep(0.25)  # Windows, or a virus scanner, still holds a file that was just written


def remove(folder):
    """Deletes a source folder, and of a joined one only the joints: rmtree() would go through them."""
    if not re.match(JOINED, os.path.basename(folder)):
        shutil.rmtree(folder, ignore_errors=True)
        return
    gone = folder if ".tmp" in os.path.basename(folder) else "%s.tmp%s" % (folder, worker())
    try:
        if gone != folder:
            os.rename(folder, gone)  # at once: half of a folder would be taken for a whole one
        for d in glob.glob(os.path.join(gone, "src", "*")):
            (os.remove if os.path.isfile(d) else os.rmdir)(d)  # rmdir() removes a joint and fails on a folder with files
        os.rmdir(os.path.join(gone, "src"))
    except OSError:  # still open somewhere, or another session does the same
        return
    shutil.rmtree(gone, ignore_errors=True)  # no joints are left in it, only what the compiler was started in


JOINED = "joined_[0-9a-f]{16}"
KEPT = "(?:%s|(?:src|part)_[0-9a-f]{16})$" % JOINED


def snapshot(commit):
    """The src/ of a commit as a folder. A commit changes files in one or two of its folders, and writing
    all 880 files took more than a minute beside other work on a hard disk. So each folder of src/ is
    kept once for each content (its git tree), and a commit's src/ holds joints to them."""
    listed = guard.git("ls-tree", commit + ":src")
    if not listed:
        raise RuntimeError("no such commit: " + commit)
    tree = guard.git("rev-parse", commit + ":src").strip()
    if not machine.WINDOWS:
        root = os.path.join(WORK, "src_" + tree[:16])
        if not os.path.isdir(root):
            unpack(root, commit, "src")
            prune_once(40, 3600)  # also for a script that calls check() a thousand times
        os.utime(root)
        return root
    root = os.path.join(WORK, "joined_" + tree[:16])
    entries = [re.match(r"\d+ (\w+) (\w+)\t(.*)", l).groups() for l in listed.splitlines()]
    parts = [(os.path.join(WORK, "part_" + key[:16]), name) for kind, key, name in entries if kind == "tree"]
    for part, name in parts:
        if not os.path.isdir(part):
            unpack(part, "%s:src/%s" % (commit, name))
        os.utime(part)
    if not os.path.isdir(root):
        import _winapi
        new = "%s.tmp%s" % (root, worker())
        os.makedirs(os.path.join(new, "src"))
        for part, name in parts:
            _winapi.CreateJunction(os.path.abspath(part), os.path.join(os.path.abspath(new), "src", name))
        for name in (name for kind, _, name in entries if kind == "blob"):
            write(os.path.join(new, "src", name), guard.git("show", "%s:src/%s" % (commit, name)))
        put(new, root)
        prune_once(40, 3600)
    os.utime(root)
    return root


def age(folder):
    try:
        return os.path.getmtime(folder)
    except OSError:  # another thread has just deleted it
        return 0


def prune_once(keep, unused, often=3600):
    """prune(), by one process and at most once in so many seconds. Seven questions at a time deleted the same thousands of files of the day before,
    each before its first answer, and kept a slow disk busy for a quarter of an hour."""
    stamp = os.path.join(WORK, "pruned")
    if time.time() - age(stamp) < often:
        return
    with open(stamp, "w"):  # first the date, so that nobody else begins
        pass
    os.utime(stamp)
    prune(keep, unused)


def prune(keep=6, unused=3600):
    """Deletes this tool's oldest source folders, those that nothing has asked for in so many seconds, and
    then what no folder is joined to."""
    if os.path.isdir(WORK):
        dirs = [os.path.join(WORK, d) for d in os.listdir(WORK) if re.match(KEPT, d) and not d.startswith("part_")]
        for d in sorted(dirs, key=age, reverse=True)[keep:]:
            if max(0, time.time() - age(d)) < unused:  # a new folder can look newer than Python's clock
                continue
            remove(d)
        for d in (os.path.join(WORK, d) for d in os.listdir(WORK) if re.match("part_[0-9a-f]{16}$", d)):
            # its date is that of the last snapshot() that asked for it, of the newest folder joined to it
            if time.time() - age(d) > max(unused, 24 * 3600):
                remove(d)


def read(root, rel):
    path = os.path.join(root, rel)
    if not os.path.exists(path):
        return None
    with open(path, "rb") as f:
        return f.read().decode("utf-8", "surrogateescape").replace("\r\n", "\n")


def write(path, text):
    with open(path, "wb") as f:
        f.write(text.encode("utf-8", "surrogateescape"))


START = "$initializer$"  # in the name of a pointer to code that sets up a global before main
# what such code may use of the C++ runtime
RUNTIME = re.compile(r"atexit$|__ImageBase$|__Cxx|__GS|__security_|__std_terminate$|_purecall$|_fltused$|mem(set|cpy|move)$|"
                     r"\?\?_7type_info@")


def reached(graph, roots):
    """The names that code and data refer to from here, step by step."""
    seen, todo = set(), list(roots)
    while todo:
        n = todo.pop()
        if n not in seen:
            seen.add(n)
            todo += graph.get(n, ())
    return seen


def refers(piece):
    return {t[0] for _, _, relocations in piece.value.values() for _, _, t in relocations if isinstance(t[0], str)}


ARRAY_SETUP = re.compile(r"\?\?_[HL]@")  # calls the constructor it is given for every element


def runs(name, piece, code):
    """What is used when this code runs: the functions it calls and the variables it names. An
    address it only stores (a callback in a menu, a virtual table, a destructor for the end of the
    program) is not used yet. `code`: names of functions. A start-up call through a stored
    address would escape this."""
    if piece.what != "code":
        return refers(piece) if START in name else set()
    names = refers(piece)
    if any(ARRAY_SETUP.match(n) for n in names):
        return names
    called = {t[0] for _, data, relocations in piece.value.values() if isinstance(data, bytes)
              for at, _, t in relocations if isinstance(t[0], str) and at and data[at - 1] in (0xe8, 0xe9)}
    return {n for n in names if n in called or n not in code}


def object_of(name, constants):
    """The constant (one of these names) that a piece holds or sets up, or None."""
    m = re.match(r"(?:\?|\?\?__E\??)(\w+)@@", name.replace(START, "")) or re.match(r"(\w+)$", name)
    return m.group(1) if m and m.group(1) in constants else None


def early_objects(part, constants=()):
    """({initializer: the global it sets up}, problems) of the pieces of one file. Files are set
    up in an order that the linker chooses, so moving one is safe only if it uses nothing else.
    `constants`: names of constants that may be in several files. One may use another, as the
    file itself keeps their order."""
    graph = {n: refers(p) for n, p in part.items()}
    objects, problems = {}, []
    for start in sorted(n for n in part if START in n):
        name = readable(("", start.replace(START, "")))
        seen = reached(graph, [start]) - {start}
        outside = sorted(n for n in seen if n not in part and not RUNTIME.match(n))
        changed = sorted(n for n in seen if n in part and part[n].what == "data")
        own = object_of(start, constants)
        if own and not outside and changed and all(object_of(n, constants) and part[n].static for n in changed):
            objects[start] = next(n for n in changed if object_of(n, constants) == own)
        elif outside or len(changed) != 1:
            problems.append("%s is set up before main with the help of %s" % (name, ", ".join((outside or changed or ["nothing known"])[:3])))
        else:
            objects[start] = changed[0]
    return objects, problems


def node(f, name, part):
    """What the merged graph calls a name that file `f` uses. A name of the file itself (`static`, or a
    `const` that is not `extern`) is another thing than the same name in another file."""
    return f + "\0" + name if name in part and part[name].static else name


def early_use(whole, objects, also=()):
    """Which of these globals other start-up code of the game (its merged graph) can reach. `also`:
    more start-up code that does not count as other code."""
    others = reached(whole, [n for n in whole if START in n and n not in objects and n not in also])
    return sorted(set(objects.values()) & others)


def merged(parts):
    """The graph of all files, {file: pieces}: what runs or is read when this code runs."""
    whole = collections.defaultdict(set)
    shared = {n for p in parts.values() for n, piece in p.items() if piece.what == "code" and not piece.static}
    for f, p in parts.items():
        code = {n for n in shared if n not in p} | {n for n, piece in p.items() if piece.what == "code"}
        for n, piece in p.items():
            whole[node(f, n, p)] |= {node(f, m, p) for m in runs(n, piece, code)}
    return whole


def whole_graph(cc, pool, root, units, mine=()):
    """`mine`: files of OTHER that take part with their own options; elsewhere they are as empty as in the game."""
    def one(f):
        played = {"played": True} if cc.home(f) and f not in mine else {}
        return compile_text(cc, f, neutral(preprocess(cc, root, f, **played)), pieces, " /Od", **played)
    return merged(dict(zip(units, pool.map(one, units))))


COPIED = "small helpers in several files, the same code and no data of their own, "


def settings_of(homes):
    """In words, the options of these files of OTHER."""
    return ", ".join(sorted({" ".join(OTHER[h][1]) + (" instead of %s" % " ".join(OTHER[h][0]) if OTHER[h][0] else "") for h in homes if h}))


def with_other_options(cc, old, new, files):
    """The conditions for files of OTHER: each compiles with its options before the step, and to nothing in the
    played build after it. Returns a note for the summary."""
    mine = [f for f in files if cc.home(f)]
    for f in mine:
        if os.path.exists(os.path.join(old, f)):
            try:
                compile_text(cc, f, neutral(preprocess(cc, old, f)))
            except RuntimeError as e:
                raise Refused("%s does not compile with %s before the step: %s" % (f, settings_of([cc.home(f)]), str(e)[-300:]))
        left = compile_text(cc, f, neutral(preprocess(cc, new, f, played=True)), pieces, played=True)
        left = {n for n in left if not n.startswith(MADE)}
        if left:
            raise Refused("%s is no longer empty in the played build, where nothing compares it: %s"
                          % (f, ", ".join(readable(("", n)) for n in sorted(left)[:4])))
    return "; %s compiled with %s" % (", ".join(mine), settings_of(map(cc.home, mine))) if mine else ""


def wrongly_opened(before, parts, opened, called=()):
    """What speaks against the variables and functions that lost `static` in a split, or None. `opened`, `called`: those that its header declares."""
    built = sorted({object_of(n, opened) for p in parts.values() for n in p if START in n} - {None})
    if built:
        return "%s is set up by code before main: it cannot lose `static`" % ", ".join(built)
    gone = lambda code: {n for n, p in before.items() if p.static and (p.what == "code") == code for q in parts.values() if n in q and not q[n].static}  # noqa: E731
    lost = sorted({readable(("", n)) for n in gone(False)} - set(opened)) + sorted({covmap.short_name(n) or n for n in gone(True) if not LAMBDA.search(n)} - set(called))
    return "%s lost `static`, and the split's header does not declare it" % ", ".join(lost[:5]) if lost else None


def only_read(text, name):
    """Does this text use the table `name` only as `Call(name[i], ...)`, never with a cast or an address? The type of
    the parameter then decides whether it can be written, and the compiler knows that. The index may have brackets
    of its own, `name[table[1] % 3]`, but it sets nothing."""
    code = cppscan.blank(text)
    for m in re.finditer(r"\b%s\b" % re.escape(name), code):
        index = re.match(r"\s*\[((?:[^][]|\[[^][]*\])*)\]\s*[,)]", code[m.end():])
        if not index or re.search(r"\+\+|--|(?<![=!<>])=(?!=)|<<=|>>=", index.group(1)):
            return False
        if not re.search(r"(?:\b(?!return\b|if\b|while\b|sizeof\b|switch\b)[A-Za-z_]\w*\s*\(|,)\s*$", code[:m.start()]):
            return False
    return True


def header_tables(before, parts, units, texts, changed=()):
    """The keys of tables like `static char names[][25] = {...};` in a header. Every file that includes it has a copy
    already, so one more changes nothing, if nobody writes to them: with `const` in front of the table each part has
    to compile to the same code. `units`: {file: (its preprocessed text, a function that compiles one)}, `texts`:
    {file: its own text}, `changed`: the texts of the headers that the step changes."""
    out = []
    for key, p in before.items():
        having = [f for f in parts if key in parts[f]]
        name = readable(("", key))
        if len(having) < 2 or p.what != "data" or not p.static or not re.match(r"\w+$", name):
            continue
        head = re.compile((r"\bstatic\s+(?=(?:%s)\s+%s\s*\[)" % (_plain(), re.escape(name))).encode())
        if any(re.search(r"\b%s\b" % re.escape(name), t) for t in changed) or not all(only_read(texts[f], name) for f in having):
            continue
        same = True
        for f in having:
            text, compiled = units[f]
            if len(head.findall(text)) != 1:
                same = False
                break
            try:
                fixed = compiled(head.sub(b"static const ", text))
            except (Refused, RuntimeError):  # it does not compile: somebody may write to the table
                same = False
                break
            other = [k for k in fixed if readable(("", k)) == name]
            strip = lambda v, k: repr(v).replace(k, "the table")  # noqa: E731
            code = lambda o, k: {n: strip(q.value, k) for n, q in o.items() if q.what == "code"}  # noqa: E731
            if len(other) != 1 or code(fixed, other[0]) != code(parts[f], key):
                same = False
                break
        if same:
            out.append(key)
    return out


def _plain():
    import splits
    return splits.PLAIN


def check_split(cc, old, new, files, texts, base, tip):
    """The check of a split (Recipe S): one .cpp file against itself and the new ones.
    Compiled without optimisation: only then does the code of a function depend on nothing but
    its own text and the types, macros and declarations it sees. The optimiser puts functions of
    the same file into each other and knows which registers they leave alone, so moving them
    changes the optimised code of others, without changing what it does. The exception is the
    order of several random calls in one expression, which order.py compares as optimised."""
    import order
    import splits
    shared = [f for f in files if texts[f][0] is None and f.endswith(".h")]  # one new header at most
    added = [f for f in files if texts[f][0] is None and f not in shared]
    originals = [f for f in files if f.endswith((".cpp", ".c")) and f not in added]
    if len(originals) != 1 or not added or not all(cc.compiles(f) for f in added + originals):
        raise Refused("%s is new: only a split of one compiled file into itself and new ones can be compared" % (added + shared)[0])
    original, together = originals[0], originals + added
    cc.learn(together, tip, original)
    other = with_other_options(cc, old, new, together)
    problem = splits.split_problem(original, texts[original][0], texts[original][1], {f: texts[f][1] for f in added + shared}, tip)
    if problem:
        raise Refused(problem)
    opened, called = list(splits.SHARED), list(splits.CALLED)  # variables and functions that were static
    headers = [f for f in files if f not in together + shared]
    rest = check(cc, headers, base, tip, skip=together) if headers else ""
    with concurrent.futures.ThreadPoolExecutor(machine.JOBS) as pool:
        job = lambda root, f: compile_text(cc, f, neutral(preprocess(cc, root, f)), pieces, " /Od")  # noqa: E731
        before = pool.submit(job, old, original)
        parts = dict(zip(together, pool.map(lambda f: job(new, f), together)))
        before = before.result()
        moved, problems, own = {}, [], set()
        fixed = splits.copied_constants(texts[original][0], [texts[f][1] for f in together])[0]
        for f in together:
            # what stays in the original is set up as before; of the constants with a copy, both count.
            # Others that stay may read these: pure_move() has seen that they come later in the file
            kept = splits.kept_constants(texts[f][0], texts[f][1], fixed) if f == original else []
            objects, wrong = early_objects(parts[f], fixed + kept)
            own |= {node(f, s, parts[f]) for s in objects if f != original or object_of(s, fixed + kept)}
            if f == original:
                objects, wrong = {s: o for s, o in objects.items() if object_of(s, fixed)}, []
            moved.update({node(f, s, parts[f]): node(f, o, parts[f]) for s, o in objects.items()})
            problems += wrong
        if moved and not problems:
            names = guard.git("ls-files", "src") if tip is None else guard.git("ls-tree", "-r", "--name-only", tip, "src")
            units = sorted(set(f for f in names.split() if cc.compiles(f) and os.path.exists(os.path.join(new, f))) | set(together))
            problems = ["%s is used before main by other files" % n for n in sorted({readable(("", n.split("\0")[-1])) for n in early_use(whole_graph(cc, pool, new, units, together), moved, own)})]
    if problems:
        raise Refused("the split would change when globals are set up: " + "; ".join(problems[:4]))
    why = wrongly_opened(before, parts, opened, called)
    if why:
        raise Refused(why)
    units = {f: (neutral(preprocess(cc, new, f)), lambda t, f=f: compile_text(cc, f, t, pieces, " /Od")) for f in together} \
        if any(p.static and p.what == "data" and sum(n in q for q in parts.values()) > 1 for n, p in before.items()) else {}
    tables = header_tables(before, parts, units, {f: texts[f][1] for f in together}, [t or "" for f in headers + shared for t in texts[f]]) if units else []
    diff = split_differences(before, parts, splits.names(texts[original][0]), fixed, tables)
    if diff:
        raise Refused("not the same code after the split of %s: %s%s" % (
            original, "; ".join(diff[:6]), " and %d more" % (len(diff) - 6) if len(diff) > 6 else ""))
    drawn = order.check(cc, old, new, original, texts[original][0], together, base)
    count = collections.Counter(p.what for p in before.values() if not p.anywhere)
    note = "; %d globals with a constructor moved, which nothing else uses before main" % len(moved) if moved else ""
    if opened:
        note += "; %d variables that were static are shared: %s" % (len(opened), ", ".join(opened))
    if called:
        note += "; %d functions that were static are called from another file: %s" % (len(called), ", ".join(called))
    if fixed:
        note += "; %d of them are constants that more than one file has: %s" % (len(fixed), ", ".join(fixed))
    if tables:
        note += "; both have their own copy of %s from a header, which nobody writes to" % ", ".join(sorted(readable(("", t)) for t in tables))
    copied = [readable(("", n)) for n, p in before.items() if p.static and p.what == "code" and sum(n in q for q in parts.values()) > 1]
    if copied:  # pure_move() allows it for a helper that keeps no data
        note += "; %s%d: %s" % (COPIED, len(copied), ", ".join(sorted(copied)))
    return "%d functions and %d variables of %s are once and unchanged in %d files%s%s" % (
        count["code"], count["data"] + count["constant"], original, len(together), "; headers: " + rest if rest else "", drawn + note + other)


def readers_of(headers, names, texts):
    """The files among `names` that could include one of these headers, themselves or through another file: judged by the last part of
    the path and whatever the #if lines say, so rather one too many. `texts`: {file: text} of all files. One that includes a macro counts as one that does"""
    last = lambda path: re.split(r"[/\\\\]", path)[-1].lower()
    asks = {}  # {last part of the path: those of the files that it includes}; files with one name are taken together
    for f, text in texts.items():
        found = asks.setdefault(last(f), set())
        for rest in re.findall(r"(?m)^[ \t]*#[ \t]*(?:include|import)\b[ \t]*(.*)", text.replace("\\\n", " ")):
            m = re.match(r"[\"<]([^\">]+)[\">]", rest)
            found.add(last(m.group(1)) if m else None)
    reach = {last(h) for h in headers} | {None}
    while True:
        more = {n for n, found in asks.items() if n not in reach and found & reach}
        if not more:
            return [f for f in names if last(f) in reach]
        reach |= more


def check(cc, files, base="HEAD", tip=None, skip=(), seen_as=None):
    """Raises Refused if the change of these files is not proven identical. Returns a summary.
    `skip`: files of a split, which check_split() compares. `seen_as`: (file, text) -> the text without
    never-compiled lines that Recipe N may delete (dead.py); the files themselves are compiled as they are."""
    import members
    old = snapshot(base)
    new = snapshot(tip) if tip else machine.REPO
    try:
        inside = members.of(files, base, tip)
    except members.Refused as e:
        raise Refused(str(e))
    files = [f for f in files if f not in {m.header for m in inside}]  # its one new line changes nothing elsewhere
    texts = {f: (read(old, f), read(new, f)) for f in files}
    cc.learn(files, tip)
    if any(a is None and b is not None for a, b in texts.values()) and all(b is not None for _, b in texts.values()):
        return check_split(cc, old, new, files, texts, base, tip)
    if seen_as and all(None not in t for t in texts.values()):
        texts = {f: (seen_as(f, a), seen_as(f, b)) for f, (a, b) in texts.items()}
    for f, (a, b) in texts.items():
        if a is None or b is None:
            raise Refused("%s is new or deleted: only changes inside existing files can be compared" % f)
        import enums
        import movedmacros
        import wrapped
        try:
            plain = enums.hoisted(a, wrapped.without(a, b), enums.reader(cc, old, f)) if f.endswith((".cpp", ".c")) else b
        except (enums.Refused, wrapped.Refused) as e:
            raise Refused("%s, %s" % (f, e))
        odd = first_change(outside(a), outside(movedmacros.put_back(a, plain)))
        if odd:
            raise Refused("%s:%d is outside functions and no plain declaration: %s" % ((f,) + odd))
    import unset
    if unset.has_rule(tip):
        for f in files:
            for why in unset.handed_over(cc, old, new, f):
                raise Refused(why)
    headers = [f for f in files if f.endswith(".h")]
    units = [f for f in files if cc.compiles(f)]
    idle = [f for f in files if f not in units and f not in headers]
    if idle:
        raise Refused("not compiled in this build: " + ", ".join(idle))
    other = with_other_options(cc, old, new, units)
    if headers:
        names = (guard.git("ls-files", "src") if tip is None else guard.git("ls-tree", "-r", "--name-only", tip, "src"))
        every = {side: {f: read(root, f) or "" for f in names.split() if f.endswith((".cpp", ".c", ".h", ".inc", ".hpp"))} for side, root in enumerate((old, new))}
        near = set(readers_of(headers, names.split(), every[0])) | set(readers_of(headers, names.split(), every[1]))
        units = [f for f in names.split() if cc.compiles(f) and f not in skip and f in near]
    with concurrent.futures.ThreadPoolExecutor(machine.JOBS) as pool:
        raw = {side: dict(zip(units, pool.map(lambda f, r=root: preprocess(cc, r, f), units)))
               for side, root in enumerate((old, new))}
        seen = [collections.defaultdict(set), collections.defaultdict(set)]
        for side, root in enumerate((old, new)):
            for text in raw[side].values():
                for name, lines in visible(text, root).items():
                    seen[side][name] |= lines
        moved = {}  # the same lines in the same order, but in another function, or in one that changed around them
        dark = {}  # what this build cannot see, and other settings of the switches have to
        for f, (a, b) in texts.items():
            odd = first_change(unseen(a, seen[0][f.upper()]), unseen(b, seen[1][f.upper()]))
            if odd:
                dark[f] = "%s:%d is a preprocessor line or switched off in this build, so the comparison cannot see " \
                          "the change: %s" % ((f,) + odd)
                if headers:
                    raise Refused(dark[f])
            else:
                odd = moved_unseen(a, b, (seen[0][f.upper()], seen[1][f.upper()]))
                if odd:
                    moved[f] = "%s:%d is behind an #if and in another function now: %s" % ((f,) + odd)
                else:
                    odd = beside_switch(a, b)
                    if odd:
                        moved[f] = "%s:%d is in a function that changed, and the code of this build may have moved past it: %s" % ((f,) + odd)
        flat = [{f: neutral(t) for f, t in raw[side].items()} for side in (0, 1)]
        todo = [f for f in units if flat[0][f] != flat[1][f]]
        jobs = [(f, pool.submit(compile_text, cc, f, flat[0][f]), pool.submit(compile_text, cc, f, flat[1][f])) for f in todo]
        objects = {}
        for f, a, b in jobs:
            a, objects[f] = a.result(), b.result()
            diff = differences(a, without_members(objects[f], inside))
            if diff:
                raise Refused("not the same code in %s: %s" % (f, "; ".join(diff[:4]) + (" and %d more" % (len(diff) - 4) if len(diff) > 4 else "")))
        def elsewhere(f, fn):
            """Is all that changed in this function switched off here? Then settings.py leaves the trace."""
            if f in moved and f in units and f not in todo:
                return True  # this build gets the very same text
            return f in dark and f in units and (f not in todo or not any(fn.start <= n <= fn.end for n in seen[1][f.upper()]))
        probes = [(f, fn) for f, pair in texts.items() for fn in new_functions(*pair) if not elsewhere(f, fn)]
        list(pool.map(lambda p: probe(cc, new, p[0], texts[p[0]][1], p[1], objects), probes))
    more = ""
    if dark or moved:
        import settings
        import wrapped
        for f, why in list(dark.items()) + list(moved.items()):
            lines = seen[0][f.upper()], seen[1][f.upper()]
            reason, found = settings.check(cc, old, new, f, texts[f], lines, f in moved or wrapped.only_these(texts[f], lines), same_code=not headers, tip=tip)
            if reason:
                raise Refused("%s. Other settings do not prove it either: %s" % (why, reason))
            more += "; %s: %s" % (f, found)
    return "%d of %d files differ after preprocessing, %d functions probed%s" % (len(todo), len(units), len(probes), more + other)


def probe(cc, root, f, text, function, objects):
    if f not in objects:
        raise Refused("%s: %s is in a header or not compiled alone, so it cannot be checked that the build contains it"
                      % (f, function.name))
    path = os.path.join(WORK, "tmp", "probe_%s_%s_%d_%s" % (worker(), hashlib.sha1(f.encode()).hexdigest()[:8],
                                                            function.start, os.path.basename(f)))
    write(path, with_trap(text, function))
    try:
        trapped = compile_text(cc, f, neutral(preprocess(cc, root, f, path)))
    finally:
        os.remove(path)
    if trapped == objects[f]:
        raise Refused("%s: %s leaves nothing in the object file, so the comparison says nothing about it" % (f, function.name))


# ---------------------------------------------------------------------------
# the record

def trailer(cc, split=False, files=()):
    other = settings_of(map(other_home, files))
    return "%s%s (MSVC %s, flags %s%s)" % (TRAILER, " without optimisation" if split else "", cc.version, cc.hash, ", with " + other if other else "")


def log(cc, commit, recipe, function, files, reason=""):
    """Adds a row, also for a refusal: those are results too. Returns the file."""
    rel = LOG % machine.LANE
    path = os.path.join(machine.REPO, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    fresh = not os.path.exists(path)
    with open(path, "a", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        if fresh:
            w.writerow(FIELDS)
        w.writerow([datetime.date.today(), commit, recipe, function, " ".join(files), "refused" if reason else "identical",
                    cc.version, cc.hash, reason])
    return rel


def message(commit):
    return guard.git("log", "-1", "--format=%B", commit) or ""


def field(name, text):
    m = re.search(r"^%s: (.*)$" % name, text, re.M)
    return m.group(1).strip() if m else ""


def rests_on_it(commit):
    return TRAILER in message(commit)


AT_ONCE = max(1, machine.JOBS // 3)  # commits; most of the time of one is spent in one compiler


def check_commits(cc, commits):
    """[(commit, reason)] of the commits that are not identical."""
    import dead

    def one(c):
        files = guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split()
        try:
            seen_as = dead.reader(dead.check(files, c + "^", c)) if dead.is_one(message(c)) else None
            check(cc, files, c + "^", c, seen_as=seen_as)
            return files, ""
        except (Refused, dead.Refused) as e:
            return files, str(e)
        finally:
            prune(4 * AT_ONCE, 3600)  # comparing a split takes longer than many other steps
    bad = []
    with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
        found = pool.map(one, commits)
        for c in commits:
            text, (files, reason) = message(c), next(found)
            if reason:
                bad.append((c, reason))
            log(cc, c[:10], field("Recipe", text), re.sub(r"^.*?: (simplify )?", "", text.split("\n")[0]), files, reason)
            print("%-9s %s %s%s" % ("NOT SAME" if reason else "identical", c[:10], text.split("\n")[0], reason and "\n          " + reason))
            sys.stdout.flush()
    prune()
    return bad


def commits_of(spec):
    out = guard.git("rev-list", "--reverse", "--no-merges", spec, "--", "src") if ".." in spec else None
    if out is None:
        raise RuntimeError("not a range of commits: " + spec)
    return out.split()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("range", nargs="*", metavar="range BASE..TIP")
    p.add_argument("--all", action="store_true", help="with range: also the commits that rest on a replay")
    p.add_argument("--base", default="HEAD")
    a = p.parse_args()
    if a.range and (a.range[0] != "range" or len(a.range) != 2):
        p.error("range BASE..TIP, or nothing for the working tree")
    if not machine.WINDOWS:
        print("this needs the campaign's Windows compiler: a Windows computer checks these commits later")
        return 2
    try:
        cc = Compiler()
        print("MSVC %s, flags %s" % (cc.version, cc.hash))
        if a.range:
            commits = [c for c in commits_of(a.range[1]) if a.all or rests_on_it(c)]
            bad = check_commits(cc, commits)
            print("%d commits checked, %d not identical" % (len(commits), len(bad)))
            if bad:
                print("revert these, the newest first:\n" + "\n".join("  git revert --no-edit " + c for c, _ in reversed(bad)))
            return 1 if bad else 0
        files = guard.changed_files(a.base)
        if not files:
            print("nothing changed under src/")
            return 2
        print("identical: " + check(cc, files, a.base))
        prune()
        return 0
    except Refused as e:
        print("NOT PROVEN IDENTICAL: %s" % e)
        return 1
    except RuntimeError as e:
        print("ERROR: %s" % e)
        return 2


if __name__ == "__main__":
    sys.exit(main())
