"""Numbers that change their type at a function of the campaign: narrowed.py TIP [--base COMMIT]

src/core/common.h switches off the warnings about `float` to `int` and the like, so a helper with a parameter or a result of another type
than the code it replaces goes unnoticed. This compiles the files of TIP with those warnings on and lists them at the calls and the
returns of every function that --base doesn't have. Read each one: did the old code convert there, too? Windows only; nothing is linked."""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import numbertypes  # noqa: E402
import splits  # noqa: E402

COMMON = "src/core/common.h"
OFF = r"(?m)^#pragma warning\(disable: (?:4244|4800|4838)\).*$"
ON = " ".join("/w1%d" % n for n in (4244, 4242, 4245, 4800, 4305, 4309, 4365))
WARNING = re.compile(r"(?m)^(.*?)\((\d+)[^)]*\)\s*:\s*warning C(\d+): (.*?)\s*$")
DRIVER = re.compile(r"/[Hh]arness")


def short(name):
    return name.split("::")[-1]


def heads(texts):
    """{short name: [(types of the parameters, type of the result)]} of the functions in these texts"""
    out = {}
    for t in texts:
        for g in splits.functions(t):
            head = " ".join(cppscan.blank(g.text).split("{")[0].split())
            inside = head[head.index("(") + 1:head.rindex(")")] if "(" in head and ")" in head else ""
            kinds = [numbertypes.plain(re.sub(r"=.*", "", p).replace("*", "* ").strip().rpartition(" ")[0]) for p in inside.split(",") if p.strip()]
            out.setdefault(short(g.name), []).append((kinds, numbertypes.plain(re.sub(r"\S+\($", "", head[:head.index("(") + 1])) if "(" in head else ""))
    return out


def target(text):
    """The type that a warning says a value goes into, or "bool", or None"""
    m = re.search(r"from '[^']*' to '?([\w ]+?)(?:'|,|\.|$)", text) or re.search(r"to '?(bool)", text)
    return numbertypes.plain(m.group(1)) if m else None


def places(text, warnings, made):
    """[(line, warning, function)] of those at a call or a return of the functions `made`, {name: heads()[name]}, that this function itself brings"""
    if not made:
        return []
    seen, out = cppscan.blank(text).split("\n"), []
    calls = re.compile(r"\b(%s)\s*\(" % "|".join(sorted(map(re.escape, made), key=len, reverse=True)))
    inside = [(g.start, g.end, short(g.name)) for g in splits.functions(text)]
    for line, words in warnings:
        kind = target(words)
        at = next((n for a, b, n in inside if a <= line <= b), "")
        if "'return'" in words and at in made and any(kind == r for _, r in made[at]):
            out.append((line, words, at))
        elif "'argument'" in words or words.startswith("C4800"):
            for n in dict.fromkeys(calls.findall("\n".join(seen[max(0, line - 4):line + 1]))):
                if any(kind in kinds for kinds, _ in made[n]):
                    out.append((line, words, n))
    return out


def check(tip, base, jobs=8, say=print):
    import everyswitch
    import identical
    cc = identical.Compiler()
    cc.learn([], tip)
    cc.learn([], base)
    new, old = everyswitch.Tree(tip), everyswitch.Tree(base)
    texts = {f: t for f, t in new.text.items() if not DRIVER.search(f)}
    was = set(heads(old.text.values()))
    made = {n: h for n, h in heads(texts.values()).items() if n not in was}
    named = re.compile(r"\b(?:%s)\s*\(" % "|".join(map(re.escape, made))) if made else None
    files = [f for f, t in sorted(texts.items()) if named and f.endswith(".cpp") and cc.compiles(f) and named.search(t)]
    say("%d functions made, %d files call them" % (len(made), len(files)))
    # a common.h of its own, in front of the other, so that the unpacked commit stays as it is
    common = os.path.join(new.dir, COMMON)
    with open(common, "w", encoding="latin-1") as h:
        h.write(re.sub(OFF, "//", new.text[COMMON]))

    def one(f):
        flags = re.sub(r"(?<!\S)/(?:w[d1-4e]?\d+|W\d|WX)(?!\S)", "", cc.options(f))
        p = subprocess.run('"%s" /nologo /Zs /W3 %s %s /Tp"%s"' % (cc.exe, ON, flags, os.path.join(new.dir, f)), cwd=os.path.join(new.dir, "build"), env=cc.env,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=everyswitch.LOW_PRIORITY)
        out = p.stdout.decode("mbcs", "replace")
        if p.returncode:
            raise RuntimeError("%s does not compile: %s" % (f, out.strip()[-300:]))
        found = sorted({(int(m.group(2)), "C%s: %s" % (m.group(3), m.group(4))) for m in WARNING.finditer(out) if m.group(1).replace("\\", "/").endswith(f)})
        here = {short(n) for n in splits.IDENTIFIER.findall(new.text[f])}
        return f, places(new.text[f], found, {n: h for n, h in made.items() if n in here})
    try:
        with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
            return [(f,) + x for f, xs in pool.map(one, files) for x in xs], new
    finally:
        with open(common, "w", encoding="latin-1") as h:
            h.write(new.text[COMMON])


def main(argv):
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("tip")
    p.add_argument("--base", required=True)
    p.add_argument("--jobs", type=int, default=8)
    a = p.parse_args(argv)
    found, tree = check(a.tip, a.base, a.jobs)
    for f, line, words, name in found:
        print("READ IT YOURSELF %s:%d %s | %s | %s" % (f, line, name, words, tree.text[f].split("\n")[line - 1].strip()[:120]))
    print("%d calls or returns where a number changes its type" % len(found))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
