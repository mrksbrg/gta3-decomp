"""What step.py refused and how long each of its checks took, from this computer's own session logs.

    python tools/refactoring/refusals.py FOLDER [--since 2026-12-26] [--out docs/refactoring/refusals-<lane>.csv]

FOLDER holds the .jsonl files of the sessions, such as ~/.claude/projects/<this project>. Only what step.py itself printed is read, and only
the name of the check, the files of src/ and the reason go into the table: the repository is public.
"""
import argparse
import collections
import csv
import json
import os
import re
import sys

SAID = re.compile(r"^(scope|[a-z][a-z ]{1,7}?) +(.*?)  \[(\d+)s\]$")
FIELDS = ["when", "result", "check", "files", "reason", "seconds"]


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


def public(reason):
    """Without paths of this computer"""
    return re.sub(r"(?:[A-Za-z]:[\\/]|/(?:Users|home|private|tmp|var)/)\S*", "PATH", reason)[:300]


def row(when, run):
    """One step: refused by the first check that says FAIL, or let through"""
    files = " ".join(sorted(set(re.findall(r"src/[\w./]+", run[0][1]))))
    bad = next(((c, w) for c, w, _ in run if w.startswith("FAIL")), None)
    return {"when": when, "result": "refused" if bad else "passed" if run[-1][0] in ("commit", "replay") else "stopped", "check": bad[0] if bad else "", "files": files,
            "reason": public(bad[1][5:].strip()) if bad else "", "seconds": run[-1][2]}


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
                    if when[:10] < since:
                        continue
                    content = [c.get("content") for c in (entry.get("message") or {}).get("content") or [] if isinstance(c, dict) and c.get("type") == "tool_result"]
                    for text in texts(content):
                        for run in runs(text):
                            key = json.dumps(run)
                            if key in seen:
                                continue  # a log that was copied, or an output that was printed again
                            seen.add(key)
                            rows.append(row(when, run))
                            for c, s in took(run).items():
                                times[c].append(s)
    return sorted(rows, key=lambda r: r["when"]), times


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("folder")
    p.add_argument("--since", default="2026-12-26")
    p.add_argument("--out")
    a = p.parse_args(argv)
    rows, times = read(a.folder, a.since)
    if a.out:
        with open(a.out, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, FIELDS, lineterminator="\n")
            w.writeheader()
            w.writerows(rows)
    print("%d steps tried: %s" % (len(rows), dict(collections.Counter(r["result"] for r in rows))))
    for c, n in collections.Counter(r["check"] for r in rows if r["check"]).most_common():
        print("  refused by %-9s %4d" % (c, n))
    print("seconds for each check, middle and longest:")
    for c, s in sorted(times.items(), key=lambda x: -sum(x[1])):
        print("  %-9s %4d %5d   %d times" % (c, sorted(s)[len(s) // 2], max(s), len(s)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
