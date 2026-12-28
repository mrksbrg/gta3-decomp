# GTA III Code Health campaign

Take every file of re3 that a machine of ours can compile to CodeScene Code Health
**10.00**, without changing behaviour, and record which refactoring recipes that takes.
It follows the 3SX, ImageMagick and Jellyfin campaigns and is meant for a journal paper.

## Baseline (2026-12-11, cs-mcp 1.5.24)

355 of 484 source files get a score; 154 are at 10 and 201 below. The average weighted by
lines is 4.0. Data: `tools/codehealth/results/2026-12-11/`.

From 2026-12-23 all scores of the campaign use cs-mcp **1.5.28**; the tools refuse another
version. All files were scored again
(`tools/codehealth/results/2026-12-23/`): 3 of 355 scores changed, and those are updated in the
*baseline* column of `backlog.csv`.

## Phases

| Phase | Files | What |
| --- | ---: | --- |
| 1 | 3 | Pilot: `Sprite.cpp`, `TrafficLights.cpp`, `Coronas.cpp` |
| 2 | 97 | At least 60% of lines replayed |
| 3 | 46 | 30-60% |
| 4 | 43 | Under 30%: new harness scenarios come first |
| 5 | 4 | Not in the replay build: another configuration must at least compile them |
| - | 8 | Compiled by no configuration we can build (PS2, RenderWare): left out |

`backlog.csv` lists the tasks, worst first within a phase. Its *owner* column says which
lane may change a file. `python tools/refactoring/backlog.py status` measures progress.
Files made by Recipe S need no row: `backlog.py` and `step.py` find them through
`splits/<lane>.csv` and give them the owner of the original (G005a, G005b, ...).

## Working in parallel

A **lane** is one working copy with one session in it, on its own branch
`campaign/<lane>-<nn>`. A computer can hold several (`lane.py`); each lane has its own
files, so lanes never edit the same code.

| Computer | Lanes | Guard, score, build | Replay |
| --- | --- | --- | --- |
| Windows desktop | `win` (integrator) | yes (Direct3D 9) | yes, for all lanes |
| Windows laptops | `lap1`, `lap2` | yes | no, commits say `Replay: pending` |
| MacBook | `mac` | yes (OpenGL) | no, commits say `Replay: pending` |

1. **A file has one owner**, the lane in `backlog.csv`; `step.py` refuses other files.
   `backlog.py deal win lap1 lap2 mac` shares out the files nobody has started. Deal only
   on `campaign/win-01`, commit it alone, and let every lane pull before going on.
2. **`campaign/win-01` is the shared branch and holds only tools, instructions and results.**
   Refactored code goes from the lane's branch to `master`, once it has passed the replay. Lane
   branches may be pushed with pending commits. Pending commits are first replayed by the desktop, all waiting lanes at once:
   `gate.py combine <lane branch>...` merges them with `master` in a test folder, builds once
   and plays every run. If that fails it replays each lane alone and names the first bad commit,
   which its own lane fixes. The results are in `<lane>-results.md` and `replay-log/`, and
   `gate.py pending` lists what still waits. A lane pushes every 30 to 50 commits, and at once
   after a split or another sensitive step. A pull request's last commit gets a check of its own.
   Between two rounds `quick.py <lane branch>...` plays only the games that reach the changed functions and ten fixed ones.
   It passes nothing: before a pull request `combine` plays all games.
3. **Few, large pull requests.** A lane works on one long-lived branch and pushes it
   regularly. It opens a pull request at roughly 200 to 300 commits, or when its files are
   finished; never one per file or function. Pull requests go to `master` on the
   fork, never to `upstream`, and the desktop replays the whole branch before one is opened.
   Merge with *Create a merge commit*, never squash: the single steps are the study's data.
4. **A shared header** belongs to the owner of the `.cpp` with the same name. A step that
   needs another lane's header waits, and is reported.
5. **Recipes are proposed by lanes and admitted by the integrator.** A lane writes
   `docs/refactoring/proposals/<lane>-<nn>-<name>.md` with the evidence the playbook asks
   for, commits it, and may go on with other functions. The integrator admits it to the
   playbook, merges it with an equivalent one, or declines it, and says so in *Catalogue
   changes*. Lanes do not read each other's open proposals: two lanes finding the same
   recipe independently is a result.
6. **Every session** pulls `campaign/win-01` at the start and pushes its branch at the
   end. No unpushed commits on a computer you walk away from.
7. **Replays compare builds on one computer only.** Every computer builds the commit in
   `BASE` itself (`gate.py init`) and records its own traces.

**The start (2026-12-23).** The lanes start beside the pilot instead of after it, so:

- A lane stops after its first five or so steps, pushes its branch and has them checked
  there, without a pull request.
- The functions in `ready-functions.csv` have at least 5 tested mutants and at least 50% of
  them killed, in a file where at least 50% of all tested mutants are killed (November 2026
  results; the three pilot files 2026-12-23). `ready.py` makes the list from the results.
  Every other function, also in files without results, may only be changed by steps whose
  compiled code is identical (`identical.py`, playbook *Identical code*); `step.py` checks it.

Setting up: [MAC-SETUP.md](MAC-SETUP.md), [WINDOWS-SETUP.md](WINDOWS-SETUP.md).

## Data for the paper

Every step is one commit with trailers (`Recipe`, `Code-Health`, `Mutants`, `Replay`,
`Lane`), so the campaign can be analysed from `git log`. *Catalogue changes* in the playbook
records the recipes' evolution. Steps of a series also carry `Series`; its goal, scores and
result, kept or undone, are in `series-log/<lane>.csv`. A step without `Series` was judged
on its own score. A deferred step keeps `Replay: pending` for good; which range
covered it, when, on which lane and with what result is in `replay-log/<lane>.csv`.
A step without tests carries `Evidence: identical code` with the compiler's version and a hash
of its flags; every comparison, also a refused one, is a row in `identical-log/<lane>.csv`.

## Tools (`tools/refactoring/`)

| Tool | Does |
| --- | --- |
| `step.py` | all checks of one step, and the commit |
| `guard.py` | literals, operators and `#if` context before and after |
| `tested.py` | how many mutants were killed on the lines a step changes |
| `series.py` | opens and closes a series: steps judged on Code Health together |
| `randoms.py` | functions where the compiler decides the order of random numbers |
| `identical.py` | compares the compiled code before and after: the evidence for functions without tests |
| `find_blocks.py` | an aid for Recipe E: blocks that can move into a function of their own with the same compiled code (Windows) |
| `gamefiles.py` | `accept` notes the game's own files once they are known to be right, and keeps a copy; every tool that plays then checks them, and stops if one changed |
| `ready.py` | rewrites `ready-functions.csv` from the mutation results |
| `splits.py` | files made by Recipe S: where the evidence for moved functions is (`splits/<lane>.csv`) |
| `score.py` | Code Health now vs a ref, or the smells of a file |
| `gate.py` | replay of the runs that execute the changed functions |
| `covmap.py` | builds and shows the map of runs to functions |
| `reach.py` | whether runs execute every line that a Recipe A or M step changes |
| `backlog.py` | a task's smells and protection; progress; sharing out files |
| `lane.py` | one more lane on this computer |
| `test_tools.py` | tests of the above, without the game |
