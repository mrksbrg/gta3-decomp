#!/usr/bin/env python
"""Does every changed file still compile where it did, with each #if switch the other way?

    python tools/refactoring/everyswitch.py                          # HEAD against the unmodified game
    python tools/refactoring/everyswitch.py origin/campaign/mac-04
    python tools/refactoring/everyswitch.py HEAD --base origin/master

A few minutes, before a pull request. The normal build, the replays and identical.py see one setting
only: code that moved out of an #if into a helper without that #if is right there and breaks the
other setting. switches.py tries five sets of switches; this tries each switch by itself, and the
other values of GTA_VERSION, on the changed files that mention it or were split off one that did.

  BROKEN     the file (or the one it was split off) compiled with this setting before: repair it
  TO READ    it did not compile before either, but there are other errors now: a person compares

Not seen: two switches changed together, and code that compiles but does something else. It needs
the compiler of this copy's last build (Windows) and changes nothing outside build/everyswitch.

Exit code 0 = nothing broken, 1 = something is, 2 = setup error.
"""

import argparse
import atexit
import collections
import itertools
import concurrent.futures
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import settings  # noqa: E402
import splits  # noqa: E402
import switches  # noqa: E402

WORK = os.path.join(machine.cache("everyswitch"), str(os.getpid()))  # step.py, narrowed.py and this may run side by side
atexit.register(shutil.rmtree, WORK, ignore_errors=True)
CONFIG = "src/core/config.h"
VERSION = r"(?m)^#[ \t]*define[ \t]+GTA_VERSION[ \t]+(\w+)[^\n]*$"
OUTSIDE = re.compile(r"__[A-Z]\w*_INCLUDED__$")  # __DINPUT_INCLUDED__: dinput.h sets it. Set by us, the compiler would skip that header and know none of its types
LOW_PRIORITY = 0x4000 if machine.WINDOWS else 0  # games may be playing


def mentioned(text):
    """All names in the #if conditions of a text."""
    out = set()
    for m in re.finditer(r"(?m)^[ \t]*#[ \t]*(ifdef|ifndef|if|elif)\b(.*)", cppscan.blank(text, True)):
        both = settings.names(m.group(2) if m.group(1) in ("if", "elif") else "defined(%s)" % m.group(2).strip())
        out |= both[0] | both[1]
    return {n for n in out if re.match(r"[A-Za-z_]\w*$", n)}


def hooked(config, names, versions):
    """config.h that obeys /D OFF_<switch>, /D ON_<switch> and /D VERSION_<version>, and is as before without."""
    for n in names:
        config = re.sub(r"(?m)^([ \t]*#[ \t]*define[ \t]+%s\b[^\n]*)$" % n, "#ifndef OFF_%s\n\\1\n#endif" % n, config)
    m = re.search(VERSION, config)
    if not m or switches.END not in config:
        raise RuntimeError("config.h is not as expected")
    choice = "".join("#%s defined(VERSION_%s)\n#define GTA_VERSION %s\n" % ("elif" if i else "if", v, v) for i, v in enumerate(versions))
    if versions:
        config = config[:m.start()] + choice + "#else\n" + m.group(0) + "\n#endif" + config[m.end():]
        # `#if defined(X) && GTA_VERSION < V` with an #error: this version goes without X, or no file would be read any further
        config = re.sub(r"(?m)^([ \t]*#[ \t]*if[ \t]+defined\((\w+)\)[ \t]*&&[ \t]*GTA_VERSION[ \t]*<[^\n]*\n)[ \t]*#[ \t]*error\b[^\n]*", r"\1#undef \2", config)
    on = "".join("#if defined(ON_%s) && !defined(%s)\n#define %s\n#endif\n" % (n, n, n) for n in names)
    off = "".join("#ifdef OFF_%s\n#undef %s\n#endif\n" % (n, n) for n in names)  # those of the command line
    config = config.replace(switches.END, switches.END + "\n" + on, 1)
    return "#ifdef ON_MASTER\n#define MASTER\n#endif\n" + off + config


class Folder:
    """A folder with a src/ whose config.h is hooked."""

    def __init__(self, path):
        self.dir = path

    def errors(self, cc, rel, flag):
        """[(line, error)] of a compilation without output."""
        # a switch from the command line is off from the first line on: a file may stand inside it as a whole
        options = cc.options(rel)
        for one in flag.split(" /D"):  # together() names several
            options = re.sub(r"\s/D\s*%s(?=\s|$)" % re.escape(one[4:]), "", options) if one.startswith("OFF_") else options
        p = subprocess.run('"%s" /nologo /Zs %s /D%s /Tp"%s"' % (cc.exe, options, flag, os.path.join(self.dir, rel)),
                           cwd=os.path.join(self.dir, "build"), env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           creationflags=LOW_PRIORITY)
        text = p.stdout.decode("mbcs", "replace")
        found = [(int(n), e.strip()) for n, e in re.findall(r"[\w.]+\((\d+)(?:,\d+)?\) ?: (?:fatal )?error (C\d+: [^\r\n]*)", text)]
        return found or ([(0, text.strip()[-200:])] if p.returncode else [])


class Tree(Folder):
    """The src/ of a commit, unpacked."""

    def __init__(self, commit):
        self.dir = os.path.join(WORK, switches.git("rev-parse", commit).decode().strip()[:16])
        if not os.path.isdir(self.dir):
            with tarfile.open(fileobj=io.BytesIO(switches.git("archive", commit, "src"))) as t:
                t.extractall(self.dir + ".new", **({"filter": "data"} if hasattr(tarfile, "data_filter") else {}))
            os.makedirs(os.path.join(self.dir + ".new", "build"))
            os.replace(self.dir + ".new", self.dir)
        self.text = {}
        for folder, _, files in os.walk(os.path.join(self.dir, "src")):
            for f in files:
                if f.endswith((".cpp", ".h")):
                    path = os.path.join(folder, f)
                    with open(path, encoding="latin-1") as h:
                        self.text[os.path.relpath(path, self.dir).replace("\\", "/")] = h.read()
        self.names = {f: mentioned(t) for f, t in self.text.items()}

    def hook(self, names, versions):
        with open(os.path.join(self.dir, CONFIG), "w", encoding="latin-1") as f:
            f.write(hooked(self.text[CONFIG], names, versions))


def defined(cc, tree, names, flag=None):
    """Which of these are defined after common.h."""
    path = os.path.join(tree.dir, "src", "everyswitch.cpp")
    if not os.path.exists(path):
        with open(path, "w") as f:
            f.write('#include "common.h"\n' + "".join("#ifdef %s\nIS_ON_%s\n#endif\n" % (n, n) for n in names))
    p = subprocess.run('"%s" /nologo /E %s %s /Tp"%s"' % (cc.exe, cc.options("src/core/Pad.cpp"), "/D" + flag if flag else "", path),
                       cwd=os.path.join(tree.dir, "build"), env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, creationflags=LOW_PRIORITY)
    if p.returncode and not flag:
        raise RuntimeError("config.h does not compile as it is: " + p.stderr.decode("mbcs", "replace").strip()[-300:])
    return set(re.findall(r"(?m)^IS_ON_(\w+)", p.stdout.decode("latin-1")))


def flags(cc, tree, names, versions, now=None):
    """({flag: switch}, [switches that nothing here can change])"""
    on, out = defined(cc, tree, names), {}
    fixed = [n for n in names if OUTSIDE.match(n) and n not in on]
    names = [n for n in names if n not in fixed]
    turned = [("OFF_" if n in on else "ON_") + n for n in names]
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        found = list(pool.map(lambda flag: defined(cc, tree, names, flag), turned))
    for n, flag, there in zip(names, turned, found):
        if (n in there) != (n in on):
            out[flag] = n
        else:
            fixed.append(n)
    now = now or re.search(VERSION, tree.text[CONFIG]).group(1)
    out.update(("VERSION_" + v, "GTA_VERSION") for v in versions if v != now)
    return out, fixed


def new_errors(now, before):
    """The errors, without their lines, that the older version does not have."""
    known = {e for _, e in before}
    return [(n, e) for n, e in now if e not in known]


DRIVER = "src/extras/harness.cpp"


def parent(rel, there, rows):
    """The file to compare a new one with: the closest one it was split off from that the older version has, or else the first.
    The files of the test driver stand in no list of splits: all of them were harness.cpp once."""
    if machine.HARNESS.match(rel) and rel not in there and DRIVER in there:
        return DRIVER
    return splits.nearest(rel, there, rows=rows) or splits.root(rel, rows=rows)


def left_behind(folder, hours=24):
    """Removes what runs that were stopped left in this folder: everything that nobody touched for a day."""
    for name in os.listdir(folder) if os.path.isdir(folder) else []:
        path = os.path.join(folder, name)
        if time.time() - os.path.getmtime(path) > hours * 3600:
            shutil.rmtree(path, ignore_errors=True)


def check(tip, start, jobs, say=print):
    """[(flag, file, compiled before?, [(line, error)])]"""
    t0 = time.time()
    cc = identical.Compiler()
    cc.learn([], tip)
    cc.learn([], start)
    shutil.rmtree(WORK, ignore_errors=True)
    left_behind(os.path.dirname(WORK))
    base, new = Tree(start), Tree(tip)
    rows = splits.load(tip)
    source = {f: parent(f, base.text, rows) for f in new.text}
    files = [f for f in new.text if f.endswith(".cpp") and cc.compiles(f) and new.text[f] != base.text.get(f)]
    from_ = {f: f if f in base.text else source[f] for f in files}
    names = sorted(set().union(*[n for t in (base, new) for f, n in t.names.items() if f.endswith(".cpp")]) - {"GTA_VERSION"})
    names = [n for n in names if not n.startswith("GTA3_")]
    versions = [v for v, _ in settings.VERSIONS.findall(base.text[CONFIG])]
    for t in (base, new):
        t.hook(names, versions)
    choice, fixed = flags(cc, base, names, versions)
    if fixed:
        say("not decided by config.h: " + ", ".join(fixed))
    todo = [(flag, f) for flag, n in sorted(choice.items()) for f in files if n in new.names[f] | base.names.get(from_[f], set())]
    say("%d settings, %d changed files, %d compilations" % (len(choice), len(files), len(todo)))
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        now = dict(zip(todo, pool.map(lambda j: new.errors(cc, j[1], j[0]), todo)))
        old = sorted({(flag, from_[f]) for (flag, f), e in now.items() if e and from_[f] in base.text})
        before = dict(zip(old, pool.map(lambda j: base.errors(cc, j[1], j[0]), old)))
    out = []
    for (flag, f), found in now.items():
        was = before.get((flag, from_[f]), [])
        fresh = new_errors(found, was)
        if fresh:
            out.append((flag, f, not was, fresh))
    say("%.0fs" % (time.time() - t0))
    return out, new


def includers(root, files, most=2):
    """The .cpp files outside `files` that include a changed header of ours directly, if they are few. A header that only a left-out file
    includes is compiled nowhere else: 2026-12-30, a function in FrontendTriggers.h was used above its declaration."""
    names = {os.path.basename(f): f for f in files if f.endswith(".h") and f.startswith("src/")}
    found = {f: set() for f in names.values()}
    for folder, _, inside in os.walk(os.path.join(root, "src")) if names else ():
        for name in inside:
            rel = os.path.relpath(os.path.join(folder, name), root).replace("\\", "/")
            if name.endswith(".cpp") and rel not in files:
                for h in set(re.findall(r'(?m)^[ \t]*#[ \t]*include[ \t]*"(?:[^"\n]*/)?([^"/\n]+)"', identical.read(root, rel))) & set(names):
                    found[names[h]].add(rel)
    return sorted({f for some in found.values() if len(some) <= most for f in some})


def together(before, after, choice):
    """[flags of two or more switches turned over at once]: every combination of those that a new struct has inside it. Its fields, the values
    between the braces and the uses each stand under an #if of their own, and one switch at a time doesn't show whether they fit together."""
    import taken
    if not after or not after.strip():
        return []
    names = {n for cs in taken.with_settings({"a": (before or "", after)}).values() for c in cs for n in re.findall(r"[A-Za-z_]\w*", c)}
    mine = sorted(flag for flag, n in choice.items() if n in names and not flag.startswith("VERSION_"))
    if len(mine) > 5:
        raise identical.Refused("a new struct with %d switches inside: too many combinations to compile" % len(mine))
    return [" /D".join(some) for k in range(2, len(mine) + 1) for some in itertools.combinations(mine, k)]


def of_step(files, base="HEAD", tip=None, jobs=8):
    """([(flag, file, compiled before?, [(line, error)])], number of settings, [switches it could not turn over]) of one step: each changed .cpp file with each
    switch that stands in it turned over, before and after, and so the one or two that include a changed header. `tip`: a commit, or None for the files as they are now."""
    import putback
    tip = tip or putback.of_working_tree(files)
    cc = identical.Compiler()
    cc.learn([], tip)
    cc.learn([], base)
    old, new = identical.snapshot(base), identical.snapshot(tip)
    if CONFIG in files:
        raise identical.Refused("config.h changed: everyswitch.py has to look at the whole branch")
    units = [f for f in files if f.endswith(".cpp") and os.path.exists(os.path.join(new, f))] + includers(new, files)
    there = [f for f in units if os.path.exists(os.path.join(old, f))]
    out, count, left, config = [], 0, set(), identical.read(old, CONFIG)
    version, versions = re.search(VERSION, config).group(1), [v for v, _ in settings.VERSIONS.findall(config)]
    for rel in units:
        was = rel if rel in there else there[0] if len(there) == 1 else None  # the file that a new one was split off
        names = mentioned(identical.read(new, rel)) | (mentioned(identical.read(old, was)) if was else set())
        some = versions if "GTA_VERSION" in names else []
        names = sorted(n for n in names if n != "GTA_VERSION" and not n.startswith("GTA3_"))
        if not names and not some:
            continue
        made = []
        try:
            for k, (root, f) in enumerate(((old, was), (new, rel))):
                if f:
                    made.append(Folder(settings.copy_of(root, "step_%d" % k, f, hooked(config, names, some))))
                    os.makedirs(os.path.join(made[-1].dir, "build"), exist_ok=True)
            choice, fixed = flags(cc, made[-1], names, some, version)
            left |= set(fixed)
            for flag in together(identical.read(old, was) if was else "", identical.read(new, rel), choice):
                choice[flag] = flag
            with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
                now = dict(zip(choice, pool.map(lambda flag: made[-1].errors(cc, rel, flag), choice)))
                bad = [flag for flag in choice if now[flag]]
                before = dict(zip(bad, pool.map(lambda flag: made[0].errors(cc, was, flag), bad))) if was else {}
            count += len(choice)
            out += [(flag, rel, not before.get(flag), fresh) for flag in bad for fresh in [new_errors(now[flag], before.get(flag, []))] if fresh]
        finally:
            for m in made:
                shutil.rmtree(m.dir, ignore_errors=True)
    return out, count, sorted(left)


def describe(flag):
    if " /D" in flag:
        return ", ".join(map(describe, flag.split(" /D")))
    kind, _, name = flag.partition("_")
    return "GTA_VERSION " + name if kind == "VERSION" else "%s %s" % (name, kind.lower())


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("tip", nargs="?", default="HEAD")
    p.add_argument("--base", default=switches.START, help="default: the last commit before the campaign")
    p.add_argument("--jobs", type=int, default=max(1, machine.JOBS // 2))
    a = p.parse_args()
    machine.need_space()
    found, tree = check(a.tip, a.base, a.jobs)
    for flag, f, compiled, errors in sorted(found, key=lambda r: (not r[2], r[1], r[0])):
        functions = cppscan.functions(tree.text[f])
        places = collections.OrderedDict()
        for n, e in errors:
            places.setdefault(next((x.name for x in functions if x.start <= n <= x.end), "outside functions"), "%s:%d %s" % (f, n, e))
        print("%s with %s: %s" % ("BROKEN " if compiled else "TO READ", describe(flag), f))
        for name, text in list(places.items())[:6]:
            print("    %s, %s" % (name, text))
    broken = sum(r[2] for r in found)
    print("%d broken, %d to read" % (broken, len(found) - broken))
    shutil.rmtree(WORK, ignore_errors=True)
    return 1 if broken else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except RuntimeError as e:
        print("everyswitch.py: %s" % e, file=sys.stderr)
        sys.exit(2)
