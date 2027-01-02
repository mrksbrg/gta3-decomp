# Refactoring Playbook

The catalogue of changes the GTA III campaign may make. If a change is not one of the
recipes below, it is not part of the campaign: propose it under *Growing the catalogue*.

It starts from the five recipes the 3SX campaign started from (its commit `fea568087`,
2026-09-01), restated for C++. Recipes that 3SX, ImageMagick or Jellyfin found later are
left out on purpose, so that the catalogues' evolution can be compared.

## The three rules

1. **One recipe, one function, one commit.** Never combine two recipes in one commit.
2. **Measure every step before committing it.** If Code Health did not go up, revert, unless
   the step belongs to an open *series* (below), which is judged as a whole.
   From about 1.1 up, a score has at most two decimals, so a small gain may not show. Then
   one commit may apply the same recipe several times in the same function, but only until
   the score visibly rises.
3. **When in doubt, stop and report.** An unfinished task is fine. A silently changed game
   is not.

## Series

Some changes pay off only together: splitting a large function first adds functions and
arguments, and above 1.1 a score shows just two decimals. A series moves the score check,
and nothing else, from the step to the end:

```
python tools/refactoring/series.py open --file src/peds/Ped.cpp --function CPed::Wait
python tools/refactoring/step.py --series <id> --recipe E --function CPed::Wait --defer-replay --commit
python tools/refactoring/series.py close
```

- Still one recipe, one function, one commit; scope, guard, mutants and build at every step.
- One goal, stated when it is opened: `--function`, one function with the helpers extracted
  from it, or `--smell "..."`, one named smell, such as one duplicated block.
- One file, at most 20 steps, one open series per lane. While it is open, change that file
  only through it. A step may also add the one line that declares its new member function (Recipe E,
  point 2) to a header with another name. A step that raises the score by itself needs no series.
- A Recipe A step of a series may also change the declaration in a header and the calls in other files, and nothing else there
  (`argmap.py` compares them word for word). Its struct may come from an earlier step. A header may name it with `struct X;`,
  and a .cpp file may add the `#include` of the header that defines it: as its last one, under no `#if`, if that header includes
  nothing itself and brings no name that the file already uses. `close` asks that none of these files is
  lower than at the opening, and an undone series is taken back in all of them.
- It may end in one split (`step.py --series <id> --recipe S --function <the function> --commit`), if the last helpers fill the file. The split
  goes into one new .cpp file and moves helpers that the series has made, and `static` functions that these use. `close` then also asks that the new file
  is not below the score of the old one at the opening. After the split the series takes no more steps.
- `close` keeps the series if the file's score is higher than at the opening. Otherwise it
  reverts every step. Both outcomes are results: never delete a failed attempt.
- An open series is never merged into `campaign/win-01`. An undone one may be, with its
  reverts: its net change is nothing.

## Absolutely forbidden

- Changing a numeric literal (including `1.0f` to `1.0`), string, character or enum value.
- Changing arithmetic, bit operations or shifts, or the grouping of floating-point terms.
- Changing a comparison, including `<` to `<=`. `!(a < b)` is not `a >= b` for floats
  that can be NaN: when Recipe G inverts a float comparison, write `!(a < b)`.
- Reordering anything with side effects: assignments, I/O, calls. `CGeneral::GetRandom*`
  and `myrand` advance one shared generator, so their order and number are behaviour.
- Changing types, signedness or width. A parameter has the exact type of the variable.
- Moving code into, out of or between `#if` branches, or changing a directive.
- "Fixing" a bug. **Report it, leave it**, also when `FIX_BUGS` fixes similar ones.
- Deleting code that looks dead.
- Touching a data table, or anything saved to disk or read by the original data files.
- Renaming a function used in another file.

---

## Recipe E - Extract Function

**Use when:** *Bumpy Road Ahead*: a function with several separate blocks of nested logic.
Each bump is a missing function.

**How:**

1. Find one nested block.
2. Cut it into a new `static` function directly above the current one. In a member
   function, pass `this` as a pointer parameter if the members it uses are public. Only
   if they are not, or if it uses a macro that calls a member (`MENU_X` calls `StretchX` when
   `ASPECT_RATIO_SCALE` is off), it becomes a member function. That one is not virtual, and is declared in the class's
   header next to the function it came from, private where the class has private functions. No function
   of that name may exist in the class, its base classes or the classes derived from it. The header
   changes by that one declaration only, so size and layout of the class stay, and every file
   that includes it has the same preprocessed text apart from that line. Take a name that occurs nowhere else under
   `src/` or `vendor/`. It counts as a new helper in every check (`members.py`).
   Code that stands under an `#if` inside the function may move with it: then the declaration, the new function and
   every call of it stand under exactly the same `#if`, and the header changes by three lines, `#ifdef X`, the
   declaration and `#endif`. In a header where the campaign has put such a block already, the line may join it.
   With Recipe V such a member function may take the new struct: the struct stands in the `.cpp` file, and the header gets one line more, `struct Name;`,
   in front of the class, outside of all brackets and under no `#if`. The header says the name once more only, as `const Name &` among the parameters of the new
   function, and the name is nowhere else in `src/` or `vendor/`.
3. Pass every variable it reads as a parameter. Return the single value it produces.
4. A block may write at most **three** outer variables that the function uses afterwards (two until 30 December 2026): all
   passed by reference, or one returned and the others by reference. A variable that some path leaves unset may not be handed on or returned,
   unless the old code read it there, too. A buffer that the caller hands over
   to be filled counts as one of them. The helper needs one purpose that its name says in full, such
   as `FindNodesOfType(type, firstNode, lastNode)` or `ReadLine(line, bp, buflen)`. If the name would
   need "and", or says nothing (`Part2`, `DoStuff`), **skip it**. Four or more: **skip it**, and do not
   invent an out-parameter struct. The proof is the usual one; `early.py` checks that the two references
   cannot be the same variable, or change something that the helper still reads.
5. A block that contains `return`, or a `break`, `continue` or `goto` that leaves it, is
   not a block: skip it. A `static` local stays with the only code that uses it.
   **One exception:** the jump may become a `return` in the helper if all of this holds:
   - it goes exactly to where the code goes on after the block: a `goto` to the statement right
     after the call, or a `return` at the end of a `void` function;
   - no other jump enters or leaves the block;
   - the compiled code of the build that is played is identical, and under the other settings too
     if an `#if` is involved. Replayed lines are not enough. `step.py` demands it for every step
     that leaves fewer `goto`s; for a `return` you have to see to it yourself (`--identical`).
   **And one more:** a block or loop may be extracted if every jump out of it is the same
   `return <constant>;` of the function, or if every one is a bare `return;`. The helper returns `bool`:
   true at those places and false at its end. The call reads `if(Helper(...)) return <constant>;`, or
   `if(Helper(...)) return;`.
   - No other jump enters or leaves the block; `break` and `continue` only for loops inside it.
   - The compiled code is identical, under the other settings too if an `#if` is involved
     (`--identical`). Replayed lines are not enough.

```cpp
// before
void
CThing::Update(void)
{
	// ... other work ...
	if(m_nState == STATE_HIT){
		if(m_nHitTimer > 0){
			m_nHitTimer--;
			if(m_nHitTimer == 0)
				m_nState = STATE_IDLE;
		}
	}
}

// after
static void
RecoverFromHit(CThing *thing)
{
	if(thing->m_nState == STATE_HIT){
		if(thing->m_nHitTimer > 0){
			thing->m_nHitTimer--;
			if(thing->m_nHitTimer == 0)
				thing->m_nState = STATE_IDLE;
		}
	}
}

void
CThing::Update(void)
{
	// ... other work ...
	RecoverFromHit(this);
}
```

Name it for **what it does**: `RecoverFromHit`, not `UpdatePart2`.

---

## Recipe G - Guard Clauses

**Use when:** *Deep, Nested Complexity* (nesting depth 4 or more).

**How:** invert the outermost condition and return early (`continue` in a loop body).
Repeat until the main body sits at one level.

```cpp
// before                                // after
if(ped != nil){                          if(ped == nil)
	if(ped->IsPlayer()){                      return;
		if(!ped->bInVehicle){             if(!ped->IsPlayer())
			DoTheRealWork(ped);                return;
		}                                 if(ped->bInVehicle)
	}                                         return;
}                                        DoTheRealWork(ped);
```

**Careful:** a guard must do exactly what falling through did. If anything follows the
nested block, or the function returns a value you cannot trace, skip it. Objects with
destructors must be destroyed at the same point.

**In a switch:** where every case does `x = 5; break;` and nothing but `return x;` follows the
switch, a case may do `return 5;` instead. `x` must have the type that the function returns, and the
`break` must be the switch's own. A case that sets nothing must still return the first value of
`x`. The step needs the same proof as any other.

`if(E) return true; break;` in a case may become `return E;` when `E` is a real `bool` (not a number
or a pointer), only `return false;` follows the switch, the `break` is the switch's own, and no case
falls through into this one or out of it. The same proof is needed.

**A `goto` that goes.** By the owner's decision of 1 January 2027: `step.py` takes the step when `logic.py` finds the same logic with every way to choose the `#if` lines. Read where the jump went and write it in a `Read-by-eye:` line.

---

## Recipe P - Named Predicate

**Use when:** *Complex Conditional*, or *Complex Method* driven by compound conditions.

**How:** move the expression into a `static bool` function whose name states the intent.

```cpp
// before
if(veh->GetStatus() == STATUS_PLAYER && veh->m_fHealth < 250.0f && !veh->bIsBus)

// after
static bool
IsPlayersBurningCar(CVehicle *veh)
{
	return veh->GetStatus() == STATUS_PLAYER && veh->m_fHealth < 250.0f && !veh->bIsBus;
}
```

Copy the expression **character for character**. Do not simplify it or reorder operands:
`&&` and `||` short-circuit, so the order decides which calls run.

**Where no run executes a line of the condition** (since 2026-12-26), `step.py` asks `putback.py` as for Recipe E, if the
condition stands at just this place of the file and moves word for word, with its `#if` lines (`predicate.py`). Part of a
condition may move only if it is a whole operand, or operands that stand side by side: `b && c` of `a || b && c`, never
`a || b`. Parameters keep the names that the caller uses, or stand for `this`. Not allowed: `=`, `++`, `--`, a random number, a call
that sets anything. A condition that stands at several places needs runs, as the step would merge copies that no run has compared.

---

## Recipe D - Deduplicate

**Use when:** *Code Duplication*.

**How:** only when the blocks are **identical or differ by a single value**. Extract one
`static` helper and pass that value. If they differ in two or more places, leave them.
All copies in one file may be replaced in the same commit.

**The `#ifdef` of a copy.** By the owner's decision of 1 January 2027: When two copies of a helper become one (Recipe D) and an `#ifdef` held nothing but the copy, the `#ifdef` may go, too. The copy has to be equal word for word to the one that stays (`everybranch.py`).

---

## Recipe S - Split File

**Use when:** *Lines of Code in a Single File*, or low cohesion of the whole file.

**The last recipe for a file, never the first.** Reduce the functions first. Exception by the
owner's decision: `Cam.cpp`, whose car camera is split off early (2026-12-23). Any other
early split needs its own decision.

**How:**

1. Group functions that share a `static` variable or an obvious theme.
2. Move the group, unchanged, to a new `.cpp` beside the original
   (`Ped.cpp` -> `PedWander.cpp`), with the includes it needs. Declarations stay in the
   existing header. Those that stood in the `.cpp` and that both files need go to one new header, see below.
3. premake globs the sources; `step.py` regenerates the project for new files.
4. Declare a global that both files use with `extern` in the new file. A `#define` may be repeated there
   with exactly the same text. A `static` function that
   both call may be copied, unchanged, if it holds no `static` data itself.
   So may a `const` with a constructor (the menu's colours) if the constructor only stores its
   arguments, all values are plain numbers or other such constants, the line and the `#if` around
   it are the same in both files, nobody takes its address, and nothing uses it before main.
5. Commit with `step.py --recipe S --function <a moved function> --commit`. It checks that
   every function and line moved unchanged and under the same `#if` conditions, replays at
   once, and records the split in `docs/refactoring/splits/<lane>.csv`.

If the file has no mutation score, or one below 50%, `step.py` also compares the compiled code:
every function and variable of the original must be in the resulting files exactly once, with the
same machine code and initial value. Both sides are compiled without optimisation, because the
optimiser copies functions of the same file into each other. So a function may be in another file
than its callers. A moved global with a constructor is refused if the constructor uses other globals
or if other files use it before main, because the linker decides the order of files. (A call at
start-up through an address stored in a variable would escape this.) On a Mac this check is left pending
for the computer that replays. `python tools/refactoring/identical.py range --all COMMIT^..COMMIT`
does it for any split.

**One new header for shared declarations** (since 2026-12-24 12:40). If both files need an `enum`, `struct`,
`union` or `typedef`, an `inline` or `static inline` function, or a `#define` that one of these uses, move them
to one small header beside the original, such as `RendererShared.h`. Rules, all checked by `step.py`:

- `#pragma once` or an include guard, the includes that the declarations need, and nothing else.
- Every declaration word for word as it was, in the same order, under the same `#if`, and gone from the `.cpp`.
- No variables, also no `static` or `const` ones, no `static` data in the functions or structs, and no use of
  names that the original declares itself and keeps.
- Every file that needs it includes it once, as the last `#include` at the top. At least two files of the
  split do, and no other file. The `#include` stands under no `#if`. Only if one `#if` without `#else` encloses
  the whole original and every `.cpp` file of the split (`#ifdef AUDIO_OAL` in `sampman_oal.cpp`), it stands
  under that one, and the header repeats that `#ifdef` and `#endif` around its declarations, inside its guard.
  Before that `#if` may stand `#define`, `#include`, `#undef` and `#pragma` lines, if they are the same in the original
  and every part, in the same order (`sampman_miles.cpp`). Nothing may stand after its `#endif`.
- No other file in `src/` declares a type or an inline function of that name, or has a file of that name.
- The compiled code of such a split is always compared, whatever the file's mutation score. On a Mac that
  is left pending for the computer that replays.

A `static` function that is not `inline` is copied, as in point 4, not moved to the header.

**A new line that declares a function of the original: written, but SWITCHED OFF** until the owner has decided (`NEW_LINES` in `splits.py`). A function that is not `static` may stay in one
file of the split and be called from the other, if no header declares it. The file that calls it then gets one new line, `int MapIdToButtonId(int mapId);`:

- Exactly the type of the original, under the same `#if`, no default argument, no `extern`. It stands once, above the first use.
- The function stands in one other file of the split, unchanged. Nothing else in `src/` or `vendor/` has its name.
- What calls it stood below it in the original, too.
- Every variable stays in the original file, so the order in which they are set up stays the same.
- The compiled code of all functions is compared, and the order of calls, whatever the file's mutation score.

Do not split if a `static` function would have to lose its `static`, but for this case:

**A big function whose `static` helpers would fill the file** (since 2026-12-27, checked by `step.py`). Where every further helper
lowers the score, the helpers may move to a new file and the big function stays (`CamControl`, `ProcessControl` of the cars).
A moved helper that is still called from another file of the split loses its `static`, and nothing else changes:

- The split's one new header declares it, and nothing but this header: the same type, the same `#if`, no default argument. Every
  file that has it or calls it includes the header.
- Its name stands nowhere else in `src/` or `vendor/`, not even as a member, a local name or in a call. A helper whose
  name does stays with the big function, with the helpers that it calls itself.
- A helper that only its new file calls keeps its `static`.
- The original may have only one function of that name, no forward declaration of it, and it is not `inline`.
- The compiled code of all functions is compared, as for every split with a header. A `#pragma optimize` goes along into the new file.
- The commit message lists the functions. A full replay, as for each split.

**A `static` variable that both files need** (approved 2026-12-24, checked by `step.py`). It may lose its `static` and be declared `extern` in the
split's one new header. All of this has to hold:

- The definition stays in the original file, at its place, with the same type and initial value.
- The initial value is a constant, or there is none, and the type has no constructor or destructor: nothing
  moves at start-up.
- No other variable, function, macro or type with external linkage in the whole program has its name, under any
  `#if` setting, the vendor headers that these files include among them. No file that includes the header
  declares the name locally or in another way.
- The unoptimised code of all functions is identical, apart from the linkage of the symbol.
- At most ten variables a split, all listed in the commit message. A full replay, as for each split.
- Of constants only a table of plain numbers, `static const float aSpeed[] = { ... };`: the original keeps it without `static`, and the
  header declares `extern const float aSpeed[];`. Nobody may compare or take its address (`&aSpeed`, `p == aSpeed`), and since the
  header does not tell its length, `ARRAY_SIZE(aSpeed)` only works in the original. Other constants: point 4.
- The same for a table of structs, `static const tCar aCars[MAX_CARS] = { ... };` (or `Const static`), if every field of the struct is a number,
  an enum or an array of these: no pointer, base, constructor or `#if`. The struct moves word for word to the header, which declares
  `extern const tCar aCars[MAX_CARS];`. There stays one table, in the original, so no second copy has to be compared.
- Not for a `static` variable inside a function.

Mutants, coverage and ready functions stay recorded under the original file. The tools find
them through these lists, by function name and unchanged line text, and refuse a function
they cannot trace. Run `ready.py` after a split: it lists the moved functions under their new
file. A file's 50% bar stays that of the original.

---

## Recipe N - Never-Compiled Code

**Use when:** a function is large because of code that no build setting compiles.

**Only for blocks that the owner has approved.** They are listed in `APPROVED` in
`tools/refactoring/dead.py`; at the moment two: the `#if 0` version of
`CStreaming::LoadAllRequestedModels`, and what `TIDY_UP_PBP` switches off in
`CMenuManager::ProcessButtonPresses`. Another block needs a new approval first.

**How:** delete the lines, with the `#` lines of this one condition. Add nothing and change nothing
else. Then `step.py --recipe N --function CMenuManager::ProcessButtonPresses --commit`.

It passes only if the macro is defined in that same file and nothing else can decide it, if the file
is the same line by line once the condition is decided, and if the compiled code is identical. A
replay does not count instead. `python tools/refactoring/dead.py` says beforehand whether it fits.
Delete within the approved function only: another function's `#ifdef TIDY_UP_PBP` stays, and so
does the `#define` while something uses it.

---

## Recipe A - Argument Structs

**Use when:** *Excess Number of Function Arguments*: five or more.

**How:** values that every caller already passes side by side become one small struct: place and
size, colour and intensity. An existing type (`CVector2D`, `CRGBA`) is better than a new one.

```cpp
// before
static void RenderOneXLUSprite(float x, float y, float z, float w, float h,
	uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a);

// after
static void RenderOneXLUSprite(const CSpriteQuad &quad, const CSpriteShade &shade);
```

- At most four arguments afterwards, in the struct's own constructor too. Otherwise the smell
  only moves.
- The struct only stores: no logic, no defaults. Its fields keep the exact types of the old
  arguments, so that every conversion happens where it did.
- The function's body changes in names only.
- Every caller changes in the same commit, in whose file ever it is. `step.py` allows another
  lane's file if only calls change there; tell that lane.
- A call may have an `#if` between its arguments, as `CarCtrlPath.cpp` has. `argmap.py` compares the step once for each way to choose those lines. Each branch closes the
  brackets that it opens, and holds no other `#if`.
- C++ leaves the order of arguments open. None may change a variable, or draw a random number or
  call something with side effects that another argument depends on.

The compiled code cannot stay the same, not even for a helper that is inlined. So this recipe
needs more than others: **some harness run executes every changed line**, the function's as well
as each caller's (`reach.py`), all changed functions are in `ready-functions.csv` or fulfil *Replayed lines*, and the step
is sensitive (a caller has an exception, below): replayed at once, or pushed at once as pending where no replay runs. A call that no run reaches, or that this build switches off, means no.

**How the logic is compared.** `packed.py` writes the arguments out again, in the function and at every call, and `logic.py` compares
that with the old text. It can do so if the struct is `CVector2D` or a new `struct` with plain fields and at most one constructor that
only stores; if the function reads single fields of it (`pos.x`, never `pos` as a whole); if each call writes it there and then,
`CVector2D(a, b)` or `{ a, b }`; and if no argument of the call changes a variable or calls more than `Abs`, `Min`, `Sin`,
`SCREEN_SCALE_X` and the like. One other argument may call anything if the packed values are numbers and plain variables of the
caller whose address nobody takes. The fields have the names of the old arguments, or stand in their order, with exactly their types.
A value in the braces may have a cast to exactly the type of its field, `{ (uint16)ScriptParams[1] }`, since braces don't make a narrower number of a wider one by
themselves, as the call did. Only for plain numbers, and the cast has to take the whole value: `(float)(a + b)`, not `(float)a + b`.
Another function may have the same last name (`cDMAudio::ReportCollision`, `cAudioManager::ReportCollision`) if each call says which one
it means: by its class, by a global object with one `extern` declaration, or by a number of arguments that only one of them has.
A **new** helper of Recipe C or E may get such a struct, too: `HitObject(victim, { shooter, source, point })`. `logic.py` reads
`hit.point` in it as `point`, under the same conditions, and the helper may hand the whole struct on to another one.
A text in quotes is a value, too, if the field is `const char *` (or `Const char *`) and the function neither casts it nor compares its address.

**Callers that no test protects.** Most callers are in files that were never mutation-tested.
Such a caller may still change if only its call changes and exactly that call was tested:
`tools/mutation/calls.py` puts every argument in a wrong place (two neighbours of one type
swapped, others set to 0), the night run replays each fault, and **all** must be noticed.
`step.py` looks the result up (`callcheck.py`); without one the answer is no. A fault that cannot
show is excused in `call-exceptions.csv` (id, reason) and reported per function. To have a
function tested, add it to `TARGETS` in `calls.py`.

**A reference kept as a pointer.** By the owner's decision of 1 January 2027: The struct may hold the address of what the function got as a reference, also of one that it writes: `const CVector *pos;`, filled in with `&at` in the braces of the call, read as `*spot.pos` or `spot.pos->x`. `const` stays, no temporary has its address taken, and the pointer ends with the call. `argmap.py` (with `pointed.py`) refuses swapped, dropped and doubled values, and another order of the writes. In the arguments of a macro write `(*spot.pos)`.

---

## Recipe M - Merge Near-Duplicates

**Use when:** *Code Duplication* that Recipe D must leave, as the copies differ in two or three
values.

**How:** keep the shared code once. The differing values become arguments, or one table when each
copy is a list of the same kind of pair. If one copy is a special case of the other (a rectangle
is four corners), it calls the other one.

- At most three differing values, or one table.
- Not when the copies differ in an operator, a call, a type or the order of two statements.
- A table holds the literals exactly as they were.
- The four arguments of Recipe A are the limit here too.

Same evidence as Recipe A, without its exception for callers: every changed line executed, functions ready or *Replayed lines*, a sensitive step.

---

## Recipe C - Case to Function

**Use when:** a function is one very big `switch` whose cases hold the logic, such as `CPed::ProcessObjective`, and its
helpers have to go to another file in the end. Smaller blocks inside a case: Recipe E.

**How:** two commits for each case.

1. The whole case, from after its label to its `break;`, moves **word by word** into a new member function of the
   class, in the same file, directly above the function it came from. `step.py --recipe C --function <the function with the switch> --commit`.
   - Without a `return;` in the case the function is `void`, and the call reads `case X: DoX(args); break;`.
   - With one, the function returns `bool`, which says whether the caller goes on: a `break;` that leaves the switch
     becomes `return true;`, a `return;` becomes `return false;`. The call reads `if(!DoX(args)) return;`, then `break;`.
   - A case that ends on every way in a `return` with a literal, as in the script files, moves with no word changed. The function
     has the type of the old one, the call reads `case X: return DoX(args);`, and no `break;` may leave the case.
   - The parameters have the names of the variables they get: at most four of them, and at most two outputs, the returned value included.
   - The class's header changes by that one declaration and nothing else: no `private:`, no comment. It is not
     virtual, and its name occurs nowhere else under `src/` or `vendor/`. Only here it need not use a private member.
   - The header may be another lane's (here and in Recipe E). Then the line stands directly after the declaration of
     the function it was taken from, or after the last one that was added there, so that lanes seldom meet in one place.
2. Recipe S moves the function, with the `static` helpers that only it calls, to a new file. Several cases may share one split.

**A series for it.** The first commits often lower the score, and only the split raises it. So judge them together:

```sh
python tools/refactoring/series.py open --file src/peds/PedObjective.cpp --cases CPed::ProcessObjective
python tools/refactoring/step.py --series <id> --recipe C --function CPed::ProcessObjective --commit   # one or more cases
python tools/refactoring/step.py --series <id> --recipe S --function CPed::ProcessObjective --commit   # one split, the last step
python tools/refactoring/series.py close
```

- It holds only Recipe C steps of this one function, and at its end one split. The split moves out exactly the functions that
  those steps have made, with the `static` helpers that only they call, into one new .cpp file.
- Each step keeps its own evidence. Only the score waits for `close`: the old file must be higher than at the opening, and
  the new one not below the old one's score at the opening. Otherwise every step is reverted, the split included.
- Without the split it cannot be closed; `close --undo` takes the steps back. While it is open, no round lets the branch pass.

**The case before may run on into it:** from there and by its label the same call is reached at the same place. The upper case
stays word by word as it was and cannot be moved itself. A variable that the switch declares outside of the moved case may not be used
in it: who comes by the label finds it unset.

**Not:** a case that runs on into the next one; a `goto` or a label in the
case; a `continue` of a loop around the switch; a `return` with a value that is no literal. `cases.py` checks all of this.

**Evidence for the first commit**, one of these: identical code; *Replayed lines*, if runs execute every line and use its
result; or, where no run executes a line, the same machine code when the compiler puts the function back (`putback.py`, which
`step.py` asks itself). That the text says the same is not enough there. The step is replayed in any case.

```cpp
// before
	case OBJECTIVE_GUARD_ATTACK:
	{
		if(m_pedInObjective){
			// ... 14 lines ...
		}else
			RestorePreviousObjective();
		break;
	}

// after
	case OBJECTIVE_GUARD_ATTACK:
		GuardAgainstIntruder(distWithTarget);
		break;
```

---

## Recipe T - Table for a Switch

It needs the relaxed rule (*Not proven*).

**Use when:** *Code Duplication* or *Complex Method* in a function of `src/audio/AudioLogicPedTalk*.cpp` that is one
`switch (sound)`, whose cases do nothing but choose a phrase: `GetPhrase(sfx, lastSfx, SFX_X, 3)` or `sfx = SFX_X`.

**How:** the exact form is at the top of `tools/refactoring/phrases.py`: the struct, `FindPhrase`, `PickSample`, and what is left
of the function. Names are free. One row per case label, in the order of the switch, constants copied word for word; the third
number is 0 for `sfx = SFX_X`. The default and the code after the switch stay as they are. One function per commit; the first
commit of a file brings the struct and the two functions.

**Not when** a case has a condition, returns, falls through into another action or sits in an `#if`.

**The check:** `phrases.py --text FILE` compares the rows on any computer. On Windows a program also calls old and new with every
sound, model and random number, and shows that it notices each row if its sound, sample or number is wrong.

---

## Recipe J - Command Table

It needs the relaxed rule (*Not proven*). For every lane, by the owner's decision of 28 December 2026.

**Use when:** a function of `src/control/Script*.cpp` is one `switch (command)` over many script commands.

**How:** the whole function in one commit. The exact form is at the top of `tools/refactoring/commandtable.py`.

1. Each case becomes a static function, `static int8 IsCharInControl(CRunningScript *script, int32)`. Its statements move word by word; a member of the
   script gets `script->` in front. Labels that shared their statements share the function.
2. A table pairs each label with its function, in the order of the old cases. Lines under an `#if` keep their `#if`, in the function and in the table.
3. One static function looks the command up and runs it. An unknown command does what `default` and the lines behind the switch did.
4. The old member function only calls that one.

`python tools/refactoring/draft_commandtable.py FILE` writes a first draft. Read it like any other step; names may be better.

Two such functions in one file (`Script6.cpp`) go in one step: a table for each, and one search that gets the table. An `#if` that begins in one switch and ends
in the next stands between the two tables.

**Not when** a case runs on into the next one, or a new function would get a name that the file already uses.
A single case that is too long: Recipe C or E, before or afterwards. Cases that are almost the same show as *Code Duplication* now: Recipe D, afterwards.

**The check:** `commandtable.py` puts the cases together again from the new file and compares them with the old switch, word by word, for every way to choose the
`#if` lines. No label may be missing, new or there twice. It works on every computer, and a round asks it again.
**What it proves:** the same statements in the same order for each command. **What it doesn't:** the time that the search through the table takes.

---

## Recipe W - Value Table

It needs the relaxed rule (*Not proven*). For every lane, by the owner's decision of 28 December 2026.

**Use when:** a `switch` does nothing but return a constant in each case, or give one variable a constant. Phrases of people on foot: Recipe T.

**How:** one row per case label, constants copied word for word, and `FindValue` of `src/core/ValueTable.h` in the place of the switch. The first step of a
lane brings that header, with exactly the text that `constants.py` has (`HELPER_TEXT`).

```cpp
static const ValueRow<eWeaponType, int32> ModelsForWeapons[] = {
	{ WEAPONTYPE_BASEBALLBAT, MI_BASEBALL_BAT },
	{ WEAPONTYPE_COLT45, MI_COLT },
};
...
	return FindValue<eWeaponType, int32>(ModelsForWeapons, weaponType, 0);
```

`draft_valuetable.py` writes a first draft. The last value is the old `default`. Without a default the variable keeps its value: `x = FindValue<int32, int32>(Table, key, x)`.

**Not when** a case does anything else or runs on; the variable may be unset; the table would hold a variable, which a switch reads each time and a table only once;
or the new code would read a field behind a pointer for every input, where the old code touched it only in some cases (`ChooseRaster` in `ParticleInitialise.cpp`).

**The check:** `constants.py` compares labels and constants word for word, for every way to choose the `#if` lines. On Windows a program also calls old and new with
**every** value of the input, up to 2^32, and shows that it notices each row if its label or its constant is wrong.
**A lane without that compiler** has only the first half before its commit; the round runs the program and undoes the step if it differs. A function that the played
build leaves out has only the comparison of the texts, on every computer, and the commit says so.

---

## Recipe L - Row Table

It needs the relaxed rule (*Not proven*). For every lane, by the owner's decision of 29 December 2026.

**Use when:** each case of a `switch`, or each line of a chain of name comparisons, does the same with other constants, and there is more than one of them per case.
One constant per case: Recipe W.

**How:** a struct with the label first, one row per label, constants copied word for word, and a loop that looks for the row:

```cpp
static const tWetSurface aWetSurfaces[] = {
	{ SURFACE_TARMAC, 0.25f },
	{ SURFACE_GRASS, 0.4f },
};
...
	for(const tWetSurface &surface : aWetSurfaces)
		if(surface.surfaceType == surfaceType)
			return 1.0f - CWeather::WetRoads*surface.slipperiness;

	return 1.0f;
```

The code behind the loop is the old `default`. Names keep their order. A table of texts by number may stand in front of a smaller switch
(`message = aMessages[choice]`), if the number comes from `CGeneral::GetRandomNumber() % N`.

**With functions** (for every lane, by the owner's decision of 29 December 2026): a value of a row may also be the function that the old case calls.

```cpp
typedef uint32 (cAudioManager::*GetSfxFunction)(uint16 sound);
...
	for(const tVoiceOfModel &voice : aVoicesOfModels)
		if(voice.model == ped->GetModelIndex())
			return (this->*voice.getSfx)(sound);
```

Functions with other parameters get a typedef, a struct and a table of their own, with a loop behind the first one. Cases that fit no table stay in a smaller `switch` behind the loops.
As soon as something stands behind a loop, each row that is found has to leave the function. The field of the input has the type of the input itself. One function per commit; the check writes
`Recipe L (with functions)` into the message, so that `git log --grep "(with functions)"` finds these steps.

**Three more kinds of tables** (for every lane, by the owner's decision of 30 December 2026):

- **A function of another class.** The row holds `&CCam::Process_1rstPerson`, and the loop calls `(cam->*row.process)(...)`. The function type stands in a `typedef` of its own, not in the
  struct. `cam` is a parameter `CCam *cam`, or a call such as `CPad::GetPad(PAD1)` whose class declares it as `static CPad *GetPad(...)`; for any other object the check can't tell the class and refuses.
- **Several loops in a function that returns nothing.** Each row that is found ends with a bare `return;`. What stands behind the loops has to run for such a row as well if it did before.
- **Cases that run on into an empty `default: break;`.** They need no row: the function does nothing for them, as before.

Each loop has a struct, a table and a row name of its own.

**Not when** a case runs on into another one that does something, is left from its middle or holds a `goto`, or a value is no constant.

**The check:** `rowtable.py` writes down for each label what the old code runs up to the end of the function, and what the new code runs with the constants of that
row; they have to be the same, word for word, also for everything else, for every way to choose the `#if` lines. On Windows the compiler also confirms that the table
is made of constants and that no constant changes its type or value on its way. **What it does not prove:** it does not run the code, and the compiled code is another one than before, so every step plays all
test games and stands in the list for playing by hand if no game runs its lines. Without the Windows compiler, and for a file that the Windows build leaves
out, only the texts are compared: types and values that the table could change are checked before the round.

**Planted faults** (29 December 2026): two values of a row swapped, a row left out, rows exchanged, a value of another row, a wrong value for everything else,
names in another order, and a value that the old code left alone in one case, planted in 13 drafted steps: 2153 of 2153 refused by the comparison of the texts.
With functions, planted in one drafted step: 559 of 559 refused by the comparison of the texts (rows left out, doubled or exchanged, a function of another row or class, other arguments,
another object, another question, another default). 6 of 6 were refused by the compiler: another whole type for the input (3), and a function type with another result or other parameters (3).
The three kinds of 30 December: 4,383 planted in four drafted files and three small ones (each line dropped, doubled or exchanged, each word replaced by up to four others, rows and functions exchanged). The texts and
the compiler refuse all but 75, and those change nothing: rows with different labels in another order, a doubled `return;`, moved or missing empty lines, the name of a parameter in a `typedef`, `int32` for `int`.

---

**A `goto` into the end of another case** may be written out in the same step, by the owner's decision of 31 December 2026: each `goto Shared;` stands for the plain statements from `Shared:` to the `break;` behind them. Not when the label is outside the switch, or an `if`, a loop, a declaration or an `#if` stands behind it. `gotocase.py` writes it out, and `rowtable.py` compares the table with that.

## Recipe X - Split Switch

It needs the relaxed rule (*Not proven*). For every lane, by the owner's decision of 29 December 2026: wherever it raises the score, also where the moved cases form no group.

**Use when:** a function is too complex mainly because its `switch` has many cases. Moving out what a case does doesn't help there, because every label counts.
Look first whether the cases differ only in constants or in the function they call: then a table is shorter (Recipes W, L and T).

**How:** some cases stay. The others go to a new static function in front of the old one, with the same `switch`, and `default:` hands the value on:

```cpp
static bool
FollowLeaderToTarget(CPed *ped, eObjective objective)
{
	switch(objective) {
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
		...
		return true;
	default:
		return false;	// the old default
	}
}
...
	switch(objective) {
	case OBJECTIVE_WAIT_ON_FOOT:
		...
		return true;
	default:
		return FollowLeaderToTarget(ped, objective);
	}
```

or `default: DoOther(menu, option); break;` where the cases give nothing back. The new function may hand on to a third one in the same way.
Copy the cases word for word and keep cases that run on into each other together. The old `default` stands in the last function.

If the cases need private members, the new function may be a member of the same class, static if the old one is: one new line in the header, as for Recipe E, point 2 (`members.py`), and `default: DoOther(option);`.
The value may also be a call without arguments that only reads, such as `switch(car->GetModelIndex())`: the new function asks again, and nothing happens in between.
**Name the new function after what its cases do**, and choose the cases so that this is possible, wherever they allow it. One function per commit.

**Not when** the value is a call, a case is left with `goto` or `continue`, a macro stands in the function that the check can't read, the `switch` doesn't stand by itself in the function,
or the score doesn't rise: new functions with up to eight cases raise the mean complexity of the file, which has to stay at 4.

**The check:** `splitswitch.py` compares the cases of all these functions with the old ones, word for word, for each way to choose the `#if` lines. It also looks at what stands in front of the
switch and behind it, at the variables that are handed on (by reference if a moved case may change one, or if it may have no value yet), and at the rest of the file. It needs no compiler.
**What it does not prove:** it does not run the code, and the compiled code is another one than before. So every step plays all test games and stands in the list for playing by hand if no game runs its lines.

**Planted faults** (29 December 2026, again on the newest tools before it was switched on): a line left out, doubled or exchanged, a label moved to another place, another name, number or operator, and another way out of a case, planted in 13 drafted steps:
10,593 of 10,651 refused. The other 58 change nothing: 48 leave out the last `break` of a `switch`, 10 hand on a copy of a value that nobody writes.

---

**A static variable of the old function** may go along with the cases that use it, by the owner's decision of 31 December 2026: `static BOOL noMemory = 0;` stands with the same words at the start of the one new function, nothing that stays behind names it, and the function is called once (`splitswitch.py`).

## Recipe O - One of These

It needs the relaxed rule (*Not proven*). For every lane, by the owner's decision of 28 December 2026.

**Use when:** *Complex Conditional* or *Complex Method*, and one value is compared with three or more constants in a chain.

**How:** `id == A || id == B || id == C` becomes `IsOneOf(id, A, B, C)`, and `id != A && id != B && id != C` becomes `!IsOneOf(id, A, B, C)`. The constants keep their
order. All chains of one function in one commit. The file includes `src/core/OneOf.h`; the first step of a lane brings it, with exactly the text that `oneof.py` has
(`HELPER_TEXT`). `common.h` stays as it is.

**Not when**

- the value is more than a variable or a field: a call, a cast, `*p`, `a[i++]`;
- a constant is a field, a call, a text or a number with a point, or a macro without brackets around its value;
- the chain stands beside an `&&` (for `==`) without brackets of its own: `a == A || a == B || a == C && ready` compares `ready` with the last one only.

A chain with an `#if` in the middle: only the part on one side of it.

**The check:** `oneof.py` writes every call out again. Then the whole file must have its old words in the old order, the lines of every `#if` included; only brackets
that change nothing may come or go. It works on every computer. **What it proves:** the same comparisons of the same constants in the same place.
**What it doesn't:** which `==` the compiler takes for the two types. Between numbers, enums and pointers there is only one.

---

## Recipe F - File Table

It needs the relaxed rule (*Not proven*). For every lane, by the owner's decision of 30 December 2026.

**Use when:** *Large Method*, and a constant table makes the function long.

**How:** `static const Row aRows[] = { ... };` goes from the body of its function to the place right in front of it, word for word, with the `struct Row { ... };`
that stands before it, if it has one. Only the indentation changes. Nothing else in the file does.

Since 2 January 2027 (rule V) a table without `static const` may move as well, if nothing ever writes it: it becomes a `static` one in front of its function.

**Not when**

- a value in the table is one that the program has to compute: a variable, a call, a field. A table in a function is filled in when the function first runs, one in
  front of it when the game starts. Numbers, texts, constants, arrays and `&name` are fine;
- the function is a member of a class, or has a parameter or a variable with a name that the table uses;
- the name of the table or of its struct stands anywhere else in the file, or in a header;
- the table is not `static const`, stands under an `#if` of the function, or in a block of its own. An `#if` within the table moves with it.

**The check:** `filetable.py` compares the file word for word, on every computer. **What it proves:** the function sees the same table.
**What it doesn't:** nothing; the table is data that nobody can change.

---

## Recipe Q - Pick by Number

It needs the relaxed rule (*Not proven*). For every lane, by the owner's decision of 30 December 2026.

**Use when:** *Complex Method* or *Code Duplication*, and a `switch` over 0, 1, 2, ... does nothing but give back a value that is only read, as the buttons of the pad do for each mode.

```cpp
static int16
PickByMode(int16 mode, const int16 (&values)[4])
{
	return mode >= 0 && mode < ARRAY_SIZE(values) ? values[mode] : 0;
}
```

**How:** the helper goes into the file once, word for word (its names and its number types may differ), in front of the functions and under no `#if`. The `switch` and the `return false;` behind it become
`return PickByMode(CURMODE, { NewState.Circle, NewState.Circle, NewState.Cross, NewState.RightShoulder1 });`: one value for each number, in their order, a value twice where two cases shared it.
In a function that gives a `bool`, `!!` may stand in front. One function per commit.

**Not when**

- a number is missing between 0 and the last one, there is a `default`, or something else than 0 or `false` is given back behind the `switch`;
- a value is more than `NewState.X`, `OldState.X`, a number that the function got by value, `!!` in front of one of them, `IsJustDown(a, b)` of two, `true` or `false`. All values are read now, not only the one that is asked for;
- the number is anything else than `CURMODE` or a parameter.

**The check:** `picknum.py`, on every computer. **What it proves:** each number has the words of its old case, and to read the others does nothing. **What it doesn't:** it does not run the code.

---

## Recipe K - Keep the Order

It needs the relaxed rule (*Not proven*), **and a Windows computer**. By the owner's decision of 30 December 2026.

**Use when:** one statement draws several random numbers, and a step around it is refused because the compiler would draw them in another order.

**How:** each call gets a variable of its own, right in front of the statement, **in the order in which the played game draws them today**. `fixedorder.py` says it if the order is another one.

```cpp
float y = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
float x = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
CVector dir(x, y, 0.0f);
```

After that the language says the order, and the next steps can't change it. Alone it raises no score, so it belongs into a series.

**Not when**

- something in the statement decides whether a call runs: `?`, `&&`, `||`, an `if`;
- the statement calls anything else that could draw a number;
- the compiler put the statement at several places with several orders, or the played build leaves it out.

**The check:** `fixedorder.py`. With the variables put back, the file has its old words; the order is read from the machine code. **What it proves:** the same numbers in the same order.
**What it doesn't:** the order in a build by another compiler. That one was never fixed, and is now the same everywhere.

---

## Recipe Z - Look the Row Up

It needs the relaxed rule (*Not proven*). By the owner's decision of 31 December 2026.

**Use when:** a long `switch` only picks constants, and the function goes on with them behind it. In Recipe L a row that is found leaves the function, so L does not fit.

**How:** the struct and the table of Recipe L, one row per label, the constants word for word, an `#if` around cases now around their rows. Directly behind them one function that returns the row or `nil`, in exactly these words:

```cpp
static const tFrontEndSound *
FindFrontEndSound(int16 sound)
{
	for(const tFrontEndSound &row : aFrontEndSounds)
		if(row.sound == sound)
			return &row;
	return nil;
}
```

`if(row != nil) { sample = row->sample; ... } else switch(sound) { ... }` takes the place of the old switch. Cases that do more than set constants stay in the smaller switch.

A case that stays may run on into the next one if that one stays too and still stands right behind it, word for word as before. A case that runs on into one that became a row is refused.

**Not when** a case reads a variable, or some row leaves a value unset that the code behind the switch reads.

**The check:** `lookrow.py`. **What it proves:** for each label, in every way to choose the `#if` lines, the same constant stands in the same place as before.

## Recipe AA - Ask for the Group First

It needs the relaxed rule (*Not proven*). By the owner's decisions of 31 December 2026, 1 January and 2 January 2027 (rule U), **in nine files only**: `CarCtrlChooseModel.cpp`, `ControllerTextKeyboard.cpp`, `src/skel/events.cpp`, `PlayerProcessStates.cpp`, `PedSetEntityObjective.cpp`, `CameraCutscene.cpp`, `AudioLogicScriptOneShot.cpp`, `CameraTrainNodes.cpp` and `SpecialFXLights.cpp`. Write what stays as `if(IsOneOf(...)) { ... } else switch(...) { ... }`.

**Use when:** many labels of a `switch` do the same thing and the rest is its `default`.

**How:** `if(IsOneOf(value, A, B, C)) { ... }` with `src/core/OneOf.h`, the labels in their order, the lines word for word without their `break;`. What the `default` did stands in the `else` or behind the `if`.

**The check:** `groupfirst.py`. **What it proves:** for each label and for every other value the same statements run, up to the end of the function.

## Recipe BB - Row Table for the Start of a Text

It needs the relaxed rule (*Not proven*). By the owner's decision of 31 December 2026.

**Use when:** a chain of `if(!strncmp("...", typed, length)) DoThis(); else if ...` calls another function without arguments in each link (`CPad::AddToCheatString`).

**How:** one row per link, `{ "URDLURDL4144", WeaponCheat }`, in the old order, and one loop that stops at the first text that fits: `if(strncmp(row.buttons, typed, strlen(row.buttons)) == 0) { row.cheat(); break; }`. A `#define` that only stood for the comparison goes.

**Not when** a link has a second condition, a last `else` does something, or the length is not that of the whole text.

**The check:** `starttable.py`. **What it proves:** the same texts and functions in the same order, and that each name is a plain function without arguments.

## Recipe CC - Hand the Question In

It needs the relaxed rule (*Not proven*). By the owner's decision of 1 January 2027.

Two functions that differ only in which function they call may share one body, which gets that function as its last argument. Each old function stays and only hands on its parameters and the function. `handed.py` reads the shared body once for each of them and has to find the old words again.

**The check:** `handed.py`. **What it proves:** with its function put in, the shared body has the words of each old function.

## Recipe DD - Compared by a Program

By the owner's decision of 2 January 2027 (rules R, S and T). It needs the relaxed rule (*Not proven*).

**Use when:** no other recipe can show the change: near-twins that become one function (R), a hard function that is drawn anew (S), or a switch or chain of questions that is asked another way (T). Not for `AudioLogicScriptPlaces.cpp`, whose answer changes without `FIX_BUGS`.

**How:** two commits. First the program, `docs/refactoring/compare/<name of the .cpp file>.cpp`, by itself. It holds the old functions in `namespace Old` and the new ones in `namespace New`, word for word, gives both the same inputs and compares everything they do, in order. For T it tries every input. Then the step. `compared.py` says at its top which lines the program may have.

**What is asked, all of it:**
1. every function of the step stands in the program, word for word;
2. the program is built and run on Windows, in every setting that it names, and finds no difference;
3. it notices at least 85 of 100 planted faults. Each fault that it misses needs a line `// missed:` with the reason, and **that line doesn't take the fault out of the count**;
4. somebody who did not draw the step reads both functions in full and is named with `--read-by-eye "..."`;
5. all test games play as before.

A file without such a program stays a draft. So does code that only the PS2 build has, unless its program brings stand-ins for what it calls. A computer without Windows checks the texts only; the round runs the program.

## Recipe EE - The Form with the Vector Holds the Code

By the owner's decision of 2 January 2027 (rule U).

A function has two forms of one name: one takes loose numbers and holds the code, the other takes a vector and hands its parts on. The step turns this round. No call changes.

**Score the header too.** If the old form goes into the header, the header gets its long list of arguments. In `WaterLevelFind.cpp`, `WorldGround.cpp` and `PhysicalForces.cpp` the header loses as much as the file wins, or more, so none of them gets this step.

**The check:** `vectorform.py`. **What it proves:** with the vector read as the old numbers, old and new body are the same, word for word.

## Recipe FF - One Struct for a Family of Functions

By the owner's decision of 2 January 2027 (rule U).

Recipe A for functions that can only change together: a virtual function in all its classes, or all functions whose addresses stand in one table. They change in one step, and the family has to be complete.

**The check:** `familystruct.py`. **What it proves:** with the struct written out again, each file is the old one, word for word.

## Recipe GG - A Block That No Path Reaches

By the owner's decision of 2 January 2027 (rule V).

An `if(!ok){ ... }` may go when each way to it has just asked the same and left.

**The check:** `deadblock.py`. Empty cases of a switch stay: that was not part of the decision.

## Recipe V - Shared Values

For every lane, by the owner's decision of 28 December 2026.

**Use when:** a block that belongs in a function of its own needs so many values that the function would get more than four arguments
(*Excess Number of Function Arguments*), and **three or more** of them belong together. Often the block stands there several times.

**How:** Recipe E or D, and the values that belong together go through one small struct.

```cpp
struct WheelForces
{
	CVector wheelFwd;
	CVector wheelRight;
	float traction;
	float brake;
};

static void
ProcessWheelOnGround(CAutomobile *car, int wheel, float thrust, const WheelForces &forces)
...
	ProcessWheelOnGround(car, CARWHEEL_FRONT_LEFT, fThrust, { wheelFwd, wheelRight, traction, brake });
```

1. The struct has plain fields only: numbers, enums, pointers, `CVector` and the like. **No reference**, no array, no constructor, no function.
2. Name it after what the values are together, not after the function that gets it. One line above it may say what that is.
3. The function takes it as `const Name &` or by value. Write the values in the call, `{ a, b, c }`, in the order of the fields and one for each. Each value has the
   type of its field.
4. An object that the function changes (`car`) stays an argument of its own.
5. The struct, the new function and its calls are in one `.cpp` file and in one commit.

The same block in another function too: this step for the first function, then Recipe D for each of the others, which knows the struct. If the score only rises
with the last one, open a series.

**Not when** the function writes one of the values for its caller (that is Recipe R), or a value is a text in quotes.

---

## Recipe R - Results in a Struct

For every lane, by the owner's decision of 28 December 2026.

**Use when:** a block that belongs in a function of its own has **three or more** results. Three may also be Recipe E, point 4.

**How:** Recipe E or D, and the results are the fields of one small struct, which the function gets as `Name &`.

```cpp
struct ExtractedMotion3d
{
	CVector pos;
	CVector trans;
	bool looped;
};
...
	ExtractedMotion3d motion = { CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f), false };
	...
		AddNodeMotion3d(node, totalBlendAmount, rot, motion);
```

1. The struct is as in Recipe V, points 1, 2 and 5. The same block in another function: as there.
2. The variable gets a value for **every** field where it is declared: the start values of the old variables. If an old variable has none, this recipe is not for it.
3. From there on it is read and written field by field, `motion.pos`, or handed whole to a function that takes this struct. No copy of the whole, no `&motion`, no array of them.
4. What the old code read again each time, the new function reads again, too: hand over `node` and write `(*node)->Update(...)`, if the old code did, not `*node`.

**The check for V and R:** `taken.py` writes every field as a variable of its own, in the function that has the struct and in those that get it. Then `logic.py` puts the
new function back into its calls and compares it with the old code, statement by statement, for every way to choose the `#if` lines. Nothing may be left open. All
that `step.py` asks of Recipe E comes on top. It works on every computer, takes up to a minute, and a round asks it again.
**What it proves:** the same statements with the same values in the same order, and that every field has a value before it is read.
**What it doesn't:** that the machine code is the same. If it isn't, the step is played, and it stands in the list *Not proven* if no run executes all of it.

---

## Recipe H - Share a Copied Helper

**Use when:** a split (Recipe S, point 4) has copied a `static` function, and the copies have to stay one function.
`python tools/refactoring/copied.py` lists them; [`copied-helpers.md`](copied-helpers.md) says which ones are true
copies and which only share a name.

**A step may not change one copy of such a function**, unless it changes all of them the same way, brings a copy
back to the text of another one, or shares them. `step.py` warns about it.

**How:** first bring the copies back to the same text with ordinary steps, each proven as usual. Then, in one step:

1. One copy loses `static`. Its text stays as it is. The other copies are deleted.
2. A small new header beside the files, with `#pragma once`, declares the function and nothing else. Every file that
   had a copy includes it once, as its last `#include`. A later step may add a declaration to that header.
3. Nothing else changes. If the helper calls another copied helper, share both in the same step, or that one first.
4. `step.py --recipe H --function <the helper> --commit`. It is a sensitive step.

`step.py` refuses it if the copies are not the same token by token or stand under an `#if`; if the function has a
`static` variable, a default argument, or uses what a file declares for itself; if the files have other `#define`s
before their includes; if anything else in the program has that name; if the copies, or anything else in the files,
do not compile to the same code without optimisation; or if no run executes the helper through one of the files that call it. A helper
that no run executes may be shared in the same step as all its callers, if one of them runs through each file. Lines
of the helper, and calls, that no run executes are fine: the identical code stands for them. The full replay is still needed.

**A series for it:** `series.py open --file A.cpp --file B.cpp ... --helper <name>`, with every file that has a copy,
may hold all these steps. It is kept if no file is lower than before and at least one is higher.

---

## The verification loop

After **every** step, before committing, one command:

```
python tools/refactoring/step.py --recipe E --function CThing::Update --defer-replay --commit
```

It checks scope, guard, score, the mutants tested on the changed lines, and the build, and
commits only if all pass. The replay comes later, for many steps at once (*Batches*).
Without `--defer-replay` it is part of the step.

| Result | Action |
| --- | --- |
| `scope` or `guard` fails | Revert: `git checkout -- <file>`. No exceptions. |
| `score` not better | Revert. Next function, or try it as a series. |
| `same` NOT PROVEN IDENTICAL | The function has no tests and the compiled code changed. If `lines ok` follows, the step goes on as *Replayed lines*. Otherwise revert, or write it another way. |
| `reach` FAIL | Recipes A and M only: no run executes the changed lines it lists, or a limit of the recipe is broken. Revert. |
| `mutants` FAIL | Mutants were tested on these lines and none was killed: no test protects them. The step goes on only as *Identical code* or *Replayed lines*. |
| `mutants` SENSITIVE | Fewer than half were killed. Replay the batch right after this step. |
| `build` fails | Fix the step, or revert. |
| `replay` FAIL | Revert, and report run and frame. Do not work around it. |
| `replay` UNPROTECTED | See below. |
| `replay` pending | Committed; it must pass on the desktop before it is merged (`gate.py pending`). |
| `replay` pending, sensitive | The same, but push now: the desktop replays this one first. |

The replay proves only what it executes, and mutation testing (2026-11-22) showed it
notices about two of three faults in the code it does execute. Rereading your diff is not
optional.

### Batches

```
python tools/refactoring/gate.py range campaign/win-01..HEAD
```

- **When:** after about 100 commits, and right after a sensitive step: one that touches the
  order of calls, random numbers or how floating-point terms are grouped (mostly forbidden
  anyway), or that `step.py` calls SENSITIVE. Always before `campaign/win-01` or a pull request.
- **Random numbers:** C++ does not say which of two calls in one expression runs first, as in
  `(GetRandomNumberInRange(a, b) + x) * GetRandomNumberInRange(c, d)`, nor which argument of a
  call. The compiler decides, and can decide otherwise when code around the expression changes
  or moves, even by naming a condition elsewhere in the function. `step.py` therefore
  calls such a step sensitive. Two such
  blocks with identical text need not behave the same: Recipe D can change the game there.
  Never rewrite the expression. `randoms.py FILE` lists them. Where no fault protects the
  function, `step.py` refuses such a step on a Mac: only a Windows computer can compare the order.
  A split moves such expressions too. Its check compares their optimised code (`order.py`): where
  that does not show the same order and no run executes the expression, the split is refused. Then
  leave that function in its old file. On a Mac this check comes with the next replay round.
- **Lost copies:** a new function that changes its own copy of a variable, which the old code reads
  afterwards, loses the change. `step.py` refuses it (`copies.py`) unless the compiled code is
  identical. Pass a reference, or return the new value.
- **FAIL:** the tool names the first bad commit, by halving the range (about 7 builds for 100
  commits). Revert it with `git revert` in a commit of its own and run the range again.
  Never rewrite pushed history.
- **UNPROTECTED** commits it lists are reverted, or reported to the owner.
- **ERROR** proves nothing: run it again.
- Commit the row it adds to `replay-log/<lane>.csv`.

### Identical code

A function that is not in `ready-functions.csv` has no test that protects it: no run reaches
it, too few of its faults were noticed, or its file was never tested. The same goes for lines of
a ready function whose mutants all survived. Such code may be changed if the
compiler makes exactly the same code of it before and after:

```
python tools/refactoring/step.py --recipe P --function CMenuManager::DrawFrontEnd --commit
python tools/refactoring/identical.py                      # only this check, without a commit
python tools/refactoring/identical.py range BASE..TIP      # the commits of a range that rest on it
```

- `step.py` sees by itself which functions need it. All other checks stay, except mutants and
  replay. The step needs no replay of its own but stays in the batch.
- **What is compared:** everything in the object file, that is code, constants, strings, tables
  and what each address refers to. Left out are addresses, debug information, and the file and
  line inside asserts. For a changed header all files of the project are compared.
- **What works:** in a trial on 319 steps 63% of the guard clauses, 56% of the named predicates,
  42% of the extractions and 27% of the deduplications were identical. A helper must disappear
  into its caller by itself. Do not add `inline` or `__forceinline` for it, and no other tricks:
  readability comes first. If it does not come out identical, revert.
- **Refused as well**, since the comparison cannot see it: a change in a function that leaves
  nothing in the object file.
- **Code behind `#if`:** a change in lines that this build switches off, or in the order of `#if` lines,
  is accepted only if the code is identical under every other setting of the switches in and around
  the changed functions too, each compiled before and after the step (`settings.py`, at most 32
  settings). `GTA_VERSION` is tried once for each way the conditions can turn out. Refused: a setting that did not
  compile before the step, `#if 0`, a changed `#define`, a changed line outside functions, a changed
  header, and a switch that is compared by its value or that `config.h` does not decide. A block that goes unchanged into
  another function, such as a helper right above, is compared as well; a setting that did not compile before the step
  either is then named in the commit (`Not-compared:`), and a person has to read that block. The rule
  against moving code into or out of a branch stays: a helper takes the whole block with it.
  If the played build has the same code and only another setting differs, since the compiler filled the new helper in
  differently there, the text decides (since 2026-12-26): it has to be the same at every place with the helper filled in,
  and the helper gets and returns plain variables of just its own types.
- **Code of this build that may have moved past a switched-off block:** the block itself is unchanged, but it
  now runs before or after something else. So every step that changes a function with an `#if`, `#elif`,
  `#else` or `#endif` in it is compared under the other settings as well, whatever else it changes. A setting
  that does not compile is named in the commit (`Not-compared:`), and a person reads that place. *Replayed
  lines* have no such check: for those, keep the order of everything around an `#if` yourself.
- **Limit:** the proof holds for this compiler and this build only. Another compiler, or the
  other platforms of the project, may treat the two texts differently. A branch that the compiler
  drops inside a living function (`if(false)`) is not seen either: reread your diff.
- **Handing over a variable that may be unset is refused, even when the code is identical.** The old
  condition `a && x == 1` reads `x` only after `a`; a helper `Is(a, x)` that gets `x` by value reads it
  always. That is undefined behaviour: one such step made
  the clang build crash while the Windows code stayed the same. Leave the reading of `x` where it was,
  hand it over by reference, or set it first. The same goes for `return x;` in a new helper. That an
  earlier step already hands it to a helper of the same file is no excuse. (`unset.py`; Windows only.)
  A variable of `checked-variables.csv` may go to a new helper by value, as a plain argument of a call that is a statement of its own,
  if the function is what it was with the helper written out there, and if the variable was read before in every case that comes
  to the call, or is the first thing that the helper reads. The step then rests on replayed lines or on the put back code, as others do.
- **A computer without the compiler** commits such steps as `Evidence: identical code, pending`.
  `gate.py range` and `identical.py range` on a Windows computer check them and list the ones to
  revert.

### Replayed lines

If the compiled code does not stay identical, such a step is allowed when **runs execute every
line it changes or adds**, and then passes all of them:

```
python tools/refactoring/replayed.py                       # only this check: which lines are not executed?
```

- `step.py` does it by itself, for all recipes but S, after *Identical code* was tried. It needs
  only the coverage map, so it works on a Mac too, and there comes first.
- **Every line** means every changed or removed line and every added one: in the function, in new
  helpers and at the changed calls. One line that no run executes, or of which that is not
  certain, and the step needs identical code.
- **Earlier steps:** the coverage map belongs to the code before the campaign. The lines are
  followed from there through every commit since, so an earlier step in the same function is no
  obstacle. For an added line it has to follow from the lines around it: a line that only moved,
  a statement before or after an executed one in the same block, a helper whose call is executed,
  a guard's `return` that a run must have taken. **A named condition** counts where the same condition
  stood before and the runs evaluated all its operands: `a || b` where no run gets to `b` needs
  identical code, and of a condition over several lines each line counts by itself. A one-line helper
  whose parameters have other names (`return f > min && f < max;`) counts if every call of it, with its arguments
  filled in, is word for word a condition that stood in the same function before, as often as before,
  and at each of those places a run evaluated all of it. The rules are in `replayed.py`. When they decide
  nothing, the answer is no. Compared with a new measurement of the code of 2026-12-23 17:55, on 6,287
  lines that the campaign had written: 4,043 called executed and right, none that no run executes
  (one template could not be compared), and 825 executed lines that it could not tell.
- **The logic has to be the same, too** (`logic.py`, part of the same check). Executed says little about a
  condition that lost an operand. So the old and the new function are compared step by step, with the
  helpers filled in: the same statements and the same operands in the same order. Negation, De Morgan,
  early returns, `else`, merged and nested conditions, renamed locals make no difference. An existing
  helper that lacks an operand of the old condition does, and so does a statement that moved, or two
  operands that changed places. What it cannot settle needs identical code. `python tools/refactoring/logic.py`
  shows the first difference and works on a Mac. 64 older steps that it cannot settle were read by hand:
  `docs/refactoring/read-steps.csv`.
- **Two forms that `logic.py` reads since 2027-01-01:** `*(&place)` is the place itself, so a helper may take `CPtrList *list` for a list that was
  named directly; and a struct written at the call, `F({ a, b })`, is read field by field also if a header defines the struct, as long as `src/`
  defines its name once and the step leaves that header alone.
- **A write that outlives the function** (part of `logic.py` since 2026-12-30). `last = now;` to a `static` variable, a reference
  parameter or a local whose address somebody holds has to stand at the same place, for the same variable, with the same value.
  Before, the check took it for a copy that nobody reads any more, and let it vanish. `test_lasting.py` plants such faults for
  16 kinds of targets. A step written with `tools/` from before that date is judged again before its round.
- **Values read too early** (`early.py`). A helper reads its arguments once, at the call. If the old text read a member, a global, an array element or
  something behind a pointer or reference later, or anew in each round of a loop, and anything in between can
  write (a store that is not to a plain local variable, or a call that is not known to write nothing), the
  step is refused as "replayed lines". Give the helper the object instead (`Use(a)` and `a->b` inside), or let
  it build the value where it was built (`CColLine(p, q)` inside the loop, from `p` and `q` by reference).
  Identical code still passes. A `const &` does not mean that nobody changes the value.
  What counts as no write is looked up in src/: a function of which every definition only reads, and a store
  to a plain number by its name, which cannot change something with another name. The file's macros are filled in.
- **Values read where they used to be skipped** (`early.py` too). The call reads its arguments even where the
  helper does not use them. If the old text read `a->b`, `list[i]` or `x / n`, or called a function, only behind
  a condition, `a` may be nil and the game crashes, perhaps in a situation that no run has. Such a step is refused
  as "replayed lines", unless the same pointer was read or tested on every way to the call, or is read on every
  way after it. Give the helper the object, and read the member inside.
- **The same place in the logic.** Where that comparison finds old and new the same, it also says which old
  statement stands where a new line stands now. A run that executed all of the old one executes the new one,
  also in a helper, under other names or as `x = Find(y);`. So two things pass that did not: a one-line loop whose body is a call
  (`for(...) Look(x, y);`) moved into one helper for several places, and both ways of an `if` whose text
  changed. Every old statement that a new one replaces has to be executed by some run. Nothing follows for a line like
  `if(a) return;` in one line, or from an old line that runs reach but none executes to its end: a `for` whose
  loop is always left before its third part, an `if(a) one();` that is never true.
- **Lines that cannot be executed:** a bare `else` counts if the code lines before and after it are
  executed. A declaration without a value (`float x;`, `CVector pos;`) counts if the compiler makes no
  code for it, all lines with the variable are executed, and, where it is new or moved into a helper
  or a loop, the next use sets it whole (`x = ...;`). Passing it to a function first is not enough.
  Declarations need the Windows compiler, so on a Mac they still need identical code.
- **Measured again:** `covmap-newer.json.gz` holds the coverage of fbe00bdbcb (lap1-10, lap2-20 and mac-05 with master). The tool starts from it
  for every version that contains that commit, so merge master to profit. Runs that the coverage
  build (clang) plays otherwise than the game's build prove nothing and are left out.
- **`#if` inside a function** is read as the build compiles it. A changed line in a
  branch that the build is known to compile counts like any other. Where that is not known, or the branch
  is off, it counts only if that very line was measured; nothing is concluded from its neighbours.
  A step that adds, removes or changes a preprocessor line needs identical code. The exception is an
  `#if` around a new helper (`wrapped.py`): a `static` helper taken out of an `#if` block stands inside
  the same `#if`, word for word, with nothing else in it but other new helpers, and is used only under
  that condition. The file is then also compared under the other settings of the switches. If the normal
  build does not compile the helper (`VC_PED_PORTS` is off), no run can prove it, so its code has to be
  identical with the switch on.
- **Outside functions** a step may add or remove prototypes, `extern` lines and forward declarations. A new
  struct is fine too if it only stores: `struct Name { ... };` with fields that are numbers, CVector,
  CVector2D, pointers or references, without functions, defaults, base class or static members, and with
  a name that no other file under src uses. A changed field or global variable needs identical code.
  A field may be of an `enum` type too (since 2026-12-25). `logic.py` follows such a struct into a new helper if
  the helper takes it as `const NAME &` and only reads single fields, and every call writes all fields between
  braces, as names or numbers: `DamageDoor(this, { CAR_DOOR_LF, COMPONENT_DOOR_FRONT_LEFT, DOOR_FRONT_LEFT }, damage, money);`.
  Keep each value's own type: no `5` in a `float` or `uint32` field, no `0.1` without `f`. A step that keeps the struct in a
  variable, copies it or changes a field is not followed (`fields.py`).
- **A function that may read a variable before it is set** needs identical code, because the value
  depends on the code around it. `python tools/refactoring/unset.py HEAD src/x.cpp` lists them: those the
  compiler warns about (C4700, C4701, C4703) and a short list by hand. Often it is only a `switch`
  without a `default`; the rule holds all the same. Steps made before your lane has this version of
  the tools are not measured by it. A Mac does not see it: the Windows computer that replays does.
- The commit says `Evidence: replayed lines, N changed or added lines, ...` and `Replay: pending,
  sensitive (replayed lines)`. `gate.py range` and `combine` then play all runs. It is not done before
  they passed.
- **Two calls in one expression, where the order may matter** (since 2026-12-26 08:44): `callorder.py`, called by `step.py` and
  `gate.py` for every recipe, splits included, unless the compiled code is the same. C++ leaves the order of
  `Use(Take(), Count())` to the compiler, and a change anywhere in the file can turn it round, also in a function that
  the step does not touch: a split once swapped two random numbers in a function that it left as it was. A step is refused if the played build calls
  two such functions in another order than before. If the order cannot be seen, `step.py` prints READ IT YOURSELF: make
  sure that at most one of the two sets something the other uses. That a run executes the line is no proof, since the
  trace may not hold what the calls set. `gate.py combine` compares all files with the game before the campaign once
  more. Do not write an order out yourself: undo the step, or ask.
- **Several random-number calls in one expression** (since 2026-12-24 22:45): covered if `drawn.py` sees in the
  optimised code of the played build that their order stays the same. Each such expression stands token by
  token as before, in its function or in exactly one new helper; no random call is new or gone; the order is
  the same at every place the compiler puts it. If the expression moves into a helper, a run has to execute it;
  if it stays in its function, it need not. An expression that an `#if` switches off in the played build has to
  stay as it is, in its function. Never split it over two variables. Calls whose order C++ fixes itself
  (`&&`, `||`, `?:`, the comma operator, separate statements or declarations) are no such case. Needs Windows: on
  a Mac such a step is refused, as before. `python tools/refactoring/drawn.py COMMIT` shows it.
  Since 2026-12-30 there is no other way: if `drawn.py` does not show the old order and the compiled code is not the same, `step.py`
  refuses the step and `gate.py` refuses the commit, whatever the recipe. A Mac has no compiler for
  `drawn.py`, so there such a step is always refused. "The games will show it" is no answer: a line that no
  run executes would keep the fault.
- **Executed is not used** (since 2026-12-25). A run can execute a line whose result nothing in that run reads: lane
  lap1 met a camera height that is worked out in the runs, but used only with the classic controls. The replay stays
  the same whatever the line does. So ask of every changed line that works out a value: does a line that a known run
  executes read it afterwards, and does that change the game, the picture or a random number? If it is only read behind a
  condition that no known run fulfils, the line counts as **not executed**: it needs identical code or a
  new run. Look yourself and write one line about it in the commit message. Before a pull request two tools look, too:
  `putback.py COMMIT...` lets the compiler put the new helper back into its caller and compares the machine code. If that
  is identical, the lines mean the same, used or not, and nothing more is asked. It is no evidence for the game's own
  code, so the replay is still needed. `noticed.py BRANCH --proven COMMIT...` plays the rest with wrong values.
- **Where no run executes a line of Recipe E** (since 2026-12-25; also lines that `#if` switches off): `step.py` asks
  `putback.py`. The machine code has to be the same with the new function put back into its caller, in this build and in
  every combination of the switches in and around the changed functions. Old and new are compiled with the same
  options. A helper that stays a call, a combination that did not compile before the step, and a line of the helper
  that no combination compiles are refused. All other checks stay, and the step is replayed as well. The commit
  names the options and the switches (`Put-back:`). Recipe C has this too, and Recipe P under conditions of its own (see there).
- **Not covered:** code that `#if` switches off (but see the point above), splits.

### Not proven (switched on)

**In force** since the owner turned it on: `SWITCH` in `tools/refactoring/unproven.py`. Take the tools from campaign/win-01 first: with
the switch off, `step.py` works as before. If it is ever turned off again, a round refuses every step that says `Not-proven:`.

With the switch on, a step of Recipe E, P, G, D, C, M, A, S or T may also be made where no test, no run and no compiler shows that it is
right: a line that no run executes, a line of `weak-lines.csv`, other machine code. `step.py` tries all other evidence first.

- **What stays:** the build, all replays before the merge, the other settings of the `#if`s, the score, one recipe on one function
  per commit, `guard.py`, `logic.py`, unset variables, the order of calls and of random numbers.
- **Where `logic.py` cannot follow** or the order of two calls is not to be seen, a person or an agent reads old and new and gives the
  reason in one line: `--read-by-eye "..."`. Without it the step is refused. A `goto` that became something else always needs it.
- **Such a step also has to keep its words** (`samewords.py`): with every new helper written out at its calls, the names, constants,
  numbers, texts, operators, loops and jumps have to be the old ones, in the old order, and a parameter has the type of what it is given.
  What was swapped, added or lost is named, and the step is refused: a swapped constant compiles, and no game shows it. A
  condition may be turned round if all of it is and a jump follows. If the check can't write a helper out, make the step smaller.
  A block may also become a call of a static helper that is there already and stays as it is: it is written out, too.
- **Recipe A** has a check of its own, as a swapped argument compiles and no run shows it: `argmap.py` writes every call, old and new,
  in the order of the old parameters, also between the `#if`s of other platforms, and the whole text has to be the old one again. The
  body of the function says which field is which parameter. Refused: a call that is left the old way in any file, a struct that is not made in the
  call, an argument that changes something, calls in arguments that change places or use the same thing. Parameters of
  one type beside each other (`float x, float y`) are read by eye only if the body never reads one of them. `only-arguments.csv` lists the files where nothing else is left.
  - A declaration may leave the names out. A name that it shares with the definition has to stand at the same place.
  - A default value stays as it is, on the last parameters and outside the struct. Every call leaves out what it left out before.
  - A class with a function of the same name is left alone where the call goes to a global object (`AudioManager.ReportCollision`).
  - A file with a call may get the one `#include` of the header that defines the struct, as its last one. That header may bring no name that
    the file uses, and include no other.
  - A variable that may be unset in a caller is no obstacle if the step changes only the arguments of the call there and the variable is
    not one of them, or only its address (`&curNode`), as before. Then read whether every path that reads it sets it, and say so with `--read-by-eye`.
- **Never:** never-compiled code, Recipe H.
- **Code that the played build leaves out by an `#if`,** a line, a function or a whole file (`leftout.py`, `unplayed.py`): no game and nobody who plays gets there. Equal machine code is the best proof. Without it, the step may go in if `everybranch.py` finds old and new the same in **every** branch of the `#if`s, the left-out ones included: by the words (`samewords.py`), by the logic, once for each combination of the conditions (`logic.py`), for Recipe A by the places of the arguments (`argmap.py`), for Recipe T row for row (`phrases.py`). If none of them can read it, it is refused. A split (Recipe S) still needs equal machine code there. `play-by-hand.md` names these steps under "Not reachable by playing". Everything else stays: one function per commit, unset variables, the order of calls, and that all settings compile.
- The commit says `Not-proven: 2 of 9 lines executed by no known run`. It waits for a round with all runs.
- A lane without the compiler may have promised `identical code, pending` where it is not. If such a step passes every check here with
  nothing to read by eye, the round keeps it, writes `NOT PROVEN` at the top of the lane's results and notes it in
  `not-proven-found.csv`. Otherwise it is refused as before.
- `not-proven.csv` lists these steps by file and function, `not-proven-play.md` says what to play by hand, the riskiest first
  (the places are in `play-places.csv`). After a crash: `python tools/refactoring/unproven.py --in FUNCTION`, then `git revert COMMIT`.
- Where fewer than a quarter of the planted faults in the function were noticed, `step.py` warns
  and writes the count into the commit. Reread such a diff twice.
- A file's 50% bar no longer closes it: its functions go by these two kinds of evidence.
- **Limit:** a run that executes a line need not notice a fault in it. In November 2026 the replay
  noticed 65% of the faults planted in code that it executes. This is weaker than identical code.

### Four relaxed rules

For all four lanes, without an end: lane mac after 4d70eee0d and lane lap2 after 158ecf1f4 (campaign/win-41) by the owner's decision of 27 December 2026, lanes
lap1 and win after 592e4ce53 (campaign/win-80, in `master` since 39be78a61) by the decision of 30 December 2026. Before that they were on trial in round 41. `trial.py` is the switch. What each rule allows is in its head, why in `safeguards.md`. A commit that uses one says so in a line
`Trial: return`, `declaration`, `left-out` or `long series`, so that the results of each rule can be counted. All other rules hold for these steps, too, and all of
them for every other step. Structs with a reference field stay refused.

### Unprotected code

No harness run executes about a third of the functions. Change them only as *Identical code*.
Do not pass `--accept-unprotected` unless the project owner said so for that file.

---

### Pull requests

Steps stay on the lane's one long-lived branch, pushed regularly. One pull request per 200 to
300 commits, or when the lane's files are finished; see the README, *Working in parallel*.

---

## Growing the catalogue

A new or changed recipe is a finding of the study, so it needs evidence:

1. **The need.** A file or function where the catalogue has nothing left, with the smell
   and score that remain.
2. **A probe.** Try the change on one real function. Record the score before and after,
   the guard and the replay.
3. **The recipe.** *Use when*, *How*, an example from this codebase, and when not to use
   it. Add it as `## Recipe <ID> - <Name>` with an ID not in use.
4. **A row** in *Catalogue changes*, in the same commit, which changes nothing else.

While several lanes work in parallel, a lane writes points 1-3 as a proposal and the
integrator adds it here (README, *Working in parallel*).

Work it out from this codebase. Do not consult the catalogues of the other campaigns; if
you already know a similar recipe from one, say so in the row.

## What the checks take since 30 December

By the owner's decision of 30 December 2026, for every lane:

- **Recipe S: a new line that declares an existing function** in the new header (`splits.py`). It has to say the same as the function itself. A type, a variable or a declaration that moves has to stand under the same `#if` conditions as before.
- **Recipe A: a copy of what the function got as `const T &`** (`heldcopy.py`), if nothing that the function can reach writes to such an object while it is still read. Only for types whose copy is their numbers, such as `CVector` or `CRGBA`; `CMatrix` stays refused.
- **`T const &` is `const T &`** for every check (`cppscan.const_first`).
- **Recipe V: a field of another object as a value**, such as `node.pos.x` (`fields.py`, `classes.py`), if its type is certain. A parameter of a member function that has the name of the field doesn't count as a second one.
- **Recipes V and R: a struct with an `#if` inside** (`taken.py`). Everything is asked once for each way to choose the lines. The recipe wants its three fields in one setting, not in all.
- **A function in a split-off file that was written anew from its first to its last line** (`splits.py`, `was_known`), if its commits show that it had lines of the original since it came.

Three more, by a second decision of the same day:

- **Recipes V and R in a function with an `#if`** (`unproven.py`, `everybranch.py`): the check follows every field through every way to choose the `#if` lines, those under `#if 0` too, and that is enough. `samewords.py` is no longer asked. For every lane.
- **A moved `return` in a helper with variables of its own** (`trial.py`, rule *return*): the helper may begin with declarations of plain numbers, such as `float eA, eB;`. Each is declared once in the old function with the same type, the helper always sets it before it reads it, and the old function no longer needs its value after the call.
- **Recipe F**, a constant table in front of its function (`filetable.py`). For every lane.

And by the decision of that evening: **Recipe Q**, *Pick by Number* (`picknum.py`), for every lane, and **Recipe K**, *Keep the Order* (`fixedorder.py`), for lanes with a Windows computer. Also: Recipe V as a member function with one forward declaration
(`members.py`), three values given back by a helper of Recipe E or D (`outputs.py`), and Recipe A with an `#if` between the arguments (`argmap.py`).

Three things that the check for tables (`rowtable.py`, Recipe L) could not read before: an empty statement behind a switch (`};`), a case that stands in braces and only sets values, breaks or returns, and the address of a field in a row, `{ rsESC, &CPad::TempKeyState.ESC }` for `*row.state = value;`.

And since the evening of that day, repairs of false refusals: a case that stays in the smaller `switch` behind the loop may be a block with what it declares and with its `break;` or `return` inside; it keeps its braces, and its words have to stay the same (`rowtable.py`). `A->m_fMass*factor;` declares nothing (`fields.py`). `const CVector &pos = ...;` writes nothing, and neither a list of pointers nor, for a `CVector`, a pointer to whole numbers can hit the copy (`heldcopy.py`).

**`checked-variables.csv` holds versions.** A step that changes a condition around a listed variable, or a line that names it, needs an entry for the version it makes, with its own commit, by somebody who has read that version. The version before needs one too. If a new helper gets the variable by reference, the entry has `helpers` in the column `scope`, and it counts only for exactly the texts of that commit. By value stays refused. On a Mac `step.py` does not see these warnings, so lane win adds the entries before a round.

**Stricter: a new struct, enum or table stands under the same `#if` as all that use it** (`sameif.py`, asked by `step.py`). Without the switch its types may not exist, and the file no longer compiles; that happened once (56137ebc0).

**Stricter: a number may not change its type on the way into a new function** (`numbertypes.py`, asked by `logic.py`). The game switches off the compiler's warnings about that (`common.h`). `float` as `int`, `uint32` as `int32`, `int32` as `uint8` and `CVector` as `CVector2D` are refused; a `bool` for a number is fine where the function only asks whether it is zero. Where nobody can tell the type, the step passes, and `narrowed.py TIP --base COMMIT` asks the compiler before a round (Windows).

Repairs of 31 December: Recipe V takes a new struct with an `#if` inside (`structif.py`), if the same `#if` stands around the whole field, around its value between the braces and around each use, without `#else` and without one `#if` in another; `everyswitch.py` compiles every combination of the switches in it. `struct X;` may be added in a header under a switch that no build here has on, and `CVector()` counts as a variable that nothing has set (`taken.py`). A new method may stand under an `#if` that the played build has on, if its declaration does, too (`wrapped.py`).

More repairs of 31 December: Recipe V takes texts in quotes for `const char *` fields that the function neither compares nor casts (`taken.py`). A split may leave names aside that stand only in files which no build compiles together with it, and one header line may declare a `static` function that stands in both halves of one `#if` (`splits.py`). A helper for the `#else` half stands in `#if !(X)`, X word for word (`wrapped.py`). A variable of a class whose constructor sets every field is not unset (`setitself.py`). Recipe L takes a switch inside a branch of an `if` (`rowtable.py`), and a table may not leave a `switch` behind that has only its `default`. With Recipe D the numbers of a removed copy may remain under a part of its `#if`s (`guard.py`). Recipe A takes a function with a plain default value in its own head, if only its file names it (`argmap.py`).

And later that morning: a struct of Recipe R or V may be made right behind an `#if`, `#else` or `#endif` line, if in each branch in front of it a statement has ended (`taken.py`). Recipe A no longer asks a person about parameters of one type beside each other: the body says which field is which, and every call is put back to its old words with that. It still asks if the body never reads one of them (`argmap.py`).

**Five checks for recipes that are only drafts** are here with their tests, and **all are off**. Nobody may use these recipes before the owner says yes:

| Draft | Check, and its switch | What it would allow |
| --- | --- | --- |
| Y | `gotocase.py`, `rowtable.GOTOS` | Recipe L for a `switch` whose cases share their ends through a `goto` |
| Z | `lookrow.py`, `ON` | a row that is looked up and then read, for a `switch` with more code behind it |
| AA | `groupfirst.py`, `ON` | a group of labels asked for with `IsOneOf()` first |
| BB | `starttable.py`, `ON` | a table for a chain of `strncmp` |
| X | `splitswitch.STATICS` | a `static` variable goes along with the only cases that use it |

## Catalogue changes

| Date | Lane | Change | Evidence |
| --- | --- | --- | --- |
| 2026-12-23 | win | Founded with E, G, P, D, S from 3SX `fea568087`, restated for C++ and re3's style. Changed from the founding text: steps are checked before the commit, not after; the target is 10.00, not 4.00; the guard also covers operators and `#if` context. | none yet |
| 2026-12-23 | win | Rule 2: the same recipe may be applied several times in one function in one commit, until the score visibly rises. | Scores from about 1.1 up are given with two decimals. |
| 2026-12-23 | win | Verification loop: replays in batches of about 100 steps; a check of the mutants on the changed lines at every step. | Replays took most of the time. |
| 2026-12-23 13:49 | win | *Series*: steps may be judged on Code Health together instead of one by one. Decided by the project owner. Every step without a `Series` trailer, so every step made before this, was judged alone. | From 1.1 up the score shows only two decimals, and splitting a large function pays off only after several extractions. |
| 2026-12-23 14:07 | win, lap1 | Recipe S: early split of `Cam.cpp` only; splits are checked, replayed at once and recorded in `splits.csv`. | The owner's decision, reported by lane lap1. 35 drafted extractions gave no visible gain in a file of 5,600 lines, and emptying its largest function would give 1.30. |
| 2026-12-23 | win | Verification loop: steps in functions with several random-number calls in one expression are replayed at once. | Merging two identical loops of `CWeather::AddRain` (dac5aef8) changed the rain: the compiled code shows that they drew their random numbers in different orders. |
| 2026-12-23 15:15 | win | Verification loop: functions that no test protects may be changed in all files if the compiled code stays identical (*Identical code*). Before, they were closed. Decided by the project owner, 2026-12-23 15:15; passed on to this lane. | Trial on 319 existing steps: about half were identical, and both steps known to change behaviour (dac5aef8, 34b8b380) were not. |
| 2026-12-23 15:58 | win | Recipes A (*Argument Structs*) and M (*Merge Near-Duplicates*). Decided by the project owner, 2026-12-23 15:58, only where replays run the function and every changed caller; passed on to this lane. Worked out from this codebase. | Drafts on `Sprite.cpp`: A alone 8.54 to 9.09 (11 functions, 28 calls in 8 other files), with M 9.68, and all 78 runs identical. `Curves.cpp` with A: 9.68 to 10.00, only compiled. The compiled code differed in every trial, also for an inlined helper. |
| 2026-12-23 | win | Recipe A: a caller outside the ready list may change its call if every fault put into that call was noticed. | Callers of the pilot's functions are in files without mutation results, so the 50% bar can say nothing about them. A value in the wrong place is what can go wrong in a changed call, so that is what is tried. |
| 2026-12-23 | win | *Replayed lines*: a function that no test is known to protect may also change where runs execute every changed and added line. | Decided by the project owner, 2026-12-23 17:53; passed on to this lane. Weaker than identical code: the replay noticed 65% of the faults planted in executed code. |
| 2026-12-23 20:35 | win | 13 more runs, one seed each (91 in all): peds with objectives of scripts, groups, gangs, trains, explosions of every kind, aiming, the remote-controlled car. | They execute 3,547 more places in the code (44,592 to 48,139 of 79,873). The 78 runs before them stay identical with the new harness, each new one repeats exactly, and the full set takes about 3 minutes. |
| 2026-12-23 21:20 | win | Several random numbers in one expression: refused before the commit on a Mac if no fault protects the function. | Extracting the animation frame from `CParticle::Update` (9dd344b4) changed the order of the three calls in `CVector(random, random, random)`, seen in the compiled code; 16 of 91 runs differed. The step waited for the comparison on Windows, and others were built on it. |
| 2026-12-23 21:55 | win | The check of a split also compares the optimised code of functions with several random numbers in one expression. | It compiled without optimisation, where such an order never changes. Of the splits checked so far, one does not show the same order: WaterLevel (`AddBirdsOverWater`). The runs execute it and passed. |
| 2026-12-23 21:55 | win | A step whose new function changes a copy of a variable that is read afterwards is refused. | Such a mistake compiles without a warning, and only a run that reads the variable shows it. Of 1,907 steps in all lanes none had one. |
| 2026-12-23 22:20 | win | The order check follows each random number to where it is stored. If a split changes the order, look for another grouping: move the function together with those it calls. | Splitting cars, waits and movement off Ped.cpp swapped the two numbers of the blood pool's position in `CPed::ProcessControl`, which no run executes, so 91 of 91 runs passed. Moved together with `Chat`, `SetWaitState` and `Wait` it keeps the order. |
| 2026-12-23 22:20 | win | Replay rounds merge a lane with master only and take just the harness from the shared branch. | The shared branch now also holds refactored files of one lane. |
| 2026-12-24 01:30 | win | Six more short runs (97 in all): shooting from a car, a shotgun that hits people and walls, a path the game searches for the player. | They execute 575 more places in the code (47,277 to 47,852 of 78,806), among them `CPedPath::CalcPedRoute` (112 of 119) and `CWeapon::FireInstantHitFromCar` (38 of 45), which no run reached. The 91 runs before them stay identical with the longer harness; each new run repeats exactly, also with disturbed timing. The mutation results so far come from the 91 runs. |
| 2026-12-24 02:20 | win | Bare `else` lines and declarations without a value no longer stop a step by themselves. Functions that may read a variable before it is set need identical code. | Neither line can be executed. An unset variable changes with the stack around it, so passing runs prove little there: found in `CWeapon::FireInstantHit`. |
| 2026-12-24 02:20 | win | Seven more short runs (104 in all): controller setups 1 to 3 on foot and in cars, a start without settings, the chase camera that scripts use under roofs and on slopes, a wall beside the rocket launcher. | They execute 287 more places in the code (47,852 to 48,139 of 78,806), among them the cheat codes in `Pad.cpp`, the roof branches of `CCam::WorkOutCamHeightWeeCar` and the lowrider's hydraulics. The 97 runs before them stay identical with the longer harness; each new run repeats exactly, also with disturbed timing. |
| 2026-12-24 02:25 | win | Eight more short runs (112 in all): fire engine, ambulance, coach, bus, a train and a plane with the view turned, police chases with a rifle or petrol bombs. | They execute 383 more places in the code (48,139 to 48,522 of 78,806), among them the change of islands in `Collision.cpp` and `CPed::Solicit`. Each repeats exactly, also with disturbed timing. The harness is unchanged. |
| 2026-12-24 03:25 | win | `PASSED: <branch> at <commit>, merged with master` in a results file now means: played by itself with that master. A branch that was only played together with others is named in one line with them. | Pull requests are merged one at a time. A branch that is in a pull request, or has a newer one after it is played by itself in the next round, and again when master has moved. |
| 2026-12-24 09:20 | win | Seven more short runs (119 in all): every page of the menu, binding every key, playing with every key and button, the cheats. | They execute 3,155 more places in the code (48,522 to 51,677 of 78,806), most of them in `Frontend*.cpp` and `ControllerConfig.cpp`. The 112 runs before them stay identical with the longer harness; each new run repeats exactly, also with disturbed timing. |
| 2026-12-24 09:20 | win | The harness fills the memory of new objects with zeros. | The original reads some fields that it never sets, so about one start in ten went its own way in one new run (3 of 32). With a fixed value all 48 repeats agree. |
| 2026-12-24 09:20 | win | The harness writes textures, render states and the vertices of 3D effects to a file beside the trace (`<trace>.draws.csv`), and `gate.py` can compare it. In force since 24 December, 11:05. | The trace missed a wrong weapon picture, a wrong texture filter and wrong fog; the new file shows each of them in 2,999 of 3,000 frames. Not covered: models (cars, people, buildings) and the settings of shaders. The trails of bullets are left out, as the original draws them differently from run to run (`CWeapon::FireInstantHit` gives a shot that hits nothing an end point that was never set): a step in `CBulletTraces` needs identical code. |
| 2026-12-24 09:35 | win | On Windows, `step.py` compares the compiled code of every step that touches no header (splits and Recipes A and M apart), also for ready functions. The same code is recorded in the commit and needs no replay of its own. | Such steps were marked "Replay: pending" although the compiler had nothing to change, and they filled the rounds. Where the code differs, nothing changes for a ready function. |
| 2026-12-24 09:35 | win | Recipe G: `if(E) return true; break;` may become `return E;` under four conditions. | Asked for by a lane; the plain `return` is one path less to read. |
| 2026-12-24 09:35 | win | One more short run (120 in all): everything that scripts put on the screen and the radar, from markers in all colours to the pager. | It executes 537 more places in the code (51,677 to 52,214 of 78,806), most of them in `Hud.cpp`, `Messages.cpp`, `Radar.cpp` and `Pager.cpp`. It repeats exactly, also with disturbed timing. |
| 2026-12-24 09:42 | win | In the newer coverage map, a run counts when the clang build plays the same game, also if the hash of its 2D draws differs while their number is the same. | Clang rounds some coordinates otherwise. In 16 of the 17 runs left out so far, today's master and the original play exactly the same when both are built with clang. Eleven of them differ only in that hash and count now; six stay out. |
| 2026-12-24 10:10 | win | `replayed.py`: a `case` label counts as reached as before if it is alone on its line and there once, its `switch` is the same and is reached, and nothing falls through into it. | `return E;` for `if(E) return true; break;` was refused although runs enter the case. Cases that no run enters are still refused. |
| 2026-12-24 10:10 | win | Recipe N: delete never-compiled code, from a fixed list of approved blocks, with identical code only. | The owner approved two blocks. |
| 2026-12-24 10:10 | win | In the first coverage map, the two cheat runs `s64` no longer prove that a line is executed. | They play otherwise when the original is built with clang, and were missing in the list of such runs since 09:31. |
| 2026-12-24 11:05 | win | Drawing steps count on the replay again: `gate.py` compares the draws files, and fails a build that wrote none. | The original three times, master and two lanes' branches draw the same in all runs. |
| 2026-12-24 11:05 | win | Two more runs (122 in all): radar icons on cars, people and objects; every key asked for. | They execute 236 more places, among them all of `GetIsKeyboardKeyJustDown`. |
| 2026-12-24 11:05 | win | The computer's own mouse stays out of a run. | In one of the first plays of the run that asks for every key, the player differed for 26 frames; most likely the real mouse reached the game, whose window was in the foreground. With pretended clicks, 3 of 9 runs differed before and none after the change. |
| 2026-12-24 11:10 | win | Recipe S: a `const` whose constructor only stores plain values may be in both files. A `static const char *` that is copied is refused also where the compiled code is not compared. | `Frontend.cpp` could not be split because of its 15 colours. Checked in the text and, for files without enough mutation evidence, in the compiled code. |
| 2026-12-24 11:45 | win | Recipe S: a constant that stays in the original may read one that both files have (`SLIDERON_COLOR = SELECTEDMENUOPTION_COLOR`). In every file the constant that is read must come first. A failed assertion ends a run and goes to its trace. | The check took the original's own start-up code for another file's. The order was not checked before: a constant that reads a later one gets zeros. All 134 splits made so far pass. A window waited for a click, and after Ignore the run went on. |
| 2026-12-24 11:50 | win | Recipes A and M: `reach.py` follows lines through earlier steps and reads the newer coverage map, with the code of `replayed.py`. The rule is the same: runs execute every changed line, each caller's too. | It refused every line that an earlier step had written. Runs that only the coverage builds play this way no longer count, as for *Replayed lines*. Checked on the steps of these recipes so far: 141 more of their lines are known to be executed, and none is lost. |
| 2026-12-24 12:00 | win | Recipe S: several splits in a row may repeat the same constants. In the check of what runs before main, a name that belongs to one file (`static`, or a `const` without `extern`) is another thing than the same name in another file. | The second split of `Frontend.cpp` was refused because of the colours that the first had copied. A constant that files share, and a call into the new file before main, are still refused. The earlier splits that move a global with a constructor pass again. |
| 2026-12-24 12:40 | win | Recipe S may move enums, structs, typedefs, inline functions and the #defines they use, which both files need, to one new header, unchanged. The compiled code of such a split is always compared. | Splits of AudioLogicVehicle, AudioLogicScriptObject and Renderer were refused only because both halves need such declarations. Tried on all three: accepted with the header, refused with one changed enum value or another order. All 130 earlier splits pass as before. |
| 2026-12-24 13:50 | win | Three gaps in the checks: (1) a whole `#if` block that moves into a helper right above its function is compared under the other settings too; (2) in a split, a warning that moved with its line is not new, counted against the original before the split; (3) a constant with a constructor may stand in a new file inside one more `#if` than in the original. | (1) The order of the lines in the file stayed the same, so a step passed although its other half no longer compiled. (2) and (3) refused splits that were right (`re3.cpp`, `Frontend.cpp`). |
| 2026-12-24 14:05 | win | Nine more runs (131 in all): saving, loading and a new game; arrests, deaths and failed missions; cameras of scripts and looking behind; low roofs; garages; the cinematic camera. The key F12 (a screenshot) is no longer pressed. | They execute 2,043 more places in the code (52,454 to 54,497 of 78,806), most of them in `Garages.cpp`, `Camera.cpp`, `GenericGameStorage.cpp` and `Pools.cpp`. Each repeats exactly, also with disturbed timing. Of the 122 runs before, 119 stay the same with the longer harness; the three that pressed F12 were recorded again. |
| 2026-12-24 14:10 | win | On the replay computer the tools put temporary files in a folder on a second drive, one folder per run, removed at its end. Replays, rounds and mutation runs stop with a clear message when a drive they write to has less than 5 GB free. Other computers: `"temp_dir"` and `"least_space_gb"` in `build/refactoring-machine.json`; without `temp_dir` nothing changes there. | Old temporary files had filled the system drive with 26 GB. Only the environment of our own processes changes, no system setting. |
| 2026-12-24 14:30 | win | `replayed.py` tells functions of the same name apart by the types of their parameters; those with the same types too (two versions behind `#if` and `#else`) prove nothing. The lines of a split-off file are followed from the commit before the split, also after a rebase. | It stopped at `CPed::SetObjective`, and where two overloads changed in one commit it gave one the runs of the other. |
| 2026-12-24 14:30 | win | A helper taken out of an `#if` block stands inside the same `#if`; a split-off file is compiled with the switches it mentions, both ways, before the commit. `everyswitch.py BRANCH` (about 5 minutes, Windows) before every pull request: it turns each switch the other way, one at a time. BROKEN has to be repaired first, TO READ is for a person. | Nine files no longer compiled in another setting. The normal build, the replays and `identical.py` do not see it. |
| 2026-12-24 15:00 | win | A step may move an enum from inside a function to file level in the same .cpp file, so that a helper can use it (`enums.py`): the same enumerators, order and values, token by token; its names stand nowhere else in the preprocessed file; the same `#if` around it. The rest of the step is judged as usual. | An enum makes no code. It opens `FindSection` in `FileLoaderObjects.cpp` and two series in `FileLoaderScene.cpp`; tried on the first with `section` given by reference (`find-section.patch`): identical code, and runs execute every line. Three other spellings, with the section returned, compile to other code. |
| 2026-12-24 15:00 | win | Steps in a split-off file need not wait for the replay of the split, if the check of the split has passed on Windows (unoptimised, every function the same), the split moved no global with a constructor or other start-up code, and the step compiles to identical optimised code. Closed until the replay: a split that moved start-up code, drawing code or render states, or whose check was refused or is pending; and steps that rest on replayed lines. | A split that is refused takes everything on top of it with it. Every split is still replayed before a pull request. |
| 2026-12-24 15:00 | win | Recipe S: in the check of a split, a lambda of the standard library's own headers is known by its code, not by its number in the file. The game's lambdas keep the strict check. | The compiler numbers lambdas per file, so functions of `std::string` seemed to differ, and a split of the debug menu off `re3.cpp` was refused. In `re3.cpp` this concerns six lambdas; its other 19 are the game's. Tried: renumbered is accepted, other code in the lambda is refused. |
| 2026-12-24 15:20 | win | `replayed.py` also compares the logic of old and new, with the helpers filled in (`logic.py`), and refuses a step where it is not certainly the same. Older steps: `read-steps.csv`. | It accepted `while(!IsFieldSeparator(*line))` for a condition that also tested for the end of the line, because runs execute it. Of the 602 steps accepted before, 538 are the same by the new check and 64 by reading; none was wrong. |
| 2026-12-24 15:20 | win | Recipe S, shared header: C++ keywords never count as names that the original declares, unless a `#define` replaces them. | `struct { ... } providers[N];` is not understood, so every word in it counted as declared, `char` and `struct` too. A split of `sampman_oal.cpp` was refused. |
| 2026-12-24 15:45 | win | New `#if` and `#endif` lines outside functions are allowed around new `static` helpers, under exactly the conditions of the block they come from (`wrapped.py`, for `identical.py`, `replayed.py`, `step.py` and `gate.py`). The other settings are compared, too; on a Mac this waits for the Windows computer that replays. | The rule of 14:30 asks for such an `#if`, but the checks refused it. Tried on `PedDamage.cpp` at campaign/lap2-11: `ReactIfOther(driverOfVeh, this, damagedBy)` and `LetPassengersReact(this, damagedBy)` pass with `VC_PED_PORTS` off and on, two others compile to other code with it on. |
| 2026-12-24 16:13 | win | Recipe S: if one `#if` without `#else` encloses the whole original and every part, the new shared header is included under it and repeats it. A helper inside its own `#if`: an older `#endif` is no longer taken for the new one, and a switch set by the build, not by `config.h`, no longer refuses a helper that the normal build compiles. | `sampman_oal.cpp` is one `#ifdef AUDIO_OAL`, so no split of it could share a header. `PadRead.cpp` was refused for an `#endif` of the function above, and then for RW_D3D9. |
| 2026-12-24 16:35 | win | Two more runs (133 in all): the ambulance mission of the story script, and the computation of what the cull zones hide. The newer coverage map is that of master 363f68f9. | They execute 1,229 more places in the code (54,497 to 55,726 of 78,806), most of them in `ZoneCull.cpp` and `AudioLogic.cpp`. Each repeats exactly. The other 131 runs play the same with the longer harness. |
| 2026-12-24 17:03 | win | Recipe E, point 5: a jump that leaves the block may become a `return` in the helper, if it goes exactly to where the code goes on after the block, no other jump enters or leaves the block, and the compiled code is identical. `step.py` asks for identical code whenever a step leaves fewer `goto`s. | Loops that end with `goto done;` could not be extracted, although the compiler can prove such a step. |
| 2026-12-24 17:37 | win | `replayed.py`: where the logic of old and new is the same, the runs of an old statement count for the new one at its place. | Two shapes were refused although runs execute them: one-line loops around a call, and both ways of a condition whose text changes. Compared with a measurement of the later version on 36,271 lines: none is called executed that was not, apart from five places where the runs themselves differed (the clock, a key pressed at the computer) or the helper has another use there. All 609 earlier steps are judged as before. |
| 2026-12-24 18:05 | win | `early.py`, asked by `logic.py`: an argument that is read at the call, before something can write what the old text read later, is refused. | `scan-column.patch` (171f374b, withdrawn) built the line of a search once per column instead of per sector. A caller gives a part of the result as the start of the line, so the search would have gone on from another point. All 635 steps with replayed lines were judged again: 20 are refused by the rule and were read by hand with their callers, as were those that cannot be compared. None can get another value (`read-steps.csv`). |
| 2026-12-24 19:28 | win | Recipe E, point 5: a block may be extracted if every jump out of it is the same `return <constant>;`, or every one a bare `return;`, with identical code. | Asked by lane lap2: `CAutomobile::RcbanditCheck1CarWheels`, 9.53 to 10.00. |
| 2026-12-24 18:40 | win | `early.py` also refuses arguments that the old text read only behind a condition. `logic.py` reads a `case` inside an `if` and a `switch` without braces, so 83 of the 85 steps that it could not compare can be; the other 2 are read by hand. `replayed.py`: lines in a branch that is known to be compiled count like others; an inner `#if` says nothing about the branch around it; an empty table of switches is never stored. | Asked by the lanes: a nil pointer there would crash the game in a situation no run has; CHud::Draw was refused although runs execute its lines; a test had stored an empty table. |
| 2026-12-24 19:03 | win | `early.py` looks up in src/ what cannot write, and fills in macros. `replayed.py` gives the reason of `logic.py`. | Asked by the lanes: three false alarms in Radar.cpp, ZoneCullTest.cpp and ZoneCullIndices.cpp. |
| 2026-12-24 19:36 | win | Recipe H: a helper that a split has copied may be shared through a small header, and a step may not change one copy alone (`step.py` warns). A series may cover all files with a copy. `sampman_miles.cpp` is compared with AUDIO_MSS. | Asked by lane lap2: four copies of `CheckForPedsOnGroundToAttack` had drifted apart; a file that the played build leaves empty could not be compared. |
| 2026-12-24 20:50 | win | Recipe H: lines and calls that no run executes are accepted if the helper runs through every file that calls it, because the compiled code of all copies and callers is identical. `early.py`: a function that only reads may also be called with arguments. | `CheckForPedsOnGroundToAttack`: no run attacks a ped on the ground. False alarm for `GetSector(x, y)` in a step of lane lap1. |
| 2026-12-24 22:10 | win | Recipe E, point 4: a block may write two outer variables, passed by reference, or one returned and one by reference, if the helper has one purpose that its name says. Three or more: skip it, as before. | Asked by the lanes. One output was the limit; four accepted steps already had two, and they stay. `step.py` will count the outputs of new helpers later. |
| 2026-12-24 22:00 | win | Nine more runs (142 in all): searches in cubes, planes at the ends of their paths, police helicopters, full memory for models, all positions of the cinematic camera, all camera modes on foot and in a car, collision shapes, island loading on medium and high. The newer coverage map is that of master 3c396721. | They execute 905 more places in the code (55,726 to 56,631 of 78,806), most of them in `Cam.cpp`, `Camera.cpp`, `Streaming.cpp`, `World.cpp` and `Heli.cpp`. Each repeats exactly. The other 133 runs play the same with the longer harness. |
| 2026-12-24 22:14 | win | `logic.py` follows calls and returns of a helper back to the lines they came from, knows the name of an array as an address, and tells `*x = 1` from `x = 1`. Recipe S: the same `#define`, `#include`, `#undef` and `#pragma` lines may stand before the `#if` that encloses the whole file. | Asked by the lanes: `WorldLineOfSightClear.cpp`, `TempColModels.cpp`, `WorldFind.cpp`, `sampman_miles.cpp`. The claims about executed lines were compared with a later measurement: 69,366 more claims, no new wrong one. |
| 2026-12-24 22:45 | win | Replayed lines cover several random-number calls in one expression, if the compiled code shows the same order (`drawn.py`). `step.py` counts what a new helper gives back (at most two) and in how many values the calls of a Recipe D helper differ (at most one, else Recipe M), for new steps only (`outputs.py`). | Asked by the lanes. The two known faults of this kind, dac5aef8 and 9dd344b4, are both found. In a trial, moving the rain splash of `CarPreRender.cpp` into a helper changed the order: refused. |
| 2026-12-24 22:45 | win | Recipe S: up to ten `static` variables may become `extern` in the split's header. Recipe E, point 2: when a helper may be a member function, and what has to stay the same then. The checks follow. | Asked by the lanes: `win.cpp`, whose seven shared variables keep it in one file, and the menu, whose macros call members. |
| 2026-12-24 23:12 | win | `step.py` and `gate.py` now check the `static` variables that a split shares, and member functions as helpers (`members.py`). The name of such a helper, or of such a variable, may not be used elsewhere. The first coverage map is new, measured in one go; five runs instead of 14 are left out of it. A file that was split, put back and split again keeps its known runs. `logic.py`: `x[i] = 1` sets no pointer `x`. | The old map was put together from pieces, some measured before the harness gave new objects cleared memory: 412 of its claims about executed lines did not agree with the later map. With the new one 213 remain, all explained: code that changed in between, the real clock, and messages to the window. |
| 2026-12-25 10:15 | win | Replayed lines: a new argument struct may have fields of an `enum` type, and `logic.py` follows it into a new helper (`fields.py`). A field must keep its value's type. | Four equal door cases in `CarHit.cpp` were refused. The compiler itself refuses a value that does not fit between braces, but 5 in a `float` or `uint32` field fits and then calculates in another way. Of eight wrong or changed forms of that step seven are refused, and the eighth, a `uint8` field, does the same as before. |
| 2026-12-25 10:15 | win | Executed is not used: a line whose result no run reads counts as not executed. | Found in the camera code by lane lap1 (`CamHeight`). |
| 2026-12-25 11:50 | win | Two more runs (144 in all): attacks beside peds who lie, get up, stand or are dead (`floor`), and passengers who change seats to make room (`seats`). The run with `zones` is stricter and has a new baseline. The newer coverage map is that of 7a4464be. | They execute 112 more places in the code (56,569 to 56,681 of 78,806), most of them in `PedFight.cpp` and `Vehicle.cpp`. Each repeats exactly and notices a planted fault. |
| 2026-12-25 12:20 | win | Identical code: a step in a function that holds an `#if` is compared under the other settings too, also when none of the switched-off lines changed. Recipe M: `step.py` counts the parameters of the new helper (at most four). | A step could move code past a switched-off block unseen if it changed something else in the file as well. Six planted steps of this kind were accepted before and are refused now. The earlier steps of all lanes are being judged again. |
| 2026-12-25 12:50 | lap1 | A series may declare its helper in a class header with another name, by the one line that Recipe E, point 2, allows (`series.py`). Other settings: when nothing changed outside the changed functions, only the lines inside them are compared (`settings.py`). | `CMenuManager` is declared in `Frontend.h`, so no menu file could have a series with a member function. A helper that took its `#if` past another line with the same text was refused, because the wrong `#endif` was taken for the moved one. Planted: ten other header changes or steps, and seven wrong forms of a moved block, all refused. |
| 2026-12-25 13:05 | win | Thirteen more runs (157 in all), s89 to s101: a door pulled shut, peds run over, objects smashed, sniper bullets, road blocks, punches with adrenaline, open doors, shots at the dead, objects rubbing along peds and mission peds who meet, brawls, the scene editor, the credits, and menu pages that nobody can open. The newer map is still that of 7a4464be, with these runs. | Made by lanes lap2 and lap1. They execute 1,415 more places in the code (56,681 to 58,096 of 78,806). Each repeats exactly, also with delays, and notices a planted fault. Run s91 draws a few flat pictures more or fewer in the build that measures, in 31 of 3,000 frames, and the cause is not known, so it is played in every round but proves nothing in `replayed.py`. |
| 2026-12-25 13:05 | win | First trial of `noticed.py` (a line counts as used only if a run changes when its result is another): of 77 executed lines that work out a value, in 47 steps of lap1-08, the runs notice 64. | The other 13 are a debug menu, map markers and helicopter timers for the most part. Until the check is part of the gate, it is run once per batch, before the pull request. |
| 2026-12-25 13:20 | win | Replayed lines: the jump of a new guard (`continue`, `return`, `break`) counts as executed in the runs where the old condition went the other way at least once, if the logic is the same and the condition stands once in the function (`ways.py`). The coverage build counts this for every single condition; the newer map has it in `covbranches-newer.json.gz`. | Asked for by lane lap2: such a jump has no old line, so a correct step in `WeaponMelee.cpp` (8.60 to 9.08) was refused. A guard with `&&` in it is no evidence, as nobody knows whether all its parts were true at once; two guards are. Planted: a condition turned wrongly, another jump, one never false in any run, a line that ran after the block and is skipped now: all refused. Of 14 earlier guard steps, two jumps count now that did not, and both are right. |
| 2026-12-25 13:30 | win | `step.py` refuses a step on replayed lines in a file that was split off in a commit which no passed round contains. Identical code is still accepted there. It asks the round log of campaign/win-01, so fetch first. | Two steps on replayed lines in `PedInCar.cpp` and `PedInterests.cpp` were accepted before their splits had been played, and lane lap1 took them back. Planted: a round that failed, a passed commit that is not on this computer, a file split twice: all refused. All 333 files split off in lap1-09 and all 325 in mac-05 count as played. |
| 2026-12-25 13:55 | win | The logic check takes `f` and `CPed::f` for the same function inside a member function of `CPed` or of a class that inherits from it, if `CPed` declares it, nothing nearer hides it, the word means nothing else in `src/`, and it is not virtual (`names.py`). The name of the own class no longer goes either in front of a call of a virtual function. | Asked for by lane lap2: a step in `PlayerProcess.cpp` writes `CPed::PedAnimDoorCloseRollingCB` where the original has the bare name. Planted: hidden by the own class, by one in between, by a second base class, by a local variable, by a function, variable or macro of a file, used by a helper that is no member, and a qualified call that goes past an override: all refused. 90 earlier steps get the same verdict as before. |
| 2026-12-25 14:06 | win | The logic check judges each parameter of a called function by itself: `scrolloffset`, passed by value, is not set by a call that takes `lineoffset` by reference. A repaired fault: the search for the functions missed a declaration whose first parameter begins with a letter, so a function that takes a reference could count as one that sets nothing. Macros are looked at, too: one that only reads its arguments, or is another name of a function that sets nothing, is allowed. | Asked for by lane lap1 for `Credits.cpp`. All 876 accepted steps with replayed lines were checked again with the repaired search: none is refused that was accepted before. |
| 2026-12-25 14:20 | win | The logic check takes `if(c) A` followed by `if(!c) B` for `if(c) A else B`, and the other way round, if `c` is a local variable or a parameter passed by value, of a number or pointer type, that only plain assignments set, none of them in A, and no label or `case` lets a jump into A or B. The condition is that variable alone. | Asked for by lane lap1 for `CMenuManager::Draw`. Planted: `c` set, counted, set in a condition or loop, its address or a reference taken before, in or after A, static, volatile, no local, a class, a reference parameter, jumps into A and B, something in between, and conditions that read through `c`: all refused. Each safeguard switched off makes a test fail. 881 accepted steps still hold. |
| 2026-12-25 14:20 | win | `gate.py combine` plays a branch whose steps the shared branch once had and took back, and says so when it leaves out a branch. The name of the own class in front of a call only matters if that class or one it inherits from declares the function virtual. | A round of three branches played only two: `campaign/win-03` counted as empty. |
| 2026-12-25 14:26 | win | The header of a split may define a type whose name another .cpp file has, too, if no build compiles both: each stands whole in `#ifdef AUDIO_OAL` or `#ifdef AUDIO_MSS`, and the build files choose one of them. | For `tMP3Entry` in `sampman_oal.cpp` and `sampman_miles.cpp`. |
| 2026-12-25 14:33 | win | Five more runs (162 in all), s102 to s106: the signs with running text, effects and glass, peds who look on, peds who follow a leader, and scraping along peds. The newer map is still that of 7a4464be, with these runs. | Made by lane lap2. They execute 445 more places of the original (58,134 to 58,579 of 78,806). Each repeats exactly, also with delays, and notices a planted fault. Run s102 (signs) plays otherwise in the build that measures, so it is played in every round but proves nothing in `replayed.py`, like s91. In s105 two planted faults do not show, so these places do not count as used: the condition in `PedLeader.cpp` for a follower who leaves the car, and the 3000 ms wait in `PedFormation.cpp`. |
| 2026-12-25 14:40 | win | A function whose old text got the warning "may be read before it is set" does not need identical code any more if the step makes the warning go away: `logic.py` finds both the same, the new text gives no such warning, and the step does not newly take the variable's address, bind a reference to it or hand it to a function that takes one. | Asked for by lane lap1: in `CMenuManager::Draw` the compiler warns of `columnWidth` and `headerHeight` until `if(!custom)` is an `else`. Planted: a variable that stays unset while its address or a reference to it silences the warning, and one that gets a value it never had: refused. |
| 2026-12-25 15:57 | lap1, win | `putback.py`: a step's new static or member function is put back into its caller by the compiler (`__forceinline`, with `/Ob1`, `/O1 /Ob1`, `/Od /Ob1` or no other options), and the machine code is compared with that before the step. A pass answers "Executed is not used" for that step. It does not replace the replay, and "says nothing" is no fault. A step that also puts its functions into new files is compared in two: in the old file, then as a plain split. | Drafted by lane lap1. Eleven kinds of planted fault are refused, among them a helper that stays a call. |
| 2026-12-25 16:52 | win | Recipe C: a whole `case` of a `switch` may go to a new function, in two commits per case. The new function may be declared by one header line although it uses no private member, and the machine code must be the same with the function put back (`putback.py`). | For the long switches in `PedObjective.cpp`. Planted: a second header line, a comment, `virtual`, other words, a name in use: all refused. |
| 2026-12-25 16:52 | win | The game's own files are checked before and after every game (`gamefiles.py`), and a planted fault plays in a full copy of the game per worker, which is put right around each game. A result says in `wrote` which files a fault changed. If more than three baselines have drifted in one round, the round stops and records nothing again. | A planted fault in `WaterLevel.cpp` made the game write its own `data/waterpro.dat` on 2026-12-25 at 15:34. The original build then drew other water, so about 100 baselines "had drifted" and were recorded again, and a round "passed" against them. That round does not count and is played again. The original file is back. |
| 2026-12-25 19:01 | win | A pause of the mutation tests lasts as long as the program that asked for it, and never ends while a game of a round plays. | It ended by itself after an hour, on 2026-12-25 at 16:40, so mutants played while the damaged game file was being looked into. |
| 2026-12-25 19:06 | win | A series for whole cases of a switch (`series.py open --cases`): Recipe C steps of one function, and one split as the last step. | On `PedObjective.cpp` the first commit of each pair lowers the score (3.69 to 3.49 after three) and only the split raises it (3.82), and no series could hold a split. Planted: no split, a split that takes another function along or leaves one, a step in another file or of another recipe, a lower score at the end, a new file below the old one: all refused or undone. |
| 2026-12-25 19:25 | win | Recipes C and E: a step may declare its one new member function in the header of another lane (`members.py`, `step.py`), directly after the function it was taken from, or after the last one that the campaign added there. Where helpers already stand there, the line may also follow them in a header of the own lane. | The first Recipe C step in `PedObjective.cpp` was refused, because `Ped.h` is another lane's. Planted: a second line, a comment, a changed line, a moved line, a data member, a virtual function, another class, another place, and the same with Recipes D and P: all refused. | |
| 2026-12-25 19:57 | win | Recipe E: where no run executes a line, or `#if` switches it off, the step may rest on `putback.py`, as Recipe C does: the same machine code with the function put back, in every combination of the switches in and around the changed functions (`step.py`, `gate.py`, `settings.py`). The step is replayed as well. Now nothing is left for a person to read there: a combination that did not compile before, or a line of the helper that none compiles, is refused, for Recipe C too. | `DrawAfterFade` in `HudAfterFade.cpp` holds two blocks with `BETA_SLIDING_TEXT`: both can be extracted, the same in 31 other combinations. Planted: another number, offset or variable, another order, a missing line and a swapped condition in switched-off lines, a helper that stays a call: all refused. | |
| 2026-12-25 19:57 | win | `guard.py`: the `#else` of `#ifdef X` counts as `#ifndef X`, and `#if defined(X)` as `#ifdef X`, also nested. Conditions with `&&`, `||` or numbers stay as they are written. | A helper for the `#else` of `PC_PARTICLE` in `ParticleObjectUpdate.cpp` counted as removed code. Planted: a helper under the other condition, under another switch, under `&&`, `||` or a value, and the inner or outer condition reversed: all refused. | |
| 2026-12-25 20:30 | win | The driver records the animations of every ped and object in each frame (which, how far, how fast, how strongly blended). Three more runs, 165 in all: s107 to s109, orders that cannot be followed, attacks in odd situations, dents. New baselines from the original game. | Until now only 3D drawing and sound showed a wrong animation, so one of a ped off camera could stay unnoticed. All 165 runs were recorded twice and repeat exactly; against the old baselines only the columns of peds and objects differ, and in s104 to s106 the world column, whose animations were missing. The new runs execute 252 more places (58,579 to 58,831 of 78,806). | |
| 2026-12-25 20:38 | win | Recipe C: `cases.py` reads each branch of an `#if` by itself. | In two garage types of `CGarage::Update`, `#ifdef FIX_BUGS` and its `#else` open the same bracket, which counted as two. Planted: another word in one branch, another switch, a bracket more in one branch, a `break` that leaves the switch in one branch and a loop in the other, a `return` with a value or a `continue` in one branch, too many `#if`s: all refused. | |
| 2026-12-25 21:36 | win | Recipes C and E: a helper may leave a function whose variables only seem unset, if the code is the same with the helper put back, and the variables are listed in `checked-variables.csv`. | The compiler warned of six colours in `CAutomobile::PreRender` that every path sets, and so refused each step there. A person reads the function once; an entry counts only while the lines that name the variable stay as they were. Planted: a variable not on the list, one of two missing, another function, a changed or new line, a helper that uses, gets or sets it, another name for it: all refused. | |
| 2026-12-25 21:36 | win | Recipe A: `packed.py` writes packed arguments out again, so that `logic.py` can compare the step. | It could not follow an existing function whose arguments became a struct. Planted: values swapped in a call, in the body or in the constructor, a changed value or type, a call with side effects, a caller that was forgotten, a constructor that calculates, a destructor, a struct passed on as a whole: all refused. | |
| 2026-12-25 21:36 | win | Recipe S: a `static const` table of plain numbers may be shared through the header of the split. | Two parts of a file read the same table. Planted: another type, length or value, no value, pointers and classes, a computed value, a second table, a parameter or a local of its name, its name elsewhere, its address compared or taken: all refused. | |
| 2026-12-25 21:36 | win | Recipe C: a case that ends every way in `return` with a literal becomes `case X: return DoX(args);`. | The script files consist of such cases. Planted: `break;` out of the case, a value that is no literal, a bare `return;`, a way that runs on, another type, another word: all refused. | |
| 2026-12-25 21:36 | win | Recipe S: on the Mac the old warnings of a split file are counted, too, with the compile command of make. | Until now one of each kind was taken for granted there, so two old ones in the parts looked new. If make does not know the file, it stays at one. | |
| 2026-12-25 21:46 | win | Recipe S: a `static` table from a header, such as `StreamedNameTable` in `sampman.h`, may be in both files of a split. | Each file that includes the header has its own copy already. It has to be used only as `Call(names[i], ...)`, and with `const` in front of it both files have to compile to the same code. Planted: a write, a call that takes `char *`, a cast, another function chosen by the type, its address kept, compared or returned, a changed header: all refused. | |
| 2026-12-25 21:46 | win | Newer coverage map: all 165 runs on fbe00bdbcb. | The old one was that of 7a4464be. What a controller executes is left out, since this computer has one plugged in. Six runs play otherwise with clang and prove nothing: s5 with all three seeds, s64 seed 2, s91, s102. | |
| 2026-12-25 22:01 | win | Recipe A: `packed.py` also follows a call with one other argument that calls something, such as `IsOutsideArea(pPed->GetPosition(), CVector2D(x, y))`, and structs with `float x, y;` or a constructor that only stores. | Three correct steps in `CarCtrlWeave.cpp` and `ShadowsCast.cpp` were refused. The packed values have to be numbers and variables of the caller that nobody else can reach. Planted there: values swapped in the call, in the struct, in the constructor or in the body, a constructor that calculates: all refused. Recipe C with values, tried on the script files: 721 cases accepted, 953 with a changed value refused. | |
| 2026-12-25 22:17 | win | Two more runs (167 in all): `wounds` (s113) and `deliver` (s114). s110 to s112 are kept free. | They execute 265 more places of `Garages.cpp` and 27 of `PedDamage.cpp`. Each recorded twice, once with delays: the same. | |
| 2026-12-25 22:17 | win | Coverage maps: a run that clang plays as the same game but draws otherwise counts for the logic of the game, not for what draws. | In s91 and s113 a coordinate is rounded otherwise, so a few 2D things more or less are drawn; random numbers, peds, vehicles, objects, player and world are the same in every frame. | |
| 2026-12-25 22:36 | win | Recipe C: the case before may run on into the moved one, and the next case may be in an `#ifdef`. | Tried on `CPed::ProcessObjective`: KILL_CHAR_ON_FOOT, ENTER_CAR_AS_DRIVER, GOTO_AREA_ON_FOOT and LEAVE_CAR are accepted; each of the 1006 words of the four cases above them, left out, is refused. | |
| 2026-12-25 23:03 | win | Replayed lines of Recipe C: a line of the moved case has the runs of the line it was; `return true;` those of its `break;`, `return false;` those of its `return;`. | cases.py compares every word and says which line is which. Of a condition only the runs count that evaluated all of it. Of the lines of `CPed::ProcessObjective` that ran before, KILL_CHAR_ON_FOOT keeps all but one, a condition of which no run is certain to evaluate the end. | |
| 2026-12-25 23:03 | win | Replayed lines: a statement has to stand under the same `#if`s as before the step. | An `#endif` one line higher was accepted: this build compiles the same, another one does not. None of the 1010 earlier steps did that. An `#ifdef` that moves counts if a run executes the code on both sides of it. | |
| 2026-12-25 23:03 | win | Splits with a table from a header: the index may have brackets of its own, `names[table[1] % 3]`, but sets nothing. | For the split of sampman_miles.cpp, which is compiled with the Miles settings. | |
| 2026-12-25 23:16 | win | Replayed lines: a line of `weak-lines.csv` counts as not executed. | Runs execute these 40 lines but noticed no fault planted in them. Of 2011 steps that rest on runs 18 changed one: 11 are the same machine code with the function put back, and for 7 each such line alone is (`weak-proofs.csv`). | |
| 2026-12-25 23:23 | win | Checked variables: a step may rest on runs, too, not only on the put back code. | `checked-variables.csv` says that a person read why the variable is always set. The lines that name it, the conditions, loops, labels and exits around them have to stay as they were read; a helper may take the whole block with its declarations, word by word (`car->` for `this->`). Whatever crosses the call needs identical code as before. | |
| 2026-12-25 23:31 | win | Recipe E: a local variable with a constant start value may go into the helper with the only block that uses it. | `starts.py` proves it: a literal or a CVector of literals, the same type and value in both, declared at the top of the helper before its first use, named nowhere else in the old function and not at all in the new one, the same loops around the block as around the old declaration, no goto, nobody keeps its address, one call. Of 5621 earlier steps 4 more pass and none fewer. | |
| 2026-12-26 00:37 | win | Three more runs (170 in all): `phone` (s110), `firemen` (s111) and `fate=passenger` (s112). | Made by lane lap1. They execute 82 more places of `Phones.cpp` and 30 of `EmergencyPed.cpp`. Each recorded twice with the original game, once with delays: the same. 19 of 19 planted faults were noticed. | |
| 2026-12-26 02:09 | win | Recipe E, start values: one helper may now take the place of equal copies in several functions, and a function that sets the variable through a reference may stand anywhere in `src/`. | Each copy has to meet all conditions of its own. The body of the called function is read, and that of every function with its name: none may keep the address. Real cases: `WarpTowards` (PedFormation.cpp, with `MustStayHere` left in the callers) and `DamageHitPiece` (CarHit.cpp). 5690 steps: 5 more pass, none fewer. | | |
| 2026-12-26 02:09 | win | `weak-lines.csv` has a column `which`, and 37 lines. | Which of several equal lines it is: the others are free if their words and all conditions around them are as in the listed version. A condition and its statement on one line count as that statement. One planted fault each: the shoot timers in `ShootAtCarOfTarget`, `HitTarget`, `ShootAtTarget` and `AttackOrApproachIntruder` were noticed and are off the list, `MustStayHere` too; `CanAppearAt` is new on it. | | |
| 2026-12-26 02:09 | win | All tools: the `#else` of `#ifdef X` is `#ifndef X`, and `defined(X)` is the same as both. | One function, `cppscan.plainly()`, for guard.py, wrapped.py, replayed.py, enums.py, members.py and splits.py. Conditions with `&&` or `||` stay as they are. Case: `PC_PARTICLE` in ParticleObjectUpdate.cpp. Lines moved from one side to the other are refused. 6244 steps: the same answers as before. | | |
| 2026-12-26 02:21 | win | One more run (171 in all): `nudge` (s115). | Made by lane lap2. It executes 34 more places of `PedSetObjective.cpp`, 27 of `PhysicalSimpleCar.cpp` and 5 of `AudioLogic*.cpp`. Recorded twice with the original game, once with delays: the same. 63 of 64 planted faults were noticed; the last one is in `weak-lines.csv`. | | |
| 2026-12-26 03:33 | win | One more run (172 in all): `lamps` (s116). | Made by lane lap2. It executes 18 more places of `CarPreRender.cpp`, with 41 more ways through its conditions, and 5 of `SpecialFXLights.cpp`. Recorded twice with the original game, once with delays: the same, also what is drawn; both coverage builds draw the same as well. 80 of 85 planted faults were noticed, 7 of them only in the drawing. The other five are in `weak-lines.csv` (43 lines now): the left headlight seen from behind, and four lamps with a drawing distance of 0. A lamp with the number `(uintptr)car + 1` in a helper counts as `(uintptr)this + 1`. | | |
| 2026-12-26 04:13 | win | `step.py`: each changed file has to compile where it did with each `#if` switch that stands in it turned over, before the commit (`everyswitch.of_step`). | Only on a Windows computer; 1 to 6 seconds a step on 34 steps. A split-off file is compared with the file it came from. Errors that were there before are printed to be read. If config.h does not decide a switch, it says so. Case: f52038050, a call outside any `#if` passed `itsLow`, declared with FIX_BUGS only. | | |
| 2026-12-26 04:13 | win | `putback.py` tries up to 128 settings of one file (it was 32), all of them, at low priority. | Every other comparison keeps 32. Case: `CHud::Draw` in `HudDraw.cpp` with 63 settings, about 90 seconds; step 55f151ea9 is shown to be the same code. | | |
| 2026-12-26 07:35 | win | Two more runs (174 in all): `ram` (s117) and `beside` (s118). | Made by lane lap2. `ram` executes 15 more places of `PhysicalImpact.cpp`; `beside` more of `PedCarJack.cpp` (10), `PedOpenCarDoor.cpp` (8), `PedCar.cpp` (5) and `PedCarDoor.cpp` (4, with 16 more ways through its conditions). Recorded twice with the original game, once with delays: the same, also what is drawn; both coverage builds draw the same as well. 47 of 54 and 43 of 44 planted faults were noticed; the lines of the others are in `weak-lines.csv` (51 lines now). | | | |
| 2026-12-26 07:56 | win | One more run (175 in all): `drift` (s119), with `boat=ghost`. | Made by lane lap2. Boats at anchor, on fire, smoking, falling, hit, wrecked, far away and on dry land: 19 more places of `Boat.cpp` with 27 more ways through its conditions, 7 of `CollisionLoad.cpp`, 3 of `CarCtrlSteer.cpp`. Recorded twice with the original game, once with delays: the same, also what is drawn; both coverage builds play it as the normal build does. 62 of 64 planted faults were noticed; the lines of the other two are in `weak-lines.csv` (53 lines now). | | |
| 2026-12-26 08:04 | win | Recipe E, start values: the value may go into several helpers, or into one that is called at several places. | `starts.py` allows it if only one of the blocks can run: they are in different branches of one `if`, or in different cases of one `switch` without a fall-through. Each helper meets all other conditions by itself. A `goto` in the function may only go down to a label of its outermost block, and a called function may have an `#if` in its body. Case: `PhysicalSimpleCar.cpp`. | |
| 2026-12-26 08:04 | win | Code behind `#if` in a new helper: if a setting that is not played gives other machine code, the step may still pass by its text (`settings.py`). | Only where the played build has the very same code. `logic.py` has to find the text that this setting compiles the same at every place, with the helpers filled in. Each new helper gets plain variables of just the types that it takes, and returns a variable of just its own type (a `bool` may also be a condition). The commit names the setting. `putback.py` does not use it. Tried on `PhysicalForces.cpp` (the direction of friction in four places) and `WeaponSpread.cpp` (the smoke of a shot); planted faults in the hidden lines, the arguments and the types are refused. | |
| 2026-12-26 08:04 | win | `drawn.py`: equal expressions with random numbers are told apart by the place where the helper is called. | The order in the compiled code of the played build still has to be the same. Identical code from `putback.py` is **not** enough for it: in `ObjectDamage.cpp` it says identical for `WoodenBox`, `TrafficCone` and `Barpost`, but in the played build the compiler then calls the random numbers in another order. Those steps would change the game and stay refused. | |
| 2026-12-26 08:04 | win | `members.py`: a protected member counts like a private one, also one of a base class. | So a helper that uses `m_type` or `m_matrix` may be a member function. | |
| 2026-12-26 08:44 | win | `callorder.py`: a step may not turn round two calls of one expression, one of which sets what the other uses; every function of the changed files is compared in the played build, also for splits. | The split that made `PedWaitState.cpp` swapped two random numbers in a function whose text it left alone. `drawn.py` looked only at functions whose text changes, and the trace does not hold what the numbers set, so 174 runs passed. | | |
| 2026-12-26 11:00 | win | Recipe P: where no run executes the condition, the same machine code with the function put back counts, as for Recipes C and E. | `predicate.py` asks for one place, the same words, the same order of `&&` and `\|\|`, and nothing that sets something. Tried on steps that are in the code: in `PedHitByCar.cpp` and twice in `PedLeaveCarObjective.cpp` it shows the same code; one in `PlayerMove.cpp` is refused, as the condition stands at two places, and one in `PedEvade.cpp`, as it draws a random number. Planted: other words, another order, `#ifndef` for `#ifdef`, a swapped argument, an assignment, a second place: all refused. |
| 2026-12-26 11:00 | win | Replayed lines: a block may move into a helper together with a constant start value at its top. | `replayed.py` looks at the step once more without these declarations, if `starts.py` allows their move. A line of `weak-lines.csv` stays refused. |
| 2026-12-26 11:00 | win | Replayed lines: `return true;` or another jump alone behind `if(Helper(x))` has the runs that execute a `return true;` of the helper. | Only if the helper is static, returns `bool` and is called at no other place. Then the jump's text may stand as often as it likes. In `CPed::KillOnFoot` four such lines counted as not executed; they have 9, 18, 10 and 10 runs now. |
| 2026-12-26 11:00 | win | `callorder.py`, `logic.py`: a static function counts only in its own file (`owned.py`). | Two files have a static `AddSparks`, and each was taken for the other. |
| 2026-12-26 11:00 | win | A third file is recorded and compared in every run: the state of the game's objects, and what is written on the screen (`.state.csv`). | The trace does not hold what a random number sets, and so missed two swapped numbers. `tools/replay_harness/README.md` names the columns and what is left out. The mutation tests do not use it, so that all scores are measured alike. |
| 2026-12-26 11:00 | win | One more run (176 in all): `words` (s120). | Made by lane lap2. It notices that a hydrant that has been hit already does not spray again. Recorded twice with the original game: the same. |
| 2026-12-26 11:00 | win | `night.py --pause` lasts until `--resume` or until the program that asked for it has ended, also without `--for`. | It ended after an hour, and mutation tests played beside other games. |
| 2026-12-26 11:30 | win | A kind of evidence for steps that nothing proves, **switched off** (`unproven.py`, `argmap.py`, see "Not proven"). | With the switch off every such step is refused, by `step.py` and in a round. Planted with the switch on: a changed number, a lost line, a turned condition, a call moved out of its `if`, a call left out: each has to be read by eye or is refused; an unset variable, another order of calls or random numbers, and a helper that changes its own copy stay refused. `argmap.py` was tried on 146 functions of the game whose arguments a script packed: all right as they were, and two swapped arguments were refused in each of the 139 that some call gives two different values. |
| 2026-12-26 14:55 | win | Recipe S: a table of structs that hold only numbers may be shared, too (`splits.py`, "A `static` variable that both files need"). | Asked for by lane mac. Tried on `aVehicleSettings` in `AudioLogicVehicle.cpp`, with the siren in a new file: every function and every byte of the table is the same. Refused in the tests: a changed number, a table that is not const, a pointer, a class or a constructor among the fields, a type nobody finds, an address taken or compared. |
| 2026-12-26 14:55 | win | `checked-variables.csv` has a column `scope`. `block`: the reason needs no more than the block that declares the variable, so the rest of the function may change (`unset.py`). | The Windows compiler warns of `car` in one case of `CRunningScript::ProcessCommands900To999`, and four steps that moved other cases were refused in a round. The Mac's compiler does not give this warning. `car` is unset only for a bike, and the game has none. |
| 2026-12-26 15:30 | win | Recipe A: `packed.py` tells functions with the same last name apart by their class. | Asked for by lane lap2 (`MarkTarget`, `ReportCollision`). Refused if a call does not say whose function it is. Planted: values swapped in the call, in either body, the other class called, a local variable with the name of the global object. |
| 2026-12-26 15:30 | win | Recipes C and E: a new helper may get a struct that the call writes there and then (`logic.py`). | Asked for by lane lap2 for `WeaponImpact.cpp`. Planted: 14 faults, such as another field, fields in another order, a constructor that mixes them up, a value that calls or sets something, the struct's address. |
| 2026-12-26 15:30 | win | Checked variables: a new helper may get one by value (`unset.py`). | Asked for by lane lap2 for `nearPed` in `CPed::FightStrike`. Refused if it was read in some cases only, if the helper reads it earlier than the code before, and if a function that may take it by reference would now set the helper's copy. |
| 2026-12-26 15:30 | win | `DoBulletImpact`: the driver takes both signatures, so the driver stays closed. | A changed call in a lane's own commit would be lost, as every round plays with the driver of the shared branch. Besides the old one it takes `DoBulletImpact(victim, { shooter, source, target, point, ahead })`. For another function the lane asks first. |
| 2026-12-26 15:50 | win | Recipe A, and structs for new helpers: a text in quotes may be the value of a `const char *` field (`packed.py`, `logic.py`). | Asked for by lane lap2 for `TrainTrackFile.cpp`; tried on its two calls in `Train.cpp`. Planted: another file name, the other call's arguments, a call that makes the name, a field that can be written through, a cast, a compared address. |
| 2026-12-26 16:00 | win | One more run (177 in all): `alight` (s121). | Made by lane lap2: people get out of coaches, vans and cars through every door. 35 of 38 planted faults showed; the lines of the other three are in `weak-lines.csv`. Recorded twice with the original game, once with delays: the same. |
| 2026-12-26 16:00 | win | Recipe A: the struct may stand in a header and be filled in by callers in other files (`replayed.py`). | Asked for by lane lap2 (`CollisionNoise`). Its name must be new in `src/` and in the libraries' headers, it is defined once, and it is used only as a `const &` or by-value parameter that is read by field or handed on, and in what a call writes. Planted: 17 other uses, such as `sizeof`, `memcpy`, a variable, a cast, a second definition. |
| 2026-12-26 16:00 | win | `reach.py`: "is still called with" tells functions with the same last name apart by their class. | Asked for by lane lap2 (`MarkTarget`). |
| 2026-12-26 16:20 | win | Recipe E: the caller may keep its own variable of the name that a new function declares (`copies.py`), if a call sets it before it is read. | Asked for by lane mac (`vec` in `FrameUpdate.cpp`). The called function takes it by reference and gives it a value before all else, and the new function sets its own first. Planted: 13 other cases, such as set in some cases only, read first, another function of this name. |
| 2026-12-26 16:20 | win | Recipe A: a packed value may come from a plain getter, `GetForward().x` (`packed.py`). | Asked for by lane mac for `Skidmarks.cpp`; tried on its three calls. Every function of the name in `src/` must take nothing and only return a member. Planted: 13 other cases, and x and y swapped in the real calls. |
| 2026-12-26 16:35 | win | Recipe T (a table instead of a switch that only chooses a phrase), **not in force** before the relaxed rule is (`phrases.py`). | Proposed by lane mac (`proposals/mac-01-phrase-table.md`). Tried on 59 functions with 380 rows in seven files: the same results for every sound, model and random number, and a wrong sound, sample or number shows in each row. |
| 2026-12-26 16:40 | win | Recipe A: *Replayed lines* sees structs that another file of the step declares, and the line of a call that writes a struct (`replayed.py`, `logic.py`). | Asked for by lane lap2 (`Train.h`, `PathLinks.cpp`). The new line counts as executed only if the old line at its place was, and the function is the old one word for word with the arguments written out. Tried on `KeepOneWayRoad`: accepted; two values swapped: refused. |
| 2026-12-26 16:40 | win | A declaration over several lines outside functions is read as one (`identical.py`, `replayed.py`). | Asked for by lane lap2 (`Train.h`, `PathFind.h`). A default value, a body and a new field are still refused. |
| 2026-12-26 18:05 | win | A series may hold Recipe A steps that change a header and the calls in other files (`series.py`); `struct X;` in a header and the one `#include` that such a step needs (`argmap.py`). | Asked for by lane lap2 (`TrainTrackFile.cpp`, `PathLinks.cpp`, `DMAudio.h`). Refused in the tests: a call left the old way, swapped arguments, another statement, a header that brings a macro, a function or an enumerator of a name in use. |
| 2026-12-26 18:05 | win | A setting that `config.h` refuses with an `#error` (such as `GTA_PS2` with the sound of the PC) is compared by its text (`settings.py`). A loop may declare its variable in its head when the helper does (`samewords.py`). | Two steps of lane mac were refused although the text of that setting was the same. If the text differs there, the step is still refused. |
| 2026-12-26 19:36 | win | Recipe A: declarations without names, default values that stay, another class with a function of that name, and callers with a variable that may be unset (`argmap.py`). A round keeps a step whose lane could not know that its code is not identical, if it passes as one that nothing proves (`not-proven-found.csv`). | Asked for by lane lap2. Faults planted for each are refused in the tests. The first two steps kept so are 5c61ebb6c and 020812fb6. |
| 2026-12-26 19:50 | win | Three more runs, 180 in all: s122 (adrenaline pill, bat), s123 (script commands), s124 (voices and sounds of places). `unproven.py --replayed` takes steps off the not-proven list that newer runs prove. | The original plays each twice the same, and the joined code of round 31 plays the same as the original. Planted faults: 3,876 played, 2,934 noticed; the lines of the other 942 are in `weak-lines.csv`. 274b2bd89 and 38eeb0932 count as replayed now. |
| 2026-12-26 20:50 | win | Recipe A: `replayed.py` takes the `#include` that a caller needs, a struct may be handed on whole to a function of another class, a header's declaration may have a default value, and only the address of a variable that may be unset may be an argument (`argmap.py`). | Asked for by lane lap2 (`cDMAudio::ReportCollision`, `CPathFind::NewGenerateCarCreationCoors`). Both steps were written on the real code; swapped arguments in them are refused. |
| 2026-12-26 21:35 | win | One more run, 181 in all: s125 (`boxes`: things in boxes of the world, the lift bridge, lock-on, friction, an order given twice). | 49 of 51 planted faults show. The other two are in weak-lines.csv: `DoesTargetHaveToBeBroken` asks for the same range as the line before it, so no run can tell them apart. |
| 2026-12-26 22:00 | win | The check for a variable that is handed on unset reads a function to its end when both ways of an `#if` open the same block, and sees calls under an `#if` (`unset.py`, `replayed.py`). `scope` block in checked-variables.csv also holds when the block moves whole to a new function without parameters, and when other cases have a variable of that name with a value. | `mi` in `CStreaming::ConvertBufferToObject` was handed on unset on 24 December, and the check would have missed it. `mi` in the case COMMAND_CREATE_RANDOM_CHAR is on the list now. |
| 2026-12-27 00:25 | win | `samewords.py` writes out calls of a static helper of an earlier step, also one with several statements. `replayed.py` takes a struct's fields for the old arguments when `argmap.py` finds every word in its place. | Three steps of lane mac use an earlier helper, and the check named each word of the block as gone. Five steps of Recipe A counted as not proven although runs execute every line. Planted swaps are still refused by both. |
| 2026-12-27 02:30 | win | Two more runs, 183 in all: s126 (`commands`: script commands 500 to 599 and 800 to 899) and s127 (`buttons`: what the pad answers in all four modes). A new coverage map, of the code of round 33: merge campaign/lap2-pr-27 at f68be84d before you use it. | 140 of 141 planted faults show. The other one is in weak-lines.csv: the radius of `COMMAND_SET_CHAR_OBJ_RUN_TO_AREA`, which the game never uses. The old map came from older code, so it could not tell for some lines whether a run executes them. |
| 2026-12-27 02:45 | win | A step in code that the played build leaves out (all of `glfw.cpp`, `custompipes_gl.cpp`, `CdStream_posix.cpp`, most of `crossplatform.cpp`; `python tools/refactoring/unplayed.py` lists every function) is refused by `step.py` and by a round, unless its commit says `Evidence: identical code (clang, Mac build)`. `Script5Collective.cpp` is now compared with `GTA_SCRIPT_COLLECTIVE` on. | "Identical code" said nothing there: the Windows compiler made nothing of the old text and nothing of the new one. Ten steps in `Script5Collective.cpp` had gone in that way; compiled with the switch, all ten are right. |
| 2026-12-27 03:20 | win | Three gaps in the checks of a round. (1) A step that does not contain the commit of the newest coverage map is followed from the map before it (`cov*-before.json.gz`), as in its own lane. (2) A helper that takes an `assert` along: the code is also compared without the function's name, which the assert prints (`putback.without_names`). (3) A variable that only a warning calls unset: runs that execute every line and the same code with the helper put back are enough together. | Thirteen steps of lane mac were refused, and all of them were right. |
| 2026-12-27 04:30 | win | Recipe S: the `static` helpers of one big function may move to a new file and lose their `static`, if the split's header declares them and their names stand nowhere else. The comparison of compiled code knows that unwind data names a `static` function in another way. | `CameraControl.cpp` and `CarUpdate.cpp` are one function with 40 to 80 helpers, and each further helper lowered their score. Drafted: 4.42 to 5.30 and 4.90 to 5.41. |
| 2026-12-27 04:40 | win | `putback.on_both_sides`, for Recipes C, D and E: the same code with all `static` helpers of the file put back into their callers, before the step and after it. `step.py` (Windows) and the rounds ask it last, and it asks every other question of a put-back step. A file that the played build leaves out is compiled with its own switch. | Recipe D gives work to a helper that was there already, which `putback.check` cannot put back. Two steps in `Script5Collective.cpp` rest on it. |
| 2026-12-27 06:20 | win | Recipe C also takes a case out of a function in which an `#if` begins or ends that has its other end outside (`Script6.cpp`). The new function has to stand under the same `#if`s as the case, so above both functions for a case that stands under none (`cases.py`). A row of `checked-variables.csv` about a member function counts in whatever file the function stands. On a Mac, each compiler writes its messages in one piece (`whole.py`), so parallel builds no longer mix them |
| 2026-12-27 08:10 | win | **Lines that the played build leaves out by an `#if` need equal machine code** (`leftout.py`): a step that changes such a line, or takes it into another function, may rest neither on replayed lines nor on no proof at all. `identical.py` and `putback.py` try the `#if` the other way, and that counts. `step.py` refuses the step where a compiler can tell; on a Mac it warns, and a round undoes the step if the code is not the same. `played-ifs.csv` says what each `#if` is in the played build, and a condition that is not in it counts as left out. The steps that were accepted before are in `left-out-waits.csv` and stay until the owner has decided. `identical.py` also took the lines of an indented `#include` for lines of the file. | No game reaches such a line and nobody who plays does. 141 of 1,300 steps changed one. The table agrees with the preprocessor on every line of 424 files, and the check finds all steps that a search with the preprocessor had found. |
| 2026-12-27 08:45 | win | A series for a function or a smell may end in one split of its helpers (`series.py`). A step of Recipe E that does nothing but take out a local variable that nothing uses needs no better score, only no lower one (`unused.py`). It needs equal machine code, though; neither replayed lines nor `Not-proven` are enough. | Five more helpers of `CameraControl.cpp` pay off only with the split behind them. A variable counts as used if any branch of an `#if` names it: `vol` in `cAudioManager::ProcessActiveQueues` stays, as the code without `EXTERNAL_3D_SOUND` uses it. |
| 2026-12-27 09:45 | win | The comparison with other settings goes up to 64 combinations of one file, not 32 (`settings.py`). | A helper inside an `#if` of `CGame::Initialise` was refused for its 63 combinations alone. With all of them compared, it is fine. Such a step takes about ten minutes. |
| 2026-12-27 12:05 | win | **Code that the played build leaves out by an `#if` may be changed as not proven,** if `everybranch.py` finds the step the same in every branch; until now it needed equal machine code. That goes for whole files that the build leaves empty, too. The steps in `left-out-waits.csv` stay. | The owner's decision of 2026-12-27. Tried on eight refused steps, which all pass, and with 13 kinds of planted faults in and around left-out branches, for both ways of reading: all are found. |
| 2026-12-27 12:30 | win | Recipe A may pack the arguments of a function whose name stands twice, if the number of arguments tells the two apart (`argmap.py`). The struct may stand in the file already and move up unchanged, and the function may hand it on as a whole to a `static` function that got the same values in braces before. | Wanted for `CStreaming::ProcessEntitiesInSectorList` with `StreamedArea`. A draft of that step passes; 14 kinds of planted faults are refused. |
| 2026-12-27 13:40 | win | A file made by Recipe S needs no row in `play-places.csv`: without one it has the place of the file it comes from (`unproven.py`). | `test_unproven.py` failed for each new file whose name fitted no row. |
| 2026-12-27 14:18 | win | Splits (Recipe S) are now checked for the order of calls and random numbers, too: by `step.py` on Windows, and by each round. | A split has the same code without optimisation only. The one that made `CarSkid.cpp` (b5209ba9c) was moved right, but in the smaller file the compiler drew the random numbers of the rain splashes in another order. 102 other splits were asked again: none does that. |
| 2026-12-27 14:35 | win | SWITCHED OFF until the owner has decided (`MOVES` in `everybranch.py`): a pure move (Recipe S) of code that the played build leaves out may stay as not proven, if `everybranch.py` finds every function word for word under the same `#if`s and nothing that surrounds them changes: every `#include`, `#undef` and `#pragma` of the original in each file (but an `#undef` of a macro that the file never names), the macros above them, too, everything in the old order, and each name declared as it was. | No compiler of the campaign's two builds sees such code, so the text has to show it. 59 of 66 splits of the played code pass this strict test; 26 kinds of planted faults are all noticed. |
| 2026-12-27 15:20 | win | A step that says `Not-proven` leaves `not-proven.csv` when a round finds its machine code the same, as it is or with the function put back (`<lane>-results.md` says so). `everyswitch.py` compares a new file with the closest file it was split off from. | The Mac cannot compare the played build, so it marks such steps before anybody knows: 80 of the 148 of round 37 had proof already, and the list told the one who plays to try them. |
| 2026-12-27 15:30 | win | SWITCHED OFF until the owner has decided (`NEW_LINES` in `splits.py`): Recipe S, a new line may declare a function of the original that is not `static`; see there. | `GameTidy.cpp`, `FileLoader.cpp` and `ControllerConfig.cpp` could not be split without it. The compiled code of all three drafts is the same. |
| 2026-12-27 15:37 | win | **Lane mac only: go on in a file straight after splitting it**, before a Windows computer has compared the split. If the comparison finds a difference, undo the split and every later step that builds on it; the round names them. Every split is still compared before a pull request, also for the order of calls: `gate.py` compares each one itself now, whatever its lane had to show. Steps on replayed lines stay as they are: until the split has been played they count as not proven. | The owner's decision for lane mac, 2026-12-27. One split of that lane has failed the comparison so far: 09dd61e24, undone and made again. |
| 2026-12-27 16:10 | win | `step.py` on a Mac refuses two kinds of steps that only a round refused so far (`fromwindows.py`, with a list that Windows makes: `from-windows.csv`): a change to a function that may read an unset variable, and a new helper inside an `#if` that no build here can compile. For the first kind there is `--identical`, if you are sure that the compiled code stays the same; the round undoes the step if it doesn't. No rule changed. | Round 38 refused 15 steps of these two kinds. Asked about 276 steps since 26 December, the check finds all 15. Apart from `FireInstantHit` it also names 21 steps that no round refused: those compared so far had the same code, a few of them but for a function's name in an assert, so `--identical` was right for them |
| 2026-12-27 16:44 | win | A variable that may be unset is not passed on by value to a new function, nor returned from one, where the old code did not read it: **identical code does not excuse that**, so `--identical` doesn't either (`unset.handed_over`). A round asks it of every step now, whatever its proof (`unset.of_commit`), and `step.py` on a Mac refuses it for the variables of `from-windows.csv` and names the others to be read. | The rule is from 24 December (0366c9f135, a crash that only the clang build showed), but it was only asked within some of the proofs. Asked again about the 970 commits since `master`, it finds none; the 30 where a compiler warning is not enough to tell were read one by one |
| 2026-12-27 18:40 | win | **Trial of four relaxed rules, lane mac, round 41 only** (`trial.py`): a moved block with a `return` if `logic.py` finds old and new the same; a split with one new declaration, or with a constant table of several lines in both files; moves and helpers in left-out code if every `#if` branch says the same; series of up to 60 steps with a goal score. Each step has a line `Trial:`. | The owner's decision on the proposal in `safeguards.md`. Tried before: 61 drafts for `return` with 472 planted mistakes, all refused; 47 of the right ones pass, the other 14 stay refused. |
| 2026-12-27 22:40 | win | The four relaxed rules hold from now on for lane mac (after 4d70eee0d) and lane lap2 (after 158ecf1f4): no last round, no end time, no greatest number of steps. All checks of the trial stay. Decided by the project owner, 2026-12-27. | Round 41: 60 steps tried, 56 kept, no fault found by the tools or by 183 runs. The runs can't see code that the build leaves out, and no long series was tried. The change of `trial.py` was read, but the tools' own tests have not run on it yet. |
| 2026-12-28 01:20 | win | Five more runs, 188 in all: s128 (`cranes`), s129 (`finds`: things to pick up), s130 and s131 (`pursuit`: the missions of cars, the player on foot and in a car) and s132 (`figures`: the statistics). BASE is a new commit: the original with the longer driver. Every lane takes the whole driver again. Between two rounds `quick.py` plays only the runs that reach a change, plus ten that together reach most code; a round before a pull request still plays all. | The runs reach about 590 places that no other run reached. The 183 older recordings still hold: the original with the new driver plays them the same, and so does the joined code of round 42. |
| 2026-12-28 02:40 | win | `--trial return`: a static helper that gets the object as its first parameter may write `list->m_x` where the member function had `m_x` (`trial.py`). Each such name has to be a member of the class and no variable of the old function; a member that stands without `list->` is refused. `logic.py` still has to find old and new the same. | Wish of lane mac. 26 planted faults refused, among them a call that loses its `list->` while a free function has the same name. Tried on `cPedComments::Add`: both checks accept the right one. |
| 2026-12-28 18:57 | win | Recipes J (*Command Table*), W (*Value Table*) and O (*One of These*), each with a check of its own (`commandtable.py`, `constants.py`, `oneof.py`), which `step.py` and every round ask through `own.py`. For all lanes. In `new-recipes.md` J is called H, a letter that was taken. | The owner's decision of 28 December 2026. Drafts of J and W on 19 files and of O on 14 played the same in 188 of 188 games. The checks refuse all planted faults, and one draft of W that would read a field more often than before. |
| 2026-12-28 20:12 | win | Recipes V (*Shared Values*) and R (*Results in a Struct*), for all lanes. Their check is `taken.py` with `logic.py`, asked by `step.py` and every round in addition to all else. `logic.py` also looks into functions that take a variable by a reference: do they only read it, or give it a new value first? | The owner's decision of 28 December 2026. Both drafts of lane mac pass, one of them after point 4 of Recipe R. 25 planted faults are refused: fields unset, swapped, read too early, or changed and not brought back. |
| 2026-12-29 02:30 | win | Seven more runs, 195 in all: s133 (`echoes`), s135 (`input=debugmenu`), s137 (`questions`), s138 (`mishaps`), s139 (`sky`), s140 and s141 (`garagekinds`); the state file has three more columns (`streaming`, `sounds`, `fades`). All 55 planted faults showed. The original was recorded anew, each game twice and once with delays, and the game with every step up to round 55 plays the seven new ones the same. s134 (`input=messages`) and s136 (`widgets`) stay out: the original game itself crashed once in each and not again in 360 plays, a fault that nobody understands yet. So a crash in a menu or with a joystick need not be a step's fault: play the original, too, before blaming one. **After taking the tools, take every `src/extras/` file with `arness` in its name from `campaign/win-01`, too**: the new recordings need the new driver. |
| 2026-12-29 06:49 | win | `members.py`: a new member function may be declared under an `#if`, if the code it took stood under that `#if`: declaration, definition and every call under exactly the same one (Recipes C and E). | Asked for by lane lap1: steps in `FrontendButtons.cpp` and `FrontendBackground.cpp`. Tested with another, a missing and a reversed condition at each of the three places. |  |
| 2026-12-29 17:10 | win | The driver calls the menu controls (`AddText`, `AddPicture`, `AddOption`, `AddTitle` with a selected mark, `AddTickBox`) and `Init` of the scroll bars and clocks in both forms: the old one, and one with structs. | The driver called these functions, so none of them could get fewer arguments. The new forms are written in `HarnessWidgets.cpp` and `HarnessHits.cpp` above their first use, as for `DoBulletImpact`; a step that packs these arguments has to take just that form. The driver draws its random numbers in the same order as before. |
| 2026-12-30 06:48 | win | The driver calls ten more functions in both forms: `TestSphereAgainstWorld`, `GetIsLineOfSightClear`, `GeneratePanesForWindow`, `AddExplosion`, `FindNodeClosestToCoors`, the five messages with numbers and that of the pager. | The driver called them, so none of them could get fewer arguments. The new forms stand in `HarnessForms.h`; a step that packs these arguments has to take just that form. |
| 2026-12-29 19:10 | win | Recipe L, *With functions*: a row of a table may hold the function that a case calls, several loops may follow each other, and a smaller `switch` may stay behind them (`rowtable.py`). For all lanes. Each such step is marked `Recipe L (with functions)`. | The owner's decision of 29 December 2026. 565 planted faults refused, all tool tests passed on the newest tools. |  |
| 2026-12-29 19:25 | win | Recipe X (*Split Switch*), with a check of its own (`splitswitch.py`), which `step.py` and every round ask through `own.py`. For all lanes, wherever it raises the score. | The owner's decision of 29 December 2026. 13 drafts; 10,593 of 10,651 planted faults refused, the other 58 change nothing. |  |
| 2026-12-30 01:15 | win | Four more runs, 199 in all: s142 (`rampages`), s143 (`company`: a passenger of the trade), s144 (`texts`) and s145 (`sights`: the cameras for aiming). BASE is a new commit: the original with the longer driver. **After taking the tools, take every `src/extras/` file with `arness` in its name from `campaign/win-01`, too.** | Code that no run reached. 45 of 46 planted faults showed; the other one is named in the driver's README. Each played 12 times with the refactored game and, with the original, twice and once with delays, always the same. The original with the new driver plays the 195 older games as recorded. The game with every step up to round 66 plays all 199 the same as the original. |  |
| 2026-12-30 09:30 | win | A step that changes or moves an expression with several random numbers is refused unless `drawn.py` shows the old order in the compiled code (`step.py`, `gate.py`); it could wait for the round before. | Round 69: the wheel water of `CAutomobile::AddWheelDirtAndWater` moved word for word into a function of its own (57c5b4969), the compiler drew its two numbers the other way round, and five runs differed. `callorder.py` had only asked a person to read the line. |  |
| 2026-12-30 11:42 | win | `logic.py`: a truth value copied from another local variable is a copy, as with numbers, not a test; start values are also compared by first use in a function with a `switch`; and a copy of a reference is read where it stands, so nothing that may change the object can come between. New tests: `test_truths.py`. | The first two misread steps in `PedDamage.cpp` that the rules allow. The third was a gap: `int then = now; f();` passed for `f(); int then = now;` with a reference `now` that `f` may change. All 9435 kept steps were looked at again: 3022 change a file in which a reference is copied, and none of them passed by this gap. |
| 2026-12-30 14:29 | win | Recipe L takes three more kinds of tables (`rowtable.py`, with `classes.py`): functions of another class, several loops in a function that returns nothing, and cases that run on into an empty `default`. For all lanes. Three searches that git on a Mac did not understand are repaired (`replayed.is_enum`, `splits.class_text`, `dead.py`); `test_patterns.py` watches over them. | The owner's decision of 30 December 2026. 4,383 planted faults: every one that changes something is refused. |
| 2026-12-30 16:12 | win | Six more of the nine wider checks, for all lanes, and a new one for the types of numbers: see "What the checks take since 30 December". | The owner's decision of 30 December 2026. Planted faults: 675 for the field of another object, 640 for the declaration in a split, 372 for the copy, 424 for the `#if` in a struct, 144 for the rewritten function, 64 for the types of numbers. |
| 2026-12-30 17:38 | win | Three more allowances: Recipes V and R in a function with an `#if` rest on their own check, a moved `return` may bring variables of its own (lanes mac and lap2), and Recipe F (*File Table*) with `filetable.py`. | The owner's second decision of 30 December 2026. Planted faults: 2,703 for V and R in 15 steps, 571 and 19 for the table, 456 and 10 for the moved `return`, 300 for the table with addresses of fields; none that changes something passes. |
| 2026-12-30 18:38 | win | `sameif.py`: a new struct, enum or table stands under the `#if` of all that use it. Three false refusals repaired (`rowtable.py`, `fields.py`, `heldcopy.py`). For all lanes. | One broken setting in 10,580 steps (56137ebc0). 259 planted faults in 895 steps: 239 found, the other 20 are in a namespace of the test driver or never used. |
| 2026-12-30 21:08 | win | The four relaxed rules (`trial.py`) hold for lanes lap1 and win, too. Recipe A takes a cast in the braces to exactly the type of the field (`argmap.py`). Recipe X takes `CCarCtrl::Steer(...)` in the new static function for `Steer(...)` in the member function (`splitswitch.py`). For all lanes. | The first two: the owner's decision of 30 December 2026. Planted faults: 28 for the cast, 21 for the static member, all refused. Tried on `CPager::AddMessageWithNumber` and on three steps in `CarCtrlSteerMission.cpp`. |
| 2026-12-30 21:42 | win | Recipe X no longer takes the type in `const CVector &at = ...` for a variable (`splitswitch.py`). | A right step in `ObjectDamage.cpp` was refused (9.66 to 10). Five functions with a real `const` variable that is not handed on stay refused. |
| 2026-12-30 22:31 | win | Repairs, no new kind of step. `guard.py` reads the history once instead of 860 times: 39 seconds a step become 2, with the same answers. `logic.py` and `taken.py` read a loop over a table, `for(const Row &row : aRows)`; a struct that was there before the step may stay whole. In a round, names are looked up in the commit that is asked about, not in the folder the round stands in (`splits.reading`). `fixedorder.py` is new and switched off: it waits for the owner. For all lanes. | A right step was refused in round 82 (867d61c8e) because of the last one. 425 pairs of commits against `git merge-base`, no difference. 12 planted faults in a loop over a table and 7 around a struct beside it, all refused. |
| 2026-12-31 00:52 | win | Five wider rules, the owner's decision of 30 December ("All five, from now on"), for all lanes: **Recipe Q**, *Pick by Number* (`picknum.py`); **Recipe K**, *Keep the Order* (`fixedorder.py`, only on Windows); Recipe V as a member function with one line `struct Name;` in the header (`members.py`, `taken.py`); three values given back by a helper of Recipe E or D (`outputs.py`); Recipe A with an `#if` between the arguments (`argmap.py`). | All 979 tests of the tools pass. Wrong versions that the tests plant, all refused: 318 for Recipe Q, 25 for Recipe K, 33 for the line in the header, 19 for the `#if` between arguments, 5 for the third value. Real drafts that pass: `ObjectDamage.cpp` and `CarPreRender.cpp` for K; with the variables of `ObjectDamage.cpp` in another order K is refused. |
| 2026-12-31 00:52 | win | Repairs, no new kind of step: `taken.py` reads a loop that both ways of an `#if` open, also with a line in front of it (`CMenuManager::Draw`); `argmap.py` knows a `static` function in a table from the member function of the same last name; `rowtable.py` leaves out the braces of a case that only calls functions; `splitswitch.py` takes `CMenuManager::LANGUAGE_FRENCH` for the value of an enum of the class, a new member function of the class for the cases that go, and `car->GetModelIndex()` for the value of a switch; `samewords.py` reads a helper right behind a `case` label; `splits.py` and `everybranch.py` no longer take the value of a variable (`= TRUE`) for a declaration, and leave a variable between the `#include` lines where it was (`glfw.cpp`); `everybranch.py` asks up to 256 ways to choose the `#if` lines; `step.py --trial left-out` asks for a helper under an `#if` what a round asks (`wrapped.excused`). For all lanes. | All 979 tests of the tools pass. Wrong versions in the tests, all refused: 11 for the loop, 10 for the table, 9 for the braces, 79 for Recipe X, 14 for the values of an enum, 68 for `samewords.py`. Real drafts that go through `step.py` from the text to the proof: `ExplosionUpdate.cpp` (9.68 to 10), `ShowSirenOrSign` in `CarPreRender.cpp` (9.04 to 9.28), `CollisionVertical.cpp` (6.52 to 8.24). |
| 2026-12-31 05:22 | win | Repairs: `taken.py` reads a struct made behind an `#else`; `argmap.py` asks a person only about a parameter that the body never reads. Five checks for drafts Y, Z, AA, BB and for a static variable in Recipe X, with tests, all switched off. | `SetDirectionToWalkAroundObject` was refused for the `#else` line in front of the struct. For two values of one type, every place where they can change places was planted, and each was refused. The five checks refused 1,455, 423, 138, 195 and 17 planted faults on the drafts' own files; what they let through was the same program (rows or settings in another order, a last `break;`). |
| 2026-12-31 06:43 | win | Repairs: `logic.py` lets an index and an unread start value go into the struct of Recipe V or R; `argmap.py` knows the class of a call on an element of an array, and in which class a declaration stands; `unset.py` lets a checked variable of the old function cover the new one if `logic.py` finds both the same. | `DrawRow` out of `CMenuManager::Draw`, `KeepNearestPlace` out of `CPed::PositionPedOutOfCollision`, and the three `Init` of the signs and clocks, were refused although they do the same. 31 planted faults are refused; 1,107 earlier steps get the same answer as before. |
| 2026-12-31 07:33 | win | Recipe E, point 2: the values of an enum in a private or protected part of a class count as private members (`members.py`), so a helper that only uses such `case` labels may be a member function. | `LoadParticleLine` in `ParticleMgr.cpp` was refused both ways: as a member function, and as a static one that can't see the names. |
| 2026-12-31 09:02 | win | Three repairs. `taken.py`: only the structs that a step of Recipe V or R brings have to meet the recipe, not older ones that the function names, too. `ownrefs.py`: a parameter `const S &` counts as unchangeable if every call writes the struct there and then, `{ i, n }`, S has only numbers and pointers, and nobody takes the address of one, points to one or casts to one. `replayed.py`: in Recipes V and R, whose own check has compared every way to choose the #if lines, one #if may be cut in two between caller and helper, with a condition that the old text has. And one check is stricter: `step.py` wants `--trial left-out` for a step in `src/skel/glfw` that puts a function under an #if. | `ExplosionParties` stopped a step in `ExplosionAdd.cpp`, `page.i` one in `DrawRow`, a second `#endif` one in `SetDirectionToWalkAroundObject`. 39 planted faults, all refused. A step in `glfwVideoMode.cpp` was only refused in its round, as no build on Windows compiles that file. |
| 2026-12-31 12:47 | win | Repairs, no new rule. `replayed.py`, `unproven.py`: one #if may be cut in two between caller and helper in Recipe E, too, if `logic.py` finds both texts the same in every way to choose the #if lines. `argmap.py`: writes out a macro that only stands for a list of arguments; a struct that a function got as `const S &` may be handed on as a whole where the old text gave its fields, if nothing can change it (`ownrefs.py`, which now follows such a struct through its callers); a default value of a parameter that goes into a struct may go if every call wrote the value. `logic.py`: a `case` that leads just where the default leads, as `case 3: break;` without a default, is no case. `drawn.py`: tries copies that stay calls when the named ones change the code. `replayed.py`: a struct may have an `RwRGBA` field, four plain bytes. Stricter, `leftout.py`: the #else of a condition that is not in `played-ifs.csv` counts as left out, too; no file has one. | `FindKindsAtCorners`, `GetIsLineOfSightSectorClear`, `ExplodeByType`, the shoulder buttons in `FrontendPs2Input.cpp` and `CarRender.cpp`. 62 planted faults, all refused. |
| 2026-12-31 13:46 | win | Stricter, `sameif.py`: a new `static` function has to stand under the same #if as all its calls, as a new struct already has to. `#ifndef X` and the `#else` of `#ifdef X` are the same condition. Repair, `early.py`: the name of an array that is a member of a class (`m_...`) is an address, as that of the file's own arrays, if every declaration of that name in `src/` is an array. Repair, `argmap.py`: a macro for a list of arguments that the step wrote out may stay behind unused, with the same words. Repair, `logic.py`: a `switch` with one value is `if(x == value)`. | `84b0650ab` in `glfw.cpp` did not compile with PS2_MENU on. `m_szCDRomRootPath` in `sampman_miles.cpp`. `ReadLeftShoulder` in `FrontendPs2Input.cpp`. `LOSARGS` in `WorldLineOfSightClear.cpp`: `guard.py` lets no `#define` go, and `argmap.py` refused it when it stayed. 38 planted faults, all refused. |
| 2026-12-31 16:21 | win | No rule changed: 44 older commits asked again with the `callorder.py` of today. No swapped call was found. | The check had a gap when they went in. It could not decide 159 places. 155 are in the test driver, whose recordings all play the same; four are in `Renderer.cpp` and `Frontend.cpp` and were read. |
| 2026-12-31 16:49 | win | Repair, no new rule. `argmap.py`: a parameter without a name in the definition is known by its place, and a function called by its bare name inside a class body belongs to that class if the class declares it. | It refused every Recipe A step next to an unnamed parameter, such as `ColTriangle.cpp`. 15 planted cases, swapped arguments among them; all 1,127 tool tests pass. |
| 2026-12-31 17:29 | win | Three repairs, no new rule. `cppscan.py`: a line with a tab and `}}` ends a function, too. `identical.py` with `movedmacros.py`: it compares the compiled code also if `#define` lines went from a function to the place right in front of it, word for word and in the same order, if no other line could tell. `step.py` asks for `--trial left-out` when a new function stands in `#if 0`. | Two functions were read as one in `Script5Collective.cpp` and `FileLoaderScene.cpp`; `PadReconcile.cpp` could not be compared; a step in `ScriptCommands0.cpp` was refused only in the round. 22 new tests with planted faults; all 1,149 tool tests pass. |
| 2026-12-31 18:38 | win | Five repairs, no new rule. `cppscan.py`: a helper for the `#elif Y` half of `#ifdef X` / `#elif Y` stands in `#if !defined X && Y`, X and Y word for word, as one for the `#else` half stands in `#if !(X)`. `argmap.py`: `p->F(...)` through a pointer with a number of arguments that neither the old nor the new form of a changed function takes is a call of another class. `cppscan.py`: a return type on a line of its own belongs to the function also if the `{` stands behind the head. `everybranch.py`: Recipe D may take away a static helper that has an equal twin; in each combination of the #if lines its calls are read as calls of the twin. `replayed.py`: the twin that stays may move up, out of an #if, for that; every other line stays under this question. | `ControllerJoyButtons.cpp` and `ControllerConfig.cpp` were refused; `CVehicle::InflictDamage` was read as `CPed::InflictDamage`; drafts of lane lap1 for `PedWalkAround.cpp` and `FrontendBackground.cpp` were refused. Refused in the tests: X and Y swapped, a missing `!`, `||` for `&&`, an `||` in Y without brackets, an earlier `#elif` left out, lines of another half, a copy with one word, type or constant changed, a static variable in it, its address taken. 21 new tests; all 1170 tool tests pass. |
| 2026-12-31 19:12 | win | `cppscan.py`: the helper for `#elif Y` behind `#if A` stands in `#if !(A) && Y`, for any A, all of it in the brackets. | a draft of lane lap1 for `MenuScreensCustom.cpp`: `#if defined RW_GL3 && !defined LIBRW_SDL2` / `#elif defined XINPUT` | new tests in `test_secondhalf.py`; planted: another order, no `!`, lost and wrong brackets, `||` for `&&`, an earlier `#elif` left out |
| 2026-12-31 20:06 | win | A repair, no new rule. `starts.py`: a start value counts also when the variable stands in a list of names, as `decided` in `bool b3D, result, debug, decided = false;`. Everything else stays as it was: the same type and value in the helper, set before its first use, no use outside the block. | The loop of `CollectiveInAreaCheckCommand` was refused for `decided`. 13 planted faults are refused (`test_startlist.py`). |
| 2026-12-31 21:06 | win | A repair, no new rule. `cppscan.py`: a line of a macro over several lines, as `} while(0)` in the first column, no longer ends the function around it. `logic.py` refuses a step that changes the text of a macro with parameters, or that puts two of one name in each other's place; until now only `guard.py` saw that. | `FixCars` in `GenericGameStorageHelpers.cpp` was read as half a function. 17 planted faults are refused (`test_cppscan_ends.py`). |
| 2026-12-31 21:59 | win | Two repairs, no new rule. (1) A new struct of Recipe V or R may stand alone in an `#if` of its own, the one that everything using it is under, as `step.py` asks (`sameif.py`); the empty `#if` left without the struct no longer counts as a new line (`taken.py`, `replayed.py`). (2) A local with a constant start value may go into the helper with its block also when the helper takes a NEW struct (`logic.py` with `starts.py`); with an older struct it could already. | `LooksOfTransition` in `CameraProcess.cpp` and the loop of `Script5CollectiveLocate.cpp` were refused. 30 planted faults are refused (`test_taken.py`). |
| 2026-12-31 23:07 | win | Five extensions, the owner's decision of 31 December, for all lanes: **Recipe Z**, *Look the Row Up* (`lookrow.py`); **Recipe AA**, *Ask for the Group First* (`groupfirst.py`), in three files only; **Recipe BB**, *Row Table for the Start of a Text* (`starttable.py`); in Recipe L a `goto` into the end of another case (`gotocase.py`); in Recipe X a static variable that goes along with its cases (`splitswitch.py`). | 163 planted faults, all refused; the drafts of lane mac pass. |
| 2026-12-31 23:42 | win | Two repairs, no new rule. (1) `lookrow.py` and `groupfirst.py`: a case that stays in the smaller `switch` of Recipe Z may run on into the next case that stays, and may have an early `break;`. (2) `constants.py`: the small question to the compiler, which `#if` lines hold, keeps the `#define` lines in front of the `#include` lines, as `#define WITHDINPUT` in `PadCheats.cpp`; without it the check stopped with an error. | 14 planted faults, all refused; the drafts of `PopulationInCar.cpp` and `PadCheats.cpp` pass. |
| 2027-01-01 01:22 | win | Three more runs, 202 in all: s146 (`strays`), s147 (`opcodes,outlines`) and s148 (`songs`: the player's own music). BASE is a new commit: the original with the longer driver. **After taking the tools, take every `src/extras/` file with `arness` in its name from `campaign/win-01`, too.** | Code that no run reached. 14 of 16 planted faults showed; the two others are named in the driver's README. Each was played three times with the original, once with delays, and once with the version of round 106: the same every time. |
| 2027-01-01 02:10 | win | A repair, no new rule. `--trial return`: a static helper may write `CClass::x` for the static member `x` that the member function named without its class (`trial.py`). Each such name has to be a member of that class and no variable of the old function or of the helper; a member that stands without the class is refused. `logic.py` still has to find old and new the same. | Two checks disagreed: one asked for a static function, the other refused the class name that it then needs. 31 planted faults refused, all 1,207 tool tests pass. Tried on `ConvertBufferToObject`. |
| 2027-01-01 07:30 | win | **Recipe A may keep a reference as a pointer**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. The struct may hold the address of what the function got as a reference, also of one that it writes: `const CVector *pos;`, filled in with `&at` in the braces of the call, read as `*spot.pos` or `spot.pos->x`. `const` stays, no temporary has its address taken, and the pointer ends with the call. `argmap.py` (with `pointed.py`) refuses swapped, dropped and doubled values, and another order of the writes. In the arguments of a macro write `(*spot.pos)`. | It opens files that no rule in force could raise. | 38 planted mistakes refused |
| 2027-01-01 07:30 | win | **Recipe AA in three more files**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. `PlayerProcessStates.cpp`, `PedSetEntityObjective.cpp` and `CameraCutscene.cpp` may ask for the group first. Not `CameraTrainNodes.cpp`. Write what stays as `if(IsOneOf(...)) { ... } else switch(...) { ... }`. | It opens files that no rule in force could raise. | 165 planted mistakes refused |
| 2027-01-01 07:30 | win | **Recipe CC, Hand the Question In**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. Two functions that differ only in which function they call may share one body, which gets that function as its last argument. Each old function stays and only hands on its parameters and the function. `handed.py` reads the shared body once for each of them and has to find the old words again. | It opens files that no rule in force could raise. | 29 planted mistakes refused |
| 2027-01-01 07:31 | win | **A `goto` may go when `logic.py` finds the same logic**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. `step.py` takes the step when `logic.py` finds the same logic with every way to choose the `#if` lines. Read where the jump went and write it in a `Read-by-eye:` line. | It opens files that no rule in force could raise. | 12 planted mistakes refused |
| 2027-01-01 07:31 | win | **An `#ifdef` may go with the copy that was all it held**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. When two copies of a helper become one (Recipe D) and an `#ifdef` held nothing but the copy, the `#ifdef` may go, too. The copy has to be equal word for word to the one that stays (`everybranch.py`). | It opens files that no rule in force could raise. | 10 planted mistakes refused |
| 2027-01-01 15:53 | win | **Code that only a PS2 build compiles may be changed** (`GTA_PS2`, `PS2`, `PS2_MENU`, `VU_COLLISION` and the like), by all lanes: text checks clean in every branch, the whole diff read by somebody who did not draw it, one function per commit, `Not-proven:` and `Trial: left-out`, counted by themselves. | The owner allowed it. No check is relaxed. Nintendo Switch code and code for the original RenderWare library on Windows stay closed. |
| 2027-01-01 16:00 | win | Stricter, `samewords.py`: an `#if` that a step puts around a new function may hold nothing else, so no `#define`, `#undef` or `#pragma` beside the function. | Found with a planted fault. None of the 12,821 commits so far did it, apart from splits, which `splits.py` compares line by line. |
| 2027-01-01 16:42 | win | **RULE J IS ON: IN RECIPE R A FIELD MAY HAVE NO START VALUE**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. If the old variable had none, the field needs none, and the struct may be made as `Name x;`. `lateset.py` walks every path in every setting: each has to set the field before it is read, also through the new functions. Recipe V is not included. If the old variable had a start value in one setting only, the new one keeps it there: `x.field = 0.0f;` under the same `#ifdef`, right behind the declaration. | Planted in the tests and in the draft of `AudioLogicPed.cpp`: a path that reads too early, one that never sets the field, a caller that reads after such a path, and each of the 33 lines that set the volume or the distance taken out: all refused. |
| 2027-01-01 16:42 | win | **RULE K IS ON: RECIPES R AND V FOR A NEW FUNCTION INSIDE AN `#if`**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. If the new function stands inside an `#if` and the build without it is not identical, the round now asks the check of Recipe R or V, which follows every field in every setting, and whether nothing else has changed outside functions. | `52b16ee75` (`CamFree.cpp`) is accepted. 15 mistakes planted in it and 21 in a small example were refused. |
| 2027-01-01 16:43 | win | **RULE L IS ON: A PRODUCT IN BRACKETS IS NO DECLARATION**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. `(CenterDist * RealGroundDist, ...)` is read as a product if the first name is a variable of a plain number type and no type of that name exists anywhere. Until now `fields.py` took it for a pointer. | 15 planted cases refused, among them a real pointer declaration, a class of that name elsewhere, and a `double`. |
| 2027-01-01 16:43 | win | **RULE F IS ON: CODE FOR THE ORIGINAL RENDERWARE LIBRARY ON WINDOWS MAY BE CHANGED**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. That is `RwPS2AlphaTest.cpp`, `RwMatFX.cpp`, `TexturePools.cpp` and other code under `#ifndef LIBRW`. Nothing here compiles it. So the same holds as for PS2 code: text checks clean, one function per commit, the whole diff read by somebody who did not draw it, `Not-proven:` and `--trial left-out`, counted by themselves. | No check is relaxed: `everybranch.py` has to find the step the same in every branch. |
| 2027-01-01 16:43 | win | **RULE G IS ON: RECIPE A MAY COPY A PLAIN NUMBER THAT CAME AS `const float &`**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. Such a parameter may become a plain field of that type, if the function writes nothing and calls nothing, and no argument of the call calls anything. | 137 planted mistakes refused, among them a write, a call, a `delete`, a call through a pointer, swapped values and another type. |
| 2027-01-01 16:43 | win | **RULE M IS ON: A FIELD MAY BE A `size_t`**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. In the structs of Recipes A, V and R. | A start value, a function of that type, a missing name and types with a similar name are refused as before. |
| 2027-01-01 16:43 | win | **RULE H IS ON: A `return` HIDDEN IN A MACRO**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. `logic.py` writes out the calls of macros whose text holds `return`, `goto`, `break` or `continue`, as the compiler does, and compares that. So a step may turn such calls into a table or a function. The macro has to be defined in the file itself, under no `#if`, and its definition stays as it is. It opens `FrontendStats.cpp` and `GenericGameStorageFix.cpp` for a try. Draw steps for `FrontendStats.cpp` only if a draft of the whole series shows more than 8.59: my first one fell to 7.13 halfway. | 32 planted mistakes refused. The written-out text was the same as that of the compiler for 10 files in 4 settings. |
| 2027-01-01 16:43 | win | **RULE I IS ON: STEPS IN `WinMain` WITHOUT IDENTICAL MACHINE CODE**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. Small batches in `src/skel/win/win.cpp`. After each batch lane win starts the game in a window and in full screen, and the round plays all games. The variable `message` stays as it is: a path may leave it unset, so no step hands it to a function, returns it, or changes a line, a condition or a loop around a line that names it. Lane win adds the entry for it in `checked-variables.csv` after reading each version. | No check changes: the lines around a listed variable have to stay, which was tested with planted faults in December. |
| 2027-01-01 17:39 | win | Two checks for rule I. `settings.py`: a library that the project chooses (`RW_D3D9`) stays fixed although a line of `config.h` asks for it; only a `#define` or `#undef` there makes it a setting. `unset.py`, `stays_unset`: in `WinMain`, `message` may stay unset where it was, if every line that names it has its place, its loops and its conditions, no new function gets or returns it, and `everybranch.py` finds the step the same. | The harness had added such a line to `config.h`, and since then no helper under an `#if` in `win.cpp` passed. Planted in `test_winmain.py`: 19 changes around `message`, among them another value, a new function that gets it, another loop head and a condition before it; another variable, function or file, no row in the list: all refused. |
| 2027-01-01 17:51 | win | A new function inside an `#if` of its own is read in `.c` files as in `.cpp` files. | The checks knew only the ending `.cpp`, so `skyfs.c` could not get such a function. Planted in a real step: another comparison, the function under the opposite `#if`, another argument; in `test_cfiles.py` a `#define`, a variable or an `#else` beside the function: all refused. |
| 2027-01-01 17:56 | win | The Nintendo Switch code in `realpath.cpp` may be changed and published, the owner's decision of 1 January 2027. | The same terms as for PS2-only code: text checks, a second reader, `Not-proven:`, `Trial: left-out`, counted by themselves. Other Switch code stays closed. |
| 2027-01-01 22:35 | win | **THE OWNER'S RULE N IS ON: ONE NAME IN THE TWO HALVES OF AN `#if`**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. Not to be confused with Recipe N. If a `static` function stands in one half of `#if ... #else ... #endif`, a step of Recipe E may add another one of the same name to the other half: the scope check counts it as new and no longer as a change of the first (`halves.py`). The first one stays word for word, there is no `#elif`, and nothing outside the two halves names it. After that two equal ones may become one in front of the `#if` with Recipe D, as since this morning: `guard.py` now lets their numbers go along, if both halves had them equally often. The meaning is compared as ever, once for every combination of the conditions. In the half that the played build leaves out the step needs `--trial left-out` and may need `--read-by-eye`. | 59 planted mistakes refused, 5 of them in real steps for `CamDebugView.cpp`: another number, a lost `else`, a lost call, two different helpers made into one, a name that is used behind the `#endif`. |
| 2027-01-01 22:35 | win | **THE OWNER'S RULE O IS ON: RECIPE A WITH A STRUCT THAT IS THERE ALREADY**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. Not to be confused with Recipe O. A function may take a struct that an earlier step has made, also where its fields are pointers and the old parameters were references, and where other files use the struct (`ownstruct.py`). The struct stays word for word, and src/ has one of that name. The calls make it in braces there and then. A struct that somebody else has made can't be handed on in such a step: then the check refuses it. | 36 planted mistakes refused, 8 of them in a real step for `ProcessSphereTriangle`: swapped values, swapped corners, another index, fields in another order, two structs of one name. |
| 2027-01-01 22:35 | win | **THE OWNER'S RULE Q IS ON: A MOVED BLOCK WITH A `return` IN CODE THAT THE PLAYED BUILD LEAVES OUT**, the owner's decision of 1 January 2027 ("from now on"), for all lanes. Not to be confused with Recipe Q. The step needs both, `--trial return --trial left-out`. The form is the same as before: `static bool`, `return true;` where the block returned, `return false;` at the end, and the call reads `if(Helper(...)) return <constant>;`. `logic.py` has to find the step the same in every combination of the conditions, and nobody's reading replaces that. The whole diff is read by somebody who did not draw it, as for all such code. | 22 planted mistakes refused, 4 of them in a real step for `realpath.cpp`: a wrong value, a turned condition, a call at another place, a change in one `#if` branch only. |
| 2027-01-01 22:59 | win | 178 old steps are off the list of unproven ones, of 1131 that were asked again. For 66 the lines they changed are executed by the newer test games, as `replayed.py` asks. For 112 the lines had changed since: each was followed forward to a later measured version, and counts only if one and the same game executes every line it has become there; then `replayed.py` asks all its other questions as always. | The list should name only steps that no game covers. This changes the list, not what a new step has to show. |
| 2027-01-01 23:30 | win | `step.py` refuses a step after which a static function is used above the place where it stands or is declared (`belowcall.py`), in every half of every `#if`. | A step that had passed a round had put a function of `mainPS2.cpp` below its first call. No build here compiles that file, so nothing noticed it. This only makes the check stricter. |
| 2027-01-01 23:30 | win | `guard.py --dedup`, two equal helpers of the two halves of an `#if` become one: what counts is how many of a token went in each half, not that the other half has none left. | A repair of the rule of 2027-01-01: one half may use `-=` or `70.0f` in another place too, and keeps it there. 26 planted faults in three steps for `CamDebugView.cpp` are all refused, 7 by the guard and 19 by `logic.py`. |
| 2027-01-02 01:22 | win | `step.py` refuses a step that writes `->NAME`, `.NAME` or `::NAME` where `NAME` is a macro for another name under an `#if` (`macroname.py`). Checks for wider rules are in the tools and switched off: `compared.py`, `vectorform.py`, `familystruct.py`, `deadblock.py`, `LOCAL` in `filetable.py`, `MORE` in `groupfirst.py`, `CAST` in `unset.py` | Four steps wrote `self->CHANNEL_PLAYER_VEHICLE_ENGINE`, which no PS2 build can compile; all four are refused now. The others wait for the owner |
| 2027-01-02 02:19 | win | Repair, no new rule: `logic.py` put brackets round a value that a struct hands on into another pair of braces, and then called `{ &step, (&color) }` and `{ &step, &color }` different. A value that stands alone between `{` or `,` and `,` or `}` needs none, as between round brackets. | 10 planted faults found (`test_bracevalue.py`), all 1,364 tool tests pass. Needed for `CParticle::Update`. |
| 2027-01-02 05:15 | win | Stricter: with Recipe V or R, `step.py` now refuses a new function that took a `return` or `continue` along which leaves the block (`trial.leaves`), unless the compiled code is identical. The relaxed rule for that is one for Recipe E. And faster: `gate.passed_tips` asks git once and not once for each of 205 commits. | `test_leaves.py` and `test_here.py`; tried on the three steps that lane mac undid (refused) and on two right ones (taken). All 1,373 tool tests pass. |
| 2027-01-02 07:18 | win | Repair: `cppscan.functions` reads a function whose header runs over several lines and has its `{` at the end of the last one. Before, no check saw such a function. In `src` it was one, `FrontendScreenAdd`. | `test_cppscan_ends.py`; over all 1,420 source files the reading changes for that function only. All 1,376 tool tests pass. |
| 2027-01-02 07:45 | win | **New check, `nomember.py`:** `step.py` refuses a step that writes `p->NAME` or `p.NAME` where no class has a member `NAME`. `logic.py` reads `this->x` as `x`, so a helper that wrote `card->icon_one` for the global `icon_one` was the same to it, and only a PS2 compiler would have said no. | `test_nomember.py`; found the three places in a draft of this lane. Asked of all 1,127 changed files against the source before the campaign: only the known `CHANNEL_PLAYER_VEHICLE_ENGINE`. |
| 2027-01-02 07:45 | win | Repair: with the relaxed rule for a moved `return`, `trial.py` reads `return(0);` as `return 0;`. | `test_trial.py`, with five wrong values. All tool tests pass. |
| 2027-01-02 11:00 | win | **The owner's rules R, S, T, U, V and W are on**: Recipes DD, EE, FF and GG, three more files for AA, Recipe F for a local table that nobody writes, and an address through a cast into a call. `repairs.csv` names the two repairs of rule W. `step.py` asks for a second reader of every step that a program has compared. | 92 planted faults refused (34 in filetable, 20 in deadblock, 19 in familystruct, 18 in vectorform, 1 in the programs, which need 85 of 100 themselves), and 5 wrong rows for rule W. All tool tests pass. |
| 2027-01-02 12:10 | win | **Faster checks, and the round asks for the machine code of a repair.** The settings of one question share their copies of `src/` (only `config.h` differs); old source folders are cleared by one process, at most once an hour; `gate.py` compares the played code of each commit in `repairs.csv`. | Every question copied the whole source for each setting, and seven questions at a time deleted the same thousands of files. All 1,392 tool tests pass, in 8 minutes instead of 15 to 23. A fault planted in a repair is found. |
| 2027-01-02 14:35 | win | `compared.py` gives every run of a comparing program 1 GB of memory at most; one that takes more counts as noticed, like one that hangs | planted faults made the log of a program grow without end, five at a time, and the computer stood still for an hour |
| 2027-01-02 15:38 | win | `members.py` lets the heads of a whole family pass that get one struct (Recipe FF, rule U), if `familystruct.py` finds nothing else changed in any file | it took the changed virtual functions of `custompipes.h` for new ones and refused the step. 9 planted faults refused, 1,395 tool tests pass |
| 2027-01-02 15:51 | win | `compared.py` keeps the answer of a program when Windows still holds its .exe for a moment; the folder goes later | one of 26 questions broke off with "access is denied", and in a round that would have stopped the whole round |
| 2027-01-02 16:32 | win | `compared.py` asks a planted fault with one setting after the other until one shows it, and not with the rest | a program with five settings took over four minutes, and now one; the same faults are found |
