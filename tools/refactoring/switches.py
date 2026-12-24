#!/usr/bin/env python
"""Do the changed files still compile when other switches of config.h are set?

    python tools/refactoring/switches.py                       # HEAD against the unmodified game
    python tools/refactoring/switches.py origin/campaign/mac-04
    python tools/refactoring/switches.py HEAD --base origin/master

The other checks see only what the normal build compiles. A helper that uses a member which
exists only with FREE_CAM, or a call that took the place of an `if` with an `else` behind an
#ifndef, is right in that build and breaks another one. This check compiles every changed .cpp
file without output for each set of switches below, before and after, and lists the errors that
are new. An error that the old code has too is no fault of the campaign and is not counted.

It needs the compiler of this copy's last build (Windows), and takes about a minute. It changes
nothing outside build/switches. A file that a split made has no older version, so check its errors
by hand. It proves nothing about how those other builds behave, only that they compile.

Exit code 0 = no new errors, 1 = some, 2 = setup error.
"""

import argparse
import concurrent.futures
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import identical  # noqa: E402
import machine  # noqa: E402

WORK = machine.cache("switches")
START = "c6cbc7f8d325923cc58fac69e95306f431d29767"  # the last commit before the campaign; every lane contains it
END = "#endif // VANILLA_DEFINES"
# name: (switches to turn off, switches to turn on)
SETS = {
    "without FIX_BUGS": ("FIX_BUGS REPLAY_HARNESS", ""),
    "with the ports from Vice City": ("", "VC_PED_PORTS NEW_WALK_AROUND_ALGORITHM PEDS_REPORT_CRIMES_ON_PHONE"),
    "without extras": (
        "PED_SKIN FREE_CAM RADIO_SCROLL_TO_PREV_STATION RADIO_OFF_TEXT HUD_ENHANCEMENTS TRIANGULAR_BLIPS "
        "ANIMATE_PED_COL_MODEL CANCELLABLE_CAR_ENTER CAMERA_PICKUP AUDIO_REFLECTIONS IMPROVED_CAMERA "
        "KANGAROO_CHEAT ALLCARSHELI_CHEAT ALT_DODO_CHEAT BIND_VEHICLE_FIREWEAPON EXPLODING_AIRTRAIN "
        "GTA_PS2_STUFF ASPECT_RATIO_SCALE PROPER_SCALING FIX_SPRITES FIX_RADAR USE_TIME_SCALE_FOR_AUDIO "
        "ATTACH_RELEASING_SOUNDS_TO_ENTITIES PAUSE_RADIO_IN_FRONTEND PS2_AUDIO_CHANNELS MULTITHREADED_AUDIO "
        "AUDIO_CACHE", ""),
    "with unused extras": ("", "PC_PARTICLE VC_RAIN_NERF PS2_HUD BETA_SLIDING_TEXT XBOX_SUBTITLES SIMPLIER_MISSIONS "
                               "MONEY_MESSAGES PS2_CAM_TRANSITION REMOVE_TREADABLE_PATHFIND PS2_ALTERNATIVE_CARSPLASH"),
    "master build": ("", "MASTER"),
}


def git(*args):
    p = subprocess.run(["git", "-C", machine.REPO] + list(args), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode:
        raise RuntimeError("git %s: %s" % (args[0], p.stderr.decode(errors="replace").strip()))
    return p.stdout


def switch(text, off, on):
    """config.h with these switches off and on; MASTER has to stand at the top."""
    for n in off:
        text, k = re.subn(r"(?m)^([ \t]*#[ \t]*define %s\b)" % n, r"//\1", text)
        if not k:
            raise RuntimeError("config.h does not define %s" % n)
    for n in on:
        line = "#ifndef %s\n#define %s\n#endif\n" % (n, n)
        if n == "MASTER":
            text = line + text
        elif END in text:
            text = text.replace(END, END + "\n" + line)
        else:
            raise RuntimeError("config.h has no line '%s'" % END)
    return text


def unpack(commit, where):
    data = git("archive", commit, "src")
    for name, (off, on) in SETS.items():
        d = os.path.join(WORK, name.replace(" ", "_"), where)
        os.makedirs(os.path.join(d, "build"))
        with tarfile.open(fileobj=io.BytesIO(data)) as t:
            # our own commit; Python before 3.8 knows no filter
            t.extractall(d, **({"filter": "data"} if hasattr(tarfile, "data_filter") else {}))
        path = os.path.join(d, "src", "core", "config.h")
        with open(path, encoding="latin-1") as f:
            text = f.read()
        with open(path, "w", encoding="latin-1") as f:
            f.write(switch(text, off.split(), on.split()))


def errors(cc, name, where, rel):
    """[(file, line, error)], or None if there is no such file."""
    d = os.path.join(WORK, name.replace(" ", "_"), where)
    path = os.path.join(d, rel)
    if not os.path.exists(path):
        return None
    p = subprocess.run('"%s" /nologo /Zs %s /Tp"%s"' % (cc.exe, cc.options(rel), path), cwd=os.path.join(d, "build"),
                       env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    text = p.stdout.decode("mbcs", "replace")
    found = re.findall(r"([\w.]+)\((\d+)(?:,\d+)?\) ?: (?:fatal )?error (C\d+: [^\r\n]*)", text)
    return found or ([(rel, "0", text.strip()[-200:])] if p.returncode else [])


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("tip", nargs="?", default="HEAD")
    p.add_argument("--base", default=START, help="default: the last commit before the campaign")
    p.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    a = p.parse_args()
    cc = identical.Compiler()
    cc.learn([], a.tip)
    shutil.rmtree(WORK, ignore_errors=True)
    unpack(a.tip, "after")
    unpack(a.base, "before")
    changed = git("diff", "--name-only", "--diff-filter=d", a.base, a.tip, "--", "src").decode().split()
    files = [f for f in changed if f.endswith(".cpp") and cc.compiles(f)]

    def one(job):
        after = errors(cc, job[0], "after", job[1])
        return job, after, errors(cc, job[0], "before", job[1]) if after else []
    new = 0
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
        for (name, rel), after, before in pool.map(one, [(n, f) for n in SETS for f in files]):
            known = {e[2] for e in before or []}
            for e in after or []:
                if e[2] not in known:
                    new += 1
                    print("%s, %s:%s: %s%s" % (name, rel, e[1], e[2], "" if before is not None else " (no older version)"))
    print("%d files, %d sets of switches, %d new errors" % (len(files), len(SETS), new))
    return 1 if new else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except RuntimeError as e:
        print("switches.py: %s" % e, file=sys.stderr)
        sys.exit(2)
