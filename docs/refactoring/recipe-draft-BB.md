# Draft: Recipe BB - Row Table for the Start of a Text

A proposal, not in force. It is Recipe L (*With functions*) for one more kind of chain.

**Need:** a chain of `if ( !strncmp("...", text, length) ) DoThis(); else if ...`, where every link calls another function without arguments. Recipe L reads chains of `strcmp`, not of `strncmp`, and not through a `#define`.

| File | Now | After | Function | Links |
|---|---|---|---|---|
| `PadCheats.cpp` | 9.2 | 10 | `CPad::AddToCheatString` | 27 |

A search through all files found only this one chain of that kind. `PadCheatsKeyboard.cpp` is at 10 already.

**How:** one row per link, `{ "URDLURDL4144", WeaponCheat }`, in the old order. The comments and the `#ifdef` lines stay at their rows. The loop compares with `strncmp(row.buttons, CheatString, strlen(row.buttons))` and stops
at the first row that fits, as `else if` did. The `#define` for the comparison goes.

**Not when**
- a link has a condition of its own, or a last `else` does something,
- the text is not a literal, or its length is not the whole literal (`sizeof(str)-1`),
- a called function takes arguments or gives something back that is used.

**For and against:** the list of cheats becomes a real list, 38 lines shorter, and a new cheat is one new line. Against it: a recipe for a single file, and the length is now counted while the game runs, not by the compiler.
The whole function stands under `#ifdef GTA_PS2_STUFF`. `config.h` switches that on for the normal builds, so the played game has this code (an earlier version of this draft said the opposite).

**What the checks say:** `rowtable.py` refuses it ("another #include, #define or #pragma"), and so does `guard.py` (the `#define` and `#undef` are gone, `== 0` is new). So `step.py` can't take it as it is.

**Compared outside the game:** a small program ran the old and the new function side by side with about 4.2 million buttons, right and wrong ones. 278,507 times a cheat was found, each of the 27 at least once.
Both always called the same function and left the same text behind. Nothing was run in the game, and nothing was compiled with the compiler of the Windows computer.

**A test in the game** is needed too: a run that types the cheats, each at least once.

**Needs before it can be adopted:** `rowtable.py` has to know `strncmp` with the length of the literal, and to look through a `#define` that is only used in the chain.
