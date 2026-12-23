#!/usr/bin/env python3
"""Join Code Health scores (score_all.py) with harness line coverage (llvm-cov report_all.txt).
usage: join_coverage.py scores.csv report_all.txt out.csv"""
import csv, sys
scores = {r["file"]: r for r in csv.DictReader(open(sys.argv[1]))}
out = []
for l in open(sys.argv[2]):
    p = l.split()
    if len(p) < 13 or not p[0].endswith((".cpp", ".c", ".h")) or "%" not in p[9]: continue
    f = "src/" + p[0]
    lines, missed = int(p[7]), int(p[8])
    s = scores.get(f)
    out.append((f, lines, lines - missed, (lines - missed) / lines if lines else 0,
                s["score"] if s else "", s["loc"] if s else ""))
with open(sys.argv[3], "w", newline="") as fh:
    w = csv.writer(fh); w.writerow(["file", "lines", "covered", "line_cov", "score", "loc"]); w.writerows(out)
