# Lane mac: where the new struct rule stops short

Written on 26 December, with the tools of c31307fbe. Nothing here is in the game code; every step below was refused and taken back.
The scores are measured, the reasons are the tools' own words. Lane win decides what, if anything, changes.

## 1. The changed line is the only one in its block (`replayed.py`)

`Script5Locate.cpp`, `LocatePlayerCommand` and `LocatePlayerCharCommand`, Recipe D: the test for a place in a rectangle, which both
spell out, becomes `IsInLocateRectangle(pos, { X, Y, dX, dY })`.

```cpp
} else {
	in_area = IsInLocateRectangle(pos, { X, Y, dX, dY });   // before: X - dX <= pos.x && ...
}
```

`logic.py` finds no difference, and runs execute all four old lines. Still: "it is not certain that a run executes it", for the two calls,
probably because no line that stayed is left in the block. 4.09 -> 4.15.

The same step for the box (`X, Y, Z, dX, dY, dZ`, 4.09 -> 4.19) is refused by `logic.py`, which prints the same text for before and now:
``did `do CTheScripts :: DrawDebugCube ( X - dX , ... )`, now `do CTheScripts :: DrawDebugCube ( X - dX , ... )` ``. `Z` and `dZ` are set only if
`b3D` is, which may be the reason; the message does not say.

## 2. A new member function cannot take a new struct (`replayed.py`)

Its declaration in the header names the struct, so the struct counts as used in another file: "outside functions and no plain
declaration". Since 16:00 Recipe A may do this, Recipes C and E may not. Met in `WaterLevelRender.cpp`, whose tables are private. (That step had a
second fault of its own, a `continue` that no run executes, so it would not have passed anyway.)

## 3. A series for one file cannot change a declaration (`step.py`, scope)

`WaterLevelWaves.cpp` has two functions with five arguments, `UpdateWaves` and `RenderOneWavySector`. Runs execute both, each has one call,
and with four arguments each the file goes from 9.68 to 10. One alone changes nothing in the score, so it needs a series, and there the declaration in
`WaterLevel.h` and the call in `WaterLevelRender.cpp` are out of scope.

## 4. A value that calls a getter (`packed.py`)

`CSkidmarks::RegisterOne` (9.68 -> 10) gets `GetForward().x, GetForward().y` in all three calls, and runs execute all of them: "is not given plain values for
each field". `GetForward()` only returns a reference to a part of the matrix.

## 5. A helper with a variable of its own (`copies.py`)

`FrameUpdate.cpp` (7.64 -> 7.90, with its twin 8.28 when it was measured): a helper declares its own `vec`, as its caller does, and sets it before it reads it. Refused. If that is
intended, nothing is to be done.
