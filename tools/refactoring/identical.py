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

  - it touches a line that an #if switches off in this build, or a preprocessor line,
  - a changed function leaves no trace in the object file: a trap instruction put into it
    changes nothing. That also finds a helper that is only called from dead code,
  - it changes something outside functions that is not a plain declaration.

It still cannot see a changed statement in a branch that the compiler drops inside a living
function (`if(false)`). The proof holds for this compiler and this build only.

Exit code 0 = identical, 1 = not, 2 = setup error.
"""

import argparse
import collections
import concurrent.futures
import csv
import datetime
import difflib
import hashlib
import io
import os
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import covmap  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

WORK = os.path.join(machine.REPO, "build", "identical")
LOG = "docs/refactoring/identical-log/%s.csv"
FIELDS = ["date", "commit", "recipe", "function", "files", "result", "compiler", "flags", "reason"]
TRAILER = "Evidence: identical code"
PENDING = TRAILER + ", pending"


class Refused(Exception):
    """The change is not proven identical; the text says why."""


# ---------------------------------------------------------------------------
# the compiler and flags of the last build

class Compiler:
    """Read from the build's own records, so that it cannot differ from the build."""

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

    def run(self, args, cwd):
        p = subprocess.run('"%s" /nologo %s' % (self.exe, args), cwd=cwd, env=self.env, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT)
        if p.returncode:
            raise RuntimeError("the compiler failed: " + p.stdout.decode("mbcs", "replace")[-600:])

    def compiles(self, rel):
        """Is it a source file of the build? One that is newer than the last build counts too,
        for example after a split, if all .cpp files have the same flags."""
        return rel.upper() in self.flags or bool(self.usual) and rel.endswith(".cpp")

    def options(self, rel):
        f = self.flags.get(rel.upper(), self.usual)
        f = re.sub(r'/F[od]"[^"]*"', "", f)
        f = re.sub(r"(^|\s)/(c|Zi|ZI|Z7|TP|TC|nologo)(?=\s|$)", " ", f)
        return re.sub(r"\.\.\\VENDOR", lambda m: os.path.join(machine.REPO, "vendor"), f, flags=re.I)


# ---------------------------------------------------------------------------
# preprocessing and compiling

# the file and line in these calls move with every step and are no behaviour
STRING = rb'"(?:[^"\\\n]|\\.)*"'
PLACES = [(re.compile(rb"(\bre3_assert\(\s*(?:" + STRING + rb"\s*)+,\s*)" + STRING + rb"\s*,\s*\d+"), rb'\1"",0'),
          (re.compile(rb"(\bre3_trace\(\s*)" + STRING + rb"\s*,\s*\d+"), rb'\1"",0')]


def language(rel):
    return "/Tc" if rel.endswith(".c") else "/Tp"


def preprocess(cc, root, rel, source=None):
    """The preprocessed text of root/rel; `source` is another file to read in its place."""
    os.makedirs(os.path.join(WORK, "tmp"), exist_ok=True)
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    path = os.path.join(root, rel.replace("/", "\\"))
    tag = hashlib.sha1((source or path).encode()).hexdigest()[:16]
    out = os.path.join(WORK, "tmp", "%s_%d.i" % (tag, os.getpid()))
    # quotes look in the file's own folder first
    beside = '/I"%s" ' % os.path.dirname(path) if source else ""
    cc.run('/P %s%s /Fi"%s" %s"%s"' % (beside, cc.options(rel), out, language(rel), source or path), os.path.join(root, "build"))
    with open(out, "rb") as f:
        text = f.read()
    os.remove(out)
    return text


def neutral(text):
    """Without line numbers: they only matter to the debugger here."""
    text = re.sub(rb"(?m)^#line [^\n]*\n", b"", text)
    for pattern, new in PLACES:
        text = pattern.sub(new, text)
    return b"\n".join(l.rstrip() for l in text.split(b"\n") if l.strip()) + b"\n"


def compile_text(cc, rel, text):
    """Canonical contents of the object file of a neutral text."""
    key = hashlib.sha1(b"\0".join([rel.encode(), cc.version.encode(), cc.options(rel).encode(), text])).hexdigest()
    base = os.path.join(WORK, "tmp", "%s_%d" % (key[:16], os.getpid()))
    os.makedirs(os.path.dirname(base), exist_ok=True)
    with open(base + ".ii", "wb") as f:
        f.write(text)
    try:
        cc.run('/c %s /Fo"%s.obj" %s"%s.ii"' % (cc.options(rel), base, language(rel), base), WORK)
        with open(base + ".obj", "rb") as f:
            return contents(f.read())
    finally:
        for ext in (".ii", ".obj"):
            if os.path.exists(base + ext):
                os.remove(base + ext)


# ---------------------------------------------------------------------------
# object files

CODE = 0x20
COMDAT = 0x1000
EXTERNAL, STATIC = 2, 3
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


def readable(key):
    """The function or variable a key belongs to."""
    while isinstance(key, tuple):
        key = next((k for k in key[1:] if isinstance(k, tuple) or isinstance(k, str) and k), key[0])
    return covmap.short_name(key) if key.startswith("?") else key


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


def outside(text):
    """[(line, text)] of the code outside functions that is no plain declaration."""
    inside = {n for f in cppscan.functions(text) for n in range(f.start, f.end + 1)}
    return [(n, re.sub(r"\s+", " ", l).strip()) for n, l in enumerate(cppscan.blank(text, True).split("\n"), 1)
            if l.strip() and n not in inside and not re.match(r"\s*[\w:<>*&,\s~()\[\].]+;\s*$", l)]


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

def snapshot(commit):
    """The src/ of a commit as a folder."""
    tree = guard.git("rev-parse", commit + ":src")
    if not tree:
        raise RuntimeError("no such commit: " + commit)
    root = os.path.join(WORK, "src_" + tree.strip()[:16])
    if not os.path.isdir(root):
        data = subprocess.run(["git", "archive", "--format=tar", commit, "src"], cwd=machine.REPO, check=True,
                              stdout=subprocess.PIPE).stdout
        new = "%s.tmp%d" % (root, os.getpid())
        with tarfile.open(fileobj=io.BytesIO(data)) as t:
            t.extractall(new)
        for attempt in range(40):
            try:
                os.replace(new, root)
                break
            except OSError:
                if os.path.isdir(root):  # another session on this folder was faster
                    shutil.rmtree(new, ignore_errors=True)
                    break
                if attempt == 39:
                    shutil.rmtree(new, ignore_errors=True)
                    raise
                time.sleep(0.25)  # Windows, or a virus scanner, still holds a file that was just written
    os.utime(root)
    return root


def prune(keep=6):
    """Deletes this tool's oldest source folders."""
    if os.path.isdir(WORK):
        dirs = [os.path.join(WORK, d) for d in os.listdir(WORK) if re.match(r"src_[0-9a-f]{16}$", d)]
        for d in sorted(dirs, key=os.path.getmtime, reverse=True)[keep:]:
            shutil.rmtree(d, ignore_errors=True)


def read(root, rel):
    path = os.path.join(root, rel)
    if not os.path.exists(path):
        return None
    with open(path, "rb") as f:
        return f.read().decode("utf-8", "surrogateescape").replace("\r\n", "\n")


def write(path, text):
    with open(path, "wb") as f:
        f.write(text.encode("utf-8", "surrogateescape"))


def check(cc, files, base="HEAD", tip=None):
    """Raises Refused if the change of these files is not proven identical. Returns a summary."""
    old = snapshot(base)
    new = snapshot(tip) if tip else machine.REPO
    texts = {f: (read(old, f), read(new, f)) for f in files}
    for f, (a, b) in texts.items():
        if a is None or b is None:
            raise Refused("%s is new or deleted: only changes inside existing files can be compared" % f)
        odd = first_change(outside(a), outside(b))
        if odd:
            raise Refused("%s:%d is outside functions and no plain declaration: %s" % ((f,) + odd))
    headers = [f for f in files if f.endswith(".h")]
    units = [f for f in files if cc.compiles(f)]
    idle = [f for f in files if f not in units and f not in headers]
    if idle:
        raise Refused("not compiled in this build: " + ", ".join(idle))
    if headers:
        names = (guard.git("ls-files", "src") if tip is None else guard.git("ls-tree", "-r", "--name-only", tip, "src"))
        units = [f for f in names.split() if cc.compiles(f)]
    with concurrent.futures.ThreadPoolExecutor(machine.JOBS) as pool:
        raw = {side: dict(zip(units, pool.map(lambda f, r=root: preprocess(cc, r, f), units)))
               for side, root in enumerate((old, new))}
        seen = [collections.defaultdict(set), collections.defaultdict(set)]
        for side, root in enumerate((old, new)):
            for text in raw[side].values():
                for name, lines in visible(text, root).items():
                    seen[side][name] |= lines
        for f, (a, b) in texts.items():
            odd = first_change(unseen(a, seen[0][f.upper()]), unseen(b, seen[1][f.upper()]))
            if odd:
                raise Refused("%s:%d is a preprocessor line or switched off in this build, so the comparison cannot see "
                              "the change: %s" % ((f,) + odd))
        flat = [{f: neutral(t) for f, t in raw[side].items()} for side in (0, 1)]
        todo = [f for f in units if flat[0][f] != flat[1][f]]
        jobs = [(f, pool.submit(compile_text, cc, f, flat[0][f]), pool.submit(compile_text, cc, f, flat[1][f])) for f in todo]
        objects = {}
        for f, a, b in jobs:
            a, objects[f] = a.result(), b.result()
            diff = differences(a, objects[f])
            if diff:
                raise Refused("not the same code in %s: %s" % (f, "; ".join(diff[:4]) + (" and %d more" % (len(diff) - 4) if len(diff) > 4 else "")))
        probes = [(f, fn) for f, pair in texts.items() for fn in new_functions(*pair)]
        list(pool.map(lambda p: probe(cc, new, p[0], texts[p[0]][1], p[1], objects), probes))
    return "%d of %d files differ after preprocessing, %d functions probed" % (len(todo), len(units), len(probes))


def probe(cc, root, f, text, function, objects):
    if f not in objects:
        raise Refused("%s: %s is in a header or not compiled alone, so it cannot be checked that the build contains it"
                      % (f, function.name))
    path = os.path.join(WORK, "tmp", "probe_%d_%s_%d_%s" % (os.getpid(), hashlib.sha1(f.encode()).hexdigest()[:8],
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

def trailer(cc):
    return "%s (MSVC %s, flags %s)" % (TRAILER, cc.version, cc.hash)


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


def check_commits(cc, commits):
    """[(commit, reason)] of the commits that are not identical."""
    bad = []
    for c in commits:
        text = message(c)
        files = guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split()
        try:
            check(cc, files, c + "^", c)
            reason = ""
        except Refused as e:
            reason = str(e)
            bad.append((c, reason))
        prune()
        log(cc, c[:10], field("Recipe", text), re.sub(r"^.*?: (simplify )?", "", text.split("\n")[0]), files, reason)
        print("%-9s %s %s%s" % ("NOT SAME" if reason else "identical", c[:10], text.split("\n")[0], reason and "\n          " + reason))
        sys.stdout.flush()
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
