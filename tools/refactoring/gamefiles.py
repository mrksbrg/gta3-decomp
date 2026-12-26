#!/usr/bin/env python
"""The game's own files may not change while our tools play.

    python tools/refactoring/gamefiles.py check       # are they as they were accepted?
    python tools/refactoring/gamefiles.py accept      # they are right as they are now: note them, and keep a copy

On 2026-12-25 a planted fault made the game write its own data/waterpro.dat. Every later run drew other
water, the original build too, so the baselines "had drifted" and were recorded again. Therefore:

  - every tool that starts a game asks check() before and after it. With a file that changed nothing
    plays until somebody has put it right and said `accept`;
  - builds with a planted fault never play in the game's folder. Each worker has a full copy, private(), and
    refresh() puts it right before and after each game. The game can write models/txd.img, audio/sound.cache
    and others besides the water, so nothing is shared by a link.
"""

import hashlib
import json
import os
import re
import shutil
import sys

NOTES = os.path.join("harness_refactoring", "gamefiles.json")
OURS = re.compile(r"(re3_.*\.(exe|pdb)|harness_.*|screen_\d+\.png|userfiles|_orig_backup)$", re.I)
CRASH = "harness_crash.txt"  # the harness writes it where the game is at that moment
NEEDLESS = ("icons", "website", "readme")
LEAST = 5  # GB that stay free


class Changed(RuntimeError):
    pass


def files(folder):
    """{path from the folder on: (size, time)} of the game's own files."""
    out = {}
    for name in os.listdir(folder):
        top = os.path.join(folder, name)
        if OURS.match(name):
            continue
        if os.path.isdir(top):
            for at, _, inside in os.walk(top):
                for f in inside:
                    if f.lower() == CRASH:
                        continue
                    s = os.stat(os.path.join(at, f))
                    out[os.path.relpath(os.path.join(at, f), folder).replace("\\", "/")] = [s.st_size, s.st_mtime_ns]
        else:
            s = os.stat(top)
            out[name] = [s.st_size, s.st_mtime_ns]
    return out


def sha(path):
    with open(path, "rb") as f:
        return hashlib.sha1(f.read()).hexdigest()


def copy(a, b):
    """With its time, which refresh() compares, but not read-only: a later copy has to replace it."""
    shutil.copyfile(a, b)
    s = os.stat(a)
    os.utime(b, ns=(s.st_mtime_ns, s.st_mtime_ns))


def check(game_dir):
    """Raises Changed if a file is other than accepted. Without notes (no tool of ours has run `accept`) nothing is known."""
    path = os.path.join(game_dir, NOTES)
    if not os.path.exists(path):
        return
    with open(path) as f:
        noted = json.load(f)["files"]
    now = files(game_dir)
    odd = []
    for name in sorted(set(noted) | set(now)):
        if name not in now or name not in noted:
            odd.append(name + (" is new" if name in now else " is gone"))
        elif now[name] != noted[name][:2] and (now[name][0] != noted[name][0] or sha(os.path.join(game_dir, name)) != noted[name][2]):
            odd.append(name + " has other contents")
    if odd:
        raise Changed("the game's own files are not as they were accepted: %s. Nothing plays until that is put right "
                      "(tools/refactoring/gamefiles.py)" % "; ".join(odd[:5]))


def accept(game_dir, keep):
    """Notes the files as they are, and copies those that have changed since the last time to `keep`."""
    noted = {}
    for name, (size, when) in files(game_dir).items():
        path, kept = os.path.join(game_dir, name), os.path.join(keep, name)
        noted[name] = [size, when, sha(path)]
        if not os.path.exists(kept) or sha(kept) != noted[name][2]:
            os.makedirs(os.path.dirname(kept), exist_ok=True)
            copy(path, kept)
    path = os.path.join(game_dir, NOTES)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".tmp", "w") as f:
        json.dump({"kept": keep, "files": noted}, f, indent=0, sort_keys=True)
    os.replace(path + ".tmp", path)
    return len(noted)


def private(game_dir, folder):
    """A folder to play in that shares nothing with the game's folder. About 1.3 GB."""
    a, b = (os.path.join(os.path.normcase(os.path.realpath(p)), "") for p in (game_dir, folder))
    if a.startswith(b) or b.startswith(a):
        raise RuntimeError("%s and %s: one holds the other" % (game_dir, folder))
    want = sum(v[0] for v in own(game_dir).values()) - sum(v[0] for v in own(folder).values()) if os.path.isdir(folder) else 2 << 30
    os.makedirs(os.path.join(folder, "harness_userfiles"), exist_ok=True)
    if shutil.disk_usage(folder).free < want + (LEAST << 30):
        raise RuntimeError("no room for a copy of the game in %s" % folder)
    refresh(game_dir, folder)
    return folder


def own(folder):
    """The files of a private folder: all that the game needs."""
    return {n: v for n, v in files(folder).items() if n.split("/")[0].lower() not in NEEDLESS and not n.lower().endswith(".exe")}


def refresh(game_dir, folder):
    """Puts the copies right. Returns the names of those that were changed, gone or new."""
    want, have, odd = own(game_dir), own(folder), []
    for name in sorted(set(want) | set(have)):
        if want.get(name) == have.get(name):
            continue
        odd.append(name)
        path = os.path.join(folder, name)
        if name in want:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            copy(os.path.join(game_dir, name), path)
        else:
            os.remove(path)
    return odd


def main():
    import machine
    if len(sys.argv) != 2 or sys.argv[1] not in ("check", "accept"):
        print(__doc__)
        return 2
    if sys.argv[1] == "accept":
        keep = machine.setting("game_copy", "E:/gta3-game-copy" if os.path.isdir("E:/") else os.path.join(machine.STATE, "game-copy"))
        print("%d files noted, copies in %s" % (accept(machine.GAME_DIR, keep), keep))
    try:
        check(machine.GAME_DIR)
    except Changed as e:
        print(e)
        return 1
    print("ok" if os.path.exists(os.path.join(machine.GAME_DIR, NOTES)) else "nothing noted yet: gamefiles.py accept")
    return 0


if __name__ == "__main__":
    sys.exit(main())
