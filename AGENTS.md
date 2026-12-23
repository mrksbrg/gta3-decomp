# Agent instructions

This is re3, a reverse-engineered GTA III, used here for a refactoring study. Read this
before changing anything.

> **Behaviour outranks code quality and your own judgement.** A cleaner function that
> changes one frame of the game is a defect. Code that looks wrong is usually the original
> game's. Report it, do not fix it. Known ones: `docs/refactoring/suspected-bugs.md`.

## Your task

A task is one file, e.g. `G004`. In this order:

1. Read [`docs/refactoring/PLAYBOOK.md`](docs/refactoring/PLAYBOOK.md): the only changes
   you may make.
2. `git pull`, and be on your lane's branch (`campaign/<lane>-<nn>`), never on `master` or `campaign/win-01`,
   which only the integrator changes.
3. `python tools/refactoring/backlog.py show G004`: the file's smells, worst function
   first, and how much of each function the replay executes.
4. Take one function and one recipe, make the change, reread the diff, then run
   `python tools/refactoring/step.py --recipe E --function CPed::Wait --commit`.
   If it pays off only after several steps, open a *series* (playbook) and pass
   `--series <id>`: its steps are judged on Code Health together, when it is closed.
5. Repeat until the file is at 10.00 or no recipe applies.

The target is 10.00 for every file. Below it a file is never finished, only paused: say for
each function that still has a smell which one it is and why it is closed (too little tested,
several random numbers in one expression, or no recipe removes it). That is how the playbook
grows. The checks of behaviour stay the same, however close a file is. New recipes start as a proposal
(`docs/refactoring/README.md`, *Working in parallel*).

## Rules

- One recipe, one function, one commit, always through `step.py`. Never commit around a
  failed check, edit a check to pass, or use `git stash` (worktrees share it).
- Change only files your lane owns in `docs/refactoring/backlog.csv`.
- Functions in `docs/refactoring/ready-functions.csv` are protected by tests: the usual checks
  decide. Any other function of your files may be changed too, but only if the compiled code
  stays exactly the same; `step.py` finds that out by itself (playbook, *Identical code*). A
  helper extracted from a ready function counts as ready if mutants were killed on its lines.
- Do not read the playbooks of the 3SX, ImageMagick or Jellyfin campaigns.
- Follow `CODING_STYLE.md` and the style of the file: tabs, return type on its own line.
- Leave the harness hooks (`#ifdef REPLAY_HARNESS`, `src/extras/harness.*`) alone.
- Replay in batches, not per step (it is the bottleneck, and it opens game windows): commit
  with `--defer-replay`, then `gate.py range` after about 100 commits or right after a
  sensitive one. See the playbook, *Batches*. Nothing goes into `campaign/win-01`, and no
  pull request is opened, before its range has passed.
- Few, large pull requests: one long-lived branch per lane, a pull request at roughly 200 to
  300 commits or when the lane's files are finished, to `campaign/win-01` on the fork.
- Ask before pushing or opening a pull request unless the owner has said to. Never push to
  or open anything at the `upstream` remote.
- Never commit game data (`models/`, `audio/`, `data/` of a GTA III installation).

## Report

Task, score before and after, steps committed and reverted (with reasons), functions left
unprotected, suspected bugs, and which smell was left without a recipe.
