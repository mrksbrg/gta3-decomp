# Draft: Recipe U - One Walk, Many Tests

A proposal, not in force. It is Recipe M for copies that differ in a call and not in a value.

**Need:** several functions walk over the same things in the same way (spheres of a model, sectors, rows of a grid, a list) and differ only in what they ask or do
at each one. CodeScene reads them as copies (*Code Duplication*). D and M must leave them: they only take copies that differ in values.

| File | Now | After | Copies |
|---|---|---|---|
| `GaragesTest.cpp` | 9.38 | 10 | 5 loops over the spheres |
| `ZoneCullEntityVisibility.cpp` | 9.38 | 10 | 3 faces of a box |
| `StreamingDeleteByView.cpp` | 8.54 | 9.38 | 6 walks over sectors, 2 over a list |
| `StreamingDelete.cpp` | 8.81 | 9.09 | 6 walks over sectors, 2 moves of the sector |

Together 2.36 points. `CamLook.cpp` was tried too and gains nothing: what stays in `LookLeft` and `LookRight` still counts as a copy.
19 more files under `src/` have *Code Duplication* (23 in all). Their copies were listed, not drafted; most look like other kinds (tables, several versions of one function).

**How:**
1. The loop goes once into a `static` function template above the copies. Its last parameter is the test or the action: `template<typename Test> static bool IsAnySphere(CEntity *pEntity, Test test)`.
2. Each copy keeps its name and its parameters, so no caller changes. Its body becomes one call, with its own words in a lambda: `return IsAnySphere(pEntity, [&](const CVector &pos, float radius) { return IsSphereOutside(self, pos, radius); });`
3. Values that differ as well (first, last, step) become arguments, at most four, else a struct.
4. All copies of one loop change in one commit.

**Not when**
- the loop is left by anything but its end and one `return true`, or the lambda would need a `break`, a `continue` or a `goto` of its own loop;
- the lambda writes to a variable of the function around it, or is kept after the call;
- a variable that the called code changes was read anew in each round and would now be read once (hand it over as a reference, as `ms_oldSectorX` here);
- a helper of its own under the old recipes would do.

**What the checks say** (`step.py --recipe M`, not committed):

| Check | GaragesTest | ZoneCull... | StreamingDelete | ...ByView |
|---|---|---|---|---|
| scope, build | ok | ok | ok | build not reached |
| changed lines that no known run executes | 2 of 35 | 0 of 15 | 9 of 62 | 0 of 64 |
| guard | ok | ok | ok | refused: `-=` is now `+= -inc` |
| score | up | up | up | not reached |
| proof | none: not the same words | none | none | not reached |

**Compared outside the game,** compiled by clang for two processors at `-O3` and `-Os`:
- `GaragesTest.cpp`, `StreamingDeleteByView.cpp` and `ZoneCullEntityVisibility.cpp` each have exactly the machine code of the old file under at least one of the four settings. So the compiler itself finds
  both versions equal there; under the others the code differs.
- `StreamingDelete.cpp` has the same code under none. A small program ran its old and new functions side by side for 2.3 million moves of the sector: the same sectors in the same order, and
  the same old sector at each. Five planted mistakes were all noticed.

Nothing was run in the game, and nothing was compiled with the compiler of the Windows computer.

**Needs before it can be adopted:** a check that puts the template back into each caller, with the words of the lambda in place of the call of `test`, and finds the old function again up to the
names of variables of its own. The identical code under one setting could count as proof beside it. The step stays a sensitive one: every changed line executed, and replayed.
