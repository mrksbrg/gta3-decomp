# Candidates for new recipes

Status: proposals, 2026-12-28. None of them is in force: `step.py` refuses them, and the owner decides which ones are adopted.
"Points" are Code Health points of single files, added up. The base is campaign/mac-05 at b3a1aefbd. The drafts of lane win are on campaign/win-try, which is never merged.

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
| H: table with one function per command | lane win | about +20.7, 11 files | 5 | builds; not played yet | open until played |
| W: table of values for a switch | lane win | about +5.7, 8 files | 4 | builds (`ControllerJoyButtons.cpp` is not in the Windows build); not played yet | open until played |
| O: is the value one of these? | lane win | +5.37, 17 files; drafted in 14 (+5.05) | 4 | builds; not played yet | open until played |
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

**What a check needs:** make the table form from the old file by a script and compare it with the new file, character by character. The script exists as a draft; it is also what writes the step.

**What stays:** cases that are almost the same become functions that are almost the same, so *Code Duplication* appears in six of the eleven files. Recipe D takes these on afterwards. `Script6.cpp` also has too many functions and needs a split.

## W: a table of values for a switch

**Need:** a `switch` whose cases only return or set a constant. Recipe T does this for the phrases of people on foot only.

**How:** one row per case label, constants copied word for word, and `FindValue(table, key, otherwise)` with the old default. A switch without a default gives back the value that the variable had.

**What a check needs:** the rows compared with the old cases on any computer; on Windows a program that calls old and new with every key, as `phrases.py` does for Recipe T.

**Not when** a case does anything else, or sits in an `#if`.

## O: is the value one of these?

**Need:** one value compared with three or more constants: 147 places in 72 files.

**How:** `id == A || id == B || id == C` becomes `IsOneOf(id, A, B, C)`; `!=` with `&&` becomes `!IsOneOf(...)`.

**What keeps the behaviour the same:** the value is a variable or a field, not something that changes when it is read. The chain may not stand beside an `&&` without brackets of its own.

**What a check needs:** write the call out again and compare it with the old text. The compiled code should be the same or nearly so.

## The drafts of lane mac

They were read, not built here.
No fault was seen in any of the five.

- **V:** the copies are safe. `logic.py` would have to follow a struct that holds values and pointers. Tried on `CarUpdatePhysics.cpp`: 8.53 to 9.22.
- **R:** `CAnimBlendNode::Update` always sets both results. `logic.py` would have to treat the fields of a local struct as variables. Tried on `FrameUpdate.cpp`: 8.81 to 9.09.
- **I:** gives variables a value at the start. On a path that leaves the variable unset, the game then saves 0 where it saved a leftover before. That is a change of behaviour, though a small one, so today's checks refuse it by design.
- **K of lane mac (table of constants):** a small program calls the old and the new function with each of the 2^32 values and compares the results. The three drafts gave the same results, and one wrong row in each was noticed.
  The tool has to be made for every machine, and has to run once with the compiler of the played build. Two rows with the same label would do both things in `CraneMilitary.cpp`, where the loop does not stop, so the tool must refuse them.
- **B (Both Halves):** the half that the played game leaves out moves to a file of its own, no word changes. The scores of the new files (6.92 to 9.68) count too, so the number of files below 10 rises.
