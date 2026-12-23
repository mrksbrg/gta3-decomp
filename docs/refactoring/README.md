# GTA III Code Health campaign

Take every file of re3 that a machine of ours can compile to CodeScene Code Health
**10.00**, without changing behaviour, and record which refactoring recipes that takes.
It follows the 3SX, ImageMagick and Jellyfin campaigns and is meant for a journal paper.

## Baseline (2026-12-11, cs-mcp 1.5.24)

355 of 484 source files get a score; 154 are at 10 and 201 below. The average weighted by
lines is 4.0. Data: `tools/codehealth/results/2026-12-11/`. All scores of the campaign use
cs-mcp **1.5.24**; the tools refuse another version.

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
machine may change a file. `python tools/refactoring/backlog.py status` measures progress.

## Two machines

| | Windows desktop (`win`) | MacBook (`mac`) |
| --- | --- | --- |
| Compiles | Direct3D 9 + OpenAL, and the Vanilla configuration | OpenGL + GLFW + OpenAL |
| Guard, score, build | yes | yes |
| Replay | yes | no, commits say `Replay: pending` |
| Work branches | `campaign/win-<nn>` | `campaign/mac-<nn>` |

Rules that keep them apart:

1. **A file has one owner.** `step.py` refuses the other machine's files. To move a file,
   change its row on `refactoring/campaign`, in its own commit, and pull on both sides.
2. **`refactoring/campaign` holds only replayed work.** Windows checks a Mac branch with
   `python tools/refactoring/gate.py range origin/refactoring/campaign..origin/campaign/mac-<nn>`
   and merges it only on PASS. On FAIL it names the first bad commit; the Mac fixes that.
   UNPROTECTED commits in a range are listed for the owner, not merged silently.
3. **Merge with merge commits**, never squash: the single steps are the study's data.
4. **Shared headers** belong to the owner of the `.cpp` with the same name. A step that
   needs the other machine's header waits, and is reported.
5. **The playbook is shared.** Pull before adding a recipe and push soon after. If both
   sides added a row, keep both; if both took the same ID, the later one gets a new one.
6. **Start and end of a session:** pull `refactoring/campaign` into the work branch at the
   start, push the work branch at the end. Never leave unpushed commits on a machine you
   walk away from.

Setting up the Mac: [MAC-SETUP.md](MAC-SETUP.md).

## Data for the paper

Every step is one commit with trailers (`Recipe`, `Code-Health`, `Replay`, `Machine`), so
the campaign can be analysed from `git log`. *Catalogue changes* in the playbook records
the recipes' evolution, and `replay-log.csv` the range checks.

## Tools (`tools/refactoring/`)

| Tool | Does |
| --- | --- |
| `step.py` | all checks of one step, and the commit |
| `guard.py` | literals, operators and `#if` context before and after |
| `score.py` | Code Health now vs a ref, or the smells of a file |
| `gate.py` | replay of the runs that execute the changed functions |
| `covmap.py` | builds and shows the map of runs to functions |
| `backlog.py` | a task's smells and protection; progress |
| `test_tools.py` | tests of the above, without the game |
