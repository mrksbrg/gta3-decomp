#!/usr/bin/env python
"""Which harness runs execute which function, from the coverage build's per-run profiles.

    python tools/refactoring/covmap.py build --cov-dir F:/gta3/harness_out/cov-2026-12-11
    python tools/refactoring/covmap.py show src/renderer/Sprite.cpp

`build` exports every run_s<K>_seed<N>.profraw of coverage_run.sh and writes one map:
file -> function -> number of code regions, and per run a bit mask of the regions it
executed. It also writes where each region is (covregions.json.gz, for reach.py). Each run's export is cached, so an interrupted build resumes. The map
belongs to the commit the coverage build was made from; functions extracted later are not
in it, and gate.py then goes by the function they came from.
"""

import argparse
import collections
import concurrent.futures
import gzip
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import machine  # noqa: E402

LLVM = r"C:\msys64\mingw64\bin"
STATE = machine.STATE
MAP = os.path.join(REPO, "docs", "refactoring", "covmap.json.gz")  # shared by all lanes


def short_name(mangled):
    """'?Name@Class@@...' -> 'Class::Name' (MSVC mangling); None for what cannot be read."""
    s = re.sub(r"^[\w.+-]+\.\w+[:;]", "", mangled)  # a static function: "Thing.cpp:?Name@@..."
    m = re.match(r"\?\?([01])((?:\w+@)+)@", s)
    if m:
        scopes = m.group(2)[:-1].split("@")[::-1]
        return "::".join(scopes + [("~" if m.group(1) == "1" else "") + scopes[-1]])
    m = re.match(r"\?((?:\w+@)+)@", s)
    if m:
        return "::".join(m.group(1)[:-1].split("@")[::-1])
    return s if re.match(r"\w+$", s) else None


def ways_of(cache):
    return os.path.splitext(cache)[0] + ".ways.json"


def export_run(job):
    raw, exe, cache = job
    if os.path.exists(cache):
        return cache
    prof = cache + ".profdata"
    subprocess.run([os.path.join(LLVM, "llvm-profdata.exe"), "merge", "-sparse", raw, "-o", prof], check=True)
    out = subprocess.run([os.path.join(LLVM, "llvm-cov.exe"), "export", exe, "-instr-profile=" + prof,
                          "-ignore-filename-regex=(vendor|librw)"], stdout=subprocess.PIPE, check=True).stdout
    # only the "functions" array is needed (the "files" part is most of the 250 MB)
    text = out[out.index(b'"functions":[') + len(b'"functions":'):].decode("utf-8", "replace")
    del out
    funcs, _ = json.JSONDecoder().raw_decode(text)
    del text
    root = REPO.replace("\\", "/").lower() + "/"
    result, places, went = collections.defaultdict(dict), collections.defaultdict(dict), collections.defaultdict(dict)
    for f in funcs:
        path = f["filenames"][0].replace("\\", "/")
        name = short_name(f["name"])
        if not path.lower().startswith(root + "src/") or not name:
            continue
        regions = [r for r in f["regions"] if r[5] == 0 and r[7] == 0]
        mask = sum(1 << i for i, r in enumerate(regions) if r[4])
        # overloads and template instances share a name: keep them apart by position
        key = "%s@%d" % (name, f["regions"][0][0])
        seen = result[path[len(root):]].get(key)  # a static function of a header is in several files
        if seen and seen[0] == len(regions):
            mask |= int(seen[1], 16)
        result[path[len(root):]][key] = [len(regions), "%x" % mask]
        places[path[len(root):]][key] = [[r[:4] for r in regions], [r[:4] for r in f["regions"] if r[5] == 0 and r[7] == 2]]
        # for ways.py: was each single condition ever true (first bit), ever false (second bit)?
        single = [b for b in f.get("branches", ()) if b[6] == 0]
        if single:
            mask = sum(((b[4] > 0) | (b[5] > 0) << 1) << 2 * i for i, b in enumerate(single))
            seen = went[path[len(root):]].get(key)
            if seen and len(seen[0]) == len(single):
                mask |= int(seen[1], 16)
            went[path[len(root):]][key] = [[b[:4] for b in single], "%x" % mask]
    # where the regions are is the same for every run of this build
    where = os.path.join(os.path.dirname(cache), "regions.json")
    if not os.path.exists(where) or os.path.getmtime(where) < os.path.getmtime(exe):
        with open("%s.%d" % (where, os.getpid()), "w") as fh:
            json.dump(places, fh)
        try:
            os.replace("%s.%d" % (where, os.getpid()), where)
        except PermissionError:  # another run's export writes the same file at this moment
            os.remove("%s.%d" % (where, os.getpid()))
    with open(ways_of(cache), "w") as fh:
        json.dump(went, fh)
    with open(cache + ".tmp", "w") as fh:
        json.dump(result, fh)
    os.replace(cache + ".tmp", cache)
    os.remove(prof)
    return cache


def build(cov_dir, exe, workers):
    parts = os.path.join(STATE, "covmap_parts")
    os.makedirs(parts, exist_ok=True)
    scenarios = [l.strip() for l in open(os.path.join(cov_dir, "scenarios.list")) if l.strip()]
    jobs = {}
    for name in sorted(os.listdir(cov_dir)):
        m = re.match(r"run_s(\d+)_seed(\d+)\.profraw$", name)
        if m:
            key = "s%s_seed%s" % m.groups()
            jobs[key] = (os.path.join(cov_dir, name), exe, os.path.join(parts, key + ".json"))
    with concurrent.futures.ProcessPoolExecutor(workers) as pool:
        list(pool.map(export_run, jobs.values()))
    files = {}
    for key, job in jobs.items():
        for path, funcs in json.load(open(job[2])).items():
            for fn, (n, mask) in funcs.items():
                e = files.setdefault(path, {}).setdefault(fn, {"regions": n, "runs": {}})
                if mask != "0":
                    e["runs"][key] = mask
    runs = {k: scenarios[int(re.match(r"s(\d+)", k).group(1)) - 1] for k in jobs}
    data = json.dumps({"runs": runs, "files": files}, sort_keys=True, separators=(",", ":")).encode()
    with open(MAP, "wb") as fh:
        fh.write(gzip.compress(data, 9))
    where = os.path.join(parts, "regions.json")
    if os.path.exists(where):
        import reach
        reach.save(json.load(open(where)))
    n = sum(len(f) for f in files.values())
    hit = sum(1 for f in files.values() for e in f.values() if e["runs"])
    print("%d runs, %d files, %d functions, %d executed by at least one run -> %s" % (len(runs), len(files), n, hit, MAP))


def load():
    with gzip.open(MAP, "rt", encoding="utf-8") as fh:
        return json.load(fh)


def entries(covmap, rel, names=None):
    """The map entries of a file, or of the functions with the given names in it."""
    fs = covmap["files"].get(rel, {})
    return {k: e for k, e in fs.items() if names is None or k.split("@")[0] in names}


def pick_runs(entry_list, at_least=4, at_most=8):
    """Greedy choice: the runs that together execute the most regions of these functions,
    then runs of other scenarios up to at_least. Returns (runs, regions hit, regions)."""
    masks, total, shift = collections.defaultdict(int), 0, 0
    for e in entry_list:
        for run, mask in e["runs"].items():
            masks[run] |= int(mask, 16) << shift
        shift += e["regions"]
        total += e["regions"]

    def bits(x):
        return bin(x).count("1")
    chosen, seen = [], 0
    while len(chosen) < at_most:
        rest = [r for r in masks if r not in chosen]
        if not rest:
            break
        used = {r.split("_")[0] for r in chosen}
        best = max(rest, key=lambda r: (bits(masks[r] & ~seen), r.split("_")[0] not in used, bits(masks[r]), r))
        if not bits(masks[best] & ~seen) and len(chosen) >= at_least:
            break
        chosen.append(best)
        seen |= masks[best]
    return chosen, bits(seen), total


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd")
    b = sub.add_parser("build")
    b.add_argument("--cov-dir", required=True)
    b.add_argument("--exe", default=os.path.join(REPO, "bin", "coverage", "re3.exe"))
    b.add_argument("--workers", type=int, default=5)
    s = sub.add_parser("show")
    s.add_argument("file")
    a = p.parse_args()
    if a.cmd == "build":
        build(a.cov_dir, a.exe, a.workers)
    elif a.cmd == "show":
        m = load()
        for fn, e in sorted(entries(m, a.file.replace("\\", "/")).items(), key=lambda x: int(x[0].split("@")[1])):
            chosen, hit, total = pick_runs([e])
            print("%-60s %3d/%3d regions, %2d runs, gate: %s" % (fn, hit, total, len(e["runs"]), " ".join(chosen) or "NONE"))
    else:
        p.print_help()
    return 0


if __name__ == "__main__":
    sys.exit(main())
