# Draft: Recipe Y - Write the Goto Out

A proposal, not in force. It is a first step for Recipe L, never a step by itself.

**Need:** a long `switch` sets the same values in each case, but pairs of cases share their end through a `goto` into the next case. Recipe L refuses a `switch` with a `goto`,
so a list of settings stays code of 500 lines.

| File | Now | Goto written out | With the table |
|---|---|---|---|
| `AudioLogicScriptObject.cpp` | 7.36 | 6.79 | 9.84 |

2.48 points; the function goes from 512 lines to about 45 lines, the 80 sounds stand in two tables, and one (`SCRIPT_SOUND_PRETEND_FIRE_LOOP`) stays in a small `switch`.

**How:** two commits, one after the other.
1. Each `goto X;` is replaced by the lines from `X:` to the `break;` that ends them, word for word, and the labels go. A value that was just set may be written out as the constant it was set to
   (here one call read `m_nSampleIndex` right after `= SFX_RAVE_COMMERCIAL`). A comment beside a `goto` moves to its row.
2. Recipe L as it is in the playbook.

**Not when** the `goto` jumps backwards, out of the `switch`, into a loop or a block, or over the start of a variable; when step 2 is not made at once; or when the compiled code of step 1 is not identical.

**What the checks say:**
- Step 1: `guard.py` passes. clang makes the same machine code as before for both processors, at `-O3` and at `-Os`. The score falls, so the two steps need a series.
- Step 2: `step.py` accepts it as Recipe L with functions, not proven. Its table check finds each old case in its row, word for word (only the texts were compared, as always on this computer).
  No mutant was killed on the changed lines (0 of 6).

**Compared outside the game:** a small program ran the old function and the one after both steps for all 256 sound numbers and compared every value they set: 81 numbers do something, no difference.
Five planted mistakes (a sample, a distance, a priority, a function, a flag) were all noticed.

Nothing was run in the game, and nothing was compiled with the compiler of the Windows computer.

**Where else:** `AudioLogicPed.cpp` (7.65) has 11 such jumps in one `switch`, but there the `switch` stands inside a loop and uses `continue`, so Recipe L does not follow at once. Not drafted.
The other 26 `goto` lines under `src/` were only counted.

**Needs before it can be adopted:** a yes to step 1 with identical code as its only proof, and a series that may start with it.
