# Draft: Recipe Q - Pick by Number

A proposal, not in force. It is Recipe T for values that are only known when the function runs.

**Need:** a button of the pad depends on the mode (0 to 3). Many short functions of `CPad` hold the same `switch` over the mode, with
one plain `return` in each case. CodeScene reads them as copies of each other (*Code Duplication*), and no recipe fits: T and L need constants in a
`static const` table, D and M do not take copies that differ in the numbers of the cases.

| File | Now | After | Functions |
|---|---|---|---|
| PadCar.cpp | 9.38 | 10 | 7 |
| PadOnFoot.cpp | 9.38 | 10 | 5 |

PadCamera.cpp has three such functions and gains nothing, so it is left out.

**Use when** *Code Duplication* names functions that are a `switch` over a small number, each case is one `return`, and the values for 0, 1, 2 ... are all there.

**How:**
1. One helper per file: `PickByMode(mode, { value of 0, value of 1, value of 2, value of 3 })`. Outside the table it gives the 0 or `false` that stood behind the `switch`.
2. The words of each value stay as they are. Cases that share a `return` get the same words twice.
3. All such functions of the file change in one commit.

**Not when** a value calls anything but a function that only compares its arguments, changes something, divides, or may be read only in its own case
(a pointer, an index, a variable set in one case): now all four values are worked out, before only one was. Not when the types of the values differ
from the type in the table, other than `bool`.

**What the checks say:** `guard.py` refuses it: the numbers 0 to 3 of the cases are gone, as their places in the list say the same. With the exception that Recipes D and M have, it passes.
The Mac build has no error and no new warning in the two files. No tool compares the values with the old cases yet, and nothing was run in the game.

**Compared outside the game:** a small program compiles the old and the new functions side by side (clang on the Mac) and calls every function of the file
without arguments for the modes -1 to 4 with 400 000 random states of the pad: 40.8 million results in PadCar.cpp and 33.6 million in PadOnFoot.cpp, no difference.
With one value broken it finds about 187 000 differences in each file.

**Needs before it can be adopted:** a check that reads the four values out of the call, puts each in place of its case, and finds the old `switch` again,
and that refuses a value with a call it does not know. The compiled code will differ, so the steps need a replay or count as not proven.
