# Draft: Recipe CC - One Loop for Twins That Call Another Function

A proposal, not in force.

**Need:** two or more functions with the same body, word for word, except for the one function they call. Recipe D takes copies that differ in a value, but not in the function they call.

| File | Now | After | Steps |
|---|---|---|---|
| `GaragesTest.cpp` | 9.38 | 10 | the three loops over spheres with a margin; then the two without one |
| `StreamingDeleteByView.cpp` | 8.54 | 9.38 | row by row; column by column; the two walks through a list |

A search through all files found about 60 more pairs of this kind, but nearly all stand in files that are at 10 already. In lane mac only these two files would rise.

**How:** the body moves into one new `static` function that gets the other function handed in, as in `DeleteRowByRow(block, mem, DeleteRwObjectsBehindCameraInSector)`. The old functions stay, with their names and parameters, and each of them becomes this one call.

**Not when**
- the twins differ in anything else than the called function (a type, a number, the direction of a loop),
- the called functions differ in their parameters or in what they give back,
- one of them is a member function of an object or a macro, or has default values for its parameters,
- the body holds a `static` variable: the twins would share it from then on.

**For and against:** the loop stands in one place, and the names of the old functions still say what they do. Against it: whoever reads the loop has to look at the calls to see what is run, and a debugger shows one more level.

**What the checks say:** `samewords.py` and `logic.py` refuse all five steps, since the name of the called function has changed. So `step.py` can't take them as they are.

**Compared outside the game:** both files were compiled before and after with clang for the Mac at `-O3`. 11 of the 14 functions are the same instruction by instruction. The other three (`IsPlayerOutsideGarage`, `EntityHasASphereWayOutsideGarage`,
`DeleteRwObjectsBehindCamera`) differ. In `EntityHasASphereWayOutsideGarage` the compiler counts through the spheres in another way; the other two were not read line by line. Nothing was run in the game, and nothing was compiled with the compiler of the Windows computer.

**Needs before it can be adopted:** a check that reads the new function once for each old one, with the handed-in name put back, and then asks `samewords.py` for the same words. It has to refuse a call with other parameters and a `static` variable in the body.
