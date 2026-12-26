"""Install the baseline's draws files (<trace>.draws.csv) and third files (<trace>.state.csv, of plays with
-harness-state) from two or more plays of every run.

    python tools/replay_harness/draws_baseline.py PLAY1 PLAY2 [PLAY3 ...]

Each PLAY is a folder with <run>.csv.draws.csv and <run>.csv.state.csv of the original game. A value that differs between
the plays becomes *, and gate.py accepts anything there. The original has such places: a bullet's
trail (CBulletTraces) can aim at a point that nobody has set. Every * in a third file needs a reason in
tools/replay_harness/README.md.
"""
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
    os.makedirs(gate.STATE_DIR, exist_ok=True)
    for suffix, place in ((gate.DRAWS, gate.BASE_DIR), (gate.STATE_FILE, gate.STATE_DIR)):
        install(folders, runs, suffix, place)


def install(folders, runs, suffix, place):
    for run, scenario in sorted(runs.items()):
        name = run + ".csv" + suffix
        texts = [open(os.path.join(f, name)).read() for f in folders if os.path.exists(os.path.join(f, name))]
        if len(texts) < 2:
            raise SystemExit("%s: played %d times, two needed" % (run, len(texts)))
        text = merge(texts)
        with open(os.path.join(place, os.path.basename(gate.base_of(run, scenario)) + suffix), "w") as f:
            f.write(text)
        frames = sum("*" in l for l in text.split("\n"))
        if frames:
            columns = {n for l in text.split("\n") for n, v in zip(text.split("\n")[0].split(","), l.split(",")) if v == "*"}
            print("%s%s: %d frames differ in the original itself (%s)" % (run, suffix, frames, ", ".join(sorted(columns))))
    print("%d files %s installed" % (len(runs), suffix))


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    main(sys.argv[1:])
