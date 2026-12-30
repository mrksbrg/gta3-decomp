# Draft: Recipe Z - Look the Row Up

A proposal, not in force. It is Recipe L for a `switch` that has more code behind it.

**Need:** a long `switch` only picks constants, and the function then goes on with them. In Recipe L each row that is found has to leave the function, so it can't be used here.

| File | Now | After | What moves |
|---|---|---|---|
| `AudioLogicFrontEnd.cpp` | 8.55 | 9.51 | 44 menu and pickup sounds with a sample and four flags |
| `PolRadioSuspect.cpp` | 8.36 | 9.68 | the police's word for each car model |

Together 2.28 points. A search through the files below 10 found four more functions with at least four such cases and nothing but such cases, or nearly:
`DrawIconBackdrop`, `AddPedInCar`, `CSpecialFX`'s `Render` and `Render` in `postfx.cpp`. None of them was drafted.

**How:**
1. The struct and the table of Recipe L, constants copied word for word, one row for each label. An `#if` around cases stands around their rows.
2. One `static` function that returns a pointer to the row, or `nil`: `static const tFrontEndSound *FindFrontEndSound(int16 sound)`.
3. `nil` takes the place of the old `default`. What stood behind the `switch` stays where it is.
4. Cases that do more than set constants stay in a smaller `switch` behind `else`, with their `#if` lines unchanged.
5. If a few cases change more values than the others (the colours of eight cars here), those go into a helper with a struct, as in Recipe R. A case that ran on into the next one then gets the row of the case that it ran into.

**Not when** a case reads a variable, a value stays unset for some row, or the old code changed something before it found out that no case fits.

**What the checks say:** scope and `guard.py` pass, and both files compile without a new warning. The table check refuses both files because of the new function ("other functions than before"),
so the later checks did not run.

**Compared outside the game:** a small program ran the old and the new function side by side.
- `ProcessFrontEnd`: 6,045 rows of three sounds for the numbers -3 to 399, each with `FIX_BUGS` and `GTA_PS2` on and off: no difference.
- `SetupSuspectLastSeenReport`: 718,592 cases (each model from -1 to 399, all 256 colours, on foot and in a car, six sets of random numbers), with `FIX_BUGS` on and off: no difference.
- Six planted mistakes were all noticed.

The compiled code differs, as with every table. Nothing was run in the game, and nothing was compiled with the compiler of the Windows computer.

**Needs before it can be adopted:** `rowtable.py` has to read the lookup function and put the fields of the row in place of the constants of the case, up to the end of the function.
Step 5 needs `logic.py` too, or stays a step of its own before this one.
