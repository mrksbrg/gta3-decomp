"""What step.py refused and how long each of its checks took, from this computer's own session logs.

    python tools/refactoring/refusals.py FOLDER [--since 2026-12-26] [--out FILE]

FOLDER holds the .jsonl files of the sessions, such as ~/.claude/projects/<this project>. A session log can hold private things and the
repository is public. So nothing made from a log goes to GitHub, not even these totals, and FILE may not be in a repository. No text of a
log is written or printed either:
  * only sessions that ran in this repository or one of its worktrees are read, and in them only the output of step.py
  * the table holds the day, a name of a check from step.py, one of the KINDS below, names of files that git tracks under src/, and seconds
"""
import argparse
import collections
import csv
import json
import os
import re
import subprocess
import sys

SAID = re.compile(r"^(scope|[a-z][a-z ]{1,7}?) +(.*?)  \[(\d+)s\]$")
FIELDS = ["day", "result", "check", "kind", "files", "seconds"]
HERE = os.path.dirname(os.path.abspath(__file__))
KINDS = [(k, re.compile(r)) for k, r in (  # the first that fits; anything else is "other"
    ("score does not rise", r"not better"), ("score of a new file", r"new file.*score|score.*new file"), ("tests notice too little", r"notices only|has no mutation score"),
    ("no run executes it", r"no known run|no run|executed by"), ("other machine code", r"not the same code|differs|is gone|identical"),
    ("left-out code", r"left out of the played build|is empty in the played build|not in the played build|compiler that has this code"),
    ("order of calls", r"another order|random numbers"), ("unset variable", r"unset|uninitiali[sz]ed|changes its own copy"), ("logic not followed", r"logic\.py|samewords|cannot follow"),
    ("no kind of evidence", r"no kind of evidence"), ("new line in a split", r"a line outside the functions is new"), ("shared header of a split", r"\.h (may hold|:)|header"),
    ("not moved unchanged", r"not moved unchanged|other #if conditions|is there \d+ times|there twice"), ("another build setting", r"with these settings"),
    ("another lane's file", r"not lane "), ("recipe or function", r"recipe|is for one function|series|is open in"), ("arguments", r"argument|struct"),
    ("values handed back", r"more than two values|gives back|outputs?"), ("warnings", r"new warnings"), ("faults on the lines", r"\d+ of \d+ killed"))]


def texts(node):
    """Every string in a part of a log"""
    if isinstance(node, str):
        yield node
    elif isinstance(node, dict):
        for v in node.values():
            yield from texts(v)
    elif isinstance(node, list):
        for v in node:
            yield from texts(v)


def runs(text):
    """[[(check, what it said, seconds since the start)]] of each step.py that printed into this text"""
    out = []
    for line in text.replace("\r\n", "\n").split("\n"):
        m = SAID.match(line.rstrip())
        if m and m.group(1) == "scope":
            out.append([])
        if m and out:
            out[-1].append((m.group(1).strip(), m.group(2), int(m.group(3))))
    return out


def kind(reason):
    """One of the names in KINDS, never a word of the reason itself"""
    return next((k for k, r in KINDS if r.search(reason)), "other")


def git(*args):
    return subprocess.run(("git",) + args, cwd=HERE, stdout=subprocess.PIPE).stdout.decode("utf-8", "replace")


def known():
    """(the names of step.py's checks, the files that git tracks under src/, the folders of this repository)"""
    with open(os.path.join(HERE, "step.py"), encoding="utf-8") as f:
        checks = set(c.strip() for c in re.findall(r'\bsay\("([a-z ]+)"', f.read()))
    roots = [plain(l[9:]) for l in git("worktree", "list", "--porcelain").split("\n") if l.startswith("worktree ")]
    return checks, set(git("ls-files", "--full-name", ":/src").split()), roots


def plain(path):
    return path.strip().replace("\\", "/").rstrip("/").lower()


def row(day, run, tracked):
    """One step: refused by the first check that says FAIL, or let through"""
    files = " ".join(sorted(set(re.findall(r"src/[\w./]+", run[0][1])) & tracked))
    bad = next(((c, w) for c, w, _ in run if w.startswith("FAIL")), None)
    return {"day": day, "result": "refused" if bad else "passed" if run[-1][0] in ("commit", "replay") else "stopped", "check": bad[0] if bad else "", "files": files,
            "kind": kind(bad[1]) if bad else "", "seconds": run[-1][2]}


def took(run):
    """{check: seconds}: from the end of the line before it to its own"""
    out, last = collections.Counter(), 0
    for c, _, s in run:
        out[c] += max(0, s - last)
        last = max(last, s)
    return out


def read(folder, since):
    """([row], {check: [seconds]})"""
    seen, rows, times = set(), [], collections.defaultdict(list)
    checks, tracked, roots = known()
    for base, _, names in os.walk(folder):
        for name in sorted(names):
            if not name.endswith(".jsonl"):
                continue
            with open(os.path.join(base, name), encoding="utf-8", errors="replace") as f:
                for line in f:
                    if '"tool_result"' not in line or "scope " not in line:
                        continue  # most of a log, and the slow part of reading it
                    try:
                        entry = json.loads(line)
                    except ValueError:
                        continue
                    when = str(entry.get("timestamp", ""))[:19]
                    at = plain(str(entry.get("cwd", "")))
                    if when[:10] < since or not any(at == r or at.startswith(r + "/") for r in roots):
                        continue
                    content = [c.get("content") for c in (entry.get("message") or {}).get("content") or [] if isinstance(c, dict) and c.get("type") == "tool_result"]
                    for text in texts(content):
                        for run in runs(text):
                            run = [r for r in run if r[0] in checks]
                            if not run:
                                continue
                            key = json.dumps(run)
                            if key in seen:
                                continue  # a log that was copied, or an output that was printed again
                            seen.add(key)
                            rows.append(row(when[:10], run, tracked))
                            for c, s in took(run).items():
                                times[c].append(s)
    return sorted(rows, key=lambda r: r["day"]), times


def in_a_repository(path):
    at = os.path.dirname(os.path.abspath(path))
    while True:
        if os.path.exists(os.path.join(at, ".git")):
            return True
        if os.path.dirname(at) == at:
            return False
        at = os.path.dirname(at)


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("folder")
    p.add_argument("--since", default="2026-12-26")
    p.add_argument("--out")
    a = p.parse_args(argv)
    if a.out and in_a_repository(a.out):
        print("nothing made from session logs goes into a repository: choose a file outside of every one")
        return 1
    rows, times = read(a.folder, a.since)
    if a.out:
        with open(a.out, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, FIELDS, lineterminator="\n")
            w.writeheader()
            w.writerows(rows)
    print("%d steps tried: %s" % (len(rows), dict(collections.Counter(r["result"] for r in rows))))
    for c, n in collections.Counter(r["check"] for r in rows if r["check"]).most_common():
        print("  refused by %-9s %4d   %s" % (c, n, dict(collections.Counter(r["kind"] for r in rows if r["check"] == c).most_common())))
    print("seconds for each check, middle and longest:")
    for c, s in sorted(times.items(), key=lambda x: -sum(x[1])):
        print("  %-9s %4d %5d   %d times" % (c, sorted(s)[len(s) // 2], max(s), len(s)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
