#!/usr/bin/env python
"""Recipe T: a `switch (sound)` whose cases only choose a phrase becomes a table. Under the relaxed rule only (unproven.py).

    python tools/refactoring/phrases.py FILE...               # the working tree against HEAD
    python tools/refactoring/phrases.py --base A --tip B FILE...
    python tools/refactoring/phrases.py --text FILE...        # only the texts, no compiler: any computer

The old code                                              the new code
    uint32 sfx;                                               static uint32 lastSfx = NO_SAMPLE;
    static uint32 lastSfx = NO_SAMPLE;                        const tPedPhrase *phrase = FindPhrase(aTable, ARRAY_SIZE(aTable), sound);
    switch (sound) {                                          if (phrase == nil)
    case SOUND_A:                                                 return GetGenericFemaleTalkSfx(sound);
        GetPhrase(sfx, lastSfx, SFX_A, 2);                    return PickSample(this, *phrase, lastSfx);
        break;
    case SOUND_B:                                         with
        sfx = SFX_B;                                          static const tPedPhrase aTable[] = {
        break;                                                    { SOUND_A, SFX_A, 2 },
    default:                                                      { SOUND_B, SFX_B, 0 },
        return GetGenericFemaleTalkSfx(sound);                };
    }
    return sfx;

If the old function does something else with `sfx` at the end, the new one says `uint32 sfx = PickSample(...);` and then the same.

Two checks, and neither knows of the other:
  - the texts: the rows are read from the old switch and from the new table and compared word for word, in their order.
    The default, the code after the switch, the struct and the two helpers (HELPERS) must be as above, and what else
    stands in the file must not have changed at all;
  - a program, compiled twice, with the old and with the new files. It calls each changed function with every sound, every
    model, every kind of ped and every random number that makes a difference, each result depending on the last one. The
    results must be equal. Then it is compiled three times with faults: every sample, every number of phrases and every
    sound of the new tables is wrong. Each row must show each time, or the program proves nothing.
"""

import argparse
import collections
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402

RECIPE = "T"
NAME = r"[A-Za-z_]\w*"
Row = collections.namedtuple("Row", "sound sample count")
HOME = "src/audio/AudioLogicPedTalk"  # the files that hold such functions begin like this

# $x stands for a name: always the same one, and another for each x
STRUCT = "struct $T { uint16 $sound ; uint32 $sample ; uint32 $count ; } ;"
HELPERS = {
    "find": ["static const $T * $f ( const $T * $rows , uint32 $n , uint16 $s ) { for ( uint32 $i = 0 ; $i < $n ; $i ++ ) if ( $rows [ $i ] . $sound == $s ) return & $rows [ $i ] ; return nil ; }"],
    "pick": ["static uint32 $f ( cAudioManager * $a , const $T & $r , uint32 & $last ) { if ( $r . $count == 0 ) return $r . $sample ; uint32 $p ; $a -> GetPhrase ( $p , $last , $r . $sample , $r . $count ) ; return $p ; }",
             "static uint32 $f ( cAudioManager * $a , const $T & $r , uint32 & $last ) { uint32 $p = $r . $sample ; if ( $r . $count != 0 ) $a -> GetPhrase ( $p , $last , $r . $sample , $r . $count ) ; return $p ; }"]}


def words(text):
    """The words and signs of a text without comments and #lines of its own, in a form that can be compared."""
    return re.findall(r"\w+|->|\+\+|--|<<=|>>=|<<|>>|[-+*/%&|^=!<>]=|&&|\|\||::|#|\S", cppscan.blank(text, True))


def fits(pattern, text, known=()):
    """{name in the pattern: name in the text}, or None. `known`: names that are already decided."""
    pattern, text, names = pattern.split(), words(text), dict(known)
    # brackets around one statement change nothing
    plain, k = [], 0
    while k < len(text):
        if text[k] == "{" and k and text[k - 1] == ")" and ";" in text[k:] and text[k + 1:].index("}") == text[k + 1:].index(";") + 1 and plain.count("{"):
            end = text.index("}", k)
            plain += text[k + 1:end]
            k = end + 1
        else:
            plain.append(text[k])
            k += 1
    if len(pattern) != len(plain):
        return None
    for p, w in zip(pattern, plain):
        if not p.startswith("$"):
            if p != w:
                return None
        elif not re.match(NAME + "$", w) or names.setdefault(p[1:], w) != w:
            return None
    own = [v for k, v in names.items() if k not in dict(known) or k == "T"]  # a field may have the name of a variable
    return names if len(set(own)) == len(own) else None


def old_rows(text):
    """(rows, default, what follows, header) of a function that chooses a phrase by a switch, or None."""
    t = " ".join(words(text))
    m = re.match(r"([^{}]*?) \{ (?:uint32 (\w+) ; static uint32 (\w+) = NO_SAMPLE ;|static uint32 (\w+) = NO_SAMPLE ; uint32 (\w+) ;) switch \( sound \) \{ (.*?) default : (return [^;{}]* ;)(?: break ;)? \} ([^#]*) \}$", t)
    if not m or "#" in t:
        return None
    phrase, last, rows, rest = m.group(2) or m.group(5), m.group(3) or m.group(4), [], m.group(6)
    while rest:
        c = re.match(r"((?:case \w+ : )+)(?:GetPhrase \( %s , %s , (\w+) , (\d+) \)|%s = (\w+)) ; break ;(?: |$)" % (phrase, last, phrase), rest)
        if not c or c.group(3) and not int(c.group(3)):
            return None
        rows += [Row(s, c.group(2) or c.group(4), c.group(3) or "0") for s in re.findall(r"case (\w+) :", c.group(1))]
        rest = rest[c.end():]
    if not rows or re.search(r"\b(?:%s|%s)\b" % (phrase, last), m.group(7)) or re.search(r"\b%s\b" % last, m.group(8)):
        return None
    return rows, m.group(7), re.sub(r"\b%s\b" % phrase, "sfx", m.group(8)), m.group(1)


def new_parts(text):
    """(table, FindPhrase, PickSample, default, what follows, header) of the new form, or None."""
    t = " ".join(words(text))
    m = re.match(r"([^{}]*?) \{ static uint32 (\w+) = NO_SAMPLE ; const (\w+) \* (\w+) = (\w+) \( (\w+) , ARRAY_SIZE \( (\w+) \) , sound \) ; if \( (?:(\w+) == nil|! (\w+)) \) (\{ )?(return [^;{}]* ;)(?(10) \}) (.*) \}$", t)
    if not m or "#" in t or m.group(6) != m.group(7) or (m.group(8) or m.group(9)) != m.group(4):
        return None
    last, found, rest = m.group(2), m.group(4), m.group(12)
    e = re.match(r"(return|uint32 (\w+) =) (\w+) \( this , \* %s , %s \) ;(?: (.*))?$" % (found, last), rest)
    if not e or bool(e.group(2)) != bool(e.group(4)):
        return None
    after = re.sub(r"\b%s\b" % e.group(2), "sfx", e.group(4)) if e.group(2) else "return sfx ;"
    if re.search(r"\b(?:%s|%s)\b" % (last, found), m.group(11) + " " + after) or e.group(2) and re.search(r"\b%s\b" % e.group(2), m.group(11)):
        return None
    return dict(table=m.group(6), kind=m.group(3), find=m.group(5), pick=e.group(3), default=m.group(11), after=after, head=m.group(1))


def tables(text):
    """{name: (kind, rows or None, start, end)} of the constant tables of a file"""
    out, seen = {}, cppscan.blank(text)
    for m in re.finditer(r"(?m)^static const (%s) (%s)\[\]\s*=\s*\{(.*?)\n?\};[ \t]*\n" % (NAME, NAME), seen, re.S):
        flat = " ".join(words(m.group(3)))
        rows = re.findall(r"\{ (\w+) , (\w+) , (\d+)(?: ,)? \}", flat)
        whole = " , ".join("{ %s , %s , %s }" % r for r in rows)
        same = re.sub(r" ,(?= \}| ?$)", "", flat) == whole
        out[m.group(2)] = m.group(1), [Row(*r) for r in rows] if same and rows else None, m.start(), m.end()
    return out


def compare(before, after):
    """([problems], {function: its rows}, the new text with every table read back) of one file"""
    before, after = before.replace("\r\n", "\n"), after.replace("\r\n", "\n")
    was = collections.defaultdict(list)
    for f in cppscan.functions(before):
        was[f.name].append(f)
    now, found, problems, done, cut = cppscan.functions(after), tables(after), [], {}, []
    used, helpers, earlier = collections.Counter(), {}, tables(before)
    for g in now:
        old = was.get(g.name, [])
        if len(old) != 1 or old[0].text == g.text:
            continue
        a, b = old_rows(old[0].text), new_parts(g.text)
        if not a or not b:
            problems.append("%s: %s" % (g.name, "the old function is no switch whose cases only choose a phrase" if not a else "the new function does not have the form in phrases.py"))
            continue
        kind, rows, _, _ = found.get(b["table"], (None, None, 0, 0))
        used[b["table"]] += 1
        helpers.setdefault(("find", b["find"], b["kind"]), g.name)
        helpers.setdefault(("pick", b["pick"], b["kind"]), g.name)
        for what, x, y in (("the head", a[3], b["head"]), ("the default", a[1], b["default"]), ("what follows the choice", a[2], b["after"]), ("the kind of the table", b["kind"], kind)):
            if x != y:
                problems.append("%s: %s was `%s`, now `%s`" % (g.name, what, x, y))
        if rows is None:
            problems.append("%s: the table %s cannot be read" % (g.name, b["table"]))
            continue
        for n in range(max(len(a[0]), len(rows))):
            x, y = (r[n] if n < len(r) else None for r in (a[0], rows))
            if x != y:
                problems.append("%s, row %d: was %s, now %s" % (g.name, n + 1, " ".join(x) if x else "nothing", " ".join(y) if y else "nothing"))
        done[g.name] = rows
        cut.append((g, old[0].text))
    kinds = {k for _, _, k in helpers}
    if len(kinds) != 1 or len(helpers) != 2:
        problems.append("expected one struct, one function that finds a row and one that picks the sample, found %s" % ", ".join(sorted("%s for %s" % (n, k) for _, n, k in helpers)))
        return problems, done, after
    kind, text = kinds.pop(), after
    m = re.search(r"(?m)^struct %s\s*\{[^{}]*\};[ \t]*\n" % kind, cppscan.blank(after))
    names = fits(STRUCT, after[m.start():m.end()]) if m else None
    if not names:
        problems.append("struct %s is not as in phrases.py" % kind)
        return problems, done, after
    there = words(before)  # an earlier step may have brought the struct and the two functions
    kept = " ".join(words(after[m.start():m.end()])) in " ".join(there)
    away = [] if kept else [after[m.start():m.end()]]
    for (what, name, _) in sorted(helpers):
        g = [x for x in now if x.name == name]
        if len(g) != 1 or not any(fits(p, g[0].text, names) for p in HELPERS[what]):
            problems.append("%s is not as in phrases.py" % name)
        elif [w.text for w in was.get(name, [])] != [g[0].text]:
            away.append(g[0].text)
    for name, (k, _, start, end) in found.items():
        if k == kind and name not in earlier:
            away.append(after[start:end])
            if used[name] != 1:
                problems.append("the table %s is used by %d functions" % (name, used[name]))
    for g, old in cut:
        if text.count(g.text) != 1:
            problems.append("%s stands there twice" % g.name)
        text = text.replace(g.text, old, 1)
    for part in away:
        if text.count(part) != 1:
            problems.append("a new part stands there %d times" % text.count(part))
        text = text.replace(part, "", 1)
    if words(text) != words(before) or re.findall(r"(?m)^[ \t]*#.*$", text) != re.findall(r"(?m)^[ \t]*#.*$", before):
        problems.append("something else in the file has changed, too")
    return problems, done, text


def texts(files, base="HEAD", tip=None):
    return {f: (guard.git("show", "%s:%s" % (base, f)) or "", guard.git("show", "%s:%s" % (tip, f)) or "") if tip else guard.before_after(f, base) for f in files}


def check(both):
    """[problems] of the texts of a step, {file: (before, after)}"""
    out, some = [], False
    for f, (a, b) in both.items():
        if (a or "").replace("\r\n", "\n") == (b or "").replace("\r\n", "\n"):
            continue
        if not f.startswith(HOME) or not a or not b:
            out.append("%s: only a file %s*.cpp may change, and none may be new" % (f, HOME))
            continue
        some = True
        out += ["%s: %s" % (f, p) for p in compare(a, b)[0]]
    return out if some or out else ["nothing has changed"]


# ---------------------------------------------------------------------------
# the program

PROGRAM = r"""// written by tools/refactoring/phrases.py
#include "common.h"
#include "AudioManager.h"
#include "ModelIndices.h"
#include <new>

static char memory[sizeof(cAudioManager)];

typedef uint32 (cAudioManager::*Plain)(uint16);
typedef uint32 (cAudioManager::*WithModel)(uint16, uint32);
struct Entry { const char *name; Plain plain; WithModel model; int phrases; };
static const Entry entries[] = {
%s};

static uint64
Mix(uint64 h, uint32 x)
{
	return (h ^ x) * 1099511628211ull;
}

int
main(void)
{
	cAudioManager *audio = (cAudioManager*)memory;	// nothing here needs a constructor
	for(int e = 0; e < (int)(sizeof(entries)/sizeof(entries[0])); e++){
		const Entry &entry = entries[e];
		int models = entry.model ? MI_LAST_PED + 40 : 1;
		for(int sound = 0; sound < 65536; sound++){
			// all that a ped can say are among the first 400; the others must reach the default, too
			int peds = sound < 400 ? 60 : 1, random = sound < 400 ? entry.phrases * 2 + 1 : 1;
			uint64 h = 14695981039346656037ull;
			for(int model = 0; model < (sound < 400 ? models : 1); model++)
				for(int ped = 0; ped < (entry.model ? (peds + 4) / 5 : peds); ped++)
					for(int r = 0; r < random; r++)
						for(int again = 0; again < 3; again++){
							audio->m_sQueueSample.m_nEntityIndex = ped;
							for(int i = 0; i < 5; i++)
								audio->m_anRandomTable[i] = r + (again == 2) * (i + 1);
							h = Mix(h, entry.model ? (audio->*entry.model)(sound, model) : (audio->*entry.plain)(sound));
						}
			printf("%%s %%d %%016llx\n", entry.name, sound, (unsigned long long)h);
		}
	}
	return 0;
}
"""


def program(done, header):
    """The text of the program for these functions, {name: rows}."""
    out = []
    for name in sorted(done):
        short = name.split("::")[-1]
        m = re.search(r"\buint32 %s\(([^)]*)\)" % short, header)
        kinds = [" ".join(p.split()[:-1]) for p in m.group(1).split(",")] if m else []
        if kinds not in (["uint16"], ["uint16", "uint32"]):
            raise RuntimeError("%s(%s): the program cannot call it" % (short, ", ".join(kinds)))
        what = "&cAudioManager::" + short
        out.append('\t{ "%s", %s, %s, %d },\n' % (short, *((what, "nil") if len(kinds) == 1 else ("nil", what)), max(int(r.count) for r in done[name])))
    return PROGRAM % "".join(out)


def planted(text, what):
    """The new text with every row of its tables wrong in one place."""
    out, last = text, None
    for name, (_, rows, start, end) in sorted(tables(text).items(), key=lambda x: -x[1][2]):
        if not rows:
            continue
        new = []
        for i, r in enumerate(rows):
            sound, sample, count = r
            if what == "sample":
                sample += " + 1"
            elif what == "count":
                count = str(int(count) + 1) if int(count) else "2"
            else:
                sound = "(uint16)(%s + 1000)" % sound
            new.append("\t{ %s, %s, %s },\n" % (sound, sample, count))
        head = text[start:text.index("{", start) + 1]
        out = out[:start] + head + "\n" + "".join(new) + "};\n" + out[end:]
        last = name
    if not last:
        raise RuntimeError("no table to put faults into")
    return out


def numbers_of(sounds, build):
    """{name of a sound: its number}, told by the compiler"""
    text = '#include "common.h"\n#include "AudioManager.h"\n#include "DMAudio.h"\n#include "audio_enums.h"\nint\nmain(void)\n{\n%s\treturn 0;\n}\n' % "".join('\tprintf("%s %%d\\n", (int)%s);\n' % (s, s) for s in sorted(sounds))
    return {l.split()[0]: int(l.split()[1]) for l in build(text, {}, "numbers").split("\n") if l.strip()}


def builder(folder, root, cc, others):
    """build(program, {file: text}, name) -> what the program prints. `others`: {file: text} of the files that are always linked."""
    import identical
    tools = os.path.dirname(cc.exe)
    lib = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(tools))), "lib", "x64")
    kits = {re.sub(r"(?i)\\include\\([\d.]+)\\ucrt$", r"\\lib\\\1", d) for d in cc.env["INCLUDE"].split(";") if d.lower().endswith("ucrt")}
    env = dict(cc.env, LIB=";".join([lib] + [os.path.join(k, d, "x64") for k in kits for d in ("ucrt", "um")]))

    def compiled(rel, text, base):
        path = os.path.join(folder, base + ".cpp")
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        beside = os.path.join(root, "src", "audio")
        cc.run('/c /w /I"%s" %s /Fo"%s.obj" /Tp"%s"' % (beside, cc.options(rel), path[:-4], path), os.path.join(root, "build"), identical_priority())
        return path[:-4] + ".obj"
    always = {}

    def build(text, changed, name):
        with concurrent.futures.ThreadPoolExecutor(4) as pool:
            jobs = [pool.submit(compiled, HOME + ".cpp", text, name + "_main")]
            for i, (f, t) in enumerate(sorted(dict(others, **changed).items()) if changed else []):
                if f in changed:
                    jobs.append(pool.submit(compiled, f, t, "%s_%d" % (name, i)))
                elif f not in always:
                    always[f] = pool.submit(compiled, f, t, "always_%d" % i)
            objects = [j.result() for j in jobs] + ([always[f].result() for f in sorted(always) if f not in changed] if changed else [])
        exe = os.path.join(folder, name + ".exe")
        # what the changed functions never call is not there: the program would crash there, and the check fail
        p = subprocess.run([os.path.join(tools, "link.exe"), "/nologo", "/SUBSYSTEM:CONSOLE", "/ENTRY:mainCRTStartup", "/FORCE:UNRESOLVED", "/OUT:" + exe] + objects + ["libcmt.lib", "legacy_stdio_definitions.lib"],
                           env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if not os.path.exists(exe):
            raise RuntimeError("the linker failed: " + p.stdout.decode("mbcs", "replace")[-600:])
        p = subprocess.run([exe], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=600)
        if p.returncode:
            raise RuntimeError("the program %s ended with %x" % (name, p.returncode & 0xffffffff))
        return p.stdout.decode()
    assert identical
    return build


def identical_priority():
    return 0x4000 if os.name == "nt" else 0  # below normal


def differing(a, b):
    """{function: {sound}} whose results differ in two outputs"""
    out = collections.defaultdict(set)
    a, b = a.splitlines(), b.splitlines()
    if len(a) != len(b) or not a:
        raise RuntimeError("the two programs printed %d and %d lines" % (len(a), len(b)))
    for x, y in zip(a, b):
        if x != y:
            out[x.split()[0]].add(int(x.split()[1]))
    return out


def played(both, root=machine.REPO, others=None, cc=None):
    """([problems], "68 functions, ..."): the program with the old and the new files, {file: (before, after)}, and with faults. `root`: a
    source tree whose headers count; `others`: {file: text} of the other phrase files, those of the root if None."""
    import identical
    cc = cc or identical.Compiler()
    both = {f: tuple(t.replace("\r\n", "\n") for t in ab) for f, ab in both.items() if ab[0].replace("\r\n", "\n") != ab[1].replace("\r\n", "\n")}
    if others is None:
        home = os.path.join(root, *HOME.split("/")[:-1])
        others = {}
        for n in sorted(os.listdir(home)):
            if n.startswith(HOME.split("/")[-1]) and n.endswith(".cpp"):
                with open(os.path.join(home, n), encoding="utf-8", errors="replace", newline="") as f:
                    others["src/audio/" + n] = f.read().replace("\r\n", "\n")
    others = {f: t for f, t in others.items() if f not in both}
    done = {}
    for f, (a, b) in both.items():
        done.update(compare(a, b)[1])
    with open(os.path.join(root, "src", "audio", "AudioManager.h"), encoding="utf-8", errors="replace") as f:
        text = program(done, f.read())
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    folder = tempfile.mkdtemp(prefix="phrases-")
    try:
        build = builder(folder, root, cc, others)
        number = numbers_of({r.sound for rows in done.values() for r in rows}, build)
        old = build(text, {f: a for f, (a, _) in both.items()}, "old")
        new = build(text, {f: b for f, (_, b) in both.items()}, "new")
        problems = ["%s: other results with the sounds %s" % (n, ", ".join(map(str, sorted(s)[:8]))) for n, s in sorted(differing(old, new).items())]
        for what in ("sample", "count", "sound"):
            seen = differing(old, build(text, {f: planted(b, what) for f, (_, b) in both.items()}, what))
            for name, rows in sorted(done.items()):
                blind = [r.sound for r in rows if number[r.sound] not in seen.get(name.split("::")[-1], ())]
                if blind:
                    problems.append("%s: the program does not notice a wrong %s of %s" % (name, what, ", ".join(blind)))
        return problems, "%d functions with %d rows give the same results with every sound, model and random number; 3 faults in every row show" % (len(done), sum(map(len, done.values())))
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("files", nargs="+")
    p.add_argument("--base", default="HEAD")
    p.add_argument("--tip")
    p.add_argument("--text", action="store_true", help="only compare the texts")
    a = p.parse_args()
    both = texts([f.replace("\\", "/") for f in a.files], a.base, a.tip)
    problems, said = check(both), "the texts are the same, row for row"
    if not problems and not a.text:
        root = machine.REPO
        if a.tip:
            import identical
            root = identical.snapshot(a.tip)
        problems, said = played(both, root)
    print("\n".join(problems) or "ok, " + said)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
