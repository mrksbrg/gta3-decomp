#!/usr/bin/env python
"""One command for a long mutation run from a prepared plan, on any Windows machine.

    python tools/mutation/night.py lap1 --minutes 10     # trial: how fast is this machine?
    python tools/mutation/night.py lap1                  # until its list is done
    python tools/mutation/night.py all                   # one machine does every list
    python tools/mutation/night.py calls near10 cam win hangs  # several lists, one after the other

The plan (tools/mutation/plans/<date>/) has one file list per machine, in order of
priority: the files closest to Code Health 10 first (`near10`: those at 7 or more, for the
desktop), and prepared.zip: which harness runs execute which line, and every mutant. They
were made from the game code of commit SOURCE, so LLVM is not needed here.

`calls` (calls.py) puts arguments in the wrong place at the calls that Recipe A would change.
Its results are kept apart, in calls.jsonl.

Two lists are retests, with their own .zip and .ids. `cam`: the mutants of Cam.cpp that
survived or were not reached before and that the runs added on 2026-12-23 reach (only those
runs). `hangs`: the kills that rest on one single hang or early end, which the unmutated game
can also do; hangs.moved gives the earlier IDs of those counted with other line endings.
--collect adds the files' earlier results, so that they stay complete.

The run works in its own copy next to this one (<repo>-mutation, a git worktree at the
newest commit of this branch or campaign/win-01 whose src/ is still that of SOURCE), and
everything it needs is put there before the first list starts. So refactoring, merging and
fetching here can go on, also after campaign/win-01 has refactored files. Stopping it (Ctrl+C) loses at most the mutants being tested: the same command goes on
where it stopped. Each file is finished before the next is begun. The runner stops itself
when the unmutated source no longer builds or no game starts.

A list name may carry a number: `queue:150 queue` tests at most 150 of the mutants on executed
lines of every file, drawn at random, and then the rest of them. `queue` has all files of the plan.
A file <list>.again in the plan names mutants whose first result does not count, for example because
the computer stood still: they are left out of the scores and tested once more by the next start.
--status and --collect name every lane that stopped before its list was done.
`queue:again` tests only the mutants of queue.again. `queue:150/near10+win` takes of these only the files that are in near10 or win too.
--from and --until ("2026-12-25 08:00") wait for a time and stop at one.

Pausing it for something that needs a quiet computer, such as a round of replays:

    python tools/mutation/night.py --pause      # returns when every lane has finished its mutant
    python tools/mutation/night.py --resume

The pause lasts until --resume or until the program that asked for it has ended: the process PID with `--for PID`,
otherwise the program from which this was called, behind all shells and scripts. It never ends by the clock. In no case does it end while a tool that compares or records games plays one, and a lane also waits
when nobody has asked for a pause but such a game is on.

Results: <repo>-mutation/build/mutation/<date>-<list>/results_lane*.jsonl and report.md.
"""

import argparse
import collections
import datetime
import glob
import json
import os
import random
import re
import shutil
import subprocess
import sys
import time
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "refactoring"))
import gate  # noqa: E402
import machine  # noqa: E402
import run  # noqa: E402

DATE = "2026-12-23"
SOURCE = "c00f8a95"
PLAN = os.path.join(HERE, "plans", DATE)


def prepared_zip(name):
    own = os.path.join(PLAN, name + ".zip")
    return own if os.path.exists(own) else os.path.join(PLAN, "prepared.zip")


def only_ids(name):
    """The mutants of a retest list, or None for all."""
    path = os.path.join(PLAN, name + ".ids")
    return set(open(path).read().split()) if os.path.exists(path) else None


def earlier_ids(name):
    """{ID in a retest list: the ID its mutant had in the earlier results}, where they differ."""
    path = os.path.join(PLAN, name + ".moved")
    return json.load(open(path)) if os.path.exists(path) else {}


def git(*args, cwd=machine.REPO):
    return subprocess.run(["git"] + list(args), cwd=cwd, stdout=subprocess.PIPE, universal_newlines=True)


def again_file(name):
    return os.path.join(PLAN, name + ".again")


def lane_commands(tree):
    """The command lines of the run in this copy, or None if they cannot be read."""
    text = subprocess.run(["powershell", "-NoProfile", "-Command", "Get-CimInstance Win32_Process -Filter \"Name like 'python%'\" | "
                           "ForEach-Object { $_.CommandLine }"], stdout=subprocess.PIPE, universal_newlines=True)
    if text.returncode:
        return None
    here = os.path.abspath(tree).replace("\\", "/") + "/tools/mutation/run.py"  # a relative path would find no lane: "quiet"
    return [l for l in text.stdout.replace("\\", "/").split("\n") if here.lower() in l.lower()]


def lanes_in(commands):
    return {m.group(1) for m in (re.search(r"--lane (\d+)", l) for l in commands) if m}


def stopped_lanes(out, commands):
    """[text] for each lane of a list that stopped before it was done: its log says so, or the
    list's other lanes are at work and it is not."""
    here = [l for l in commands or [] if "--out %s " % out.replace("\\", "/") in l]
    running, found = lanes_in(here), []
    for path in sorted(glob.glob(os.path.join(out, "lane*.log"))):
        k = re.search(r"(\d+)\.log$", path).group(1)
        with open(path, errors="replace") as f:
            lines = f.read().split("\n")
        last = ([l for l in lines if l.strip()] or ["nothing in its log"])[-1]
        said = re.search(r"STOPPED|; stopping$|^clean build failed", last)
        if k not in running and (said or running and not last.endswith(": finished")):
            when = time.strftime("%d %b %H:%M", time.localtime(os.path.getmtime(path)))
            last = re.sub(r"\b[A-Za-z]:[\\/](?:[^\\/:*?\"<>|\r\n]+[\\/])*", "", last.strip())  # published: no folders of this computer
            found.append("STOPPED LANE %s at %s: %s" % (k, when, last[:200]))
    return found


def rows(out, again=()):
    """The results so far, without mutants that no run reaches (they take no time)."""
    names = [n for n in sorted(os.listdir(out)) if re.match(r"results_lane\d+\.jsonl$", n)] if os.path.isdir(out) else []
    result = []
    for n in names:
        with open(os.path.join(out, n)) as f:
            result += [r for r in map(json.loads, f) if r["status"] != "no_coverage"]
    return run.settled(result, again)


def progress(out, name, lanes):
    done, total = rows(out, run.read_ids(again_file(name))), 0
    files, ids = open(os.path.join(PLAN, name + ".txt")).read().split(), only_ids(name)
    with zipfile.ZipFile(prepared_zip(name)) as z:
        cover = json.loads(z.read("coverage_map.json").decode())["files"]
        for f in files:
            mutants = json.loads(z.read("mutants_%s.json" % os.path.basename(f)).decode())
            total += sum(1 for m in mutants if cover[f].get(str(m["line"])) and (ids is None or m["id"] in ids))
    print("%d of %d mutants tested" % (len(done), total))
    if done:
        speed = lanes * 3600 / (sum(r["seconds"] for r in done) / len(done))
        print("speed with %d lanes: about %.0f mutants an hour (desktop: 657), %.1f h for the rest"
              % (lanes, speed, (total - len(done)) / speed))


def earlier_results():
    """The newest recorded results of every file, as lines."""
    found = {}
    for path in sorted(glob.glob(os.path.join(HERE, "results", "*", "results.jsonl")), key=os.path.dirname):
        here = collections.defaultdict(list)
        with open(path) as f:
            for l in f:
                here[json.loads(l)["file"]].append(l)
        found.update(here)
    return [l for ls in found.values() for l in ls]


def with_earlier(lines, earlier, files, moved=None):
    """The results of a retest, and before them those of its files that it did not repeat."""
    again = {(moved or {}).get(i, i) for i in (json.loads(l)["id"] for l in lines)}
    old = [l.strip() for l in earlier if l.strip()]
    return [l for l in old if json.loads(l)["file"] in files and json.loads(l)["id"] not in again] + lines


def without_folders(line):
    """A result as it may be published: a message of the compiler names files of this computer, and only what comes
    from the copy's own folder on (`gta3-mutlane0\\src\\...`) says something to others."""
    return re.sub(r"\b[A-Za-z]:(?:(?:\\\\)+|\\|/)(?:[^\\/:*?\"<>|\r\n]+(?:(?:\\\\)+|\\|/))*?(?=[^\\/:*?\"<>|\s]*-mutlane\d)", "", line)


def collect(out, name, stopped=()):
    """Copies the results to tools/mutation/results/ of this copy, ready to commit."""
    # the last folder by name counts for a file: a retest after the results it completes
    dest = os.path.join(HERE, "results", "%s-%s%s" % (DATE, "" if only_ids(name) is None else "retest-", name))
    os.makedirs(dest, exist_ok=True)
    # faulty calls say nothing about the rest of their files: another name, read by callcheck.py
    target = "calls.jsonl" if name == "calls" else "results.jsonl"
    lines = []
    for n in sorted(os.listdir(out)):
        if re.match(r"results_lane\d+\.jsonl$", n):
            lines += [l for l in open(os.path.join(out, n)).read().splitlines() if l.endswith("}")]  # it may be writing
    text = {json.dumps(json.loads(l), sort_keys=True): l for l in lines}
    lines = [text[json.dumps(r, sort_keys=True)] for r in run.settled(map(json.loads, lines), run.read_ids(again_file(name)))]
    if only_ids(name) is not None:
        lines = with_earlier(lines, earlier_results(), open(os.path.join(PLAN, name + ".txt")).read().split(),
                             earlier_ids(name))
    with open(os.path.join(dest, target), "w", newline="\n") as f:
        f.write("".join(without_folders(l) + "\n" for l in lines))
    for n in ("report.md", "baseline_drift.json"):
        if os.path.exists(os.path.join(out, n)):
            shutil.copyfile(os.path.join(out, n), os.path.join(dest, n))
    note = os.path.join(dest, "stopped-lanes.txt")
    if stopped:
        with open(note, "w", newline="\n") as f:
            f.write("".join(l + "\n" for l in stopped))
    elif os.path.exists(note):
        os.remove(note)
    print("copied to " + dest)


def check_positions(tree, prepared, files):
    """Mutants are byte offsets: with other line endings every one would hit the wrong text."""
    for f in files:
        with open(os.path.join(tree, f), "rb") as h:
            data = h.read()
        with open(os.path.join(prepared, "mutants_%s.json" % os.path.basename(f))) as h:
            for m in json.load(h):
                if data[m["offset"]:m["offset"] + m["length"]] != m["original"].encode("latin-1"):
                    raise SystemExit("%s: mutant %s is not at its place. The lists need CRLF line endings "
                                     "(git config core.autocrlf true, then check out again)" % (f, m["id"]))


def start_commit():
    """The newest commit whose src/ the mutants fit. It stays an ancestor of campaign/win-01
    when that gets refactored files, so a run can be started or resumed at any time."""
    src = git("rev-parse", SOURCE + ":src").stdout
    refs = [r for r in ("HEAD", "origin/campaign/win-01") if git("rev-parse", "--verify", "--quiet", r).returncode == 0]
    for commit in git("rev-list", "--date-order", *refs).stdout.split():
        if git("rev-parse", commit + ":src").stdout == src:
            return commit
    raise SystemExit("no commit of HEAD or origin/campaign/win-01 (git fetch origin) has the src/ of %s" % SOURCE)


def bring_tools(tree):
    """The game code of the copy is old, its runner must not be: it needs pauses, for example."""
    for folder in ("mutation", "refactoring"):
        for path in glob.glob(os.path.join(HERE, "..", folder, "*.py")):
            shutil.copyfile(path, os.path.join(tree, "tools", folder, os.path.basename(path)))


DRIVER = "src/extras/harness.cpp"  # the test driver: no mutant is in it


def no_windows(text):
    """The driver of the plan's game code, changed so that a failed assertion ends the run as a crash.
    Without this a window waits for a click, and a click on Ignore lets the game go on. The hook is
    that of today's driver; in a run without a failed assertion it does nothing."""
    today = open(os.path.join(HERE, "..", "..", DRIVER), encoding="utf-8").read()
    first = today.index("// A failed assertion opens a window")
    last = today.index("\n}\n", today.index("HookMessageBox(void)", first)) + 3
    place, start = "LONG WINAPI\nHarnessCrashFilter(", "SetUnhandledExceptionFilter(HarnessCrashFilter);\n"
    if text.count(place) != 1 or text.count(start) != 1:
        raise SystemExit("the driver of %s is not as expected: %s" % (SOURCE, DRIVER))
    at = text.rindex("static ", 0, text.index(place) + 1)
    text = text[:at] + today[first:last] + "\n" + text[at:]
    return text.replace(start, start + "\t\tHookMessageBox();\n")


def bring_driver(tree):
    path = os.path.join(tree, *DRIVER.split("/"))
    with open(path, encoding="utf-8") as f:
        text = no_windows(f.read())
    with open(path, "w", encoding="utf-8", newline="\r\n") as f:
        f.write(text)


AGAIN = -1


def split_name(text):
    """"queue:150" -> ("queue", 150); 0 = all of its mutants, AGAIN those of `queue:again`."""
    name, _, most = text.partition("/")[0].partition(":")
    return name, AGAIN if most == "again" else int(most or 0)


def files_of(text, files):
    """Of the files of the list "queue:150/near10+win" those that are in near10 or win too; without `/` all.
    One list alone, "queue:50/noscore", also gives the order."""
    others = [o for o in text.partition("/")[2].split("+") if o]
    wanted = [f for o in others for f in open(os.path.join(PLAN, o + ".txt")).read().split()]
    if len(others) == 1:
        return [f for f in wanted if f in files]
    return [f for f in files if f in wanted] if others else files


def draw(prepared, files, most, seed=1):
    """The ids of at most `most` mutants on executed lines per file. A larger number contains
    a smaller one's."""
    with open(os.path.join(prepared, "coverage_map.json")) as f:
        cover = json.load(f)["files"]
    ids = []
    for f in files:
        with open(os.path.join(prepared, "mutants_%s.json" % os.path.basename(f))) as h:
            reached = [m["id"] for m in json.load(h) if cover.get(f, {}).get(str(m["line"]))]
        random.Random("%d:%s" % (seed, f)).shuffle(reached)
        ids += reached[:most]
    return ids


def moment(text):
    return datetime.datetime.strptime(text, "%Y-%m-%d %H:%M").timestamp() if text else 0


def unpack(tree, name, most=0):
    """Puts a list and its mutants in the copy: from then on this copy may change."""
    prepared = os.path.join(tree, "build", "mutation", DATE + ("-prepared" if prepared_zip(name).endswith("prepared.zip") else "-" + name + "-prepared"))
    with zipfile.ZipFile(prepared_zip(name)) as z:
        z.extractall(prepared)
    files = open(os.path.join(PLAN, name + ".txt")).read().split()
    check_positions(tree, prepared, files)
    ids = None
    if only_ids(name) is not None:
        ids = os.path.join(prepared, name + ".ids")
        shutil.copyfile(os.path.join(PLAN, name + ".ids"), ids)
    elif most == AGAIN:
        ids = os.path.join(prepared, name + "-again.ids")
        again = run.read_ids(again_file(name))
        files = [f for f in files if any(i.startswith(f + ":") for i in again)]
        with open(ids, "w") as f:
            f.write("\n".join(sorted(again)))
    elif most:
        ids = os.path.join(prepared, "%s-%d.ids" % (name, most))
        with open(ids, "w") as f:
            f.write("\n".join(draw(prepared, files, most)))
    return prepared, files, ids


def refresh(out, prepared):
    """A list that was begun with an older plan: the runner keeps the map it began with, which
    lacks files added since. The results so far stay."""
    path = os.path.join(out, "coverage_map.json")
    if os.path.exists(path):
        with open(path) as f, open(os.path.join(prepared, "coverage_map.json")) as g:
            if json.load(f) == json.load(g):
                return
        shutil.copyfile(os.path.join(prepared, "coverage_map.json"), path)


BETWEEN = re.compile(r"(python\w*|py|bash|sh|dash|zsh|cmd|powershell|pwsh|env|timeout|tee|git|mintty|winpty|conhost)(\.exe)?$", re.I)
NOBODY = re.compile(r"(explorer|services|svchost|wininit|winlogon|system.*)(\.exe)?$", re.I)  # these never end


def processes():
    """{process: (its parent, name)}"""
    text = subprocess.run(["powershell", "-NoProfile", "-Command", "Get-CimInstance Win32_Process | "
                           "ForEach-Object { \"$($_.ProcessId) $($_.ParentProcessId) $($_.Name)\" }"], stdout=subprocess.PIPE, universal_newlines=True, errors="replace")
    return {int(m.group(1)): (int(m.group(2)), m.group(3).strip()) for m in re.finditer(r"(?m)^(\d+) (\d+) (.+)$", text.stdout)}


def who_asks(all_, me):
    """The program that this command serves, or None: the nearest one above it that is no shell and no script. The shell itself
    may end with the command, long before the quiet is over."""
    seen = set()
    while me in all_ and me not in seen:
        seen.add(me)
        above, name = all_[me]
        if NOBODY.match(name):
            return None
        if not BETWEEN.match(name):
            return me
        me = above
    return None


def pause(tree, wait=900, owner=""):
    """Asks the running lanes to stop between two mutants and waits until all have. Returns
    whether the computer is quiet. The coordinator itself (baselines, the check at the end)
    does not pause: then this waits for `wait` seconds at most and says so."""
    folder = os.path.join(tree, "build", "mutation")
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, "PAUSE"), "w") as f:
        f.write(str(owner or ""))
    until = time.time() + wait
    while time.time() < until:
        running = lanes_running(tree)
        quiet = {n[len("PAUSED_lane"):] for n in os.listdir(folder) if n.startswith("PAUSED_lane")}
        if running is not None and running <= quiet:
            return True
        time.sleep(1)
    return False


def lanes_running(tree):
    """The numbers of the lanes at work, "" for a coordinator without lanes (it is busy itself)."""
    mine = lane_commands(tree)
    if mine is None:
        return None
    return lanes_in(mine) or ({""} if mine else set())


def resume(tree):
    path = os.path.join(tree, "build", "mutation", "PAUSE")
    if os.path.exists(path):
        os.remove(path)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    known = sorted(n[:-4] for n in os.listdir(PLAN) if n.endswith(".txt"))
    p.add_argument("lists", nargs="*", metavar="list", help=", ".join(known))
    p.add_argument("--minutes", type=float, default=0, help="stop each list after this time (0 = when it is done)")
    p.add_argument("--lanes", type=int, default=machine.GAMES, help="builds and games at once (default: parallel_games)")
    p.add_argument("--prepare-only", action="store_true", help="make the copy and check it, start nothing")
    p.add_argument("--from", dest="begin", help="wait until YYYY-MM-DD HH:MM, when all is prepared")
    p.add_argument("--until", help="stop at YYYY-MM-DD HH:MM")
    p.add_argument("--of", help="with --status and --collect: the copy that runs, if not <repo>-mutation")
    p.add_argument("--status", action="store_true", help="progress and speed, also while it runs")
    p.add_argument("--collect", action="store_true", help="copy the results to tools/mutation/results/")
    p.add_argument("--pause", action="store_true", help="wait until every lane is quiet")
    p.add_argument("--for", dest="owner", type=int, help="with --pause: the process that needs the quiet")
    p.add_argument("--resume", action="store_true")
    a = p.parse_args()

    tree = machine.REPO + "-mutation"
    if a.pause or a.resume:
        if a.resume:
            resume(tree)
        elif not (a.owner or who_asks(processes(), os.getpid())):
            p.error("nobody is found who needs the quiet: name the process with --for PID")
        elif not pause(tree, owner=a.owner or who_asks(processes(), os.getpid())):
            print("not quiet: a list is just starting or ending")
            return 1
        print("quiet" if a.pause else "goes on")
        return 0
    if not a.lists or set(split_name(n)[0] for n in a.lists) - set(known):
        p.error("which list? There are " + ", ".join(known))
    out = {n: os.path.join(tree, "build", "mutation", "%s-%s" % (DATE, split_name(n)[0])) for n in a.lists}
    if a.status or a.collect:
        tree = os.path.abspath(a.of or tree)
        commands = lane_commands(tree)
        for n in dict.fromkeys(split_name(n)[0] for n in a.lists):
            out[n] = os.path.join(tree, "build", "mutation", "%s-%s" % (DATE, n))
            if not os.path.isdir(out[n]):
                print(n + ": not begun")
                continue
            stopped = stopped_lanes(out[n], commands)
            if a.collect:
                collect(out[n], n, stopped)
            print(n, end=": ")
            progress(out[n], n, a.lanes)
            for text in stopped:
                print("%s: %s" % (n, text))
        return 0
    if os.path.exists(tree):
        git("checkout", "--quiet", "--", "tools", DRIVER, cwd=tree)  # what bring_tools() and bring_driver() put there
    gate.prepare_worktree(tree, start_commit())
    if git("status", "--porcelain", "--", "src", cwd=tree).stdout.strip():
        raise SystemExit("%s has changes in src/" % tree)
    bring_tools(tree)
    bring_driver(tree)
    ready = {n: unpack(tree, *split_name(n)) for n in a.lists}
    ok, errors, _ = machine.build(tree, regenerate=True)
    if not ok:
        raise SystemExit("the build failed: %s" % errors[:3])
    for n in a.lists:
        print("%s: %d files, %d lanes, results in %s" % (n, len(ready[n][1]), a.lanes, out[n]))
    if a.prepare_only:
        return 0
    if a.begin:
        print("starts at " + a.begin, flush=True)
        while time.time() < moment(a.begin):
            time.sleep(min(30, max(0.1, moment(a.begin) - time.time())))
    if not lanes_running(tree):  # a lane that was stopped while paused leaves its mark: the next pause would take it for quiet
        for m in glob.glob(os.path.join(tree, "build", "mutation", "PAUSED_lane*")):
            os.remove(m)
    worst = 0
    for n in a.lists:
        if a.until and time.time() > moment(a.until):
            break
        prepared, files, ids = ready[n]
        files = files_of(n, files)
        try:
            machine.need_space()
        except RuntimeError as e:
            print("STOPPED before %s: %s" % (n, e), flush=True)
            return 5
        refresh(out[n], prepared)
        cmd = [sys.executable, "-u", os.path.join(tree, "tools", "mutation", "run.py"), "--game-dir", machine.GAME_DIR,
               "--prepared", prepared, "--sample", "0", "--file-by-file", "--lanes", str(max(a.lanes, 2)),
               "--hours", str(a.minutes / 60), "--until", str(moment(a.until)), "--out", out[n]] + (["--only-ids", ids] if ids else []) + (
                   ["--again", again_file(split_name(n)[0])] if os.path.exists(again_file(split_name(n)[0])) else []) + ["--files"] + files
        # a list that stops early does not stop the next: each starts with a check of the clean build
        rc = subprocess.run(cmd, cwd=tree).returncode
        print("%s: exit code %d" % (n, rc), flush=True)
        progress(out[n], split_name(n)[0], a.lanes)
        worst = worst or rc
    return worst

if __name__ == "__main__":
    sys.exit(main())
