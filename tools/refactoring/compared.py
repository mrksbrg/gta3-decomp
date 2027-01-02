"""compared.py PROGRAM COMMIT [--texts] [--faults N]   Recipe DD, Compared by a Program: a change that no text check can follow, proven by a
program that compares the old and the new functions. On since 2 January 2027.

The program is docs/refactoring/compare/<name of the .cpp file>.cpp, and it is on the branch before the step. It builds by itself. It has the
old functions in `namespace Old` and the new ones in `namespace New`, gives both the same inputs, compares everything that they do in order, and
returns 0 only if nothing differs. Its last line says `same: N ...`.

What is asked here:
1. every function that the step changes, adds or takes away stands in the program, word for word, in the right namespace. Only the head of a
   function may be adapted (`CPhysical::ApplyCollision` may lose its class); then its body has to be word for word, but for `self` where
   it says `this`. A new line outside the functions, as of a struct, stands in namespace New as well. A function that can't be in the program
   is named in a line `// not compared: NAME, why`, and somebody reads it;
2. what an #if decides about these functions is named in a line `// settings: FIX_BUGS, GTA_PS2`: the program is built and run for each way to
   choose them;
3. the program finds no difference with the compiler of the played game;
4. it notices planted faults: small changes in the new functions, spread over all of them. One that it misses needs a line
   `// missed: <as printed>, why` in the program, and most of them have to be found all the same."""
import argparse
import collections
import concurrent.futures
import contextlib
import ctypes
import os
import random
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

RECIPE = "DD"
LEAVE = {"AudioLogicScriptPlaces.cpp": "its answer changes without FIX_BUGS",  # not under this rule, by the owner's decision
         **dict.fromkeys(("VehiclePhysics.cpp", "CamMotion.cpp", "EventList.cpp", "PedTypeLoad.cpp", "debugmenu.cpp"), "its draft is another idea, which is still with the owner")}
ON = True  # rules R, S and T, the owner's decision of 2 January 2027
FOLDER = "docs/refactoring/compare/"
FAULTS, AT_A_TIME, SECONDS = 40, 5, 60
MEMORY = 1 << 30  # bytes that one run of a program may use
ENOUGH = 0.85  # of the planted faults that build; the others have to be read one by one
CHANGES = [("<=", "<"), (">=", ">"), (" < ", " <= "), (" > ", " >= "), (" + ", " - "), (" - ", " + "), ("++", "--"), ("&&", "||"), ("||", "&&"), ("true", "false"), ("false", "true"),
           ("==", "!="), ("!=", "=="), (".x", ".y"), (".y", ".x"), ("+=", "-="), ("-=", "+="), ("*", "+"), ("!", ""), ("break;", ";"), ("return;", ";")]
SETTINGS = re.compile(r"(?m)^// settings: (\w+(?:, \w+)*)$")
FIXED = re.compile(r"(?m)^// not compared under: (\w+), \S.{8,}$")  # somebody has to read what the functions do there
MISSED = re.compile(r"(?m)^// missed: (.*)$")
ASIDE = re.compile(r"(?m)^// not compared: ([\w:~]+), (\S.*)$")


def words(text):
    return re.sub(r"\s+", " ", re.sub(r"\s*([^\w\s])\s*", r"\1", cppscan.blank(text, True))).strip()


def one_branch(clean):
    """The text with the #else parts blank, so that its brackets go in pairs"""
    out, stack = [], []
    for l in clean.split("\n"):
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|else|elif|endif)\b", l)
        if m and m.group(1).startswith("if"):
            stack.append(False)
        elif m and m.group(1) in ("else", "elif") and stack:
            stack[-1] = True
        elif m and stack:
            stack.pop()
        out.append(" " * len(l) if m or any(stack) else l)
    return "\n".join(out)


def namespace(text, name):
    """[(first, behind the last) character of what stands in this namespace], for each place where it is opened"""
    clean, out = one_branch(cppscan.blank(text)), []
    for m in re.finditer(r"\bnamespace\s+%s\s*\{" % name, clean):
        depth = 0
        for i in range(m.end() - 1, len(clean)):
            depth += (clean[i] == "{") - (clean[i] == "}")
            if not depth:
                out.append((m.end(), i))
                break
        else:
            return []
    return out


def body(text):
    return text[text.index("{"):] if "{" in text else text


def missing(program, both):
    """[what the program does not hold of the step]; `both`: {file: (before, after)}"""
    places = [namespace(program, n) for n in ("Old", "New")]
    if not all(places):
        return ["the program needs a namespace Old and a namespace New"]
    held = [" ; ".join(words(program[a:b]) for a, b in k) for k in places]
    aside, out = {m.group(1) for m in ASIDE.finditer(program)}, []
    count = 0
    for f, pair in sorted(both.items()):
        fs = [cppscan.functions((t or "").replace("\r\n", "\n")) for t in pair]
        texts = [collections.Counter(words(x.text) for x in k) for k in fs]
        for side, name in ((0, "Old"), (1, "New")):
            for x in fs[side]:
                w = words(x.text)
                if texts[side][w] <= texts[1 - side][w] or x.name in aside:
                    continue
                count += 1
                inner = words(body(x.text))
                if not any(t in held[side] for t in (w, inner, re.sub(r"\bthis\b", "self", inner))):
                    out.append("%s: %s is not in namespace %s word for word" % (f, x.name, name))
    return out or ([] if count else ["the program compares none of the functions that the step changes"])


def outside(program, both):
    """[a new line outside the functions that namespace New does not have]"""
    place, out = namespace(program, "New"), []
    held = words(program[:place[0][0]]) + " ; " + " ; ".join(words(program[a:b]) for a, b in place) if place else ""
    for f, pair in sorted(both.items()):
        rest = []
        for t in pair:
            lines = (t or "").replace("\r\n", "\n").split("\n")
            clean = cppscan.blank("\n".join(lines), True).split("\n")
            for x in cppscan.functions("\n".join(lines)):
                for n in range(x.start - 1, x.start - 1 + x.text.count("\n") + 1):
                    if n < len(clean):
                        clean[n] = ""
            rest.append(collections.Counter(" ".join(l.split()) for l in clean))
        for l in rest[1] - rest[0]:
            if not re.search(r"\w", l) or l.startswith("#") or re.match(r"(?:extern |static )?[\w:<>*& ]+\([^{}]*\);$|(?:static |extern |inline )*[\w:<>*& ]+$", l):
                continue  # an #include, the declaration of a function, or the line of its type, which stands above its head
            if words(l) not in held:
                out.append("%s: `%s` is new and not in the program" % (f, l))
    return out


def unnamed_settings(program, both):
    """[what an #if decides about the changed functions, and the program doesn't name]"""
    import everybranch
    named = set(", ".join(SETTINGS.findall(program)).split(", ")) | set(FIXED.findall(program))
    need = set()
    for f, pair in both.items():
        if f.endswith((".cpp", ".c")):
            need |= everybranch.conditions([(t or "").replace("\r\n", "\n") for t in pair])
    return ["an #if decides with `%s`, and the program does not name it in `// settings: `" % n for n in sorted(need) if not set(re.findall(r"\w+", n)) & (named - {"", "defined"})]


def texts_problems(program, both):
    return missing(program, both) + outside(program, both) + unnamed_settings(program, both)


def faults(program, number, seed=1):
    """[(what, line, text of the program)]: changes in the functions of namespace New, taken in turns from all of them"""
    clean, by = cppscan.blank(program), collections.defaultdict(list)
    for a, x in ((a, x) for a, b in namespace(program, "New") for x in cppscan.functions(program[a:b].lstrip("\n"))):
        at = program.find(x.text, a)
        if at < 0:
            continue
        for old, new in CHANGES:
            for m in re.finditer(re.escape(old), clean[at + x.text.index("{"):at + len(x.text)]):
                if old.strip() == "*" and re.search(r"\w \*\w+\s*(?:=(?!=)|[;,)])", program[at + x.text.index("{") + max(0, m.start() - 1):][:80].split("\n")[0][:40]):
                    continue  # `CPed *ped =` declares a pointer
                by[x.name].append((at + x.text.index("{") + m.start(), old, new))
    dice = random.Random(seed)
    for v in by.values():
        dice.shuffle(v)
    out = []
    while len(out) < number and any(by.values()):
        for name in sorted(by):
            if by[name] and len(out) < number:
                p, old, new = by[name].pop()
                line = program[program.rfind("\n", 0, p) + 1:program.find("\n", p)].strip()
                out.append(("%s: `%s` for `%s`" % (name, new, old), line, program[:p] + new + program[p + len(old):]))
    return out


def tools(tree=None):
    """The compiler of the played game, and what it needs to make a program that runs"""
    import identical
    cl = identical.Compiler(tree) if tree else identical.Compiler()
    home, kit = cl.exe.lower().index("\\bin\\hostx64"), cl.env["INCLUDE"].split(";")[1]
    libs = re.sub(r"(?i)\\include\\([\d.]+)\\ucrt$", r"\\lib\\\1", kit)
    return cl.exe, dict(cl.env, LIB=";".join([os.path.join(cl.exe[:home], "lib", "x64"), os.path.join(libs, "ucrt", "x64"), os.path.join(libs, "um", "x64")]))


def ways(program):
    """Each way to choose the settings that the program names, all of them off first"""
    import itertools
    names = [n for n in ", ".join(SETTINGS.findall(program)).split(", ") if n]
    return [tuple(n for n, on in zip(names, x) if on) for x in itertools.product((False, True), repeat=len(names))]


def limited(command, cwd, timeout, memory=MEMORY):
    """Runs a program that may not use more than `memory` bytes. A planted fault can make its log grow without end: several of them
    at once once took all the memory, and the computer stood still for an hour. A program over the limit gets no more and ends."""
    job = None
    if os.name == "nt":
        import ctypes
        k = ctypes.WinDLL("kernel32", use_last_error=True)
        k.CreateJobObjectW.restype = ctypes.c_void_p
        job = ctypes.c_void_p(k.CreateJobObjectW(None, None))
        # JOBOBJECT_EXTENDED_LIMIT_INFORMATION of a 64-bit Windows: 144 bytes, the flags at 16, the limit of a process at 112
        info = ctypes.create_string_buffer(144)
        ctypes.c_uint32.from_buffer(info, 16).value = 0x100 | 0x2000  # the memory of a process; all of them end with the job
        ctypes.c_uint64.from_buffer(info, 112).value = memory
        if not job or not k.SetInformationJobObject(job, 9, info, 144):
            raise OSError("no memory limit for a comparing program: Windows error %d" % ctypes.get_last_error())
    try:
        p = subprocess.Popen(command, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        try:
            if job and not k.AssignProcessToJobObject(job, ctypes.c_void_p(int(p._handle))) and p.poll() is None:
                raise OSError("no memory limit for a comparing program: Windows error %d" % ctypes.get_last_error())
            out, _ = p.communicate(timeout=timeout)
        except BaseException:
            p.kill()
            p.communicate()
            raise
        return subprocess.CompletedProcess(command, p.returncode, out)
    finally:
        if job:
            k.CloseHandle(job)


@contextlib.contextmanager
def folder():
    """A folder for one program. Windows may hold an .exe for a moment after its end: what can't go yet goes with the folder of this
    process (machine.use_temp), and the answer of the program stands."""
    d = tempfile.mkdtemp(prefix="compared_")
    try:
        yield d
    finally:
        machine.remove_tree(d)


def run(cl, env, text, settings=(), speed="/O2"):
    """"same: ...", "differs: its last line", "hangs", "crashes: code", or "no build: why" """
    with folder() as d:
        with open(os.path.join(d, "p.cpp"), "w", encoding="latin-1", newline="") as f:
            f.write(text)
        p = subprocess.run([cl, "/nologo", speed, "/EHsc", "/std:c++14"] + ["/D" + n for n in settings] + ["p.cpp", "/Fep.exe"], cwd=d, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if p.returncode:
            return "no build: " + "; ".join(re.findall(r"error C\d+: .*", p.stdout.decode("latin-1")))[:300]
        for again in (True, True, False):  # now and then a program does not start at all here, so a crash is asked again
            try:
                r = limited([os.path.join(d, "p.exe")], d, SECONDS)
            except subprocess.TimeoutExpired:
                return "hangs"
            if r.returncode in (0, 1) or not again:
                break
        last = (r.stdout.decode("latin-1").strip().split("\n") or [""])[-1].strip()
        if r.returncode not in (0, 1):
            return "crashes: 0x%08x" % (r.returncode & 0xffffffff)
        return last if not r.returncode and last.startswith("same: ") else "differs: " + last[:150]


def judged(results):
    """[what is wrong], [the missed ones]; `results`: [(what, line, what came out)]"""
    built = [r for r in results if not r[2].startswith(("no build", PARTLY))]
    missed = [r for r in built if r[2].startswith("same: ")]
    bad = []
    if len(built) < 10:
        bad.append("only %d planted faults build" % len(built))
    elif len(built) - len(missed) < ENOUGH * len(built):
        bad.append("the program finds only %d of %d planted faults" % (len(built) - len(missed), len(built)))
    return bad, missed + [r for r in results if r[2].startswith(PARTLY)]


PARTLY = "partly: "


def is_shown(said):
    return not said.startswith(("same: ", "no build"))


def outcome(said):
    """What came of one planted fault, from what the program said with each of its settings: found as soon as one setting
    shows it. Where it does not build with one setting and nothing shows with the others, its lines may be switched off
    there: it does not count among the built ones, but still has to be explained."""
    shown = [r for r in said if is_shown(r)]
    quiet = [r for r in said if r.startswith("same: ")]
    if shown or not quiet:
        return (shown or said)[0]
    return quiet[0] if len(quiet) == len(said) else PARTLY + quiet[0]


def no_crash_reports():
    """A planted fault may crash the program; Windows then needn't write a report of it, which fills a slow disk. Programs take this over from the one that starts them."""
    if os.name == "nt":
        k = ctypes.windll.kernel32
        k.SetErrorMode(k.GetErrorMode() | 0x0003)  # SEM_FAILCRITICALERRORS, SEM_NOGPFAULTERRORBOX


def executed(program, number=FAULTS, tree=None, say=lambda text: None):
    """[what the program itself shows against the step], "what it showed" """
    no_crash_reports()
    cl, env = tools(tree)
    ran = []
    # with each setting once more without optimisation: another order of the arguments, and of two calls in one expression, shows itself there
    with concurrent.futures.ThreadPoolExecutor(AT_A_TIME) as ex:
        both = list(ex.map(lambda x: run(cl, env, program, x[0], x[1]), [(way, speed) for way in ways(program) for speed in ("/O2", "/Od")]))
    for way, said, plain in zip(ways(program), both[::2], both[1::2]):
        say("%s: %s" % (" ".join(way) or "no setting", said))
        if not said.startswith("same: "):
            return ["the program says with %s: %s" % (" ".join(way) or "no setting", said)], ""
        ran.append(said)
        if plain != said:
            return ["the program says %s without optimisation and %s with it, with %s" % (plain, said, " ".join(way) or "no setting")], ""
    together = collections.OrderedDict(((w, l, t), []) for way in ways(program) for w, l, t in faults(program, number))
    with concurrent.futures.ThreadPoolExecutor(AT_A_TIME) as ex:
        for way in ways(program):  # a fault in the lines of one setting is found only there; what one setting has shown needs no other
            left = [k for k in together if not any(is_shown(r) for r in together[k])]
            for k, r in zip(left, ex.map(lambda k: run(cl, env, k[2], way), left)):
                together[k].append(r)
    results = [(w, l, outcome(rs)) for (w, l, t), rs in together.items()]
    bad, missed = judged(results)
    read = [m.strip() for m in MISSED.findall(program)]
    for w, l, _ in missed:
        line = "%s in `%s`" % (w, l)
        say("missed " + line)
        if not any(r.startswith(line + ", ") and len(r) > len(line) + 8 for r in read):
            bad.append("the program misses a planted fault, and no line `// missed: ` says why it changes nothing: " + line)
    n = sum(not r[2].startswith(("no build", PARTLY)) for r in results)
    missed = [r for r in missed if not r[2].startswith(PARTLY)]
    return bad, "" if bad else "a program compared old and new, %s, and found %d of %d planted faults" % ("; ".join(ran), n - len(missed), n)


def check(both, tip=None, root=None):
    """[(file, problem or "", what was compared)] as the other checks give it"""
    code = sorted(f for f in both if f.endswith((".cpp", ".c")))
    for f in code:
        if os.path.basename(f) in LEAVE:
            return [(f, "%s is not under this rule: %s" % (os.path.basename(f), LEAVE[os.path.basename(f)]), "")]
    names = [FOLDER + os.path.splitext(os.path.basename(f))[0] + ".cpp" for f in code]
    have = [(n, t) for n, t in ((n, guard.git("show", "%s:%s" % ((tip + "^") if tip else "HEAD", n))) for n in names) if t]
    if len(have) != 1:
        return [(code[0] if code else "src", "%s comparing program for this step in %s, on the branch before the step" % ("no" if not have else "more than one", FOLDER), "")]
    name, program = have[0][0], have[0][1].replace("\r\n", "\n")
    bad, said = texts_problems(program, both), "the functions of %s are those of the step, word for word" % os.path.basename(name)
    if not bad and root:
        bad, said = executed(program, tree=root if os.path.isdir(os.path.join(root, "build", "obj")) else None)
    return [(code[0], b, "") for b in bad] or [(code[0], "", said + "".join("; to read: %s is not compared, %s" % m.groups() for m in ASIDE.finditer(program)) + "".join("; to read: the other way to choose " + n for n in FIXED.findall(program)))]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("program")
    p.add_argument("commit", nargs="?", default="HEAD")
    p.add_argument("--texts", action="store_true", help="only ask whether the program holds the functions of the step")
    p.add_argument("--faults", type=int, default=FAULTS)
    p.add_argument("--tree", help="a folder with a finished build, from which the compiler is read")
    a = p.parse_args()
    with open(a.program, encoding="latin-1", newline="") as f:
        program = f.read().replace("\r\n", "\n")
    files = guard.git("diff", "--name-only", "--no-renames", a.commit + "^", a.commit, "--", "src").split()
    bad = texts_problems(program, {f: tuple(guard.git("show", "%s:%s" % (c, f)) for c in (a.commit + "^", a.commit)) for f in files if f.endswith((".cpp", ".c", ".h"))})
    for m in ASIDE.finditer(program):
        print("to read: %s is not compared, %s" % m.groups())
    if not bad and not a.texts:
        bad, said = executed(program, a.faults, a.tree, print)
        print(said)
    for b in bad:
        print("FAIL " + b)
    print("ok" if not bad else "not proven")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
