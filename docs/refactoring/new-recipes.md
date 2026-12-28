# Candidates for new recipes

Status: proposals, 2026-12-28. None of them is in force: `step.py` refuses them, and the owner decides which ones are adopted.
"Points" are Code Health points of single files, added up. The base is campaign/mac-05 at b3a1aefbd. The drafts of lane win are on campaign/win-try, which is never merged; they were built and played together on 2026-12-28 with the 188 games.

## What holds the files below 10 down

548 files are below 10 after round 41; they miss 618.5 points. A file can have several of these findings.

| Finding | Files |
|---|---|
| Complex Method | 361 |
| Bumpy Road Ahead | 251 |
| Large Method | 163 |
| Excess Function Arguments | 121 |
| Deep, Nested Complexity | 98 |
| Complex Conditional | 87 |
| Primitive Obsession | 77 |

## The candidates

| Candidate | Drafted in | Points gained | Files that reach 10 | Built and played | Recommendation |
|---|---|---|---|---|---|
| H: table with one function per command | lane win | +20.7, 11 files | 5 | yes: 188 of 188 games the same; they run 1,177 of the 1,278 changed places | **adopt**, once the check below is a tool; the greatest gain per file |
| W: table of values for a switch | lane win | +5.7, 8 files | 4 | yes: 188 of 188; 160 of 233 places (`ControllerJoyButtons.cpp` is not in the Windows build, no game runs `Bones.cpp`'s) | **adopt with the proof of K** of lane mac, which needs no games |
| O: is the value one of these? | lane win | +5.37, 17 files; drafted in 14 (+5.05) | 4 | yes: 188 of 188; 228 of 250 places | **adopt**; the simplest one to check |
| K of lane mac: the same idea as W, with a proof for every possible input | lane mac | +7.9 for 28 files, by a script | 10 | read, not built here; three files drafted | take W's place: its check is the better one |
| B: Both Halves, one file for each half of an `#if` pair | lane mac | about +5.1 for 5 files that keep the played half; the new files stay below 10 | 0 | read, not built here; two files drafted | open; `everybranch.py` and `splits.csv` need a rule first |
| V | lane mac | estimated 18.9 | 9 | not here | open; the tools need a change first |
| R | lane mac | estimated 8.1 | 4 | not here | open; the tools need a change first |
| I | lane mac | `Script5Save.cpp` 9.24 to 10; 128 variables in 77 files | 1 so far | not here | needs a decision of its own |

## H: a table with one function per command

**Need:** eleven script files are one `switch` over about 100 commands each. Moving single cases out by Recipe C helps little, because every case stays a branch.

**How:** each case becomes a static function that gets the script, `static int8 IsCharInControl(CRunningScript *script, int32)`. Its statements move word by word; a member gets `script->` in front.
A table pairs each command with its function, in the order of the old cases. One short function looks the command up and runs it; `default` stays what it does when nothing is found.

**What keeps the behaviour the same:** the same statements in the same order, one row per old case label, no label twice. The search reads up to about 100 rows for a command, where the old code jumped at once.

**The check:** `python tools/refactoring/commandtable.py COMMIT`. It puts the cases together again from the new file and compares them with the old switch, token by token, for every way to choose the `#if` lines. 37 planted faults are refused.
It asks for more than the first draft did: each new function has a name that the file did not use before, and a file has one switch, or both would then know each other's commands. So `Script6.cpp` needs a split first.
The other ten drafted files are the same: 907 labels.

**What no game runs:** 101 of the 1,278 changed places. Most are in `Script6.cpp` (50), `Script4.cpp` (16) and `ScriptCommands100.cpp` (9). There the check is the only proof.

**What stays:** cases that are almost the same become functions that are almost the same, so *Code Duplication* appears in six of the eleven files. Recipe D takes these on afterwards. `Script6.cpp` also has too many functions and needs a split.

## W: a table of values for a switch

**Need:** a `switch` whose cases only return or set a constant. Recipe T does this for the phrases of people on foot only.

**How:** one row per case label, constants copied word for word, and `FindValue(table, key, otherwise)` with the old default. A switch without a default gives back the value that the variable had.

**The check:** `python tools/refactoring/constants.py COMMIT`, for W and for K alike. The rows are compared with the old cases word for word, for every way to choose the `#if` lines.
Then a program with the compiler of the played build calls the old and the new lines with **every** value of the input, up to 2^32, and compares. It takes about 5 to 25 seconds a function.
With each constant of the table wrong, and with each label wrong, the program has to notice every row. On a Mac only the texts are compared (`--text`); the program runs before a round.

**What it said about the drafts:** the same for every input in eight functions of seven files, among them two of lane mac's three (`EventCrime.cpp`, `CraneMilitary.cpp`).
Two functions that the played build leaves out have only the comparison of the texts (`ControllerJoyButtons.cpp`, `WantedCrimes.cpp`).
**One draft is refused, rightly:** `ChooseRaster` in `ParticleInitialise.cpp` would now read a field of the entry for every type, also where the old code touched nothing.

**What no game runs:** `Bones.cpp` 14 of 14 places, `PedRadio.cpp` 37 of 62, `SurfaceTable.cpp` 10 of 35, `Pickups.cpp` 9 of 31, `CraneMilitary.cpp` 6 of 9, `EventCrime.cpp` 2 of 15. Here that matters little, because the program tries every input.

**Not when** a case does anything else, when the variable may be unset, or when the table would hold a variable: the switch reads it each time, the table only once.

## O: is the value one of these?

**Need:** one value compared with three or more constants: 147 places in 72 files.

**How:** `id == A || id == B || id == C` becomes `IsOneOf(id, A, B, C)`; `!=` with `&&` becomes `!IsOneOf(...)`.

**What keeps the behaviour the same:** the value is a variable or a field, not something that changes when it is read. The chain may not stand beside an `&&` without brackets of its own.

**What a check needs:** write the call out again and compare it with the old text. No such tool is finished yet; about an hour with its tests.

**What no game runs:** `FrontendBackground.cpp` 10 of 10 places, `CivilianPed.cpp` 7 of 7, `PedProcess.cpp` 5 of 74.

## The drafts of lane mac

They were read, not built here, but for K. No fault was seen in any of them. The work below is a guess, for lane win with its tools, tests and planted faults included.

- **K (table of constants):** the same idea as W, and the same check holds for both (above).
- **V (shared values in a struct):** the copies are safe. Tried on `CarUpdatePhysics.cpp`. **Needs:** `logic.py` has to follow a struct that is written in the call: put each value back where its field is read, tell an address from a copy, and refuse a field that the helper writes. **Work: 2 to 3 hours.**
  No game runs 4 of the 47 places of `MoveCarByPhysics`; all four wheels are run.
- **R (results in a struct):** `CAnimBlendNode::Update` always sets both results. Tried on `FrameUpdate.cpp`. **Needs:** `logic.py` has to treat each field of such a local struct as a variable of its own, also through the reference, and check that all are set at the start. **Work: 1 to 2 hours.**
  No game runs any of the three `...Skinned` functions in this file, and only seven games run the one with 3D velocity.
- **B (Both Halves):** the half that the played game leaves out moves to a file of its own, no word changes. The scores of the new files (6.92 to 9.68) count too, so the number of files below 10 rises.
  **Needs:** `everybranch.py` has to compare both settings of the switch after the preprocessor, and `splits.csv` has to take half a function. **Work: 1 to 2 hours.** No game runs the half that moves, by its nature; the half that stays is run almost fully.

## Kept apart: I, a value for every variable at the start

This one **changes what the game saves**, so it is no refactoring. On a path that leaves a variable unset, the old game saves whatever was left in memory, the new one 0. Today's checks refuse it by design, and it is not counted with the others.
It would need the owner's decision that such a change is wanted. Tried on `Script5Save.cpp`; 128 variables in 77 files are of this kind. Two games run the saving, and they leave 8 of the 15 places of `SaveInvisibilitySettings` out.
