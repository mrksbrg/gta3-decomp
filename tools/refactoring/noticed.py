#!/usr/bin/env python
"""Is the value that a changed line works out used in any run? (Windows)

    python tools/refactoring/noticed.py origin/campaign/lap1-09 [--base origin/master] [--worktree FOLDER]

For the steps of a batch that rest on "replayed lines" (replayed.py). That evidence says that runs
execute a line, not that anything reads its result: the camera height was worked out in every run and
used only with the classic controls. So this builds the batch once, with a switch at every line of those
steps that works out a value (an assignment, a variable with a value, a `return`). A switch that is on
changes the value: a number is one more, a condition the opposite, a vector 1 m off. Then

  1. all runs are played with every switch off, which also tells which runs execute which line
  2. each switch is played alone, in up to --first of its runs, until one differs
  3. the switches that nothing noticed so far are played together in all runs that execute one of
     them, and in two halves where something differs, until each is noticed or alone

What stays is listed: no run notices a wrong value there. That does not undo a step. The line
needs identical code, or a run that uses the value. Lines without a switch are counted: conditions,
calls, arguments, references, constants and values of types that have no rule here.
"""

import argparse
import collections
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "replay_harness")]
import cppscan  # noqa: E402
import gate  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import new_runs  # noqa: E402
import replayed  # noqa: E402

HEADER = "src/extras/noticed.h"
SWITCH = r'''#pragma once
// Made by tools/refactoring/noticed.py for one build; never part of a commit.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <type_traits>
class CVector;
class CVector2D;
extern "C" __declspec(dllimport) char *__stdcall GetCommandLineA(void);
struct NoticedSwitches {
	enum { MOST = 20000 };
	bool on[MOST], hit[MOST];
	char hits[260];
	NoticedSwitches(void) {
		memset(this, 0, sizeof(*this));
		const char *all = GetCommandLineA(), *p = strstr(all, "-noticed-on=");
		for(p = p ? p + 12 : ""; *p >= '0' && *p <= '9'; p += *p == '+')
			on[strtol(p, (char**)&p, 10) % MOST] = true;
		p = strstr(all, "-noticed-hits=");
		if(p) sscanf(p + 14, "%259[^ \"]", hits);
	}
	bool Is(int k) {
		if(!hit[k]){
			hit[k] = true;
			FILE *f = hits[0] ? fopen(hits, "a") : nullptr;
			if(f){ fprintf(f, "%d\n", k); fclose(f); }
		}
		return on[k];
	}
};
inline NoticedSwitches &TheNoticedSwitches(void) { static NoticedSwitches s; return s; }
template<class T> typename std::enable_if<std::is_arithmetic<T>::value || std::is_enum<T>::value, T>::type
Noticed(int k, T v) { return TheNoticedSwitches().Is(k) ? (T)((int)v + 1) : v; }
inline bool Noticed(int k, bool v) { return TheNoticedSwitches().Is(k) ? !v : v; }
inline float Noticed(int k, float v) { return TheNoticedSwitches().Is(k) ? v + 1.0f : v; }
inline double Noticed(int k, double v) { return TheNoticedSwitches().Is(k) ? v + 1.0 : v; }
template<class T> T *Noticed(int k, T *v) { return TheNoticedSwitches().Is(k) ? nullptr : v; }
template<class T> typename std::enable_if<std::is_same<T, CVector>::value || std::is_same<T, CVector2D>::value, T>::type
Noticed(int k, T v) { if(TheNoticedSwitches().Is(k)) v.x += 1.0f; return v; }
'''
Place = collections.namedtuple("Place", "file line function text new")

NOT_A_VALUE = re.compile(r"\s*(?:static|const\s+static|constexpr|extern|case|default|else|goto|typedef|using|delete|throw)\b")


def value_in(line):
    """Where in the code of a line the value that it works out begins and ends, or None."""
    m = re.match(r"\s*return\b\s*(?=[^\s;])", line)
    if not NOT_A_VALUE.match(line) and line.rstrip().endswith(";") and line.count(";") == 1:
        end = line.rindex(";")
        if m:
            return (m.end(), end) if balanced(line[m.end():end]) else None
        depth = 0
        for i, c in enumerate(line):
            depth += (c in "([{") - (c in ")]}")
            if c == "=" and depth == 0 and i and line[i + 1:i + 2] != "=" and line[i - 1] not in "=!<>":
                left = line[:i].rstrip("+-*/%&|^ \t")
                if re.search(r"&\s*\w+$", left) or re.search(r"\w[\s*]+\w+\s*\[[^\]]*\]$", left) and re.match(r"\s*\{", line[i + 1:]):
                    return None  # a reference; an array
                start = i + 1 + len(line[i + 1:]) - len(line[i + 1:].lstrip())
                return (start, end) if balanced(line[start:end]) and line[start] != "{" else None
    return None


def balanced(text):
    depth, top = 0, False
    for c in text:
        depth += (c in "([{") - (c in ")]}")
        top |= c == "," and depth == 0
        if depth < 0:
            return False
    return depth == 0 and not top


def places(f, text, lines):
    """The switches for these lines of a file: [Place], and the lines that get none."""
    code, raw, out, without = cppscan.blank(text).split("\n"), text.split("\n"), [], []
    for x in cppscan.functions(text):
        for n in range(x.start, x.end + 1):
            if n not in lines or not re.search(r"\w", code[n - 1]):
                continue
            at = value_in(code[n - 1]) if n > x.start else None
            if at:
                line = raw[n - 1]
                out.append(Place(f, n, x.name, line.strip(), (line[:at[0]] + "Noticed(%d, ", line[at[0]:at[1]] + ")" + line[at[1]:])))
            else:
                without.append(n)
    return out, without


def lines_of(f, base, tip, wanted):
    """The lines of a file at `tip` that one of these commits wrote."""
    out, commit = set(), None
    for l in (guard.git("blame", "--line-porcelain", "%s..%s" % (base, tip), "--", f) or "").split("\n"):
        m = re.match(r"([0-9a-f]{40}) \d+ (\d+)", l)
        if m and m.group(1) in wanted:
            out.add(int(m.group(2)))
    return out


def find(base, tip, proven=()):
    """`proven`: commits whose lines mean the same for another reason, such as putback.py."""
    commits = guard.git("log", "--no-merges", "--format=%H", "%s..%s" % (base, tip)).split()
    wanted = {c for c in commits if replayed.rests_on_it(guard.git("log", "-1", "--format=%B", c)) and not c.startswith(tuple(proven))}
    files = sorted({f for c in wanted for f in guard.git("diff-tree", "--no-commit-id", "--name-only", "-r", c, "--", "src").split() if f.endswith(".cpp")})
    found, without = [], 0
    for f in files:
        text = guard.git("show", "%s:%s" % (tip, f))
        if text:
            a, b = places(f, text.replace("\r\n", "\n"), lines_of(f, base, tip, wanted))
            found, without = found + a, without + len(b)
    return found, without, len(wanted)


def put_in(worktree, tip, found, skip):
    by_file = collections.defaultdict(list)
    for k, p in enumerate(found):
        if k not in skip:
            by_file[p.file].append((k, p))
    for f in {p.file for p in found}:
        lines = guard.git("show", "%s:%s" % (tip, f)).replace("\r\n", "\n").split("\n")
        for k, p in by_file[f]:
            lines[p.line - 1] = p.new[0] % k + p.new[1]
        # the header goes in front of the first line, on the same line: line numbers in errors stay
        text = '#include "%s"\n#line 1\n' % os.path.join(worktree, HEADER).replace("\\", "/") + "\n".join(lines)
        path = os.path.join(worktree, f)
        with open(path, encoding="latin-1", newline="") as g:
            old = g.read()
        new = text.encode("utf-8", "surrogateescape").decode("latin-1")
        if old != new:
            with open(path, "w", encoding="latin-1", newline="") as g:
                g.write(new)


def build(worktree, tip, found):
    """Builds with the switches; those that do not compile are taken out. -> the numbers left out"""
    gate.prepare_worktree(worktree, tip)
    shared = guard.git("ls-tree", "--name-only", gate.SHARED, "--", *gate.HARNESS).split()
    subprocess.run(["git", "checkout", "--quiet", "--force", tip, "--", "src"], cwd=worktree, check=True)
    subprocess.run(["git", "checkout", "--quiet", gate.SHARED, "--"] + shared, cwd=worktree, check=True)
    with open(os.path.join(worktree, HEADER), "w") as f:
        f.write(SWITCH)
    skip = set()
    for attempt in range(8):
        put_in(worktree, tip, found, skip)
        ok, errors, _ = machine.build(worktree, regenerate=not attempt)
        if ok:
            return skip
        at = {(m.group(1).lower(), int(m.group(2))) for m in (re.search(r"([\w.]+\.cpp)\((\d+)", e) for e in errors) if m}
        bad = {k for k, p in enumerate(found) if (os.path.basename(p.file).lower(), p.line) in at} - skip
        if not bad:
            raise SystemExit("the build failed:\n" + "\n".join(errors[:5]))
        skip |= bad
    raise SystemExit("the build still fails after 8 attempts:\n" + "\n".join(errors[:5]))


class Runs:
    def __init__(self, exe, out):
        self.exe, self.out = exe, out
        self.scenario = new_runs.wanted()[0]

    def trace(self, run):
        return os.path.join(self.out, run + ".csv").replace("\\", "/")

    def base(self, run):
        """Every switch off: which lines does the run execute?"""
        hits = self.trace(run) + ".hits"
        if os.path.exists(hits):
            os.remove(hits)
        r = new_runs.play(self.exe, run, self.scenario[run], self.trace(run), ["-noticed-hits=" + hits])
        with open(hits) if os.path.exists(hits) else open(os.devnull) as f:
            return run, r, {int(l) for l in f if l.strip()}

    def notices(self, run, on):
        trace = "%s.%s.csv" % (self.trace(run)[:-4], min(on))
        r = new_runs.play(self.exe, run, self.scenario[run], trace, ["-noticed-on=" + "+".join(map(str, sorted(on))), "-harness-expect=" + self.trace(run)])
        differs = r != "same" or bool(gate.draws_differ(self.trace(run), trace))
        for t in (trace, trace + gate.DRAWS):
            if os.path.exists(t):
                os.remove(t)
        return differs


def spread(runs):
    """Different scenarios first."""
    return sorted(runs, key=lambda r: (gate.parse(r)[1], gate.parse(r)[0]))


def one_by_one(play, hits, first, pool):
    """-> the switches that none of its first runs noticed"""
    def alone(k):
        return any(play(r, {k}) for r in spread(hits[k])[:first])
    ks = sorted(hits)
    return {k for k, yes in zip(ks, pool.map(alone, ks)) if not yes}


def together(play, hits, left, first, pool):
    """-> of these switches those that no run at all notices"""
    done, waiting = set(), [frozenset(left)] if left else []
    while waiting:
        group = waiting.pop()
        runs = spread({r for k in group for r in hits[k]})
        if len(group) == 1:
            runs = runs[first:]  # it was alone in the others already
        if not any(pool.map(lambda r: play(r, group & {k for k in group if r in hits[k]}), runs)):
            done |= group
        elif len(group) > 1:
            some = sorted(group)
            waiting += [frozenset(some[:len(some) // 2]), frozenset(some[len(some) // 2:])]
    return done


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("tip")
    p.add_argument("--base", default="origin/master")
    p.add_argument("--worktree", default=machine.REPO + "-noticed")
    p.add_argument("--out", default=os.path.join(machine.GAME_DIR, "harness_out", "noticed"))
    p.add_argument("--first", type=int, default=3)
    p.add_argument("--list", action="store_true", help="only the lines")
    p.add_argument("--proven", nargs="*", default=[], metavar="COMMIT", help="leave out these steps: putback.py found them identical")
    a = p.parse_args()
    if any(len(c) < 7 for c in a.proven):
        p.error("--proven: at least seven characters of each commit")
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(line_buffering=True)
    machine.need_space()
    tip = guard.git("rev-parse", a.tip).strip()
    base = guard.git("merge-base", a.base, tip).strip()
    found, without, steps = find(base, tip, a.proven)
    print("%d steps on replayed lines: %d lines work out a value, %d others" % (steps, len(found), without))
    if a.list or not found:
        for q in found:
            print("%s:%d %s: %s" % (q.file, q.line, q.function, q.text))
        return 0
    skip = build(a.worktree, tip, found)
    print("built; %d of them have no rule" % len(skip))
    os.makedirs(a.out, exist_ok=True)
    exe = os.path.join(a.out, "re3_noticed.exe")
    shutil.copyfile(os.path.join(a.worktree, machine.EXE), exe)
    runs, hits = Runs(exe, a.out), collections.defaultdict(set)
    with concurrent.futures.ThreadPoolExecutor(machine.GAMES) as pool:
        for run, r, ks in pool.map(runs.base, spread(runs.scenario)):
            if r != "same":
                raise SystemExit("%s does not finish without a fault: %s" % (run, r))
            for k in ks:
                hits[k].add(run)
        never = set(range(len(found))) - skip - set(hits)
        print("%d runs played; %d lines are executed, %d are not" % (len(runs.scenario), len(hits), len(never)))
        left = one_by_one(runs.notices, hits, a.first, pool)
        print("%d noticed at once, %d not yet" % (len(hits) - len(left), len(left)))
        left = together(runs.notices, hits, left, a.first, pool)
    for title, ks in (("NOT EXECUTED", never), ("NOT NOTICED", left)):
        for k in sorted(ks):
            q = found[k]
            print("%s %s:%d %s (%d runs): %s" % (title, q.file, q.line, q.function, len(hits.get(k, ())), q.text))
    print("%d of %d executed lines are noticed" % (len(hits) - len(left), len(hits)))
    return 1 if never or left else 0


if __name__ == "__main__":
    sys.exit(main())
