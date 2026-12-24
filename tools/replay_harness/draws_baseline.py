"""Install the baseline's draws files (<trace>.draws.csv) from two or more plays of every run.

    python tools/replay_harness/draws_baseline.py PLAY1 PLAY2 [PLAY3 ...]

Each PLAY is a folder with <run>.csv.draws.csv of the original game. A value that differs between
the plays becomes *, and gate.py accepts anything there. The original has such places: a bullet's
trail (CBulletTraces) can aim at a point that nobody has set.
"""
import hashlib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import new_runs  # noqa: E402  (also finds tools/refactoring)
from new_runs import gate  # noqa: E402


def merge(texts):
    """The lines of the first play, with * where another one has something else."""
    plays = [[l.split(",") for l in t.split("\n")] for t in texts]
    if len({len(p) for p in plays}) != 1:
        raise ValueError("the plays have different numbers of frames")
    return "\n".join(",".join(v[0] if len(set(v)) == 1 else "*" for v in zip(*rows)) for rows in zip(*plays))


def main(folders):
    runs, _ = new_runs.wanted()
    for run, scenario in sorted(runs.items()):
        name = run + ".csv" + gate.DRAWS
        texts = [open(os.path.join(f, name)).read() for f in folders if os.path.exists(os.path.join(f, name))]
        if len(texts) < 2:
            raise SystemExit("%s: played %d times, two needed" % (run, len(texts)))
        text = merge(texts)
        key = "%s_%s_f%d.csv" % (run, hashlib.sha1(scenario.encode()).hexdigest()[:8], gate.FRAMES)
        with open(os.path.join(gate.BASE_DIR, key + gate.DRAWS), "w") as f:
            f.write(text)
        frames = sum("*" in l for l in text.split("\n"))
        if frames:
            print("%s: %d frames differ in the original itself" % (run, frames))
    print("%d draws files installed" % len(runs))


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    main(sys.argv[1:])
