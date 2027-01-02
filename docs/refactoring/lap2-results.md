**LENT TO LANE MAC** (2027-01-02 17:02) while this lane is off: `ParticleAdd.cpp`. Draw nothing there when you are back, and look at `backlog.csv` first.

**THE OWNER'S RULES R, S, T, U, V AND W ARE ON FOR ALL LANES** (2027-01-02 11:00, the owner's decision of 2 January 2027 ("from now on")). Take `tools/` and the playbook from `campaign/win-01`.

- **R, S and T: Recipe DD, Compared by a Program** (`compared.py`). R: near-twins become one function. S: a hard function is drawn anew. T: a switch or a comparison is asked another way, and the program tries every input. Two commits: first the program `docs/refactoring/compare/<file>.cpp`, then the step. The program finds no difference in any setting, notices at least 85 of 100 planted faults, and each one it misses has its line. Somebody who did not draw the step reads both functions in full (`--read-by-eye "..."`, always asked for). `AudioLogicScriptPlaces.cpp` stays out. A file without such a program stays a draft.
- **U:** Recipe AA also in `AudioLogicScriptOneShot.cpp`, `CameraTrainNodes.cpp` and `SpecialFXLights.cpp`; Recipe EE, the form with the vector holds the code (`vectorform.py`; no gain in its three files, since the header then has the long list of arguments); Recipe FF, one struct for a virtual function in all its classes, or for all functions of one table (`familystruct.py`).
- **V:** Recipe F also for a local table without `static const` that nobody writes; Recipe GG, a block that no path reaches goes (`deadblock.py`); the check for unset variables accepts an address through a cast into a call, `(char*)&header`. Empty cases of a switch stay.

- **W:** a repair of a mistake of this campaign in code that only a PS2 build compiles may go in although the code there differs from the step before it (`docs/refactoring/repairs.csv`, `leftout.py`). It needs the same machine code in the played game and a named second reader. It is for `AudioLogicVehicle.cpp` and `AudioLogicVehicleEngine.cpp` only; both repairs are made here.

**Still off:** two functions of one name in two classes, a call inside a macro, rows for a variable that is handed on by value, a moved block with `return` or `continue` with Recipes V and R, leaving explained missed faults out of the 85, Recipe X with three values. Make no steps that need them.

**`WaterLevelFind.cpp` IS WITH LANE WIN** (2027-01-02 10:33), until your computer is back (`backlog.csv`): I make its step to 10 with Recipe EE.

**NEW CHECK, STRICTER: A NAME BEHIND `->` HAS TO BE A MEMBER** (2027-01-02 07:45). `logic.py` takes `card->icon_one` and a bare `icon_one` for the same, also where `icon_one` is a global variable, and in code that no build here compiles nobody else notices. `step.py` refuses that now (`nomember.py`). In all of `src` there was no such mistake but the known `CHANNEL_PLAYER_VEHICLE_ENGINE`. Also, `trial.py` reads `return(0);` as `return 0;`. Take `tools/` from `campaign/win-01`.

**TOOLS: A FUNCTION WITH ITS HEADER OVER TWO LINES IS READ NOW** (2027-01-02 07:18). `cppscan.py` missed a function whose header runs over several lines with the `{` at the end of the last. In `src` it was only `FrontendScreenAdd`. Take `tools/` from `campaign/win-01`.

**THREE MORE OF YOUR FILES ARE WITH LANE WIN FOR NOW** (2027-01-02 05:44): `ParticleInitialise.cpp`, `WaterLevelVisibility.cpp` and `Pager.cpp` (with `Pager.h`). Steps that take all three to 10 go into round 124. Until you are back, lane win may take others of your files too, each named here first; `Shadows*` and `VuVector.cpp` stay yours. As for the three below: push your own work to `campaign/lap2-44` first, as it is, then merge the newest `campaign/win-NN`. Nothing of yours gets lost.

**NEW TOOLS, ONE CHECK IS STRICTER** (2027-01-02 05:15): with Recipe V or R, `step.py` refuses a new function that took a `return` or `continue` along which leaves the block, unless the code is identical. Do it in two steps: first Recipe E (`--trial return` where a `return` moves), then the struct with Recipe A. `ReplayInterpolation.cpp` and `AudioLogicFrontEnd.cpp` came to 10 that way. Take `tools/` from `campaign/win-01`.

**THREE OF YOUR FILES ARE WITH LANE WIN FOR NOW** (2027-01-02 02:12): `ParticleUpdate.cpp`, `WaterLevelRender.cpp` and `MBlur.cpp` (with the declarations in `WaterLevel.h` and `MBlur.h`). Steps that take all three to 10 go into round 122. Nothing of yours gets lost:

1. Push what you have to `campaign/lap2-44` first, as it is, also if it has steps in these files.
2. Then merge the newest `campaign/win-NN`. What has passed a round stays. If a good step of your own in one of these files clashes with it, keep your commit on that branch and draw the step again on top.
3. Your other files are as they were.

**STEP.PY ASKS ONE MORE QUESTION: `->NAME` WHERE `NAME` IS A MACRO UNDER AN `#if`** (2027-01-02 01:22, `macroname.py`, for all lanes). Such a name may be something else in another build: `CHANNEL_PLAYER_VEHICLE_ENGINE` is a member on the PC and a value of an enum on the PS2, so `self->CHANNEL_PLAYER_VEHICLE_ENGINE` in a new helper does not compile there (four steps, 51c404f64 and three more; the played game is not touched). Hand the value in instead. Copy the tools from `campaign/win-01`. The same push brings checks for wider rules that the owner has been asked about (`compared.py`, `vectorform.py`, `familystruct.py`, `deadblock.py` and three switches in old files). **They are all off; nothing new is allowed by them.**

**A NEW CHECK IS ON FOR ALL LANES: NO STATIC FUNCTION BELOW ITS FIRST CALL** (2027-01-01 23:30). `step.py` refuses a step after which a static function is used above the place where it stands, unless something declares it before (`belowcall.py`). It reads every half of every `#if`, so it finds this also in code that no build here compiles. That is how `3158224b2` slipped through in `mainPS2.cpp`; the repair is in round 120. Over the whole of `src` the check finds nothing else.

**THE OWNER'S RULE Q IS ON: A MOVED BLOCK WITH A `return` IN CODE THAT THE PLAYED BUILD LEAVES OUT** (2027-01-01 22:35, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Not to be confused with Recipe Q. The step needs both, `--trial return --trial left-out`. The form is the same as before: `static bool`, `return true;` where the block returned, `return false;` at the end, and the call reads `if(Helper(...)) return <constant>;`. `logic.py` has to find the step the same in every combination of the conditions, and nobody's reading replaces that. The whole diff is read by somebody who did not draw it, as for all such code.

**THE OWNER'S RULE O IS ON: RECIPE A WITH A STRUCT THAT IS THERE ALREADY** (2027-01-01 22:35, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Not to be confused with Recipe O. A function may take a struct that an earlier step has made, also where its fields are pointers and the old parameters were references, and where other files use the struct (`ownstruct.py`). The struct stays word for word, and src/ has one of that name. The calls make it in braces there and then. A struct that somebody else has made can't be handed on in such a step: then the check refuses it.

**THE OWNER'S RULE N IS ON: ONE NAME IN THE TWO HALVES OF AN `#if`** (2027-01-01 22:35, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Not to be confused with Recipe N. If a `static` function stands in one half of `#if ... #else ... #endif`, a step of Recipe E may add another one of the same name to the other half: the scope check counts it as new and no longer as a change of the first (`halves.py`). The first one stays word for word, there is no `#elif`, and nothing outside the two halves names it. After that two equal ones may become one in front of the `#if` with Recipe D, as since this morning: `guard.py` now lets their numbers go along, if both halves had them equally often. The meaning is compared as ever, once for every combination of the conditions. In the half that the played build leaves out the step needs `--trial left-out` and may need `--read-by-eye`.

**RULE I IS ON: STEPS IN `WinMain` WITHOUT IDENTICAL MACHINE CODE** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Small batches in `src/skel/win/win.cpp`. After each batch lane win starts the game in a window and in full screen, and the round plays all games. The variable `message` stays as it is: a path may leave it unset, so no step hands it to a function, returns it, or changes a line, a condition or a loop around a line that names it. Lane win adds the entry for it in `checked-variables.csv` after reading each version.

**RULE H IS ON: A `return` HIDDEN IN A MACRO** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). `logic.py` writes out the calls of macros whose text holds `return`, `goto`, `break` or `continue`, as the compiler does, and compares that. So a step may turn such calls into a table or a function. The macro has to be defined in the file itself, under no `#if`, and its definition stays as it is. It opens `FrontendStats.cpp` and `GenericGameStorageFix.cpp` for a try. Draw steps for `FrontendStats.cpp` only if a draft of the whole series shows more than 8.59: my first one fell to 7.13 halfway.

**RULE M IS ON: A FIELD MAY BE A `size_t`** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). In the structs of Recipes A, V and R.

**RULE G IS ON: RECIPE A MAY COPY A PLAIN NUMBER THAT CAME AS `const float &`** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Such a parameter may become a plain field of that type, if the function writes nothing and calls nothing, and no argument of the call calls anything.

**RULE F IS ON: CODE FOR THE ORIGINAL RENDERWARE LIBRARY ON WINDOWS MAY BE CHANGED** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). That is `RwPS2AlphaTest.cpp`, `RwMatFX.cpp`, `TexturePools.cpp` and other code under `#ifndef LIBRW`. Nothing here compiles it. So the same holds as for PS2 code: text checks clean, one function per commit, the whole diff read by somebody who did not draw it, `Not-proven:` and `--trial left-out`, counted by themselves.

**RULE L IS ON: A PRODUCT IN BRACKETS IS NO DECLARATION** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). `(CenterDist * RealGroundDist, ...)` is read as a product if the first name is a variable of a plain number type and no type of that name exists anywhere. Until now `fields.py` took it for a pointer.

**RULE K IS ON: RECIPES R AND V FOR A NEW FUNCTION INSIDE AN `#if`** (2027-01-01 16:42, the owner's decision of 1 January 2027 ("from now on"), for all lanes). If the new function stands inside an `#if` and the build without it is not identical, the round now asks the check of Recipe R or V, which follows every field in every setting, and whether nothing else has changed outside functions.

**RULE J IS ON: IN RECIPE R A FIELD MAY HAVE NO START VALUE** (2027-01-01 16:42, the owner's decision of 1 January 2027 ("from now on"), for all lanes). If the old variable had none, the field needs none, and the struct may be made as `Name x;`. `lateset.py` walks every path in every setting: each has to set the field before it is read, also through the new functions. Recipe V is not included. If the old variable had a start value in one setting only, the new one keeps it there: `x.field = 0.0f;` under the same `#ifdef`, right behind the declaration.

**STEPS IN CODE THAT ONLY A PS2 BUILD COMPILES ARE ALLOWED NOW** (the owner, 1 January 2027; for all four lanes, from now on). That is code under `GTA_PS2`, `PS2`, `PS2_MENU`, `VU_COLLISION`, `USE_CUSTOM_ALLOCATOR`, `ANIM_COMPRESSION` and the like, in the memory card files and everywhere else. All older lines here that say it waits for the owner no longer hold. For each such step:

- The text checks are clean: `everybranch.py` finds the step the same in every branch. No check is relaxed for it.
- Somebody who did not draw it reads the whole diff: another lane or a second reader, and lane win again before the round.
- One function per commit, with `Not-proven:` and `--trial left-out` (the line `Trial: left-out`). They are counted by themselves in the results and in the pull request.
- Where it can be compiled, compile it: with `PS2_MENU` on for the memory card files and the menu. The text checks do not see a name that does not exist, and no game plays this code.

Still closed: Nintendo Switch code (`__SWITCH__`, `realpath.cpp`), code for the original RenderWare library on Windows, and the wider rules that wait for the owner.

**RULE E IS ON FOR ALL LANES: An `#ifdef` may go with the copy that was all it held** (2027-01-01 07:31; 10 planted mistakes refused; 1,244 tool tests). When two copies of a helper become one (Recipe D) and an `#ifdef` held nothing but the copy, the `#ifdef` may go, too. The copy has to be equal word for word to the one that stays (`everybranch.py`). Please copy `tools/` from `campaign/win-01`.

**RULE D IS ON FOR ALL LANES: A `goto` may go when `logic.py` finds the same logic** (2027-01-01 07:31; 12 planted mistakes refused; 1,244 tool tests). `step.py` takes the step when `logic.py` finds the same logic with every way to choose the `#if` lines. Read where the jump went and write it in a `Read-by-eye:` line. Please copy `tools/` from `campaign/win-01`.

**RULE C IS ON FOR ALL LANES: Recipe CC, Hand the Question In** (2027-01-01 07:30; 29 planted mistakes refused; 1,244 tool tests). Two functions that differ only in which function they call may share one body, which gets that function as its last argument. Each old function stays and only hands on its parameters and the function. `handed.py` reads the shared body once for each of them and has to find the old words again. Please copy `tools/` from `campaign/win-01`.

**RULE B IS ON FOR ALL LANES: Recipe AA in three more files** (2027-01-01 07:30; 165 planted mistakes refused; 1,244 tool tests). `PlayerProcessStates.cpp`, `PedSetEntityObjective.cpp` and `CameraCutscene.cpp` may ask for the group first. Not `CameraTrainNodes.cpp`. Write what stays as `if(IsOneOf(...)) { ... } else switch(...) { ... }`. Please copy `tools/` from `campaign/win-01`.

**RULE A IS ON FOR ALL LANES: Recipe A may keep a reference as a pointer** (2027-01-01 07:30; 38 planted mistakes refused; 1,244 tool tests). The struct may hold the address of what the function got as a reference, also of one that it writes: `const CVector *pos;`, filled in with `&at` in the braces of the call, read as `*spot.pos` or `spot.pos->x`. `const` stays, no temporary has its address taken, and the pointer ends with the call. `argmap.py` (with `pointed.py`) refuses swapped, dropped and doubled values, and another order of the writes. In the arguments of a macro write `(*spot.pos)`. Please copy `tools/` from `campaign/win-01`.

**TWO REPAIRS OF `logic.py`, ON FOR ALL LANES** (2027-01-01 04:35; 48 planted faults, all found; 1,244 tool tests). It reads `*(&place)` as the place itself, and a struct written at the call, `F({ a, b })`, field by field also if an untouched header defines it. No rule is wider: steps that were right and were refused now pass. Please copy `tools/` from `campaign/win-01`.

**THREE REPAIRS OF CHECKS ARE ON `campaign/win-01`, ROUND 107 PASSED** (2027-01-01 03:05). No rule is wider. Please copy `tools/` from `campaign/win-01`. Go on from `campaign/win-107`, once `campaign/lap2-44` is pushed.

**202 TEST GAMES, A FRESH MAP, AND A REPAIRED CHECK** (2027-01-01 02:10). `--trial return` takes a static helper that names the class of a static member, `CClass::x`. After taking the tools, take every `src/extras/` file with `arness` in its name from `campaign/win-01`, too.

**TWO REPAIRS FOR EVERY LANE** (2026-12-31 23:42, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge.

- Recipe Z: a case that stays in the smaller `switch` may run on into the next one, if that one stays too and stands right behind it, word for word as before. Running on into a case that became a row stays refused. 14 planted faults, all refused.
- The checks of the row tables stopped with an error of the compiler in a file with a `#define` in front of its headers (`PadCheats.cpp`). They don't any more.

# Results of the checks of lane lap2

**FIVE EXTENSIONS ARE ON, FOR EVERY LANE** (2026-12-31 23:07, in the commit that brings this line). By the owner's decision of 31 December 2026, from now on. Take `tools/` from `campaign/win-01`. All are not proven by the compiled code, so each step plays all games.

- **Recipe Z**, *Look the Row Up*: `AudioLogicFrontEnd.cpp` (lane mac), `PopulationInCar.cpp` (lane lap1).
- **Recipe AA**, *Ask for the Group First*: only in `CarCtrlChooseModel.cpp`, `ControllerTextKeyboard.cpp` and `src/skel/events.cpp` (lane mac).
- **Recipe BB**, *Row Table for the Start of a Text*: `PadCheats.cpp` (lane mac).
- **Recipe L**, a `goto` into the end of another case: `AudioLogicScriptObject.cpp` (lane mac).
- **Recipe X**, a static variable goes along with its cases: WM_SIZE in `winMessages.cpp` (lane lap1).
- **Tested:** 163 planted faults, all refused.

**TWO REPAIRS FOR EVERY LANE** (2026-12-31 21:59, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge. No rule is wider; all 1,199 tool tests pass, and 30 planted faults are refused.

- A new struct of Recipe V or R may stand alone in an `#ifdef` of its own, the same one that everything using it is under.
- A local with a constant start value may go into the helper with its block also when the helper takes a new struct.

**A REPAIR FOR EVERY LANE** (2026-12-31 21:06, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge. No rule is wider; all 1,193 tool tests pass, and 17 planted faults are refused. A macro line such as `} while(0)` in the first column no longer ends the function around it, and `logic.py` refuses a changed text of a macro with parameters by itself now.

**NO STEPS IN CODE THAT ONLY A PS2 BUILD COMPILES** (`#if defined(PS2)`, `GTA_PS2`), until the owner has answered. Nothing we have compiles it.

**A REPAIR FOR EVERY LANE** (2026-12-31 20:06, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge. No rule is wider; all 1,185 tool tests pass, and 13 planted faults are refused. A start value may move into a helper also when the variable stands in a list of names: `bool b3D, result, debug, decided = false;`.

**ONE MORE REPAIR FOR EVERY LANE** (2026-12-31 19:12, in the commit that brings this line). A helper for the `#elif Y` half may also stand behind a longer first line: for `#if A` / `#elif Y` it stands in `#if !(A) && Y`, with A and Y word for word and the brackets around all of A. A wrong order, a missing `!`, lost or wrong brackets, `||` for `&&` and an earlier `#elif` left out are refused (planted faults in `test_secondhalf.py`).

**FIVE REPAIRS FOR EVERY LANE** (2026-12-31 18:38, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge. No rule is wider; all 1170 tool tests pass.

- **A helper for an `#elif` half.** For `#ifdef X` / `#elif Y` the new function stands in `#if !defined X && Y`, with X and Y word for word. If Y has an `||`, it stays refused, unless Y has brackets around all of it. Only the first `#elif` behind an `#ifdef X` or `#if defined X` counts.
- **Recipe A, two classes with a function of one name:** `car->InflictDamage(a, b, c)` no longer counts as a call of `CPed::InflictDamage` with five arguments.
- **A return type on a line of its own** is read as part of the function, also if the `{` stands behind the head.
- **Recipe D, two equal static helpers in the two halves of an `#if`:** one of them may go, and the one that stays may move up in front of the `#if`. They have to be the same but for the names of the parameters, and hold no static variable. The step needs `--trial left-out`.

**THREE REPAIRS FOR EVERY LANE** (2026-12-31 17:29, in the commit that brings this line). Take `tools/` and `docs/refactoring/checked-variables.csv` from `campaign/win-01` as files, never as a merge. No rule is wider; all 1,149 tool tests pass.

- **The end of a function may be written as `}}` on one line.** The scanner read such a function and the next one as one, so refusals named the wrong function. Better still: write the last `}` on a line of its own.
- **`#define` lines may move from a function to right in front of it, if the compiled code stays identical.** Without identical code such a step stays refused.
- **`step.py` asks for `--trial left-out`** when a new function stands in `#if 0`. Until now only the round refused such a step.

**PARAMETERS WITHOUT A NAME NO LONGER STOP RECIPE A, A REPAIR FOR EVERY LANE** (2026-12-31 16:49, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge.

- `argmap.py` could not follow a call to a function that leaves a parameter unnamed. It now goes by the place of the parameter.
- No rule is wider: 15 planted cases, swapped arguments among them, are judged right, and all 1,127 tool tests pass.

**AN OLDER STRUCT NEXT TO A NEW ONE NO LONGER STOPS RECIPES V AND R, A REPAIR FOR EVERY LANE** (15:40, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- `taken.py` refused a step when the changed function also named an older struct that some function returns, such as `SpawnArea` in `CarCtrlSpawn.cpp`. The step doesn't rest on that struct, so it stays whole on both sides now.
- No rule is wider: a new struct is asked as before, and so is an older one that the step changes. 16 planted cases are refused, and all 1,122 tool tests pass.

**A FIELD WHOSE NAME IS ALSO A PARAMETER HAS A KNOWN TYPE NOW, A REPAIR FOR EVERY LANE** (15:07, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- `struct CColLine` has a field `p0`, and its constructor and `Set` have parameters called `p0`. `classes.py` found the name more than once and gave no answer, so Recipe V refused `line.p0.x` and `box.min.x` as values. It leaves parameters out now.
- No rule is wider: a second field, a function pointer, an array, a bit field or a macro of that name still gives no answer. 15 planted cases of this kind are refused, and all 1,117 tool tests pass.
- Asked for every class in `src/` with such a name: no old answer changed, 30 fields have one now. Among them are those of `CColLine`, `CColBox`, `CColSphere`, `CColTriangle` and `CColPoint`.

**ONE STRICTER CHECK AND THREE REPAIRS, FOR EVERY LANE** (2026-12-31 13:46, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- **A new `static` function stands under the same `#if` as all its calls** (`sameif.py`, asked by `step.py`). `84b0650ab` took three statements out of the `#else` of `#ifdef PS2_MENU`, left the new function under no condition, and the file no longer compiled with that switch. For the `#else` half write `#ifndef X` around the function. A function that is called in both halves, or outside as well, stays as it is.
- **An array that is a member of a class** may be given to a helper by its name, as `m_szCDRomRootPath` in `sampman_miles.cpp`: the name is an address and can't change (`early.py`). A pointer of that name anywhere in `src/`, or an element of the array, is refused as before.
- **A macro such as `#define LOSARGS a, b, c`** that a Recipe A step writes out at its last use stays in the file, with its `#undef`, word for word (`argmap.py`). `guard.py` still lets no `#define` go.
- **A `switch` with one value that does something** (`logic.py`) is the same as `if(x == value)`, with its `default` as the `else`. The value is one name or a number below 128. Two values, a case that falls into the default, or a `break` that would now leave a loop are refused as before.
- **Tested:** all 1,116 tool tests; 38 planted faults, all refused.

**WELCOME BACK, READ THIS FIRST** (2026-12-31 12:47). It replaces what the notes below say about the loan and about the branch to merge.

1. Push what you have as `campaign/lap2-44` before anything else. Nobody deletes or resets anything of it.
2. Then merge `origin/campaign/win-89` into it. It has passed all 199 games and contains the newest `master` (`2621c12c3`, with pull requests 53 and 54). Take `tools/refactoring` and the lists in `docs/refactoring` from `campaign/win-01` as files; never merge that branch.
3. Your files now: `Pager.cpp`, `MBlur`, `Shadows*`, `WaterLevel*`, `WaterCannon`, `VuVector` and all `Particle*` files but `ParticleMgr`, together with every call of a `CShadows` function, wherever it stands. The others have left these calls as they were.
4. The files on loan stay with lanes lap1 and mac for now, as both have steps under way there. `backlog.csv` names the owner of each file, and `step.py` asks it.
5. New since you were away: Recipes Q and K, longer series, and four relaxed rules with `--trial` for every lane. The playbook has them under *What the checks take since 30 December*. Drafts that lane win keeps for you: `ParticleInitialise.cpp` with Recipe F (`campaign/mac-try-314`) and `Pager.cpp`.

**REPAIRS OF THE CHECKS, FOR EVERY LANE** (2026-12-31 12:47, in the commit that brings this line). Take `tools/` from `campaign/win-01`. No new rule.

- **Recipe E:** an `#if` may be cut in two between caller and helper, as Recipes V and R may already, if the old text has the same condition and `logic.py` finds both texts the same in every branch.
- **Recipe A:** a macro that only stands for a list of arguments, as `LOSARGS`, is written out. A struct that a function got as `const S &` may be handed on as a whole, where the old text gave its fields one by one. A default value may go if every call wrote that value anyway.
- **Recipes V and R:** the struct may have an `RwRGBA` field.
- **`logic.py`:** `case 3: break;` in a switch without a default equals no case.
- **Stricter:** the `#else` of a condition that is not in `played-ifs.csv` counts as left out, as its `#if` does. No file in `src/` has one now.
- **Left-out code is compiled already:** `step.py` turns each switch in the changed file over and compiles it on Windows (its line `switches`). A draft that has not been through `step.py` has not been compiled that way. What no Windows build reaches: `GTA_PS2` and `PS2`, `glfw.cpp`, and code under `#if 0`.
- **Tested:** all 1,105 tool tests; 62 planted faults, all refused.

**THREE REPAIRS AND ONE STRICTER CHECK, FOR EVERY LANE** (2026-12-31 09:02, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- **Recipes V and R:** only structs that the step brings have to meet the recipe. An older one that the function also names, as `ExplosionParties` in `AddExplosion`, no longer counts.
- **Recipe E and others:** a field of a `const S &` parameter, as `page.i` in `DrawRow`, no longer counts as changeable if every call of the function writes the struct there and then, `{ i, n }`. S may have only numbers and pointers, and nobody in `src/` may take the address of one, point to one or cast to one.
- **Recipes V and R:** an `#if` may be cut in two, one part in the caller and one in the helper, as in `FindKindsAtCorners`, if the old text has the same condition.
- **Stricter:** a step in `src/skel/glfw` that puts a function under an `#if` needs `--trial left-out`. No build on Windows compiles that file, so the round would refuse the step otherwise.
- **Tested:** all 1,093 tool tests; 39 planted faults, all refused.

**ONE REPAIR, FOR EVERY LANE** (2026-12-31 07:33, in the commit that brings this line). Take `tools/` from `campaign/win-01`. `members.py` now counts the values of an enum that stands in a private or protected part of a class as private members, so a helper that only uses such values, as the `case` labels in `LoadParticleLine` (`ParticleMgr.cpp`), may be a member function (Recipe E, point 2). Before, it was told to be a static function, which can't see those names. An enum in a public part or outside the class changes nothing. All 1,086 tool tests pass.

**FIVE REPAIRS, FOR EVERY LANE** (2026-12-31 06:43, in the commit that brings this line). Take `tools/` from `campaign/win-01`. No rule changes, and what a step may do stays the same.

- **Recipes V and R: a value that is only an index** (`logic.py`), as `i` in `aScreens[n].m_aEntries[i]` where the entry is taken by reference, may go into the struct. Not if the class has an `operator[]` that takes its index by reference.
- **Recipes V and R: a start value that nobody reads on the way** (`logic.py`), such as `bool isOptionDisabled = false;`, may move into the new function with its variable. Between its old and its new place nothing may read it, take its address or a reference to it. If something may keep the address of the variable, nothing may run between the end of its new scope and the end of its old one. A `static` variable, one declared outside the loop, a start value that is a call, and a way in by `goto` or `case` stay strict. For `CMenuManager::Draw` in `Frontend.cpp` (6.40): **`DrawRow` as lane lap1 drew it passes, without `--trial left-out`**; that flag is only for steps that change something the played build leaves out.
- **Recipe A: a call on an element of an array** (`argmap.py`), such as `aTowerClocks[0].Init(...)`, with a number or a plain name between the brackets. Every declaration of that array in `src/` has to name the same class.
- **Recipe A: two classes in one header with a function of the same name and the same types** (`argmap.py`). The declaration in the other class has to stay as it is, word for word. With the repair before it, the look of a sign in one struct passes for `FluffScrollBar.cpp`, `FluffClocks.cpp` and `FluffDigitalClockInit.cpp`, all three to 10, in the form that the driver takes already. **For lane mac: these three steps are yours.**
- **A variable that may be read before it is set, and that a person has read** (`checked-variables.csv`; `unset.py`). The row for the old function now also covers the new one if `logic.py` finds that both do the same, so names such as `places.putNearVeh` in the conditions no longer need a row of their own. A row for the old version is still needed. `KeepNearestPlace` in `PedAfterExit.cpp` (lane lap1) passes with the row that is there, as Recipe R.
- `uline` in `FrontendTriggers.h`, `PrintStatLine`, is in `checked-variables.csv`: it is cleared before it is used.
- **Tested:** all 1,085 tool tests; 31 planted faults refused (10 in `DrawRow`, 7 in `KeepNearestPlace`, 14 in the signs and clocks) and one swap that changes nothing accepted; 1,107 earlier steps asked again, 237 refused before and the same 237 now. The older tests found a gap in the first version (a variable whose address is kept), which was closed before this push.

**PART OF YOUR FILES IS ON LOAN WHILE YOU ARE AWAY** (2026-12-31 04:28). Lane lap1 has `src/core/World*`, `src/audio/sampman_miles*`, `Sprite*`, `Clouds`, `SpecialFX*`, `ParticleMgr`, `Coronas`, `CoronaRender`, `EntityLights`, `PointLights`, `Skidmarks`, `Rubbish` and `Timecycle`; lane mac has `src/text` without `Pager`, `Pickup*`, `Hud*`, `Credits*`, `Glass*`, `Fluff*`, `Renderer*`, `Weather`, `Draw`, `Lines` and `Antennas`. **When you are back: push what you have before anything else**, then take `backlog.csv` from `campaign/win-01`.

Rules of the loan: take `backlog.csv` from `campaign/win-01` first. These stay with lane lap2 and closed, as unpushed work there touches them: `Pager`, `MBlur`, `Shadows*`, `WaterLevel*`, `WaterCannon`, `Particle*` except `ParticleMgr`, `VuVector`. A step may not change a call in one of them. When lane lap2 is back, it pushes first, and nobody deletes anything of it.

**THREE MORE FORMS OF CODE, FOR EVERY LANE** (2026-12-31 05:46, in the commit that brings this line). Take `tools/` from `campaign/win-01`. Repairs; what a step may do stays the same.

- **Recipes R and V behind an `#else`** (`taken.py`): `CornerOfWay way = { ... };` may stand right behind an `#if`, `#else` or `#endif` line, if a statement has ended in each branch in front of it. For `PedWalkAround.cpp`, `SetDirectionToWalkAroundObject`.
- **Recipe A with values of one type beside each other** (`argmap.py`) needs no reading by eye any more, if the function reads each of them. For `PedAI.cpp`, `SelectClosestNodeForSeek`.
- **Call order with a macro of the same name in another file** (`callorder.py`): in a `.cpp` file only the macros count that this file or a header it includes defines. If the name is used above its `#define` or after an `#undef`, or an `#include` names no file, all macros of that name count, as before; in a header they always do. For `FrontendController.cpp`, `PrintController`, whose `X` was taken for the `X` of the debug menu.
- `veh` in `PedAfterExit.cpp`, `PositionPedOutOfCollision`, is in `checked-variables.csv`: it is always set where it is read.
- Five checks for recipes that are only drafts (Y, Z, AA, BB, and a static variable in Recipe X) came along. **They are off, for every lane.**

**THE CHECKS READ ELEVEN MORE FORMS OF CODE, AND ONE OF THEM IS SIX TIMES FASTER, FOR EVERY LANE** (2026-12-31 05:00, in the commit that brings this line). Take `tools/` from `campaign/win-01`. These are repairs: no rule changes, and what a step may do stays the same.

- **Recipe V: quoted texts among the values between the braces** (`taken.py`), for fields of type `const char *`. The function may not compare or cast them. For `FrontendController.cpp` (7.68), the button texts of `PrintController`.
- **Split: files that no build compiles together** (`splits.py`). A name that stands in `src/skel/win` too no longer stops a split in `src/skel/glfw`, if each of these files stands as a whole in its own `#if`. For `glfw.cpp`.
- **Split: a `static` function that stands in both halves of one `#if`** (`splits.py`) may be declared with one line in the header, under the conditions around that `#if`. For `initkeymap` in `glfw.cpp`.
- **A helper for the `#else` half of an `#if`** (`cppscan.py`, `wrapped.py`): write `#if !(X)` around it, with the whole condition X in the brackets, as it stands in the `#if`. Not for `#elif`. For `PadMouseUpdate.cpp` and `ControllerConfig.cpp`.
- **A call whose last arguments and `);` stand in both halves of an `#if`** (`copies.py`, `taken.py`) no longer hides what follows it, and a helper may be called in the head of an `if` within a loop. For `CollisionModels.cpp` (5.97).
- **Variables of a class whose constructor sets every field** (`setitself.py`), `std::string` among them, do not count as unset. For `ini.h` (6.63). A plain struct, `CVector` and `CVector2D` stay as they are.
- **Recipe A for a function with a default value in its own head** (`argmap.py`), such as `int runCount = 3`, if only its file names it. For `SelectClosestNodeForSeek` in `PedAI.cpp` (9.53).
- **A line `struct X;` in a header whose class stands in one half of an `#if`** (`members.py`), such as `CMenuManager` in the `#else` of `#ifdef PS2_MENU`: the line has to stand above the class, under the same `#if`s. For `Frontend.h`.
- **Recipe L: a switch inside a branch of an `if`** (`rowtable.py`), in one or in both branches, with more code behind it. The code behind the `if` runs for every row that is found, so write it down in the loop, in front of the `return;`, where the old `default` left the function. `CPad::GetPad(0)->Mode` may be asked again for each row. For the four tables of `PrintController` in `FrontendController.cpp`.
- **A variable that is set in the line before a call** (`unset.py`) does not count as unset there. For `KeepNearestPlace` in `PedAfterExit.cpp` (9.09).
- **Recipe D: one copy inside an `#ifdef`, the other outside it** (`guard.py`): the numbers of the removed copy may remain under a part of its `#if`s, never the other way round. For `AddFrameTime` in `Timer.cpp` (9.53).
- **New: no `switch` with only its `default` left.** `step.py` refuses a step of Recipe L or W that leaves one; write the statement down without the `switch`. The compiler warned of the one in `ControllerTextKeyboard.cpp`.
- **Faster:** the question about structs in a function with many `#if`s took 9.5 minutes for `CMenuManager::Draw` and takes 1.5 minutes now, with the same answer.
- **Tested:** more than 250 planted faults, all refused, and all 1040 tests of the tools.

**THE CHECKS READ FOUR MORE FORMS OF CODE, FOR EVERY LANE** (2026-12-31 03:50, in the commit that brings this line). Take `tools/` from `campaign/win-01`. These are repairs: no rule changes, and what a step may do stays the same.

- **Recipe V: a new struct with an `#if` inside** (`structif.py`), such as a field under `#ifdef CUSTOM_FRONTEND_OPTIONS`. The same `#if` has to stand around the whole field, around its value between the braces, and around each use. No `#else` there, and no `#if` in another. `everyswitch.py` compiles every combination of the switches. For `Frontend.cpp`.
- **A line `struct X;` in a header, under a switch that no build here has on** (`taken.py`), such as `PS2_MENU`. For `Frontend.h`.
- **Recipes V and R: a vector without values, `CVector()`** (`taken.py`), counts as a variable that nothing has set yet. For `PedAfterExit.cpp`.
- **A new method that needs an `#if` the played build has on** (`wrapped.py`), if its declaration stands under the same one.
- **Tested:** 89 planted faults, all refused, and all 1,007 tests of the tools.

**s123 GOES WRONG BY ITSELF NOW AND THEN, IN THE ORIGINAL TOO:** the game writes to an animation that it has deleted (`CPed::SetExitCar`, see `suspected-bugs.md`). No step causes it, and nobody has to look for it.

**THE CHECKS READ SIX MORE FORMS OF CODE, FOR EVERY LANE** (2026-12-31 01:47, in the commit that brings this line). Take `tools/` from `campaign/win-01`. These are repairs: no rule changes, and what a step may do stays the same.

- **Two functions of one name** in a file (`commandtable.py`, `rowtable.py`, `constants.py`), told apart as `F` and `F #2`. For `PedSetObjective.cpp`.
- **Functions written inside a class or a namespace** (`cppscan.py`), such as `CGeneral::GetATanOfXY` in `General.h`, `ini.h` and `Ped.h`. Functions that a macro writes, as in `debugmenu.cpp`, are still not seen: no check could say what the macro makes of them.
- **A default value that stands in the definition** itself, `int runCount = 3` (`reach.py`). For `PedAI.cpp`.
- **A loop over a table** where the row is only read (`early.py`). For `FrontendBackground.cpp` and `fake.cpp`.
- **A vector that a function gets as a copy and now as a reference** (`heldcopy.py`, `callerslocal.py`): allowed when every caller hands on a variable of its own that nothing else can write to. For `PedThreats.cpp`.
- **An `#if defined RW_D3D9 || ...` around a whole file** (`settings.py`): it holds in every build made here, so its other way is not asked. With an `#else` it is. For `winGameStates.cpp`, `winMessages.cpp`, `winVideo.cpp`.
- **A split of another lane that is not in this copy yet** no longer stops `ready.py`.
- **Tested:** 109 planted faults, all refused, and the tools' own tests.

**ROUND 83 PASSED, WITH YOUR 2 STEPS UP TO 83a158d3f** (2026-12-31 01:28), 199 of 199. All of them stay. Go on from `campaign/win-83`; push the next batch as soon as it is ready.

**Your logs are whole again:** `identical-log/lap2.csv`, `series-log/lap2.csv` and `splits.csv` on `campaign/win-01` were old, short versions, and a merge of lane win had copied them over the long ones. If your branch has a short one, take these from `campaign/win-83`.

**ROUND 129 PASSED** (2027-01-02 17:02), 202 of 202. No step of yours is in it. Go on from `campaign/win-129`; push the next batch as soon as it is ready.

**ROUND 128 PASSED** (2027-01-02 16:15), 202 of 202. No step of yours is in it. Go on from `campaign/win-128`; push the next batch as soon as it is ready.

**ROUND 127 PASSED** (2027-01-02 15:06), 202 of 202. No step of yours is in it. Go on from `campaign/win-127`; push the next batch as soon as it is ready.

**ROUND 126 PASSED** (2027-01-02 12:00), 202 of 202. No step of yours is in it. Go on from `campaign/win-126`; push the next batch as soon as it is ready.

**ROUND 125 PASSED** (2027-01-02 07:07), 202 of 202. No step of yours is in it. Go on from `campaign/win-125`; push the next batch as soon as it is ready.

**ROUND 124 PASSED** (2027-01-02 06:22), 202 of 202. Three of your files came to 10: `ParticleInitialise`, `WaterLevelVisibility` and `Pager`. Go on from `campaign/win-124`; push the next batch as soon as it is ready.

**ROUND 123 PASSED** (2027-01-02 05:15), 202 of 202. No step of yours is in it. Go on from `campaign/win-123`; push the next batch as soon as it is ready.

**ROUND 122 PASSED WITH THREE OF YOUR FILES** (2027-01-02 04:40), 202 of 202. `ParticleUpdate.cpp`, `WaterLevelRender.cpp` and `MBlur.cpp` are at 10; lane win has them now. Go on from `campaign/win-122`; push the next batch as soon as it is ready.

**ROUND 121 PASSED** (2027-01-02 01:45), 202 of 202. No step of yours is in it. Go on from `campaign/win-121`; push the next batch as soon as it is ready.

**ROUND 120 PASSED** (2027-01-02 00:34), 202 of 202. No step of yours is in it. Go on from `campaign/win-120`; push the next batch as soon as it is ready.

**ROUND 119 PASSED** (2027-01-01 22:59), 202 of 202. No step of yours is in it. Go on from `campaign/win-119`; push the next batch as soon as it is ready.

**ROUND 118 PASSED** (2027-01-01 20:05), 202 of 202. No step of yours is in it. Go on from `campaign/win-118`; push the next batch as soon as it is ready.

**ROUND 117 PASSED** (2027-01-01 17:31), 202 of 202. No step of yours is in it. Go on from `campaign/win-117`; push the next batch as soon as it is ready.

**ROUND 116 PASSED** (2027-01-01 15:49), 202 of 202. No step of yours is in it. Go on from `campaign/win-116`; push the next batch as soon as it is ready.

**ROUND 115 PASSED** (2027-01-01 13:05), 202 of 202. No step of yours is in it. Go on from `campaign/win-115`; push the next batch as soon as it is ready.

**ROUND 114 PASSED** (2027-01-01 09:11), 202 of 202. No step of yours is in it. Go on from `campaign/win-114`; push the next batch as soon as it is ready.

**ROUND 113 PASSED** (2027-01-01 08:43), 202 of 202. No step of yours is in it. Go on from `campaign/win-113`; push the next batch as soon as it is ready.

**ROUND 112 PASSED** (2027-01-01 08:06), 202 of 202. No step of yours is in it. Go on from `campaign/win-112`; push the next batch as soon as it is ready.

**ROUND 111 PASSED** (2027-01-01 07:18), 202 of 202. No step of yours is in it. Go on from `campaign/win-111`; push the next batch as soon as it is ready.

**ROUND 110 PASSED** (2027-01-01 05:23), 202 of 202. No step of yours is in it. Go on from `campaign/win-110`; push the next batch as soon as it is ready.

**ROUND 109 PASSED** (2027-01-01 04:51), 202 of 202. No step of yours is in it. Go on from `campaign/win-109`; push the next batch as soon as it is ready.

**ROUND 108 PASSED** (2027-01-01 04:06), 202 of 202. No step of yours is in it. Go on from `campaign/win-108`; push the next batch as soon as it is ready.

**ROUND 107 PASSED** (2027-01-01 02:56), 202 of 202. No step of yours is in it. Go on from `campaign/win-107`; push the next batch as soon as it is ready.

**ROUND 106 PASSED** (2027-01-01 01:09), 199 of 199. No step of yours is in it. Go on from `campaign/win-106`; push the next batch as soon as it is ready.

**ROUND 105 PASSED** (2027-01-01 00:43), 199 of 199. No step of yours is in it. Go on from `campaign/win-105`; push the next batch as soon as it is ready.

**ROUND 104 PASSED** (2027-01-01 00:06), 199 of 199. No step of yours is in it. Go on from `campaign/win-104`; push the next batch as soon as it is ready.

**ROUND 103 PASSED** (2026-12-31 23:37), 199 of 199. No step of yours is in it. Go on from `campaign/win-103`; push the next batch as soon as it is ready.

**ROUND 102 PASSED** (2026-12-31 23:01), 199 of 199. No step of yours is in it. Go on from `campaign/win-102`; push the next batch as soon as it is ready.

**ROUND 101 PASSED** (2026-12-31 21:57), 199 of 199. No step of yours is in it. Go on from `campaign/win-101`; push the next batch as soon as it is ready.

**ROUND 100 PASSED** (2026-12-31 21:26), 199 of 199. No step of yours is in it. Go on from `campaign/win-100`; push the next batch as soon as it is ready.

**ROUND 99 PASSED** (2026-12-31 20:44), 199 of 199. No step of yours is in it. Go on from `campaign/win-99`; push the next batch as soon as it is ready.

**ROUND 98 PASSED** (2026-12-31 19:58), 199 of 199. No step of yours is in it. Four steps of lane win change the arguments of `CPed::InflictDamage`, `CPed::SetInvestigateEvent`, `CPathFind::FindNodeClosestToCoors` and `KeepClosestNode`: merge `campaign/win-98` before your next step in a file that calls one of them. No such call stands in a file that is closed for the others while you are away. Go on from `campaign/win-98`; push the next batch as soon as it is ready.

**ROUND 97 PASSED** (2026-12-31 18:37), 199 of 199. No step of yours is in it. Go on from `campaign/win-97`; push the next batch as soon as it is ready.

**ROUND 96 PASSED** (2026-12-31 17:26), 199 of 199. No step of yours is in it. Go on from `campaign/win-96`; push the next batch as soon as it is ready.

**ROUND 95 PASSED** (2026-12-31 16:39), 199 of 199. No step of yours is in it. Go on from `campaign/win-95`; push the next batch as soon as it is ready.

**ROUND 94 PASSED** (2026-12-31 16:07), 199 of 199. No step of yours is in it. Go on from `campaign/win-94`; push the next batch as soon as it is ready.

**ROUND 93 PASSED** (2026-12-31 15:30), 199 of 199. No step of yours is in it. Go on from `campaign/win-93`; push the next batch as soon as it is ready.

**ROUND 92 PASSED** (2026-12-31 15:02), 199 of 199. No step of yours is in it. Go on from `campaign/win-92`; push the next batch as soon as it is ready.

**ROUND 91 PASSED** (2026-12-31 14:14), 199 of 199. No step of yours is in it. Go on from `campaign/win-91`; push the next batch as soon as it is ready.

**ROUND 90 PASSED** (2026-12-31 13:40), 199 of 199. No step of yours is in it. Go on from `campaign/win-90`; push the next batch as soon as it is ready.

**ROUND 89 PASSED** (2026-12-31 10:18), 199 of 199. No step of yours is in it. Go on from `campaign/win-89`; push the next batch as soon as it is ready.

**ROUND 88 PASSED** (2026-12-31 08:38), 199 of 199. No step of yours is in it. Go on from `campaign/win-88`; push the next batch as soon as it is ready.

**ROUND 87 PASSED** (2026-12-31 07:27), 199 of 199. No step of yours is in it. Go on from `campaign/win-87`; push the next batch as soon as it is ready.

**ROUND 86 PASSED** (2026-12-31 05:32), 199 of 199. No step of yours is in it. Go on from `campaign/win-86`; push the next batch as soon as it is ready.

**ROUND 85 PASSED, ** (2026-12-31 04:35), 199 of 199. No step of yours is in it. All steps stay. Go on from `campaign/win-85`; push the next batch as soon as it is ready.

**FIVE WIDER RULES ARE ON, FOR EVERY LANE** (2026-12-31 00:52, in the commit that brings this line; the owner's decision of 30 December). Take `tools/` from `campaign/win-01`. The text is in `PLAYBOOK.md`.

- **Recipe Q, *Pick by Number*** (`picknum.py`).
- **Recipe K, *Keep the Order*** (`fixedorder.py`): the random numbers of one statement get a variable each, in the order in which the played game draws them. It needs a Windows computer.
- **Recipe V with a member function:** the struct stands in the `.cpp` file, the header gets `struct Name;` in front of the class and the one declaration (`members.py`).
- **Recipes E and D may give back three values** (`outputs.py`), the returned one included. A variable that some path leaves unset may still not be handed on or returned, unless the old code read it there.
- **Recipe A with an `#if` between the arguments of a call** (`argmap.py`): compared once for each way to choose those lines.
- **Repaired as well:** a loop that both ways of an `#if` open, with a line in front (`taken.py`); a `static` function in a table beside a member function of the same last name (`argmap.py`); a case with braces that only calls functions (`rowtable.py`); a constant of the class as a case label, `CMenuManager::LANGUAGE_FRENCH` (`splitswitch.py`); a helper under an `#if` with `--trial left-out`, also where no build here compiles that setting (`step.py`, `replayed.py`); a helper right behind a `case` label (`samewords.py`); the value of a variable, `= TRUE`, that was taken for a declaration, and a variable between the `#include` lines in a split (`splits.py`, `everybranch.py`); up to 256 ways to choose the `#if` lines with `--trial left-out` (`everybranch.py`).
- **Recipe X, wider in two ways** (`splitswitch.py`): the cases may go into a new member function of the class, declared by one line in the header, and the value of the `switch` may be a call that only reads, such as `car->GetModelIndex()`.

**FILES LENT TO LANE MAC** (2026-12-30 22:40): `src/entities`, `src/animation`, `src/math` (without `VuVector.cpp`), `Garages*`, `Record*`, `Replay*`, `FileLoader*`, `Streaming*`, `ZoneCull*`. Please start nothing new there. You still change your single calls in `Entity.cpp` (shadows and lights); lane mac leaves that file and `TransformPoints` alone. You keep `src/renderer`, `src/text`, `Pickup*`, `World*` and `sampman_miles*`.

**A CAST IN RECIPE A IS ALLOWED** (2026-12-30 21:08, in the commit that brings this line; the owner's decision of 30 December). Take `tools/` from `campaign/win-01`.

- **Recipe A, a cast in the braces:** `{ (uint16)ScriptParams[1] }` is allowed if the cast is to exactly the type of the field, a plain number, and takes the whole value: `(float)(a + b)`, not `(float)a + b`.
- **Recipe X, a static member function:** `Steer(...)` in the member function may be `CCarCtrl::Steer(...)` in the new static one. A name that the function also uses for anything else than a call stays refused.
- **Tested:** 49 planted faults, all refused, and the tools' own tests. Structs with a reference field, unset variables, the order of calls and one function per commit stay as they are.

**Open with the cast, in your files:**

- **`text/Pager.cpp`, 9.68 to 10:** `AddMessageWithNumber` with `const CBriefNumbers &numbers` (it is in `Messages.h`) and a new struct for `speed`, `priority` and `a11`, all three `uint16`. The one caller, in `Script3.cpp` (lane mac's file, only this call changes), writes `{ (uint16)ScriptParams[1], (uint16)ScriptParams[2], (uint16)ScriptParams[3] }`. The test driver already takes both forms. A draft passes `argmap.py`; it was not compiled yet.
- **`renderer/MBlur.cpp`, 9.68:** `MotionBlurRender` with seven arguments, one caller in `CameraFade.cpp`. `ChooseBlurColor` and `OverlayRender` with five each have to follow for 10.
- **`StoreShadowToBeRendered` and `StoreStaticShadow`** in the shadow files: the calls that hand an `int` or a `float` to a narrower parameter.

**A NEW CHECK AND THREE REPAIRED ONES** (2026-12-30 18:38, in the commit that brings this line; `PLAYBOOK.md`, "What the checks take since 30 December"). Take `tools/` from `campaign/win-01`.

- **New, `sameif.py`, asked by `step.py`:** a new struct, enum or table in a `.cpp` stands under the same `#if` as all that use it. A step from round 78 broke `GTA_PC_CONTROLS` that way.
- **No longer refused:** `A->m_fMass*factor;` in Recipe V (`PhysicalImpact.cpp`); `const CVector &pos = ...;` and a list of pointers in Recipe A (`WorldFindInCubeSectors.cpp`); in Recipe L a case that stays in the smaller `switch` as a block (`ControllerTextKeyboard.cpp`, `RadioDisplay.cpp`: a draft of each passes `rowtable.py`).

**ROUND 79 PASSED, AND THE FILES THAT LANE WIN HAD KEPT ARE YOURS AGAIN** (2026-12-30 18:01): `core/StreamingRequest.cpp`, `core/WorldLineOfSightClear.cpp`, `core/WorldCallOffChase.cpp`, `control/ReplayRecord.cpp`, `renderer/ParticleUpdate.cpp`, `audio/sampman_miles.cpp`, `audio/sampman_milesChannels.cpp`, `audio/sampman_milesVolume.cpp`. Merge `campaign/win-79` first; it has round 78 and the last steps of lane win in these files.

**THE LAST THREE CHECKS ARE ON, THE ONE FOR `PedDamage.cpp` AMONG THEM** (2026-12-30 17:38, in the commit that brings this line; `PLAYBOOK.md`, "What the checks take since 30 December"). Take `tools/` from `campaign/win-01`.

- **Recipes V and R in a function with an `#if`** no longer ask `samewords.py`. A draft for `PedDamage.cpp`: Recipe R, the five results of `CPed::InflictDamage` (`dieDelta`, `dieSpeed`, `dieAnim`, `headShot`, `willLinger`) in a struct, 6.59 to about 9.1.
- **A moved `return` in a helper with variables of its own:** in your lane, with `--trial return`; `PhysicalImpact.cpp`.
- **Recipe F, a constant table in front of its function,** for every lane. `ParticleInitialise.cpp` (lane lap2) goes from 9.51 to 10 with it.
- **Recipe L** reads three more things: `};` behind a switch, cases in braces, and the address of a field in a row. `GetRadarTraceColour` (`RadarSprites.cpp`) and `SetNamedKey` (`events.cpp`, 7.97 to 8.97: a table for 44 keys, the function keys stay in a small switch behind the loop) are accepted with it.

Every `tools/` test passes (891 of 891).

**ALL NINE WIDER CHECKS ARE ON** (2026-12-30 16:12, in the commit that brings this line; `PLAYBOOK.md`, "What the checks take since 30 December"): a declaration of an existing function in a split, a copy of a `const T &` in Recipe A, `T const &`, a field of another object as a value in Recipe V, a struct with an `#if` inside in Recipes V and R, and a function that was written anew in a split-off file. Take `tools/` from `campaign/win-01`. **One check is stricter now:** a new function has to take a number as the type that it had, or `logic.py` refuses (`numbertypes.py`). Every `tools/` test passes (877).

**START HERE** (2026-12-30 16:05):

1. **Base:** `master` at abaff3231 (pull request 51), new branch `campaign/lap2-41`. `campaign/lap2-40` is not played. Take `tools/` and `docs/refactoring/` from `campaign/win-01`.
2. **Your files** (`backlog.csv`): `src/renderer`, `src/entities`, `src/animation`, `src/text` and `src/math`; `World*`, `Streaming*`, `ZoneCull*` and `FileLoader*` in `src/core`; `Garages*`, `Pickup*`, `Record*` and `Replay*` in `src/control`; `sampman_miles*` in `src/audio`; and everything split from them.
3. **Not yet:** `core/StreamingRequest.cpp`, `core/WorldLineOfSightClear.cpp`, `core/WorldCallOffChase.cpp`, `control/ReplayRecord.cpp`, `renderer/ParticleUpdate.cpp`, `audio/sampman_miles.cpp`, `audio/sampman_milesChannels.cpp` and `audio/sampman_milesVolume.cpp`. Lane win has steps in them that have not been played; you get them after that round. **So your own steps in `sampman_milesChannels.cpp` have to wait as well:** otherwise two versions of one file would meet.
4. **Script files stay with lane mac,** `Script5Area`, `Script5AreaChar`, `Script5AreaPlayer` and `Script5AngledArea` too. Leave your steps in them out; lane mac may draw them itself.
5. **Checks:** the relaxed rules of `trial.py` hold in your lane (`--trial`). The nine wider checks and three more are on, see above. New recipes since 28 December: L also with functions, X, V, R and H, see `PLAYBOOK.md`.

**YOUR SCRIPT FILES ARE LENT TO LANE MAC** (2026-12-30 14:15, `backlog.csv`): every `src/control/Script*.cpp`, `Script.h` and everything split from them, because this computer has been off since 28 December.

1. **First push what you have made and not pushed:** the command tables made after cafeeb46f, on a branch of their own (`campaign/lap2-40`, or the next free number), as they are.
2. **Delete nothing and reset nothing,** no commit, no branch, no uncommitted file.
3. **Make no new step** until this lane has files again; lane win deals them when it sees your branch.

Where lane mac has made a table for the same file and it passed a round, that one stays. Your tables for other files go into a round.

**GO ON WITH ALL STEPS** (2026-12-30 13:56). `logic.py` is repaired in the commit that brings this line: a write to a `static` variable, a reference parameter or a local whose address somebody holds has to stand in both texts, at the same place and with the same value. Take `tools/` from `campaign/win-01`. **Steps since your last batch that touch such a line** have to be judged again: `python tools/refactoring/logic.py COMMIT`. Every `tools/` test passes (827).

**Two random numbers in one expression** (new, `PLAYBOOK.md`): C++ leaves open which is drawn first, and a word-for-word move turned two of them round in round 69. `step.py` now refuses such a step unless `drawn.py` shows the old order in the compiled code. **In the tools since `792534f0b`:** copy `tools/` from that commit or a later one. With older tools, search each function yourself for two random numbers in one expression or in the arguments of one call, and leave such a function alone.

**New original for the replays, 199 games** (2026-12-30 02:00). `BASE` names 5ba26c10f, a commit that is on no pushed branch. Every computer makes the same source itself, before its next replay:

```sh
git fetch origin campaign/win-01
git worktree add --detach ../gta3-original 1aebfd441
cd ../gta3-original
git rm -q $(git ls-files src/extras | grep arness)
git checkout c93c38a80 -- $(git ls-tree -r --name-only c93c38a80 src/extras | grep arness)
git commit -qm "The original game with the driver of 199 games"
git rev-parse HEAD:src     # has to be 2b7664af6be53c5e6b4ea367b35c527a639e1409
git rev-parse HEAD         # the number for BASE on this computer
```

- 1aebfd441 is on `master`: the unmodified game with the engine-sound fix. c93c38a80 is on `campaign/win-01` and has the driver. If `src` has another number, stop and ask; don't replay.
- Copy `tools/`, `docs/refactoring/` and the driver from `campaign/win-01` as files. Then put the last number into `docs/refactoring/BASE` in place of 5ba26c10f, on this computer only: **don't commit that line**.
- Rename the old `baseline` folder (don't delete it), then `python tools/refactoring/gate.py init` builds the new original. All games are recorded again on this computer.
- Tried on 2026-12-30 up to the number of `src`. The build from it was not tried in this way.

**36 of your files are lent to lane win for this night**, with everything split from them (2026-12-28 22:44). They hold 88.5 missing points; `campaign/lap2-39` has changed none of them.

- **Which:** `audio/AudioLogic.cpp`, `collision/CollisionModels.cpp`, `control/PathFind.cpp`, `vehicles/Vehicle.cpp`, `peds/Population.cpp`, `core/GameTidy.cpp`, `core/WorldLineOfSightClear.cpp`, `control/Replay.cpp`, `renderer/FluffMessages.cpp`, `core/PoolsSave.cpp`, `vehicles/CarBuoyancy.cpp`, `peds/PopulationAdd.cpp`, `fakerw/fake.cpp`, `core/FileLoaderObjects.cpp`, `peds/PedLineUp.cpp`, `weapons/WeaponInstantHit.cpp`, `core/re3.cpp`, `extras/debugmenu.cpp`, `audio/AudioActive.cpp`, `peds/PedType.cpp`, `core/SurfaceTable.cpp`, `renderer/ParticleUpdate.cpp`, `renderer/Particle.cpp`, `core/ZoneCullTest.cpp`, `save/GenericGameStorage.cpp`, `core/FileLoaderReload.cpp`, `core/WorldTestSphere.cpp`, `weapons/Weapon.cpp`, `core/RadarMap.cpp`, `peds/PedSetEntityObjective.cpp`, `core/Radar.cpp`, `control/PathSearch.cpp`, `vehicles/CarDoorAnim.cpp`, `renderer/SpecialFX.cpp`, `renderer/Clouds.cpp`, `audio/AudioCollisionSound.cpp`.
- **Lent, too,** since 2026-12-29 02:45, 20 more files with everything split from them: `renderer/PointLights.cpp`, `renderer/ParticleRender.cpp`, `rw/ClumpRead.cpp`, `rw/Lights.cpp`, `animation/FrameUpdate.cpp`, `rw/TexRead.cpp`, `save/Date.cpp`, `peds/PedOnGround.cpp`, `weapons/ExplosionAdd.cpp`, `vehicles/Boat.cpp`, `renderer/Skidmarks.cpp`, `peds/PopulationAddPed.cpp`, `core/Fire.cpp`, `renderer/Credits.cpp`, `peds/PlayerTarget.cpp`, `peds/PedKillObjective.cpp`, `peds/PedSetObjective.cpp`, `objects/ObjectDamage.cpp`, `core/Stats.cpp`, `renderer/ShadowsCast.cpp`. `campaign/lap2-39` has changed none of them beyond what is in campaign/win-55.
- **Lent, too,** since 2026-12-29 06:02: `renderer/ParticleAdd.cpp`, `text/MessageNumbers.cpp`, `core/main.cpp`. `campaign/lap2-39` has not changed them.
- **Lent, too,** since 2026-12-29 08:32: `control/TrafficLights.cpp`, `renderer/Renderer.cpp`, `core/FileLoader.cpp`, `core/FileLoaderScene.cpp`, `core/ZoneCull.cpp`. `campaign/lap2-39` has not changed them.
- **Lent, too,** since 2026-12-29 09:25: `vehicles/CarLights.cpp`, `vehicles/CarHeadlights.cpp`, `vehicles/CarTankControl.cpp`, `vehicles/CarGen.cpp`. `campaign/lap2-39` has not changed them; the rest of `Automobile.cpp` stays yours.
- **Lent, too,** since 2026-12-29 11:16, 38 more files with everything split from them: `peds/PedAI.cpp`, `peds/PlayerControl.cpp`, `core/FileLoaderModels.cpp`, `animation/AnimManager.cpp`, `core/EventList.cpp`, `core/Timer.cpp`, `save/PCSave.cpp`, `vehicles/Transmission.cpp`, `weapons/BulletSniper.cpp`, `weapons/Explosion.cpp`, `weapons/ProjectileInfo.cpp`, `weapons/WeaponInfo.cpp`, `weapons/WeaponSpread.cpp`, `weapons/WeaponImpact.cpp`, `weapons/WeaponProjectile.cpp`, `extras/postfx.cpp`, `renderer/FluffClocks.cpp`, `renderer/Fluff.cpp`, `renderer/Glass.cpp`, `renderer/GlassPane.cpp`, `text/MessageText.cpp`, `text/MessageInsert.cpp`, `core/WorldLineOfSight.cpp`, `core/WorldFindInCube.cpp`, `core/WorldArea.cpp`, `core/ZoneCullPoints.cpp`, `peds/PedAfterExit.cpp`, `peds/PopulationInCar.cpp`, `peds/PlayerProcess.cpp`, `peds/PedObjective.cpp`, `peds/PedRestoreObjective.cpp`, `objects/ParticleObjectAdd.cpp`, `objects/ParticleObject.cpp`, `renderer/ParticleMgr.cpp`, `vehicles/CranePickUp.cpp`, `core/StreamingConvert.cpp`, `renderer/Coronas.cpp`, `renderer/Hud.cpp`. `campaign/lap2-39` has not changed them.
- **Lent, too,** since 2026-12-29 13:50, with everything split from them: `text/Messages.cpp`, `text/Pager.cpp`. `campaign/lap2-39` has not changed them.
- **Lent, too,** since 2026-12-29 16:26: `text/Text.cpp`, and of the splits only `core/StreamingInit.cpp`, `core/StreamingLoad.cpp` and `audio/eax/eax-range.cpp`. `campaign/lap2-39` has not changed them; the rest of `Streaming.cpp` and `eax-util.cpp` stays yours.
- **Lent, too,** since 2026-12-29 16:31: `extras/screendroplets.cpp`. `campaign/lap2-39` has not changed it.
- **Lent, too,** since 2026-12-29 19:20: of the splits of `audio/AudioManager.cpp` only `audio/AudioEntities.cpp`. `campaign/lap2-39` has not changed it.
- **Lent, too,** since 2026-12-30 07:00: **all your other files**, with everything split from them, until your computer works again: also those that `campaign/lap2-39` has changed (cafeeb46f; its 17 steps are merged into lane win's branch and passed round 69, 199 of 199, on 2026-12-30: all of them stay, also the five with a relaxed rule), and those that this list held back before.
- **Divided again** on 2026-12-30 10:05 (`backlog.csv`), until your computer works again. Lane mac has `Camera*`, `Cam*`, `Controller*`, `Pad*`, `Garages*`, `Pickup*`, `Phone*`, `PedFight*`, `Cop*`, `Civilian*`, `CarAI*`, `SceneEdit*` and `Record.cpp`; lane lap1 has the rest of `src/peds`; lane win has all the others.
- **Not lent: every `Script*.cpp`, and `Script.h`.** Your work on their tables is only on your computer, and nothing there is deleted or reset.
- **Before your next step:** merge the branch of lane win (`campaign/win-129` passed round 129; a newer number stands here then), and take `backlog.csv` from `campaign/win-01`.
- **Before your next step:** merge the branch of lane win (`campaign/win-128` passed round 128; a newer number stands here then), and take `backlog.csv` from `campaign/win-01`.
- **If you have changed a lent file after all:** what has passed a round stays, and your own step is drawn again.

**A new recipe is in force for every lane: X, Split Switch** (2026-12-29 19:25, by the owner's decision). Copy `tools/` and `docs/refactoring/` from `campaign/win-01` as files; never merge that branch.

- **X:** a `switch` with many cases is split over several functions: some cases stay, and `default:` hands the value on to a new static function with the others. It may be used wherever it raises the score, also where the cases form no group.
- **How and when not:** `PLAYBOOK.md`, Recipe X. One function per commit. Name the new function after what its cases do, and choose the cases so that this is possible, wherever they allow it. If the cases differ only in constants or in the function they call, a table (W, L, T) is shorter.
- **What the check (`splitswitch.py`) does not prove:** it compares the cases word for word, but does not run them, and the compiled code is another one than before. Every step plays all test games and counts as not proven where no game runs all changed lines.
- **Planted faults,** again on the newest tools: 10,593 of 10,651 refused; the other 58 change nothing.

**Recipe L may also hold functions, for every lane** (2026-12-29 19:10, by the owner's decision). Copy `tools/` and `docs/refactoring/` from `campaign/win-01` as files; never merge that branch.

- **New:** a value of a row may be the function that the old case calls, several loops may stand one behind the other, and cases that fit no table stay in a smaller `switch` behind them.
- **How:** `PLAYBOOK.md`, Recipe L, *With functions*. The check writes `Recipe L (with functions)` into the message of each such step, so that they are easy to find and to undo.
- **What the check does not prove** is the same as for Recipe L: the statements are compared, not run. Every step plays all test games.
- **Planted faults,** again on the newest tools: 559 of 559 refused by the comparison of the texts, 6 of 6 by the compiler. Without the Windows compiler, the kind of each function is checked before the round.

**A new recipe is in force for every lane: L, Row Table** (2026-12-29 09:30, by the owner's decision). Copy `tools/` and `docs/refactoring/` from `campaign/win-01` as files; never merge that branch.

- **L:** a `switch` whose cases do the same with several other constants each, or a chain of name comparisons, becomes a table with one row per label and a loop that looks for the row. First tries: 13 functions, in lane win.
- **How and when not:** `playbook.md`, Recipe L. One function per commit; every step plays all test games. One constant per case stays Recipe W.
- **What the check (`rowtable.py`) does not prove:** it compares the statements of each case, word for word, but does not run them, and the compiled code is not the same as before. Without the Windows compiler it can't see whether a value changes its type in the table; that is checked before the round.

**Three new recipes are in force for every lane: J, W and O** (2026-12-28 18:57, by the owner's decision). Copy `tools/`, `docs/refactoring/` and the whole test driver (every `src/extras/` file with `arness` in its name) from `campaign/win-01` as files, from the commit that brings this line or a later one, but keep your lane's own files there; never merge that branch. `step.py` takes the recipes from there on.

- **J, Command Table:** a `switch` over many script commands becomes a table of functions. `draft_commandtable.py FILE` writes a first draft. First try: `ScriptCommands200.cpp` 8.07 to 10.
- **W, Value Table:** a `switch` that only gives constants becomes a table of values. `draft_valuetable.py` writes a first draft. First try: `PickupGoods.cpp` 9.02 to 9.36.
- **O, One of These:** a chain `id == A || id == B || id == C` becomes `IsOneOf(id, A, B, C)`.
- **How, when not, and what each check proves:** `playbook.md`, Recipes J, W and O. One function per commit, as always; every step is played, and the relaxed rule applies (*Not proven*).
- **W without the Windows compiler:** your check compares the texts; the program that tries every input runs before the round.
- **V, Shared Values, and R, Results in a Struct, are on, too** (2026-12-28 20:12): three or more values that a block takes (V) or gives back (R) go through a small struct, which only holds plain values. `playbook.md`, Recipes V and R.
  - The struct stands in the `.cpp` file. A field that is a reference is refused, and so is a text in quotes as a value.
  - V: write the values in the call, in braces. A struct variable that is filled first is refused if it takes arrays.
  - What the old code read again each time, hand over as it was: the pointer `node`, not `*node`.
  - The same block in a second function: Recipe D, with the struct that is there.
- **The steps with J, W and O in your files are yours to draw.** Three first tries passed `step.py`, on campaign/win-try, to take over with `git cherry-pick -n` or only to read: f2b445e65 (J, `ScriptCommands200.cpp`), c6c3f286f (W, `PickupGoods.cpp`, brings `ValueTable.h`) and 33f7bb882 (O, `GaragesDoorModels.cpp`, brings `OneOf.h`). No games have been played with them. Run `step.py` again for your own commit, and never merge that branch.
- **The gaps that you found are closed** (2026-12-28 19:32, take the tools from `campaign/win-01` again).
  - J, `Script3.cpp`, `Script4.cpp`, `Script3Commands600.cpp`: rows under an `#if` that no build here compiles pass now, if row and function stand under the same `#if`.
  - W: a `break;` right behind a `return X;` is no obstacle. Any other dead line is.
  - W, `WantedCrimes.cpp`, `CivilianAI.cpp`, `ControllerJoyButtons.cpp`: the texts are compared, and the commit says so. Put the table under the same `#if` as its function.
  - W, `Bones.cpp`: texts are compared letter by letter, not by address.
  - W, `RadioStation.cpp`: the program takes the `#include` lines under their own `#if`, and may include `windows.h`.
  - `draft_valuetable.py` keeps an `#if` around a single label (`ControllerActionType.cpp`). Earlier it lost it, and the check refused the draft.
  - `Script6.cpp` can go now, as one step for both functions: `draft_commandtable.py` gives each function a table of its own and one search for both. The `#if` between the functions stands between the tables.
- **`Script6.cpp` and the files named `Script...Commands...` needn't wait any longer.** `Script6.cpp` has to be split before its command table.

**New work for you: 159 files of lane mac below 10, with 130 missing points** (2026-12-28 08:44). They are yours in `backlog.csv`, with everything split from them.

- **Start now.** Your own tip, campaign/lap2-38 at 615dd0b38, holds the newest code of all of them. Take only `campaign/win-01` first, for `backlog.csv`, the maps and the tools.
- **What is yours:** `src/control` without `CarCtrl.cpp` and `RoadBlocks.cpp`, `src/audio` without `sampman_oal.cpp` and `stream.cpp`, `src/core` without the menu, and the open files of `src/renderer`, `src/rw`, `src/save`, `src/text`, `src/math`, `src/animation` and `src/extras`, `fake.cpp`, `CollisionVertical.cpp` and `CollisionLineModel.cpp`.
- **The most is missing in** `CollisionVertical.cpp` 6.45, `AudioLogicScriptObject.cpp` 7.36, `AudioLogicPed.cpp` 7.65, `AudioLogicPedCommentSfx.cpp` 7.87, `fake.cpp` 7.95, `debugmenu.cpp` 8.15, `AudioActive.cpp` 8.15, `AudioLogicVehicleEngine.cpp` 8.19, `CollisionLineModel.cpp` 8.22, `ControllerTextKeyboard.cpp` 8.26 and `WaterLevelRender.cpp` 8.27.
- **Leave for last:** `Script6.cpp` and the files named `Script...Commands...`. A draft that turns their long `switch` into a table waits for the owner's answer and would change the same lines.
- **Before you draft something in one of these, look at campaign/mac-try***: lane mac has drafts for about 36 of them, mostly the `Script5...` files. `mac-blockers.md` says what stopped it.
- **It stays with lane mac:** `Ped.cpp`, `Frontend.cpp` and `FrontEndControls.cpp` with everything split from them, `PedIK.cpp`, `PedChat.cpp`, the cars, the rest of collision, and the files for the Mac.

**The pull request of the night is #45** (2026-12-28 06:30): campaign/win-48 at f0bc044a7, rounds 42 to 48 with every lane's steps. It contains #44, the split of the test driver. Go on on your own branch as before; when #45 is merged, take `master` into it.

**Round 51 passed** (2026-12-28 09:24), 188 of 188: campaign/lap2-38 at 615dd0b38, 52 steps, played together with campaign/mac-05. Nothing has to be undone.

- **The 15 splits are right,** the same compiled code and all calls in the same order: 34d1ce68f, bf7a62d82, 25e28b8ec, 86b57faea, debb4c9e0, 2f3d10de6, 1a64522ba, f86b69df0, bdfa3e623, cafcf5de7, 1753a1d37, 1be536972, 255a4c66d, 713991af2 and 5565607ad.
- **Read by eye, no fault seen:** the 13 steps you named as not proven (5f7d0f213, 2f301b306, 1a1eb8797, 1497cc087, acbb7943b, c0aacb5b3, 720712429, c16239726, 6baf527e3, 7b0153436, 0775ed834, 3311e9d60 and b6c151dc7), and 7829979f1, 6840a5be0, 711b021b2, 1a564e1d8 and b65f0a888.
- **New test games are written, but not tried yet:** cars with all four ways to fly, burst tyres, bombs and sirens; helicopters and aeroplanes; garages of every type in every state. They are meant for `VehicleFlying.cpp`, among others.

**Round 50 passed** (2026-12-28 07:21), 188 of 188: campaign/lap2-37 at e75ec8576. Nothing has to be undone.

- **The 15 splits are right,** the same compiled code and all calls in the same order: 3e72087ae, c7beb63c0, 2da041a83, eb0b1ba95, b7a0499c2, e0be5ea68, e5c8b615f, a35dfcc73, 9b275965d, c66e87aef, 3c296ca1d, 637e64d63, 98e4cf9a4, cb3146743 and 308b497c8.
- **Both steps with a `return` are right,** the same compiled code: bdc0ba183 and dbd6f5281.
- **14 steps are not proven.** All are read, no fault seen: c27f15ca9, a12804d2f, f1eaa9c14, 0f487d617, 2290aea94, 37141fb63, 09407b454, 6d81c0064, a2b8ba88d, 955ecd786, 5056048f0, 5fd1fe0d6, 978471394 and 3d389eb51.

**Round 47 passed** (2026-12-28 05:37), 188 of 188: campaign/lap2-36 at e59f8770c. Nothing has to be undone.

- **The split 11a65d3a0 is right:** the same compiled code, all calls in the same order. The new declaration of `FindTimeMessage` is what `Trial: declaration` allows.
- **6a0456840 is right,** the same compiled code.
- **Eight steps are not proven.** All are read, no fault seen: ece5cfe35, 1612d5e83, 159057ef4, aa0198575, 404cd5415, f253cf9e9, aff428f79 and f65d09088.
- **One game hung at its first try** (s18, seed 3) and was the same when it was repeated. That happens now and then, with other games and other code, too.

**Round 46 passed** (2026-12-28 04:53), 188 of 188: campaign/lap2-35 at cea2da1f6. Nothing has to be undone.

- **The seven splits are right:** bf43dcaf7, dafb55dae, 5c0521cb9, 59edca5ac, e768d27d4, c04c7d453 and f534265e2, the same compiled code and all calls in the same order.
- **d55a53b5e stays** (the block with a `return` in code that the played build leaves out). The relaxed rule for a `return` does not cover it, but Recipe E, point 5, does: the `return` goes to the end of a `void` function, and the compiled code is identical, also with `VC_PED_PORTS` on. Compile such a step with the switch on, too, and write that into the commit.
- **Eight steps are not proven.** All are read, no fault seen: 52abd0a38, 3fe180793, 23141c05b, 3a50da492, 9218a9ee4, f31aa4489, b2ddee5d8 and bcb9a7784. The first two are identical with `VC_PED_PORTS` on.
- **`everyswitch.py`** compares new files of the driver with `harness.cpp` now: take the tools from campaign/win-01.

**Round 45 passed** (2026-12-28 03:54), 188 of 188: campaign/lap2-34 at 6a87be8d3. Nothing has to be undone.

- **The five splits of `CarAI.cpp` are right,** 77193124f, 43effe450, d5fd39ca3, b156be7bd and 7cb318b99: the same compiled code, and all calls in the same order.
- **Seven steps are not proven.** All are read, no fault seen: 6236515e5, 4aede4418, 11b9f1344, a93641754, 6a379426d, cdc0053fb and d8d69f54c.
- **`everyswitch.py` is red for `HarnessDraws.cpp` and `HarnessTrace.cpp` with `LIBRW` off:** nothing for you to do. The game's own headers have never compiled that way, and the old `harness.cpp` had the same error. The check compares new files of the driver with `harness.cpp` now.

**`list->m_x` in a moved block is allowed now** (2026-12-28 02:40), with `step.py --trial return`.

- **What:** when a block with a `return` moves out of a member function into a static helper that gets `this` as its first parameter, the helper writes `list->m_x` where the old code had `m_x`. Until now that was refused as "not word by word".
- **How:** the first parameter is a pointer to the same class, and **every** member in the block gets the `list->`. One without it is refused.
- **Take** `tools/` and `docs/refactoring/` from the newest campaign/win-01 first. All other checks stay, `logic.py` too.

**Take the whole test driver at once, once more** (2026-12-28 01:30): there are 188 games now, and the driver has one more file, `src/extras/HarnessYard.cpp`. All 188 give the same results with the joined code of round 42.

- **How:** take `tools/`, `docs/refactoring/` and **every** file `src/extras/[Hh]arness*` from the newest campaign/win-01, in one commit, and make the project files again. One old file beside new ones does not build, and the tools refuse such a mix.
- **Nothing else changes:** you still leave the driver alone.

**Tonight** (2026-12-27 23:55): lane win plays games again, all night.

- **Push batches of about 60 to 100 steps** and name the tip of each in your report. They go before lane win's own work.
- **The last batch for the morning's pull request** is pushed and reported by about 06:00 (Central Europe).
- **Round 42 passed** (2026-12-28 00:46), 183 of 183: campaign/mac-05 at b3a1aefbd and campaign/lap2-33 at 5c6ee59f0. Push the next batch when it is ready.

**Four relaxed rules hold for you from now on** (2026-12-27 22:40, the owner's decision), without an end, for steps after 158ecf1f4.

- **First:** take `tools/`, `docs/refactoring/` and the driver from the newest campaign/win-01. Your branch has to hold campaign/win-41 at 158ecf1f4; before that `step.py` refuses `--trial`.
- **A block with a `return` in it:** `step.py --trial return`, Recipe E. `logic.py` has to find old and new the same, nobody's reading replaces that. Not in code that the played build leaves out.
- **A split with one new declaration,** or with a constant table of several lines in both files: `--trial declaration`, Recipe S. The compiled code has to be the same.
- **Code that the played build leaves out,** also a new helper in an `#if` that nobody compiles: `--trial left-out`. `everybranch.py` has to find every branch the same.
- **A long series,** up to 60 steps: `series.py open ... --target 9.0`. It is undone if it misses that score.
- `step.py` writes the line `Trial: ...` into each such commit. Leave it there: without it the usual rules judge the step.
- **Still refused:** structs with a reference field. All other checks stay.
- **Tested:** the tools' own tests pass with this change of `trial.py` (2026-12-28).

**The 61 borrowed files are yours again** (2026-12-27 22:38, `backlog.csv`; lane mac gave them back in bbb9fc048), with everything split from them: 102 files, 65 of which campaign/lap2-33 does not hold yet. Take the joined code first, campaign/win-41 at 158ecf1f4: lane mac changed these files, and its steps up to 778db939c are in there. Its 16 steps after that commit are in no round yet. Six parts belonged to lane mac before the loan and stay there, with what is split from them: `ParticleAdd.cpp`, `ParticleRender.cpp`, `Script3Commands600.cpp`, `Script3Commands700.cpp`, `Script4Commands900.cpp` and `Script4World.cpp`.

**The split that made `CarSkid.cpp` (b5209ba9c) is undone in the joined tree** (2026-12-27 14:18). Take the revert c8d2048c5 over when the joined branch is in master; don't revert it a second time.

- **Why:** every line moved unchanged. But in the smaller `CarPreRender.cpp` the compiler draws the random numbers of the rain splashes in `CAutomobile::PreRender` in another order than in the original game, so the drops would land elsewhere and every later random number would mean something else. C++ leaves that order to the compiler, and it may choose again when the file around a function changes.
- **To split it again:** take the newest tools from campaign/win-01 first. `step.py` now asks `callorder.py` for each split, too, and refuses such a one at once. Then cut elsewhere: leave the rain splashes and the static functions that `PreRender` calls together in one file, or move only some of the skid functions, and let `step.py` decide. Don't change the expression with the random numbers.
- **Your other splits are not concerned:** all 212 splits in master together, and the whole joined tree, call everything in the order of the original game.

**Code that the played build leaves out by an `#if` may be changed again** (2026-12-27 12:05, take the tools from campaign/win-01). Without equal machine code such a step goes in as not proven, if `everybranch.py` finds old and new the same in every branch of the `#if`s; `step.py` asks it by itself. That goes for lines, functions and whole files that the build leaves empty. If the script can't read the step, it is refused. The steps in `left-out-waits.csv` stay as they are: the owner has decided that.

**RELAXED RULE, IN FORCE** since campaign/win-01 7012b2087 (2026-12-26): a step of Recipe E, P, G, D, C, M, A, S or T may also be made where no test, no run and no compiler shows that it is right. PLAYBOOK, *Not proven*.

- **How:** take `tools/`, `docs/refactoring/` and the driver from campaign/win-01 at that commit or newer, as files. Use `step.py` as before. It tries all other evidence first; if there is none it writes a line `Not-proven: ...` into the commit. Where it asks for it, read old and new beside each other and give the reason with `--read-by-eye "..."`.
- **What stays:** the build, all replays before the merge, the other settings of the `#if`s, one recipe on one function per commit, a better score, `guard.py`, `logic.py`, the order of calls and random numbers. A variable that may be read before it is set still needs identical code.
- **Never covered:** never-compiled code, Recipe H. Files and lines that the played build leaves out: only what `everybranch.py` finds the same in every branch (2026-12-27).
- Prefer proof where it is easy; proven steps first in every file. Begin with `only-arguments.csv` and the paused lists.
- **The words are checked now**, `samewords.py`, since campaign/win-01 929e60f4a: take the tools again. Where `logic.py` cannot follow a step, the names, constants, numbers, texts, operators, loops and jumps have to be the old ones in the old order, with the new helpers written out at their calls. What was swapped is named, and the step is refused. Run `python tools/refactoring/samewords.py COMMIT` on not-proven steps that you made before it.
- Nothing notices a fault in such a step, so read each diff twice.

**Moved to lane lap1 on 2026-12-24:** `src/vehicles/HandlingMgr.cpp`. Push or drop uncommitted work in it first, and change nothing in it afterwards.

## Rounds, newest first

- 2026-12-28 09:20 PASSED, round 51: campaign/lap2-38 at 615dd0b38, together with campaign/win-50 and the other lane's batch, as campaign/win-51 at 5d489129535e8ba81d30870fbbc55836631fedae, merged with master 0ea8145d51bd6789bd8cb9007b782a5443008c53, 188 of 188, the merged src/ is tree 2dba91635e20b776061157f0b154987539e542b7
- 2026-12-28 07:21 PASSED, round 50: campaign/lap2-37 at e75ec8576, together with campaign/win-49, as campaign/win-50 at f57f8c30ada9f132d6e84f151fc3cf8bb9eaab2e, merged with master 0ea8145d51bd6789bd8cb9007b782a5443008c53, 188 of 188, the merged src/ is tree f44de0d6bc6cf13380a41af9f05142495d5d1197
- 2026-12-28 05:34 PASSED, round 47: campaign/lap2-36 at e59f8770c, together with campaign/win-46, as campaign/win-47 at c8993dd5c3ee8e4783eb056302b9d98d992ea2b6, merged with master 0ea8145d51, 188 of 188, the merged src/ is tree b25f36e0c410db918acdf4a1d63507795bb40772
- 2026-12-28 04:53 PASSED, round 46: campaign/lap2-35 at cea2da1f6, together with campaign/win-45, as campaign/win-46 at b1f379b5faaa4578b01f60f32400c2fed4920086, merged with master 0ea8145d51, 188 of 188, the merged src/ is tree d91f3d8411eb0b43d0983d02898d8adf4b9ab91b
- 2026-12-28 03:54 PASSED, round 45: campaign/lap2-34 at 6a87be8d3, together with campaign/win-44, as campaign/win-45 at f274c777ea4366958498fd6db1716847324d7237, merged with master 0ea8145d51, 188 of 188, the merged src/ is tree ad0e4c54cd2973f02bf7337887d8d3f2eb9436e0
- 2026-12-28 00:46 PASSED, round 42: campaign/mac-05 at b3a1aefbd (with master as 0204cccc2d) and campaign/lap2-33 at 5c6ee59f0e, merged together with master 0ea8145d51, 183 of 183, the merged src/ is tree d29b5d1f82d45ded51780536865e06ac3cc626bd
- 2026-12-27 14:57 PASSED: campaign/mac-05 at d1a83cab8 and campaign/lap2-32 at bd530a88f, merged together with master f7680f34d without b5209ba9c (together c8d2048c5), 183 of 183, the merged src/ is tree a7c6e603997665f4159e5180d338785231dc25b0
- 2026-12-27 06:54 PASSED: campaign/mac-05 at d6ffff3dfd and campaign/lap2-29 at b621456e6b, merged together with master d57cc003b7, 183 of 183, the merged src/ is tree f952b6cb82a2440388bcae7a1868664d4f05153d
- 2026-12-27 05:42 PASSED: campaign/win-34 at 49aa58a93e and campaign/lap2-28 at 059f8d714d, merged together with master d57cc003b7, 183 of 183, the merged src/ is tree f3f016d4ac6669593567b91c5bc9445fdd885ede
- 2026-12-27 01:55 PASSED: campaign/mac-05 at b3c0a70c89 and campaign/lap2-27 at 02993bcfe3, merged together with master d57cc003b7, 181 of 181, the merged src/ is tree 9f6a6e00ebc5964a6928976655e998b8461a20d3
- 2026-12-26 21:14 PASSED: campaign/lap2-26 at 08d0240c1e4d0154be1f00eedc2539dcb8762c38, merged with master 5be1eec13bd1951a5d4fff002677b87b8c1abe58, 180 of 180, the merged src/ is tree f9eb4565c34a1a12ef39dded4f0a67d55010bd2b
- 2026-12-26 19:36 READY: One pull request may hold everything up to these two commits; the two steps marked NOT PROVEN in mac-results.md are part of it
- 2026-12-26 19:29 PASSED: campaign/mac-05 at d4260dfec8 and campaign/lap2-25 at ad5f3fc364, merged together with master 5be1eec13b, 177 of 177, the merged src/ is tree 41ffde2cf2d74f2a2bf9d1f37b5b8716337a8ee3
- 2026-12-26 18:46 READY: campaign/lap2-24 at daf10e3d5830 has passed all checks and 177 of 177 runs together with campaign/mac-05 at efb6f1fbf. No pull request yet: one after the next round is to hold everything.
- 2026-12-26 18:46 TOOLS, take them from campaign/win-01 (0c0be398d): 1. a series may hold Recipe A steps that change the declaration in a header and the calls in other files (`TrainTrackFile.cpp`, `PathLinks.cpp`); each is proven by itself, `close` judges and undoes them together. 2. A header may name a struct with `struct CollisionNoise;`, and a .cpp file may add the one `#include` that defines it (`DMAudio.h`); PLAYBOOK, "Series".
- 2026-12-26 18:44 PASSED: campaign/mac-05 at efb6f1fbff and campaign/lap2-24 at daf10e3d58, merged together with master 5be1eec13b, 177 of 177, the merged src/ is tree 425b9554b01d529fdb0ee33c95a663821dda357e
- 2026-12-26 17:08 TOOLS, your first three wishes are in: `same_place` over all files of a step, heads over two lines, the line of the call of a new helper. An `#include` in a header is being looked at next, then `reach.py` after a series that changed every line.
- 2026-12-26 17:08 Next round: campaign/lap2-24 at daf10e3d5830. Recipe A in a series (header and calls in other files) comes after it.
- 2026-12-26 16:31 READY for a pull request: campaign/lap2-23 at 28d07072bf2c. All steps pass the text and code checks, 177 of 177 runs together with campaign/mac-05 at 4359fdbc10 and master 5be1eec13b, and with every other setting of the `#if`s 88 compilations, none broken.
- 2026-12-26 16:28 PASSED: campaign/mac-05 at 4359fdbc10 and campaign/lap2-23 at 28d07072bf, merged together with master 5be1eec13b, 177 of 177, the merged src/ is tree 3139215c08ac88304f09a0199da2a70826913d8d
- 2026-12-26 16:03 RUN AND TOOLS, take them from campaign/win-01: `alight` is s121, recorded twice with the original game, and the coverage maps have it (`PedStartExitCar.cpp` 35 more places, `PedLineUp.cpp` 3, `PedInCar.cpp` 2, `PedProcess.cpp` 1, `CarDoorAnim.cpp` 1 place and 2 more ways through its conditions). Its three faults that did not show are in `weak-lines.csv`. A text in quotes may be a packed value of a `const char *` field; tried on the two calls of `ReadAndInterpretTrackFile`. `reach.py` tells the two `MarkTarget` apart. `replayed.py` accepts a new struct in a header that callers in other files fill in, if its name is new everywhere and it is used only in these calls and as a parameter; tried on a struct in `Train.h`, not yet on `CollisionNoise`.
- 2026-12-26 15:42 TOOLS, take them from campaign/win-01: 1. `logic.py` reads the fields of a struct that the call of a new helper writes there and then, `HitObject(victim, { shooter, source, point, ahead })` (Recipe A, "How the logic is compared"). 2. `packed.py` tells functions with the same last name apart by their class (`MarkTarget`, `ReportCollision`). 3. A variable of `checked-variables.csv` may go to a new helper by value, such as `nearPed` in `CPed::FightStrike` ("Handing over a variable" in the verification loop). 4. The driver stays closed: the one of campaign/win-01 takes the old `DoBulletImpact` as well as `DoBulletImpact(CEntity *victim, const BulletHit &hit)` with the fields `shooter, source, target, point, ahead` in this order. Take that driver into the branch before the step. `target` in `CWeapon::FireInstantHit` is in `suspected-bugs.md`: the original game has it too, and nobody repairs it.
- 2026-12-26 15:38 READY for a pull request, still: campaign/lap2-22 at 2ef3252887 has now been played with campaign/mac-05 at 4359fdbc10, too.
- 2026-12-26 15:35 PASSED: campaign/mac-05 at 4359fdbc10 and campaign/lap2-22 at 2ef3252887, merged together with master 5be1eec13b, 176 of 176, the merged src/ is tree 17013d1d1ee5d2120596f5f709442c9e630f64c1
- 2026-12-26 14:02 campaign/lap2-22 at 2ef3252887fa also passes together with campaign/mac-05. Merged with that master alone, not played by itself: mac-05 is src/ tree 48a6112de083ef428744069b8ba4450cb5b8bb46, lap2-22 is 3efbfa1a5ce83b5387a4e293cd8efcdff8fe064e (played on 2026-12-26 11:37).
- 2026-12-26 14:00 PASSED: campaign/campaign/mac-05 at 263a14f041 and campaign/campaign/lap2-22 at 2ef3252887, merged together with master 5be1eec13b, 176 of 176, the merged src/ is tree 749cf65c7caa68b611953701fc05673b91a3a233
- 2026-12-26 11:48 campaign/lap2-22 at 2ef3252887fa compiled with every other setting of the `#if`s (`everyswitch.py`, 58 compilations of 42 files): 0 broken, 0 to read.
- 2026-12-26 11:38 READY for a pull request: campaign/lap2-22 at 2ef3252887fa. Take the driver (`src/extras/harness.cpp`, `harness.h`) from campaign/win-01 before the next step: the one of campaign/lap2-tools lacks `if(gWords)` in `HashWorld`, which changes the trace of every run.
- 2026-12-26 11:37 PASSED: campaign/campaign/lap2-22 at 2ef3252887faf88035ef66d109d490bee660b595, merged with master 5be1eec13bd1951a5d4fff002677b87b8c1abe58, 176 of 176, the merged src/ is tree 3efbfa1a5ce83b5387a4e293cd8efcdff8fe064e
- 2026-12-26 11:10 NEW, take tools and driver from campaign/win-01: 176 runs, with s120 `words`. (1) The driver on this lane's branch for the tools lacks `if(gWords)` in `HashWorld`, which changes the trace of every run: use the one of campaign/win-01. (2) A third file is compared in every run, the state of the game's objects (`tools/replay_harness/README.md`). (3) Recipe P may rest on `putback.py` where no run executes the condition, if it stands at one place and moves word for word. (4) A block may move into a helper with a constant start value at its top. (5) `return true;` alone behind `if(Helper(x))` has the runs of the helper's own `return true;`: four such lines of `CPed::KillOnFoot` count now. (6) `weak-lines.csv`: the hydrant that has been hit already is noticed by `words` and left the list; `BigMessageInUse[0] = 120.0f;` in `FadeOutBigMessage` joined it.
- 2026-12-26 08:57 ORDER OF CALLS CONFIRMED for e793a1553495: the blood spot of a bleeding ped draws length, x, y as in the original build, and x and y go into the same fields with the same constants. The other 26 of 27 expressions with several random numbers have the original's order, and no other pair of calls is seen in another one. Where the compiler hides one of the two calls: `docs/refactoring/hidden-call-order.csv`; those that no run executes were read, and their order does not matter. Not replayed yet.
- 2026-12-26 08:44 ORDER OF CALLS, take the tools of campaign/win-01. `step.py` now compares, in every function of the changed files and also for splits, the order in which the played build makes two calls of one expression (`callorder.py`). It refuses a step that turns it round, and prints READ IT YOURSELF where it cannot see it. It takes some 20 seconds a step. `gate.py` compares all files with the original game in each round. PLAYBOOK.md, "Two calls in one expression".
- 2026-12-26 08:04 NEW tools, take them from campaign/win-01. (1) A constant start value may go into several helpers if only one of their blocks can run (`starts.py`). (2) A helper may take an `#if` block with it although the setting that is not played gives other machine code, if the text is the same and the helper gets and returns plain variables of just its own types (`settings.py`); tried on the direction of friction in `PhysicalForces.cpp` and the smoke in `WeaponSpread.cpp`. (3) Protected members count like private ones (`members.py`). (4) Several random numbers in one expression: `ObjectDamage.cpp` stays refused, because the played build really calls them in another order after the step, although `putback.py` says identical.
- 2026-12-26 07:56 NEW, take the files from campaign/win-01: 175 runs. s119 `drift` (boats at anchor, on fire, smoking, falling, hit, wrecked, far away and on dry land) is recorded and in both maps; the driver there is the one every lane builds with now. `weak-lines.csv` has two new lines, both in `CBoat::ProcessControl`: `bIsInWater = false;` and `float splash1Size = speed;`.
- 2026-12-26 07:51 PASSED: campaign/lap2-22 at 016994ad1309be78af965a0e9860b9c81b5acbe2, merged with master c0b269c925bfa2fd5ec6da3e9cc58f638b1b82f9, 174 of 174, the merged src/ is tree 03c01d7a5bb921a8fe36d43f6af1cfaaed10e8bb
- 2026-12-26 07:36 NEW, take the files from campaign/win-01: 174 runs. s117 `ram` (hard and soft hits between cars, pedestrians and boxes, heavy shots, people run over) and s118 `beside` (a pedestrian gets in as the driver beside a passenger who stays, and the nearest door for all kinds of taken seats) are recorded and in both maps; the driver there is the one every lane builds with now. `weak-lines.csv` has eight new lines: `model == MI_FIRE_HYDRANT && !Bobj->bHasBeenDamaged`, the whole condition of `CanComeToRest`, `bIsStanding = false` in `CWeapon::DoBulletImpact`, the upper limit in `ShakePadOfDriver` (two lines), `IsHardHit`, `IsCarriedByVehicle`, and the first line-of-sight check of `CAutomobile::IsRoomForPedToLeaveCar`. `checked-variables.csv`: `closestEntity` in `DoDoomAiming`, `DoTankDoomAiming` and `DoDriveByAutoAiming` was read in the code and is always set where it is used. `door` in `PedAnimDoorCloseCB` can really be unset, so steps there still need identical code. Two old bugs are new in `suspected-bugs.md`; both stay as they are.
- 2026-12-26 04:16 Step 740817210 stays, nothing to undo. The round first refused it, for a line that joined `weak-lines.csv` after the step was made (the lamp of the left headlight, seen from behind). With `MoveHeadLights` put back the whole step is the same machine code (/Od /Ob1), and four planted faults in that line are refused, so it stands in `weak-proofs.csv` now. All 34 steps judged again after that: none refused.
- 2026-12-26 04:16 `step.py` compiles the changed file with each switch that stands in it turned over, before the commit (1 to 6 seconds; it stops f52038050 with `itsLow`). `putback.py` takes up to 128 settings of one file: `HudDraw.cpp` with its 63 takes about 90 seconds.
- 2026-12-26 03:52 PASSED: campaign/lap2-21 at 76433d11a8e404768089be0a4075f0ac30600ca1, merged with master c0b269c925bfa2fd5ec6da3e9cc58f638b1b82f9, 172 of 172, the merged src/ is tree 46e826e7660044476ce89e6d9df5917fcfa38855
- 2026-12-26 03:35 NEW, take the files from campaign/win-01: 172 runs. s116 `lamps` (the lamps, sirens and wheels of parked cars) is recorded and in both maps, the driver there is the one every lane builds with now. The coverage builds draw the same as the normal build, so what is drawn counts there, too. `weak-lines.csv` has 43 lines: new are the left headlight seen from behind and the four lamps with a drawing distance of 0 in `CAutomobile::PreRender` (their first two rows each), also in a helper with `(uintptr)car`. One helper for the left and the right lamp writes these lines in a new way, which the list cannot recognise: such a step needs identical code or a proof of its own.
- 2026-12-26 02:20 PASSED: campaign/lap2-21 at ea44444d7ba3980205365ccdcd5a759081cca0b7, merged with master c0b269c925bfa2fd5ec6da3e9cc58f638b1b82f9, 170 of 170, the merged src/ is tree 1ee242226f7db6e91707557ab4ede53c26c5df9b
- 2026-12-26 02:26 NEW, take the files from campaign/win-01: (a) 171 runs. s115 `nudge` is recorded and in both maps: 34 more places of `PedSetObjective.cpp`, 27 of `PhysicalSimpleCar.cpp`. The driver there is the one every lane builds with now. (b) `weak-lines.csv` has 37 lines. One fault planted in each doubtful line: the shoot timers in `ShootAtCarOfTarget`, `HitTarget`, `ShootAtTarget` and `AttackOrApproachIntruder` are noticed and off the list, `MustStayHere` too. These stay, no run notices: `IsEmptyCarOffScreen` without `!ped->GetIsOnScreen()` (its two other conditions are noticed), `else if (!GetIsOnScreen())` always taken, `LeaveCarWithLeader` always leaving, the timer in `ShootAtCarToDestroy`, `CanLeaveCar`, `CanAppearAt`. `MustGetOut` and `GetOutIfNeeded` are executed by no run at all. `WaitAfterWarp` stays, although 4000 instead of 3000 is noticed. (c) New column `which`: of the equal lines `B->bHasContacted = true;` in `ProcessCollisionSectorList_SimpleCar` only the first counts, as long as the others keep their words and all conditions around them. (d) `starts.py`: one helper may take the place of equal copies in several functions, and a function in another file may set the variable through a reference if its body does not keep the address. `WarpTowards` passes if `MustStayHere` stays in both callers and they pass the position, not the ped: `m_leader` could change before it is read. `DamageHitPiece` passes. (e) The `#else` of `#ifdef X` counts as `#ifndef X` in all tools, `defined(X)` too. For `PC_PARTICLE` in `ParticleObjectUpdate.cpp` the #ifs no longer stand in the way; the helper still needs the same machine code with `PC_PARTICLE` on.
- 2026-12-26 00:45 NEW RUNS, take the files from campaign/win-01: 170 runs now. s110 `phone` rings the phones of the map and the player answers, s111 `firemen` has men get out of a fire truck and go to fires, s112 `fate=passenger` is death, arrest and a failed mission in a car that somebody else drives. They execute 82 more places of `Phones.cpp`, 30 of `EmergencyPed.cpp`, 5 of `CarAI.cpp` and 3 of `GameLogic.cpp`; both maps know them. All 19 planted faults were noticed, so no line of theirs is in `weak-lines.csv`.
- 2026-12-26 00:30 PASSED: campaign/mac-05 at f0a5c69678 and campaign/lap1-11 at ec6499cea3 and campaign/lap2-21 at 1e2cc70148, merged together with master c0b269c925, 167 of 167, the merged src/ is tree dbff6a2d5b01faa92ee95b73b88226f9a209e594. Each branch with that master, not played alone: mac-05 is tree 1742d5e91d2b323123943afb6ea744fe9d7af973, lap1-11 is 1ff1ae0ff5de4d1cc50fc91ae1079a160a3a7329, lap2-21 is d072d6aa4f2a3e85a179e6b215db9e225231b698
- 2026-12-25 23:55 PROOF for 5202e5c97 (KillOnFoot) repeated: on its parent a small helper around `bScriptObjectiveCompleted = true;`, the first `bIsDucking = false;` and `SetShootTimer(time - 500);`, each alone, is the same machine code when it is put back, with VC_PED_PORTS on and off; a planted fault in each is refused. The same for the line in 75027b046, fafbe95a4 and bf71231f5. 9e90da697 (HitTargetWithGun) and d979fcd6c are the same machine code as a whole. How to do it for the next one: `tools/replay_harness/README.md`, "Lines that no step may rest on".
- 2026-12-25 23:35 NEW on campaign/win-01, files only: (a) `docs/refactoring/weak-lines.csv` lists 40 lines that runs execute without noticing a planted fault; `replayed.py` counts them as not executed, so a step that changes one needs identical code or `putback.py`. Of all steps so far 18 changed one. `putback.py` proves 11 of them whole, and for 7 each such line alone (`weak-proofs.csv`). (b) A constant start value may go into the helper with the only block that uses it (`starts.py`, conditions there): `goForward` in `CPed::Fight` works, `CarHit.cpp` and `PedFormation.cpp` have not been tried. (c) `CAutomobile::PreRender`: a step may rest on runs although `r1` to `b2` seem unset, as long as the lines, conditions, labels and exits around them stay; the siren block may move as a whole, with its declarations and `int i;`, word by word. No run lights a taxi sign, so that block still needs identical code.
- 2026-12-25 23:10 Take the tools from campaign/win-01. replayed.py: the lines of a whole case (Recipe C) have the runs of the lines they were, also `return true;` for `break;`. It refuses a statement that stands under other #ifs than before. identical.py: a table from a header may have an index with brackets of its own.
- 2026-12-25 22:45 Recipe C, take the tools from campaign/win-01: the case before may run on into the moved one, and the next case may stand in an `#ifdef`. In CPed::ProcessObjective KILL_CHAR_ON_FOOT, ENTER_CAR_AS_DRIVER, GOTO_AREA_ON_FOOT and LEAVE_CAR can be moved now. The upper case stays word by word; it cannot be moved itself.
- 2026-12-25 22:22 NEW RUNS, take the files from campaign/win-01: 167 runs now. s113 `wounds` hurts peds with every kind of weapon at every part of the body and breaks objects; s114 `deliver` brings cars to every kind of garage and executes 265 more places of Garages.cpp. s110 to s112 stay free for three runs of lane lap1. Both coverage maps know them. The end of `tools/replay_harness/README.md` lists the garage lines that no step may rest on.
- 2026-12-25 21:02 PASSED: campaign/lap1-10 at 3d16d0dbf6 and campaign/lap2-20 at b9b9db8d85 and campaign/mac-05 at 3a3d694838, merged together with master bc3650963a, 165 of 165, the merged src/ is tree 58241887f443c5786d4a8aecc0fdc5e01ed1e785
- 2026-12-25 21:25 LISTS at the end of `tools/replay_harness/README.md` on campaign/win-01: the garage lines that need a run, and four lines of PedObjective.cpp that no step may rest on (1225, the attack timer, shows now).
- 2026-12-25 20:43 NEW RUNS, take them from campaign/win-01: 165 runs now, and the animations of every ped and object are compared in every frame. s107 to s109 are new: orders that cannot be followed, attacks in odd situations, dents. Master bc3650963a passed all 165. The places in s107 to s109 that no step may rest on are named in `tools/replay_harness/README.md`; for s104 to s106 the animation lines count again.
- 2026-12-25 19:45 PASSED: campaign/lap1-10 at 3d16d0dbf6 and campaign/lap2-20 at b9b9db8d85, merged together with master bc3650963a, 162 of 162, the merged src/ is tree 5f6ec616f77ecddaf8afa02c72b2093d944a5ad2
- 2026-12-25 19:31 PASSED: campaign/lap2-20 at b9b9db8d85cefd8202f0be59fe5dd8eedaf52ed9, merged with master bc3650963a5b5707943bed56911ade8f19a708ad, 162 of 162, the merged src/ is tree 6dc567162a491ad9379b1c149f9a9d7afd8888f5
- 2026-12-25 14:30 PASSED: campaign/lap2-19 at 24c358f259de6877bc84af80440a5d6b2d07c101, merged with master 377fd708f7bd4b3e5957dcbfe3085165aa58a3ed, 157 of 157, the merged src/ is tree ce14c799dd236673359a318f71b46fa63b3fc11b (the tool wrote NOT READY because of e5677df80, 2888f46af and 68c2b999b: they passed in mac-results.md, are plain moves for logic.py, and were judged again only as this lane's results did not name them)
- 2026-12-25 14:33 NEW RUNS AND TOOLS, take them from campaign/win-01: 162 runs now, s102 to s106 are new (signs, effects and glass, onlookers, followers, scraping along peds). They execute 445 more places, most in `Glass.cpp` (99), `ParticleObject.cpp` (98), `Fluff.cpp` (95), `PedAI.cpp` (80) and `PedFight.cpp` (30), and in files split off them. Both maps know them. s102 (signs) is played, but does not count as proof. TWO PLACES THAT s105 EXECUTES ARE NOT USED BY ANY RUN: the condition in `PedLeader.cpp` for a follower who leaves the car, and the 3000 ms wait in `PedFormation.cpp`: no step may rest on them. `logic.py` had a fault (functions that take a reference could count as harmless); it is repaired, and no accepted step has to be undone.
- 2026-12-25 14:12 PASSED: campaign/lap2-19 at c934013ff9 and campaign/mac-pr-05 at d373cef3b2, merged together with master 377fd708f7, 157 of 157
- 2026-12-25 13:50 PASSED: campaign/lap2-19 at c934013ff908dadf7d834512c8adb2d91d4f3875, merged with master 377fd708f7bd4b3e5957dcbfe3085165aa58a3ed, 157 of 157, the merged src/ is tree e459a8908d24df6554cc74646a966bde67c23ea3
- 2026-12-25 13:05 NEW RUNS, take them from campaign/win-01: 157 runs now, s89 to s101 are new (doors, peds run over, smashed objects, bullets, road blocks, adrenaline, open doors, shots, rubbing and meeting, brawls, scene editor, credits, rare menu pages). They execute 1,415 more places, most in `SceneEdit.cpp` (452), `Frontend.cpp` (156), `PedFight.cpp` (94), `Cam.cpp` (78), `Credits.cpp` (70), `Automobile.cpp` (66), `Ped.cpp` (60) and `Fluff.cpp` (57), and in files split off them. Both maps know them. s91 (smashed objects) is played, but does not count as proof yet.
- 2026-12-25 11:49 MUTATION RESULTS for PedType.cpp and the player files: PedType.cpp is done, 81 of its 128 reachable faults are noticed (63%), so it is over the bar. FindPedType (20 of 21), LoadPedData (31 of 43) and LoadPedStats (15 of 21) may be refactored on the replays. FindPedFlag may not (7 of 26 noticed): it needs identical code or replayed lines, like the functions with fewer than 5 tested faults. PlayerAnim.cpp was split off PlayerPed.cpp, which is over the bar too (92 of 150, 61%). ProcessAnimGroups has 3 of 3 noticed, which is under the minimum of 5 tested faults: its other 8 are tested first when the mutation tests start again. Until then its steps need identical code or replayed lines.
- 2026-12-25 11:50 NEW RUNS AND A NEWER MAP, take them from campaign/win-01: 144 runs now. The new ones attack beside peds who lie on the ground, get up, stand or are dead (`floor`), and let passengers change seats to make room for one more (`seats`). They execute 112 more places, most in `PedFight.cpp` (51) and `Vehicle.cpp` (46), and in files split off them. The newer map is that of 7a4464be (lap1-08), used by every branch that contains it.
- 2026-12-25 11:40 PASSED TOGETHER: campaign/lap1-08 at 7a4464beac849e9b0deae3d5b55a86523760c1de, campaign/mac-05 at c8659825fd6a971d87b274948fe6b8a26a4e9b83, campaign/win-02 at 45472512154f37b8de1a0a051ac2b17987c82f17 and campaign/lap2-18 at 874db64eec33a6863e0e4e23adf7d48440f19a76, merged in this order with master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree 49ea6e94bdf9904462bb54d35608931c92d9da11. On the way, not played by itself: lap1-08 + mac-05 is tree b70739ab95828068c7ee0b1a9fb16eec56162b64, + win-02 is tree e2d480126ef9cc151d3d36883992e13aa3f471df. A merge of master into one of these branches needs no new round if its src/ holds nothing but these parts.
- 2026-12-25 11:29 PASSED: campaign/lap2-18 at 874db64eec33a6863e0e4e23adf7d48440f19a76, merged with master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree 8a8b556dd40642f71e82507d444e8598eeb1d6de
- 2026-12-25 11:12 PASSED: campaign/lap1-08 at 7a4464beac and campaign/mac-05 at 83e3a1d202 and campaign/lap2-18 at 874db64eec, merged together with master 2401cf291b, 142 of 142
- 2026-12-25 10:15 READY, take the tools of campaign/win-01: a small struct that carries arguments into a new helper may have `enum` fields, and `step.py` follows it (see "Outside functions" in the playbook). New rule, please read "Executed is not used" there: a line whose result no known run reads needs identical code or a new run. The four door cases of `CarHit.cpp` pass if `GetComponentWorldPosition` and the particles stay in each case and the helper sets `doubleMoney` through a reference: `DamageDoor(this, { CAR_DOOR_LF, COMPONENT_DOOR_FRONT_LEFT, DOOR_FRONT_LEFT }, impulse*impulseMult, doubleMoney);`. With `return true` and `return false` it is refused: no run is known to reach the second one.
- 2026-12-25 00:15 TIP: if `step.py` refuses a helper because the compiler would then swap random-number calls in another line of the same function, first move that other line into a helper of its own, as a step of its own, and then try again. In `WeaponCar.cpp` that kept the order: `ScatterShot` first (7b069b890), then `BleedFromShot` (a91ab6f4a).
- 2026-12-24 23:12 READY, take the tools of campaign/win-01: a split may share up to ten `static` variables through its new header (`extern` there, the definition stays at its place), and a helper that needs a private member or a macro such as `MENU_X` may be a member function (Recipe E, point 2). `step.py` checks both. Take names that nothing else in the program uses.
- 2026-12-24 22:45 SEVERAL RANDOM CALLS IN ONE EXPRESSION no longer close a function, take the tools of campaign/win-01. `step.py` reads from the optimised code whether their order stays the same (`drawn.py`, see "Replayed lines" in the playbook). Keep the expression token by token, in its function or in one new helper; runs have to execute it only if it moves. TRIED: in `CarPreRender.cpp` the rain splash (line 269) cannot move into a helper, the compiler swaps its two calls, and no run executes it; other blocks of that function are free. In `Boat.cpp` the four expressions are switched off by an `#if` in the played build: leave them in `ProcessControl`, everything else there is open; the colour of the splashes passed as a trial.
- 2026-12-24 22:45 `step.py` counts what a new helper gives back: more than two values are refused. For Recipe D, calls that differ in more than one value are refused: use Recipe M. Steps that are already accepted stay.
- 2026-12-24 23:07 PASSED: campaign/lap2-14 at dbf8ee41498561767e7aa3720e3f7d5c96457e1b, merged with master 3c39672163e76173fe1caad9c44a78b0e9db6c04, 142 of 142, the merged src/ is tree 3a6aba4ce5354c0e5dd6c28d0acedf8ddcacfc92
- 2026-12-24 22:57 PASSED: campaign/lap2-14 at dbf8ee4149 and campaign/mac-05 at 4f75e9ce1a, merged together with master 3c39672163, 142 of 142
- 2026-12-24 22:10 TWO OUTPUTS ARE ALLOWED NOW, recipe E, point 4: a helper may write two outer variables that the function uses afterwards (both by reference, or one returned), a buffer to be filled counted as one. Its name has to say its one purpose in full, without "and". Three or more: skip the block. Accepted steps with two outputs stay. Copies that differ in two or three values are recipe M, not D; `RememberFirst` in the PedAttack files stays as it is.
- 2026-12-24 22:14 LESS IS REFUSED BY `logic.py`, take the tools of campaign/win-01: (1) a new helper that is called where the old text had a loop with `if(!f(...)) return false;`, as `IsColumnClear` in `WorldLineOfSightClear.cpp`: the runs of such lines are now followed through the marks of the calls and returns; (2) the name of an array given to a helper, as in `TempColModels.cpp` (`SetRadius`, `SetSurface`): its address never changes, only its elements; (3) `++*count`, `*count += n` and `*count = n` in a helper change what count points to, not count. `*count++` still counts as a change of count, and is no longer taken for `++*count`. Also closed: a value behind a macro that was read too early went unnoticed. All 696 accepted steps with replayed lines were judged again: none is refused newly.
- 2026-12-24 22:14 SPLIT OF `sampman_miles.cpp` WITH A SHARED HEADER MAY BE RETRIED: `#define`, `#include`, `#undef` and `#pragma` lines may stand before the one `#if` around the whole file, if they are the same, in the same order, in the original and every part, and nothing stands after its `#endif`.
- 2026-12-24 22:14 `everyswitch.py`, `switches.py` and `wrapped.py` know the files split off `sampman_miles.cpp` now and compile them with AUDIO_MSS. The "4 broken" of `sampman_milesBanks.cpp` and `sampman_milesChannels.cpp` were a fault of the tool.
- 2026-12-24 22:00 NEW RUNS AND A NEWER MAP, take them from campaign/win-01: 142 runs now. The new ones search the world in cubes, let planes start, land and begin their paths again, bring police helicopters that hover, shoot and are shot down, fill the memory for models, use every position of the cinematic camera and 30 camera modes, draw the collision shapes, and load islands on medium and high. They execute 905 more places, most in `Cam.cpp` (197), `Camera.cpp` (188), `Streaming.cpp` (151), `World.cpp` (82), `Heli.cpp` (74), `Collision.cpp` (45), `AudioLogic.cpp` (33) and `Plane.cpp` (26), and in files split off them. The check still looks at every single line. The newer map is that of master 3c396721, used by every branch that contains it.
- 2026-12-24 21:20 `everyswitch.py` on campaign/lap2-13 at 2e53d7bf (tree 25684c7d): 184 settings, 3489 compilations, nothing broken. Together with campaign/lap1-07 on master 3c396721 the src/ is tree 032ea6c0ed3d38e57a1e4147265033bcf10f3d85, which passed too, so the two can be merged in either order.
- 2026-12-24 21:19 PASSED: campaign/lap1-07 at 239e99d02a and campaign/lap2-13 at 2e53d7bf3c, merged together with master 3c39672163, 133 of 133
- 2026-12-24 21:12 PASSED: campaign/lap2-13 at 2e53d7bf3ca1d7bb3f599be6a51127ad1cd8be45, merged with master 3c39672163e76173fe1caad9c44a78b0e9db6c04, 133 of 133, the merged src/ is tree 25684c7d72c42d36c95c41db7cc819ae5b7f13bd
- 2026-12-24 21:01 RECIPE H, `LiesInReach`: a helper that no run executes may be shared, if only helpers that are shared in the same step call it, in every file and under every `#if`, and one of them runs through each of the files. Everything else stays as it was: the same tokens, the same unoptimised code, no static variable, the full replay.
- 2026-12-24 20:41 CHECKS ARE FAST AGAIN, take the tools of campaign/win-01. Since 5c099ff5 each check read the table of the splits again for every one of 322 files, over a minute in all. It is read once per commit now, and files are read with one `git` process, not one each.
- 2026-12-24 20:41 `CheckForPedsOnGroundToAttack` MAY BE SHARED (recipe H). Lines and calls that no run executes are accepted now if the helper runs through every file that calls it: the unoptimised code of all copies and callers is compared, and stands for them. The copies must first be brought back to one text, and the full replay is still needed.
- 2026-12-24 19:28 NEW IN THE PLAYBOOK, recipe E, point 5: a block or loop whose jumps out are all the same `return <constant>;`, or all a bare `return;`, may be extracted. The helper returns `bool`: true there and false at its end, and the call reads `if(Helper(...)) return <constant>;` or `if(Helper(...)) return;`. No other jump enters or leaves the block, and the compiled code has to be identical, under the other settings too if an `#if` is involved. Replayed lines are not enough: use `--identical`. `CAutomobile::RcbanditCheck1CarWheels` in CarRcbandit.cpp (9.53 to 10.00) may be committed this way, and the drafts that waited for this rule.
- 2026-12-24 19:12 PASSED: campaign/lap2-11 at e6f944c432 and campaign/mac-04 at 05fcebf7bd and campaign/lap1-06 at c3cfe8af3b and campaign/lap2-12 at 6470e1e9e5, merged together with master 363f68f9c2, 133 of 133, the merged src/ is tree 7433386e0ce2485a0dfcf46af778ad18222024da
- 2026-12-24 18:50 PASSED: campaign/lap2-11 at e6f944c432 and campaign/mac-04 at 05fcebf7bd and campaign/lap1-06 at c3cfe8af3b, merged together with master 363f68f9c2, 133 of 133, the merged src/ is tree a53727a110762db989faf940edee0db1974a4401
- 2026-12-24 18:32 PASSED: campaign/lap2-12 at 6470e1e9e5e86cb442cd87f2a389d766804e3c46, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 133 of 133, the merged src/ is tree b3f873b68a61bc7e35b31f5892eef9ef8dc27a6b
- 2026-12-24 19:13 PASSED: campaign/lap2-11 at e6f944c432 and campaign/lap2-12 at 6470e1e9e5, merged together with master 363f68f9c2, 133 of 133
- 2026-12-24 19:13 PASSED: campaign/lap2-11 at e6f944c432 and campaign/lap2-12 at 6470e1e9e5, merged together with master 363f68f9c2, 133 of 133
- 2026-12-24 19:36 NEW: RECIPE H, SHARE A COPIED HELPER (PLAYBOOK). [`copied-helpers.md`](copied-helpers.md) lists every static helper that a split family has more than once: which are true copies that must stay one function, and which only share a name. `step.py` now warns if a step changes one copy and leaves another behind. `series.py open --helper NAME` with several `--file` makes one series over all files that have a copy. For `CheckForPedsOnGroundToAttack` read its row first: 12 of its lines are executed by no run, so sharing it is refused for now.
- 2026-12-24 19:36 `src/audio/sampman_miles.cpp` MAY BE REFACTORED NOW. The played build compiles it to nothing, so `step.py` compares it, and every file split off it, with AUDIO_MSS instead of AUDIO_OAL and the headers in vendor/milessdk. Identical optimised code is the only evidence there, never replayed lines; the file has to compile without errors before the step and stay empty in the played build. The commit's Evidence line names the options. Tried on the real file: a pure extraction passes, a changed operator is refused.
- 2026-12-24 19:03 FEWER FALSE ALARMS in `early.py`, take the tools of campaign/win-01. (1) A function of which every definition in src/ only reads, like `IsDebugOn()`, counts as writing nothing. (2) A store to a plain number by its name does not change something with another name; a store through a pointer or a reference still may. (3) Macros of the file are filled in first, so `MEM(x, y, z) |= 1` counts where it stands. (4) A value that is copied by the next call before anything can write is safe. `replayed.py` now also gives the reason of `logic.py`, not only "it is not certain".
- 2026-12-24 18:40 TWO GAPS CLOSED in `replayed.py`, for HudDraw.cpp: an inner `#if` that is off no longer makes the branch around it count as half compiled, and a line in a branch that the build is known to compile counts like any other line. Tried on CHud::Draw at 6470e1e9: `if (HasCrossHair(WeaponType))` with the helper in its own `#ifdef GTA_PC` passes with the 13 runs, and the logic is the same. Both gaps were there with a correct table of switches, too.
- 2026-12-24 18:40 SECOND RULE in `early.py`: a step with replayed lines is also refused if a helper gets a value that the old text did not read on every way: `a->b` with an `a` that may be nil, an index, a division, a call. It passes if the same pointer was read or tested before the call, or is read in any case after it. All earlier steps are judged: none has to be undone.
- 2026-12-24 18:40 DELETE `build/switches-*.json` IF IT HAS 8 BYTES (the right one has about 72 KB). A test could write an empty table there, and then `replayed.py` refused steps that it should accept. Take the tools of campaign/win-01, delete the file, and try again the steps that `replayed.py` refused since then. Nothing was accepted wrongly.
- 2026-12-24 18:05 NEW CHECK in `logic.py`, take the tools of campaign/win-01: A helper reads its arguments once, at the call. If the old text read a member, a global, an array element or something behind a pointer or reference later, or anew in each round of a loop, and anything in between can write (a store that is not to a plain local variable, or a call that is not known to write nothing), the step is refused as "replayed lines". Give the helper the object instead (`Use(a)` and `a->b` inside), or let it build the value where it was built (`CColLine(p, q)` inside the loop, from `p` and `q` by reference). Identical code still passes. All steps so far with replayed lines are judged: none has to be undone.
- 2026-12-24 17:37 `replayed.py` ACCEPTS MORE, take the tools of campaign/win-01: one-line loops whose body is a call, moved into one helper for several places, and both ways of a condition whose text changes, if `logic.py` finds the logic the same. Steps refused with "it is not certain that a run executes it" are worth another try.
- 2026-12-24 17:03 RECIPE E, POINT 5, HAS AN EXCEPTION now: a block with a jump that leaves it may become a helper, with the jump as a `return`, if the jump goes exactly to where the code goes on after the block, no other jump enters or leaves it, and the compiled code is identical (with an `#if`, under the other settings too). Replayed lines are not enough. `step.py` of campaign/win-01 checks this for every `goto`; for a `return` that leaves the block use `--identical`. So the three loops of `CPlayerPed::ProcessWeaponSwitch` in `PlayerControl.cpp` (8.68 to 9.53) may be committed, if `step.py` finds the code identical, also with `VC_PED_PORTS` on where a loop stands inside that `#if`.
- 2026-12-24 16:35 NEW RUNS AND A NEWER MAP, take them from campaign/win-01: 133 runs now, with the ambulance mission of the story script and the computation of cull zones. The newer map is that of master 363f68f9, used by every branch that contains it.
- 2026-12-24 16:13 `#if` CHECK REPAIRED, take the tools of campaign/win-01 before trying helpers inside an `#if`: an older `#endif` right above could be taken for the new one, and the step was refused with "is outside the changed functions: #endif".
- 2026-12-24 16:13 `everyswitch.py` on campaign/lap2-11 at a33a09ef: 34 compilations, nothing broken, nothing to read.
- 2026-12-24 15:41 PASSED: campaign/lap1-05 at 0f8c2a33c0 and campaign/lap2-11 at a33a09efc3, merged together with master 363f68f9c2, 131 of 131, the merged src/ is tree f28ba0c67d0944f5023b861840f5d1dc8f3161e3 (with campaign/mac-04 at 05fcebf7bd as well it is fdca8394097dca9d56428bfa08a3e81f672edb1d, which passed at 15:28)
- 2026-12-24 15:39 A HELPER INSIDE ITS OWN #if IS ACCEPTED NOW, take the tools of campaign/win-01 (`wrapped.py`): `#ifdef X`, new `static` helpers, `#endif` outside functions, if everything that uses them stands under exactly the same conditions. No `#else`, `#define`, declaration or older function in between. The other settings of the switches are compared as well. Where the normal build leaves the helper out, as with `VC_PED_PORTS`, its code has to be identical with the switch on: no run plays it. In `PedDamage.cpp`, InflictDamage, two helpers passed that way: the last `if` about driverOfVeh, and the loop over the passengers. Taking out the block about `IsCar()`, or the condition with FindPlayerVehicle, gave other code.
- 2026-12-24 15:24 NEW CHECK, take the tools of campaign/win-01: `replayed.py` also compares the logic of old and new (`logic.py`, works without a compiler) and refuses a step where it is not certainly the same. A step that only this check refuses may still pass with identical code. The comparison by hand of conditions replaced by an existing helper is no longer needed.
- 2026-12-24 15:28 PASSED: campaign/lap1-05 at 0f8c2a33c0 and campaign/mac-04 at 05fcebf7bd and campaign/lap2-11 at a33a09efc3, merged together with master 363f68f9c2, 131 of 131, the merged src/ is tree fdca8394097dca9d56428bfa08a3e81f672edb1d
- 2026-12-24 15:17 PASSED: campaign/lap2-11 at a33a09efc31e0c77a4a26493c2b36740b2fb47dd, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 131 of 131, the merged src/ is tree 479ab37485157391252524a8872407adf9dfe7b6
- 2026-12-24 14:05 NEW RUNS: 131 now, with arrests and deaths, cameras of scripts, roofs, garages, the cinematic camera, and saves (s68 to s75). They execute 2,043 more places, most in Garages, Camera, GenericGameStorage, Pools, Script5 and World. Both coverage maps have them: take the newest `tools/` and `docs/refactoring/` from campaign/win-01.
- 2026-12-24 13:50 PASSED: campaign/lap1-05 at 8caa802a66 and campaign/lap2-10 at 546444fd1d and campaign/mac-04 at fe34dac1d5, merged together with master c2588d4d4a, 122 of 122
- 2026-12-24 13:35 PASSED: campaign/lap1-03 at 54e260db32 and campaign/lap2-10 at 546444fd1d, merged together with master c2588d4d4a, 122 of 122; pictures compared; src tree of the merge 9f76052877a6903100de82e6916bfe0b7d1ea28a
- 2026-12-24 13:12 PASSED: campaign/lap2-10 at 546444fd1dec874229bb9d8c877485114f4c0010, merged with master c2588d4d4a3e7a730f4bea400a952972b1e83d62, 122 of 122
- 2026-12-24 12:28 MOVED to mac: these 11 files belong to lane mac now: `src/vehicles/CarUpdate.cpp`, `src/audio/sampman_oal.cpp`, `src/audio/oal/stream.cpp`, `src/animation/FrameUpdate.cpp`, `src/audio/AudioActive.cpp`, `src/extras/debugmenu.cpp`, `src/audio/AudioCollisionSound.cpp`, `src/vehicles/CraneUpdate.cpp`, `src/audio/AudioQueue.cpp`, `src/vehicles/Train.cpp`, `src/vehicles/CranePickUp.cpp`. The files already split off three of them stay yours: `TrainPassengers.cpp`, `TrainRender.cpp`, `TrainTrackFile.cpp`, `CraneMove.cpp` and `AudioReflections.cpp`.
- 2026-12-24 11:05 DRAWING STEPS COUNT ON REPLAYS AGAIN. MERGE campaign/win-01 first. Every replay now also compares, frame by frame, the textures and render states of all 2D and immediate-mode 3D draws and the vertices of 3D effects (shadows, particles, glass, water) with the original. The original plays the same three times, and master b8e6ab6d, campaign/lap2-09 and campaign/mac-04 at d58ff5dc draw the same in all their runs. NOT compared, so these still need identical code or a reader of the difference: models (cars, people, buildings), the settings of shaders, and the trails of bullets (CBulletTraces). The usual rule stays: a run has to execute the changed lines. A build without the newest harness writes no such data, and gate.py now fails it instead of passing it; rounds put the newest harness in by themselves. Two more runs, 122 in all: radar icons on cars, people and objects (s66), and every key asked for (s67: all 192 places of GetIsKeyboardKeyJustDown). Maps measured again.
- 2026-12-24 10:34 PASSED: campaign/lap1-04 at 109e90874a and campaign/lap2-10 at af173848ff and campaign/mac-04 at e933eeb6f7, merged together with master b8e6ab6d70, 120 of 120
- 2026-12-24 08:18 MOVED to lap1, with the parts already split off them: Collision*.cpp and TempColModels.cpp (src/collision); Vehicle*.cpp, Heli.cpp and Plane.cpp (src/vehicles); Population*.cpp (src/peds); PolRadio*.cpp, Radio*.cpp and Music*.cpp (src/audio); MessageInsert.cpp, MessageNumbers.cpp and MessageText.cpp (src/text). Change nothing in them after campaign/lap2-09. Boat*, HeliRender.cpp, Messages.cpp and MessagesClear.cpp stay yours.
- 2026-12-24 10:10 TOOLS, merge campaign/win-01. (1) replayed.py now accepts `return E;` for `if(E) return true; break;` where runs enter that case. Tried on ControllerKeys.cpp: all of GetIsKeyboardKeyDown passes; 42 cases of GetIsKeyboardKeyJustDown are entered by no run, so they still need identical code. (2) New Recipe N for approved never-compiled code, see the playbook. In FrontendButtons.cpp delete only within ProcessButtonPresses: the #ifdef TIDY_UP_PBP at line 118 is in another function and stays, and so does the #define. (3) A correction: since 09:31, the first coverage map also counted the two cheat runs s64, which play otherwise in the coverage build. If you committed a "replayed lines" step since then on a branch that does not contain master b8e6ab6d, the next round checks it again by itself.
- 2026-12-24 09:42 MAPS AND step.py. (1) MERGE campaign/win-01 AGAIN: in the newer map of 09:31 the three runs through the menu's pages did not count, as the clang build rounds one drawing otherwise; the original built with clang does exactly the same, so they count now. With one more run (everything scripts put on the screen and the radar: Hud, Messages, Radar, Pager), 54,076 places are in runs that count, before 51,524. (2) On Windows, step.py now compares the compiled code of every step that touches no header, also for ready functions; where it is the same, the commit says so and is not marked "Replay: pending". (3) Recipe G: `if(E) return true; break;` may become `return E;`, see the conditions there. Drawing steps still do not count on replays.
- 2026-12-24 09:25 MORE RUNS, AND A CORRECTION. (1) Seven more runs, 119 in all: every page of the menu, binding every key, playing with every key and button, the cheats. They execute 3,155 more places (48,522 to 51,677 of 78,806), most of them in Frontend and ControllerConfig; both coverage maps have them. (2) Correction of the line of 07:56: its planted wrong render state changed nothing on the screen, as the icon is drawn that way anyway, so it proved nothing. New faults (a wrong texture filter, wrong fog, a wrong weapon picture) really were missed by the trace. Replays can now compare textures and render states too, but this is still being tried on the original and on three versions: UNTIL A LINE HERE SAYS SO, DRAWING STEPS DO NOT COUNT ON REPLAYS and the rule of 07:56 stays.
- 2026-12-24 07:56 DOES A REPLAY NOTICE A WRONG 2D DRAWING? Tested with four planted faults in Hud.cpp, one run each. Noticed in every frame: the money text one pixel to the right, and its colour off by 1 of 255. NOT noticed: another weapon's picture in the same place, and a wrong render state (transparency off). So a trace proves positions, sizes, colours and the order of the drawings, but neither the texture nor RwRenderStateSet. For HudDraw.cpp and every other file that draws: steps that move or change the choice of a sprite or texture, or a render state, or the order of a state and a drawing, need identical code (identical.py) or stay undone; steps about texts, numbers, rectangles and colours can count on the replay where a run executes the line.
- 2026-12-24 08:18 NOT READY: campaign/lap2-08 at 0915da01bbe5970a8c573de8a8c4e6f922d68e8e passed 112 of 112, but holds the commits to undo above or below this line
- 2026-12-24 08:18 PLAYED, BUT NOT READY: campaign/lap2-08 at 0915da01bb and campaign/mac-04 at d58ff5dcc5, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 08:08 FAILED: undo 239413fd86a362c0016154dd2dcc1178271e0600, refused: replayed lines, but no run that counts executes them, and the compiled code differs
- 2026-12-24 08:08 FAILED: undo 32e3e8c7d1e6354f825bae0644e5eb8e8a1786be, refused: replayed lines, but no run that counts executes them, and the compiled code differs
- 2026-12-24 07:42 UNBROKEN BLOCKS: replayed.py accepts each line of a block that moved unchanged into a new helper, also a single `continue;` or `}while(cont);`. The block must have stood in the old function once and unbroken, no jump may leave it, one call (`Help(...);` or `x = Help(...);`) must stand in its place, keep the brackets of an `if` around it, and nothing else in the function may change except declarations without a value at its top. So one block for each step. Each line still has to be measured. The helper may begin with such declarations and end with a `return`. Tried on PathLinks.cpp at 4d23a514 (the search for nearestId): accepted, refused before. Merge campaign/win-01
- 2026-12-24 07:39 step.py now refuses a new function that sets its own copy of a variable (declared again in it) while the caller still reads the old one (the colPoint case). All 3529 steps of all lanes were searched: no accepted step loses a value. Merge campaign/win-01
- 2026-12-24 07:39 switches.py is in campaign/win-01 and runs with Python 3.7 too. At 4d23a514 it names only the two known files, ShadowsEntity.cpp and PedModelInfo.cpp. Still to do: unbroken blocks moved into a helper (PathLinks.cpp), and whether a replay notices a wrong 2D drawing
- 2026-12-24 07:36 PASSED: campaign/lap2-09 at 4d23a5141060222cbd75d99be09b35d7a7f36852, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 07:27 PASSED: campaign/lap2-09 at 4d23a51410 and campaign/mac-04 at 3767db9ff9, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 07:06 CHECKED: the undone steps in campaign/lap2-09 at 4d23a514. What is left in CarRender rests on measured lines (100 runs, 6 for the middle wheels, 3 for the Dodo). What is left in WeaponImpact does too: both calls AddSparks(point, 16) replace loops whose bodies 18 and 17 runs executed. The four new steps with replayed lines (b0c27f71, 94e20832, c7593dcc, 62726e37) hold as well. lap2-08 is left out, lap2-09 takes its place
- 2026-12-24 06:37 Clang build of campaign/lap2-08 at 0915da01: all ten boat runs (s10, s11, s25) reach the end, and so do the other 102. They play as the original's baseline does, apart from runs that master's clang build plays otherwise too; two runs differed once (s3_seed3, s31_seed1) and not in 6 and 4 repeats
- 2026-12-24 06:24 replayed.py reads functions with `#if` now. At master b8e6ab6d all seven that you named can be read: CPed::Fight, CPed::CollideWithPed, CPed::SetObjective, CPlayerPed::ProcessPlayerWeapon, CPhysical::ApplyCollisionAlt, CPopulation::ManagePopulation and CBoat::ProcessControl. A changed line inside an `#if` counts only if that very line was measured. Merge campaign/win-01 to get it
- 2026-12-24 06:24 NOT PROVEN: undo, the newest first, 95b67f195681024a4b5e4cb6685680a0df9e3e62 and ae985a5828928b15f60b8b307ab332dee9e37d46 (CarRender, CAutomobile::Render): the front wheels of the Rhino are never drawn in a run that counts. No fault is known and all runs passed, but the proof is missing: the lines are executed by no run of the new measurement of master, or only by runs that the coverage build plays otherwise than the game's build. The compiled code differs as well. Undo it in your newest branch that is not frozen, or do it again so that the code stays identical
- 2026-12-24 06:24 NOT PROVEN: undo 182393b354716537c0cc555d9fab584bba8f9d00 (WeaponImpact, CWeapon::DoBulletImpact, the AddSparks with 8), 239413fd86a362c0016154dd2dcc1178271e0600 (VehicleDamage, MakeOccupantsFlee, the passengers) and 32e3e8c7d1e6354f825bae0644e5eb8e8a1786be (PedFightStrike, CPed::FightStrike, `unk2 = 101`). No fault is known and all runs passed, but the proof is missing: the lines are executed by no run of the new measurement of master, or only by runs that the coverage build plays otherwise than the game's build. The compiled code differs as well. Undo it in your newest branch that is not frozen, or do it again so that the code stays identical
- 2026-12-24 06:20 REPAIRED in campaign/lap2-08 at 0915da01: the six helpers that got a variable that may be unset by value (0366c9f1, d51b78c1, 4e891af2, c354ca24, db8a1d2d, 1ad93c13) are undone or changed there. The "undo 0366c9f1" line below is done with that
- 2026-12-24 06:42 PASSED: campaign/lap2-07 at 7dae04fc083120c44d883b309411a1b7ed1bdc13, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 06:32 PASSED: campaign/lap2-07 at 7dae04fc08 and campaign/mac-04 at dafd4874e9, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 05:37 FAULT IN MASTER: undo 0366c9f135205646e72370fe1797ad11fa2abacc (PedEnterCar, CPed::SetEnterCar) in your newest branch that is not frozen; frozen branches stay as they are. For a boat `door` is never set. The old condition read it only with a door flag; the new helper CannotEnterCar gets it handed over always, which is undefined behaviour: built with clang, the game crashes when the player enters a boat. If the revert conflicts, keep `doorFlag && !car->IsDoorReady(door) && !car->IsDoorFullyOpen(door)` as a condition of its own in SetEnterCar and leave `door` out of the helper. The Windows code is identical, so the check could not see it
- 2026-12-24 04:09 PASSED: campaign/lap2-07 at 8af7085e8f and campaign/mac-04 at e815e5f42a, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 03:49 PASSED: campaign/lap2-06 at 8d26eb14b0308971aa2a7d1b73cca62b5dde1405, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 03:44 PASSED: campaign/lap2-05 at 30dcccbb76de8f0372d10ea3a0b846fbc881786c, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 03:17 PASSED: campaign/lap2-06 at 8d26eb14b0308971aa2a7d1b73cca62b5dde1405, not by itself, only together with the branch named in the next line, 112 of 112
- 2026-12-24 03:17 PASSED: campaign/lap2-06 at 8d26eb14b0 and campaign/mac-04 at f8f92d53ec, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 02:06 PASSED: campaign/lap2-05 at 30dcccbb76de8f0372d10ea3a0b846fbc881786c, not by itself, only together with the branch named in the next line, 97 of 97
- 2026-12-24 02:06 PASSED: campaign/lap2-05 at 30dcccbb76 and campaign/mac-04 at 578a99d0b4, merged together with master b8e6ab6d70, 97 of 97
- 2026-12-24 01:30 PASSED: campaign/lap2-04 at c88ab694ffdd1010f0b99ce5b4d1c7c7083233f0, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 91 of 91
- 2026-12-24 01:02 PASSED: campaign/lap2-03 at 4c0b9a7751ae5891111d35d37845f26e4566d1da, not by itself, only together with the branch named in the next line, 91 of 91
- 2026-12-24 01:02 PASSED: campaign/lap2-03 at 4c0b9a7751 and campaign/mac-04 at 66d4cb321f, merged together with master b8e6ab6d70, 91 of 91
- 2026-12-24 00:36 PASSED: campaign/lap2-04 at b91f5311663e36dcc765fb6fbff02277799e9ce1, not by itself, only together with the branch named in the next line, 91 of 91
- 2026-12-24 00:36 PASSED: campaign/lap2-04 at b91f531166 and campaign/mac-04 at c4599a92d8, merged together with master b8e6ab6d70, 91 of 91
- 2026-12-23 23:57 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347, merged with master b8e6ab6d (tree 5a9a2ab2), 91 of 91
- 2026-12-24 00:00 PASSED: campaign/lap2-04 at d5358aced930eca1ac1261935c17d7e9b03c3256, not by itself, only together with the branch named in the next line, 91 of 91
- 2026-12-24 00:00 PASSED: campaign/lap2-04 at d5358aced9 and campaign/mac-04 at 94b2f59c19, merged together with master b8e6ab6d70, 91 of 91
- 2026-12-23 23:52 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347, merged with master 85b9ed0b, 91 of 91
- 2026-12-23 23:52 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347 and campaign/lap1-02 at 5973128d, merged together with master 85b9ed0b (tree 5d0be756), 91 of 91
- 2026-12-23 22:24 PASSED: campaign/lap2-03 at 3d6b393726779d1f11876f61906febd228cfb6a7, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 21:47 PASSED: campaign/lap1-02 at 5973128d, campaign/lap2-02 at c9d081a6 and campaign/mac-03 at 7c40afd1, merged together with master d3956e22, 91 of 91
- 2026-12-23 22:12 PASSED: campaign/lap2-03 at 8839c8b0e69d38453d85d9137f4bb1dcb687f26e, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 22:07 PASSED: campaign/lap2-03 at 3a1008fa6d84988a3000a78d68446ee0a0259517, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 21:35 PASSED: campaign/lap2-02 at c9d081a66fb05ce879b0158d74f092a7ae6a3426, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 20:56 PASSED: campaign/lap2-02 at f46e98abed519cf1d3c6c52dff050618e0a23ec4, merged with master 1254fa783c157597a9b0be02d4aba87f5edd0498, 91 of 91
- 2026-12-23 19:53 PASSED: campaign/lap2-02 at e048a2887a51a8ca06a0fea928e50e1f07486591, merged with master 1254fa783c157597a9b0be02d4aba87f5edd0498, 78 of 78
- 2026-12-23 19:48 PASSED: campaign/lap2-02 at 4cebad262ac9e73505c43a5d02c9cbad7f0ccf95, merged with master 1254fa783c157597a9b0be02d4aba87f5edd0498, 78 of 78
- 2026-12-23 19:18 PASSED: campaign/lap2-02 at 8835c8a69d91d7cef84202e0d119935441ddb53a, merged with master 48df617ff22229f9df8b1474925865ed1607bdec, 78 of 78

## Trials, newest first

- 2026-12-25 14:10 NOT IDENTICAL `441a2007b6fefb9145195116c9f21c8c1a4d2e81` Trial, never to be merged: an order with returns in a file of its own: Ped.h may change by the declaration of the one new member function and nothing else
- 2026-12-25 14:05 NOT IDENTICAL `29c7bcb6a836988fd07730efcce9c4f3ab5dc53e` Trial, never to be merged: one order of ProcessObjective in a file of its own: Ped.h may change by the declaration of the one new member function and nothing else

**Splits of files without a mutation score, or with one below 50%, are possible now** (2026-12-23).
Merge `origin/campaign/win-01`; `step.py --recipe S` then compares the compiled code by itself and
commits. Every function and variable of the original must be there exactly once in the resulting
files, with the same code and initial value. Both sides are compiled **without optimisation**, so a
function may be in another file than its callers. It also accepts: a repeated `#define` with exactly
the text it has in the original; an `extern` line with the type of the definition; a small `static`
helper in two files, if it keeps no data. It refuses a moved global with a constructor that uses
other globals, or that other files use before main. The step is still "Replay: pending, sensitive".

**New evidence "replayed lines"** (2026-12-23): where runs execute every line a step changes or adds,
the compiled code need not stay identical. Merge `origin/campaign/win-01`; `step.py` then finds it out
by itself and commits as "Replay: pending, sensitive (replayed lines)". Push those commits soon.
`python tools/refactoring/replayed.py` lists the lines that are not executed. A file under 50% is no
longer closed by that. PLAYBOOK.md, *Replayed lines*, has the rule and its limit.
`identical.py` no longer refuses a header or file for its lambdas or file paths (`CarGen.h`, `re3.cpp`).

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..2e53d7bf3ca1d7bb3f599be6a51127ad1cd8be45` | 128 commits | all 133 runs, merged with 239e99d02a | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..2e53d7bf3ca1d7bb3f599be6a51127ad1cd8be45` | 128 commits | all 133 runs, merged with master only | passed |
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..257f80fb6640fecef7c109dc3f264049893527f3` | 194 commits | all 78 runs, merged with the shared branch only; build | passed |
| `c861c75446e7aedd0ad95a0dda5f4fb8f1ef803a` | split of PedAI.cpp | pure move | passed |
| `644e8a3d68a7278bf44f979ec4ef73aa00b2629e` | split of Automobile.cpp | pure move | passed |
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..257f80fb6640fecef7c109dc3f264049893527f3` | the 42 steps that rest on it | identical code | passed |
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..257f80fb6640fecef7c109dc3f264049893527f3` | 194 commits | all 78 runs, merged with the shared branch only | passed |
| `2211bcb860923b7622fd5adbfb0c9f3b77a5cf77` | the front wings of CAutomobile::VehicleDamage (recipe M) | build and all 78 runs, on its own, merged with 542a3705 and 50882a6a | passed |
| `542a3705bce45c02a59e8a4ff4ca6fa3f0da77b4..6ff0616ec11ff4c6f381106c64f6ce46f5971079` | 184 commits | build and all 78 runs, merged with 542a3705 and 50882a6a | passed |
| `257f80fb6640fecef7c109dc3f264049893527f3..6ff0616ec11ff4c6f381106c64f6ce46f5971079` | 122 of the 126 steps that rest on it | identical code (MSVC 19.44.35215) | passed |
| `bcf7d10df947e0a812d235751cad99293c08ae3f^..9f77a7012892eb17d9920c8bc20045fcac0e3b54` | the four steps in CCrane::Update | identical code (MSVC 19.44.35215) | passed: identical for the four together; one by one the order of additions in an unchanged line (x*x + y*y or y*y + x*x) goes back and forth |
| `0fa2ff1e1e35fee1dfc8f6cfc323c20d8073cc0b..8835c8a69d91d7cef84202e0d119935441ddb53a` | 199 commits | all 78 runs, merged with df99d89b9e | passed |
| `c0761f5546c6c6e2206903ef2f505bfcad49765f..4cebad262ac9e73505c43a5d02c9cbad7f0ccf95` | 67 commits | all 78 runs, merged with a5239741b2 | passed |
| `c0761f5546c6c6e2206903ef2f505bfcad49765f..e048a2887a51a8ca06a0fea928e50e1f07486591` | 92 commits | all 78 runs, merged with 3a2e6e0eaf | passed |
| `e459ead7656f8a315690bb3c600596d120447c55..f46e98abed519cf1d3c6c52dff050618e0a23ec4` | 115 commits | all 91 runs, merged with the shared branch only | passed |
| `ce46a3215fae3f66f3239e5dbbec140fce49cff6..c9d081a66fb05ce879b0158d74f092a7ae6a3426` | 224 commits | all 91 runs, merged with 3f8c912752; s21_seed3 differed once: diverged at frame 1832; again 0 of 20, base 0 of 20 | passed |
| `9c25470b66f0a960c2b9f4abc3685c4f4428c0f4..3a1008fa6d84988a3000a78d68446ee0a0259517` | 317 commits | all 91 runs, merged with the shared branch only | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..8839c8b0e69d38453d85d9137f4bb1dcb687f26e` | 347 commits | all 91 runs, merged with the shared branch only | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..3d6b393726779d1f11876f61906febd228cfb6a7` | 356 commits | all 91 runs, merged with 84b5d586db | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..d5358aced930eca1ac1261935c17d7e9b03c3256` | 217 commits | all 91 runs, merged with 94b2f59c19 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..b91f5311663e36dcc765fb6fbff02277799e9ce1` | 260 commits | all 91 runs, merged with c4599a92d8 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..4c0b9a7751ae5891111d35d37845f26e4566d1da` | 169 commits | all 91 runs, merged with 66d4cb321f | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c88ab694ffdd1010f0b99ce5b4d1c7c7083233f0` | 481 commits | all 91 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..30dcccbb76de8f0372d10ea3a0b846fbc881786c` | 682 commits | all 97 runs, merged with 578a99d0b4 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..8d26eb14b0308971aa2a7d1b73cca62b5dde1405` | 798 commits | all 112 runs, merged with f8f92d53ec | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..30dcccbb76de8f0372d10ea3a0b846fbc881786c` | 682 commits | all 112 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..8d26eb14b0308971aa2a7d1b73cca62b5dde1405` | 798 commits | all 112 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..8af7085e8fa8d5698d9f3781dbe6b2f1aedb9f81` | 862 commits | all 112 runs, merged with e815e5f42a | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..7dae04fc083120c44d883b309411a1b7ed1bdc13` | 976 commits | all 112 runs, merged with dafd4874e9 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..7dae04fc083120c44d883b309411a1b7ed1bdc13` | 976 commits | all 112 runs, merged with master only | passed |
| `182393b354716537c0cc555d9fab584bba8f9d00` | refactor(WeaponImpact): simplify CWeapon::DoBulletImpact | replayed lines, checked again | reverted where it was not proven, by 336d655f; what is left was measured |
| `239413fd86a362c0016154dd2dcc1178271e0600` | refactor(VehicleDamage): simplify MakeOccupantsFlee | replayed lines, checked again | refused: replayed lines, but no run that counts executes them, and the compiled code differs |
| `32e3e8c7d1e6354f825bae0644e5eb8e8a1786be` | refactor(PedFightStrike): simplify CPed::FightStrike | replayed lines, checked again | refused: replayed lines, but no run that counts executes them, and the compiled code differs |
| `95b67f195681024a4b5e4cb6685680a0df9e3e62` | refactor(CarRender): simplify CAutomobile::Render | replayed lines, checked again | reverted where it was not proven, by 5e3bf3ce; what is left was measured |
| `ae985a5828928b15f60b8b307ab332dee9e37d46` | refactor(CarRender): simplify CAutomobile::Render | replayed lines, checked again | reverted where it was not proven, by 5e3bf3ce; what is left was measured |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..4d23a5141060222cbd75d99be09b35d7a7f36852` | 1024 commits | all 112 runs, merged with 3767db9ff9 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..4d23a5141060222cbd75d99be09b35d7a7f36852` | 1024 commits | all 112 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..0915da01bbe5970a8c573de8a8c4e6f922d68e8e` | 998 commits | all 112 runs, merged with d58ff5dcc5 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..af173848ff1eb4ab90f58bb6f1af26bb044c2b2e` | 1082 commits | all 120 runs, merged with 109e90874a, e933eeb6f7 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..546444fd1dec874229bb9d8c877485114f4c0010` | 181 commits | all 122 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..546444fd1dec874229bb9d8c877485114f4c0010` | 181 commits | all 122 runs, merged with 54e260db32 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..546444fd1dec874229bb9d8c877485114f4c0010` | 181 commits | all 122 runs, merged with 8caa802a66, fe34dac1d5 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..a33a09efc31e0c77a4a26493c2b36740b2fb47dd` | 157 commits | all 131 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..a33a09efc31e0c77a4a26493c2b36740b2fb47dd` | 157 commits | all 131 runs, merged with 0f8c2a33c0, 05fcebf7bd | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..a33a09efc31e0c77a4a26493c2b36740b2fb47dd` | 157 commits | all 131 runs, merged with 0f8c2a33c0 | passed |
| `c97d6bb17a774986aa4b09f0af273a34a9ce5b94` | refactor(Fluff): split src/renderer/FluffClocks.cpp, src/renderer/FluffScrollBar.cpp, src/renderer/FluffShared.h off | identical code | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..6470e1e9e5e86cb442cd87f2a389d766804e3c46` | 251 commits | all 133 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..e6f944c432a487f888326e0fd0a23025755cea77` | 244 commits | all 133 runs, merged with 05fcebf7bd, c3cfe8af3b | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..e6f944c432a487f888326e0fd0a23025755cea77` | 244 commits | all 133 runs, merged with 05fcebf7bd, c3cfe8af3b, 6470e1e9e5 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..6470e1e9e5e86cb442cd87f2a389d766804e3c46` | 251 commits | all 133 runs, merged with e6f944c432, 05fcebf7bd, c3cfe8af3b | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..e6f944c432a487f888326e0fd0a23025755cea77` | 244 commits | all 133 runs, merged with 6470e1e9e5 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..6470e1e9e5e86cb442cd87f2a389d766804e3c46` | 251 commits | all 133 runs, merged with e6f944c432 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..dbf8ee41498561767e7aa3720e3f7d5c96457e1b` | 222 commits | all 142 runs, merged with 4f75e9ce1a | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..dbf8ee41498561767e7aa3720e3f7d5c96457e1b` | 222 commits | all 142 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..874db64eec33a6863e0e4e23adf7d48440f19a76` | 17 commits | all 142 runs, merged with 7a4464beac, 83e3a1d202 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..874db64eec33a6863e0e4e23adf7d48440f19a76` | 17 commits | all 142 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c934013ff908dadf7d834512c8adb2d91d4f3875` | 35 commits | all 157 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c934013ff908dadf7d834512c8adb2d91d4f3875` | 35 commits | all 157 runs, merged with d373cef3b2 | passed |
| `16b10f6c8a21c6cceccaf9f2545a67fad1dc8c5b` | refactor(Renderer): simplify CRenderer::SetupBigBuildingVisibility | identical code | passed |
| `06a5711fda7a86ae73d3802392b2c1a49f1b2d87` | refactor(Garages): simplify CGarage::RemoveCarsBlockingDoorNotInside | identical code | passed |
| `0238bcad7ca151f2484c84b43f6340bceee3948f` | refactor(Renderer): simplify RenderBuildingsWithoutRoads | identical code | passed |
| `3a2c2929421b87add2a3efdd924699952e4ee9fb` | refactor(Script5): simplify CRunningScript::DoDeatharrestCheck | identical code | passed |
| `9f4f17177026a53aa4fb78030e997095d72c2d23` | refactor(PolRadio): simplify cAudioManager::SetupCrimeReport | identical code | passed |
| `3f5df285d087e779157d8eb85766fc5a67b2bf54` | refactor(CranePickUp): simplify CCrane::FindCarInSectorList | identical code | passed |
| `0c4334550b39c03d2fca73586d2d32ae360ea4e1` | refactor(EventList): simplify CEventList::RegisterEvent | identical code | passed |
| `efa57751f9fcb70da157a1452f31efdbcea6340e` | refactor(RwHelper): simplify CameraSize | identical code | passed |
| `b603aac1044329479d42773ed3416c6b84997048` | refactor(AudioActive): simplify cAudioManager::ProcessActiveQueues | identical code | passed |
| `d206d3622ab65b5ddb5aaf17f7ec3e4f4ea838f7` | refactor(CraneUpdate): simplify CCrane::Update | identical code | passed |
| `a0b0575a69a877a9371259fb05dd7f27356fa04c` | refactor(Clouds): simplify CClouds::Render | identical code | passed |
| `d31e78c7841fdf5b72ddc30eff64431d9c3bcf96` | refactor(VehicleModelInfo): simplify CVehicleModelInfo::PreprocessHierarchy | identical code | passed |
| `0710e41667364d2ab46fd0ed1e249485e8ac831f` | refactor(Weather): simplify UpdateRain | identical code | passed |
| `82484911c985fd4ec22f87b52a093db28b03ca41` | refactor(Script5): simplify CTheScripts::UpdateObjectIndices | identical code | passed |
| `d5d11c5a8dd0d40589203510c6039b76a829d154` | refactor(Renderer): simplify CRenderer::ScanWorld | identical code | passed |
| `2b63f5dea5681858871d3bda84af8670045f3653` | refactor(ParticleRender): simplify CParticle::Render | identical code | passed |
| `7d7eb765f7c692ba894c212be94fb48f1476ba98` | refactor(RadioStation): simplify cMusicManager::GetNextCarTuning | identical code | passed |
| `811351b616c9ad2a6944bae0818277b267cab3de` | refactor(AnimManager): simplify ReadSequence | identical code | passed |
| `1e1e1fd790c78def49fe5db566d4d5cd7d7adf00` | refactor(Script): simplify CTheScripts::Process | identical code | passed |
| `e4c66d9e5e5ed64b677064cd3c5d6cdf8c27b87e` | refactor(RadioDisplay): simplify cMusicManager::DisplayRadioStationName | identical code | passed |
| `1d022ab2cf586cd60c6cba32a7e8f23c40b7e767` | refactor(RwHelper): simplify CameraSize | identical code | passed |
| `6b7a2583ea8519ac393e38292f0aed19ef9f3c4b` | refactor(CollisionTestLine): simplify CCollision::TestVerticalLineBox | identical code | passed |
| `382c87522b6b1822a544a7ee0e1b57efdad600fa` | refactor(CollisionTestLine): simplify CCollision::TestLineBox | identical code | passed |
| `d0ae6fd3b96460dad66b8a5587fabc1b4a24cce2` | refactor(AudioLogicScriptObject): simplify cAudioManager::ProcessOneShotScriptObject | identical code | passed |
| `a8d92d34a87c0f2564af2e3c430796b27760b6e2` | refactor(ScriptCommands100): simplify CRunningScript::ProcessCommands100To199 | identical code | passed |
| `457edf9b2de72448fa14fc4ab81ae367c939b3aa` | refactor(GaragesDoors): simplify CGarage::RefreshDoorPointers | identical code | passed |
| `a875c66590702e7e3f0bac63d1fc244d9f93eb77` | refactor(GaragesDoors): simplify CGarage::FindDoorsEntitiesSectorList | identical code | passed |
| `664e5f3a649a3becf56140133babbe3e54974b51` | refactor(GaragesTest): simplify CGarage::IsAnyOtherCarTouchingGarage | identical code | passed |
| `87071465949ea57dcba5641d68da4dbf8f329cee` | refactor(SpecialFXMarkers): simplify C3dMarkers::PlaceMarker | identical code | passed |
| `2c3bad31b832865106c2635af951a393f52b6500` | refactor(Script5): simplify CTheScripts::ClearSpaceForMissionEntity | identical code | passed |
| `27f89e218009cdf6581a96c3fa4ad107a8929e1b` | refactor(GaragesTest): simplify CGarage::CountCarsWithCenterPointWithinGarage | identical code | passed |
| `afe0489f82e8faf766280806daf63d4441a7eb84` | refactor(GaragesTest): simplify CGarage::IsStaticPlayerCarEntirelyInside | identical code | passed |
| `5d77bdebae88f8e3f93fcef0eb50b7018c66a9c7` | refactor(GaragesDoors): simplify CGarage::RefreshDoorPointers | identical code | passed |
| `60f9b649522265890c43e05557938472b8924e58` | refactor(SpecialFXMarkers): simplify C3dMarkers::PlaceMarker | identical code | passed |
| `8129b3552b621ca04df33699ff30449928ec3bdc` | refactor(GaragesTest): simplify CGarage::IsAnyCarBlockingDoor | identical code | passed |
| `842696a62f01ba791841525b66b284ade580a59f` | refactor(Clouds): simplify CClouds::Render | identical code | passed |
| `4f75e9ce1ab240c625bbdd15ae2b01c6984ed59a` | refactor(events): simplify HandlePadButtonUp | identical code | passed |
| `7b3cacb04b93f1cf645730bf6a03e55db014ace1` | refactor(Script4World): simplify CTheScripts::AddToInvisibilitySwapArray | identical code | passed |
| `69e169e2a627efda82e30106fee44ad5ad255452` | refactor(Weather): simplify CWeather::RenderRainStreaks | identical code | passed |
| `4426dbffcce99045095719bf8e08e0e830b239c4` | refactor(Train): simplify CTrain::ProcessControl | identical code | passed |
| `830c94d1069a8dfe3350beec4ecdb28a85a48e80` | refactor(Script4World): simplify CTheScripts::AddToInvisibilitySwapArray | identical code | passed |
| `dcf3e82bebc1f6efbeb7172f99cf8435677e019a` | refactor(Weather): simplify UpdateRain | identical code | passed |
| `e46126c211807da267a739d8d5abc7ad69b714bb` | refactor(ParticleAdd): simplify CEntity::AddSteamsFromGround | identical code | passed |
| `1f5a00982ac7e13370bfb7adaacf51961e853c6f` | refactor(WaterLevelWaves): simplify CWaterLevel::AllocateBoatWakeArray | identical code | passed |
| `746607689c3ed015eb67a74ee8cb37b466a753bb` | refactor(SpecialFX): simplify CMotionBlurStreaks::RegisterStreak | identical code | passed |
| `676d3c5bf94a16fb2434de8a00c5a4fd48e2eab5` | refactor(AudioLogicWorld): simplify cAudioManager::ProcessProjectiles | identical code | passed |
| `06ca327403b32cbd0f605d5bc69dc2647f85978d` | refactor(Train): simplify ProcessTrainAnnouncements | identical code | passed |
| `1f6b062b77d09670ddc8dfa3dcf3c7bdf0be14ae` | refactor(stream): split src/audio/oal/StreamPlayback.cpp off | identical code | passed |
| `eabcbfa988ec8954b2809287df76f3968dfd4694` | refactor(sampman_oal): simplify cSampleManager::SetCurrent3DProvider | identical code | passed |
| `f6104e65a7488a39f6accfd0431b1cfda6d1e601` | refactor(FrameUpdate): simplify FrameUpdateCallBackWith3dVelocityExtractionNonSkinned | identical code | passed |
| `3b62863fe6a1ce038c394036015adf4d548f28e4` | refactor(Script5Locate): simplify CRunningScript::LocatePlayerCommand | identical code | passed |
| `51fc621ff0d298fa8dd391d935d4eba3d56e3643` | refactor(Script5Collective): simplify CRunningScript::LocateCollectiveCommand | identical code | passed |
| `7c4f3aa23b5a2d57f6017f4b190b1955066af768` | refactor(Script5Collective): simplify CRunningScript::LocateCollectiveCommand | identical code | passed |
| `8200b95064c3f58453546caca0adf2219f7a4d10` | refactor(Script5Collective): simplify CRunningScript::LocateCollectiveCharCommand | identical code | passed |
| `273407962b28e9256bec95f75c9589d5e99be56b` | refactor(Script5Locate): simplify CRunningScript::LocateCharCommand | identical code | passed |
| `0536fb0fd3ab7e13bea24a05e6fd1a8b15b014d8` | refactor(AudioLogicScriptPlaces): simplify cAudioManager::ProcessPornCinema | identical code | passed |
| `83e3a1d20248a47326f191e602770043018ac25d` | refactor(FrameUpdate): simplify FrameUpdateCallBackNonSkinned | identical code | passed |
| `6c9b6fbe7d29485188af4934f99ffebb43023065` | refactor(Renderer): simplify CRenderer::RenderRoads | identical code | passed |
| `218551289aa051bb8618214df2a95b3a8a598e20` | refactor(CarCtrlSteer): simplify FindSpeedMultiplierForDrivingStyle | identical code | passed |
| `d3dbd9159765e50bb030540008717a438832d4d4` | refactor(events): simplify HandleKeyDown | identical code | passed |
| `4df2b7a739998a71355dece5b0b9dae4969d8c15` | refactor(Script5Locate): simplify CRunningScript::LocateCarCommand | identical code | passed |
| `2ce519d833d233cd594aadbc8a6540a847e7a7ce` | refactor(Script5Collective): simplify CTheScripts::SetObjectiveForAllPedsInCollective | identical code | passed |
| `cde03d84d06647654c4e4a1f45faf4dd3f14d500` | refactor(ScriptCommands100): simplify CRunningScript::ProcessCommands100To199 | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..24c358f259de6877bc84af80440a5d6b2d07c101` | 258 commits | all 157 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..b9b9db8d85cefd8202f0be59fe5dd8eedaf52ed9` | 25 commits | all 162 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..b9b9db8d85cefd8202f0be59fe5dd8eedaf52ed9` | 25 commits | all 162 runs, merged with 3d16d0dbf6 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..b9b9db8d85cefd8202f0be59fe5dd8eedaf52ed9` | 25 commits | all 165 runs, merged with 3d16d0dbf6, 3a3d694838 | passed |
| `68a50292d6e03f797f237b21ba19201526f5c8fa` | refactor(sampman_miles): split src/audio/sampman_milesMP3.h, src/audio/sampman_milesStreams.cpp off | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..1e2cc70148c65b70ff8d7b2cabe09cbc8ac349d2` | 217 commits | all 167 runs, merged with f0a5c69678, ec6499cea3 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..ea44444d7ba3980205365ccdcd5a759081cca0b7` | 463 commits | all 170 runs, merged with master only | passed |
| `740817210ea31fe3a10dbb863112f34cd6f24e1b` | refactor(CarPreRender): simplify CAutomobile::PreRender | text and compiled code | passed: the same code with MoveHeadLights put back, see weak-proofs.csv; first refused |
| `45472512154f37b8de1a0a051ac2b17987c82f17..76433d11a8e404768089be0a4075f0ac30600ca1` | 500 commits | all 172 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..016994ad1309be78af965a0e9860b9c81b5acbe2` | 565 commits | all 174 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..2ef3252887faf88035ef66d109d490bee660b595` | 131 commits | all 176 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..2ef3252887faf88035ef66d109d490bee660b595` | 131 commits | all 176 runs, merged with 263a14f041 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..2ef3252887faf88035ef66d109d490bee660b595` | 131 commits | all 176 runs, merged with 4359fdbc10 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..28d07072bf2c524e46914381e2ab81bbe6ab5353` | 201 commits | all 177 runs, merged with 4359fdbc10 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..daf10e3d5830b884500231a0398763bb03e07aa2` | 237 commits | all 177 runs, merged with efb6f1fbff | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..ad5f3fc364a1ae569d1e3e75e845de7c07faf698` | 292 commits | all 177 runs, merged with d4260dfec8 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..08d0240c1e4d0154be1f00eedc2539dcb8762c38` | 532 commits | all 180 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..02993bcfe36dff2d48d4afa3a9acd7ef85b3a83f` | 132 commits | all 181 runs, merged with b3c0a70c89 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..059f8d714d598061deabc550e9daf7093651ab4b` | 387 commits | all 183 runs, merged with 49aa58a93e | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..b621456e6be276d5f85f30d6674f0b36754b5ca8` | 503 commits | all 183 runs, merged with d6ffff3dfd; s81_seed1 differed once: state otherwise at frame 1 (shadows); again 0 of 20, base 0 of 20 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..5c6ee59f0e529ebf0eb0ec0a865470b94cd5a600` | 106 commits | all 183 runs, merged with 0204cccc2d | passed |
| `77193124f383a3a6583e467f10f24b284c99c243` | refactor(CarAI): split src/control/CarAIOccupants.cpp off | identical code | passed |
| `43effe45097c8d977fc872c3eaa148448355ae1c` | refactor(CarAI): split src/control/CarAIWanted.cpp off | identical code | passed |
| `d5fd39ca312f78bd27e90ae35b359a45b2a64dbc` | refactor(CarAI): split src/control/CarAISiren.cpp off | identical code | passed |
| `b156be7bdcbd1584ce98dccfadab70318ea4aa8c` | refactor(CarAI): split src/control/CarAIChase.cpp, src/control/CarAIChase.h off | identical code | passed |
| `7cb318b9902b8dcfa39de03df1e64186e5e0fd74` | refactor(CarAI): split src/control/CarAIDestination.cpp, src/control/CarAIDestination.h off | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..f274c777ea4366958498fd6db1716847324d7237` | 382 commits | all 188 runs, merged with master only | passed |
| `bf43dcaf765bf027ae717b1d71d2f574f985f895` | refactor(CopPed): split src/peds/CopPursuit.cpp off | identical code | passed |
| `dafb55dae28f281c329fe1da98da312ec74a2700` | refactor(CopPed): split src/peds/CopControl.cpp off | identical code | passed |
| `5c0521cb9f5b6f09e91f11dc552ff4c76434f622` | refactor(CopPed): split src/peds/CopAI.cpp off | identical code | passed |
| `59edca5ac0f97f9a069dc1e05bf79dc4df1b4a46` | refactor(Pickups): split src/control/PacManPickups.cpp off | identical code | passed |
| `e768d27d4e62c78a48405c7bd91e698c5ae08512` | refactor(Pickups): split src/control/PickupEffects.cpp off | identical code | passed |
| `c04c7d4537526d9057fd648279ddb7fcbcb68ed2` | refactor(Pickups): split src/control/Pickup.cpp off | identical code | passed |
| `f534265e23eecda723a4c99c640aff8c3aa279f2` | refactor(CivilianPed): split src/peds/CivilianAI.cpp off | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..b1f379b5faaa4578b01f60f32400c2fed4920086` | 453 commits | all 188 runs, merged with master only | passed |
| `11a65d3a0b2c2c2e30a765b9c2f0aae73e63c048` | refactor(FluffMessages): split src/renderer/FluffAdverts.cpp, src/renderer/FluffAdverts.h off | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..c8993dd5c3ee8e4783eb056302b9d98d992ea2b6` | 499 commits | all 188 runs, merged with master only | passed |
| `308b497c8b3f4af74fd3a95bf5565b3c6d08326a` | refactor(PickupEffects): split src/control/PickupText.cpp off | identical code | passed |
| `cb31467432b1941ab122a8a95b8ff532daf4364e` | refactor(Pickup): split src/control/PickupObject.cpp off | identical code | passed |
| `98e4cf9a4a0d467eb9deb2ad4c02ad9628ec16c9` | refactor(PhysicalSectorList): split src/entities/PhysicalMovable.cpp, src/entities/PhysicalMovable.h off | identical code | passed |
| `637e64d63adf8535f799612bf81950e959923668` | refactor(PedFightHit): split src/peds/PedFightHitRunning.cpp, src/peds/PedFightHitRunning.h off | identical code | passed |
| `3c296ca1d56a7a0dab553b9da7e3af919fc4baed` | refactor(Shadows): split src/renderer/ShadowsStore.cpp off | identical code | passed |
| `c66e87aeff6728eb8f4a5068db2f60ed819202b1` | refactor(Darkel): split src/control/DarkelStart.cpp off | identical code | passed |
| `9b275965dc8035bbe47e7dda18967a35253060cf` | refactor(PedInvestigate): split src/peds/PedInvestigateEvent.cpp off | identical code | passed |
| `a35dfcc73e0f9e93996155a01b9c9adab811c22b` | refactor(StreamingLoad): split src/core/StreamingLoadAll.cpp off | identical code | passed |
| `e5c8b615fdd28c60844a1a62ed35d6fb005ec97e` | refactor(CopAI): split src/peds/CopPatrol.cpp, src/peds/CopPatrol.h off | identical code | passed |
| `e0be5ea688182004bd3b519cd6f69d9993c3d743` | refactor(PathNodes): split src/control/PathCarCreation.cpp off | identical code | passed |
| `b7a0499c2a646033bd66fdb26aeb54759e5ab8b8` | refactor(ReplayPlayback): split src/control/ReplayInterpolation.cpp off | identical code | passed |
| `eb0b1ba953ca99822623af796a17afb875074daf` | refactor(CameraProcess): split src/core/CameraPs2Transition.cpp, src/core/CameraPs2Transition.h off | identical code | passed |
| `2da041a831da08c5a7e1d16d9d329d6b765d1cb2` | refactor(eax-util): split src/audio/eax/eax-range.cpp off | identical code | passed |
| `c7beb63c0ad6c660a19b7bf2b71088b67cedb076` | refactor(Pickups): split src/control/PickupGoods.cpp off | identical code | passed |
| `3e72087ae0872a9f023cc99d86a35998581bd127` | refactor(CamPed): split src/core/CamFollowPed.cpp off | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..f57f8c30ada9f132d6e84f151fc3cf8bb9eaab2e` | 776 commits | all 188 runs, merged with master only | passed |
| `71372a37f843cc34c0077e37270926ee488e248e` | refactor(PedPhysics): simplify CPed::ProcessBuoyancy | not identical, but MakeRaindrops put back, with /Od /Ob1, not the played build: 1 of 1 files differ after preprocessing, 2 functions probed; src/peds/PedPhysics.cpp: the same with 3 other settings of PC_PARTICLE, VC_PED_PORTS | passed, if its replay does |
| `404ed8e9c9d097fa26eb81b8ce8c1c86d60192d6` | refactor(PedPhysics): simplify CPed::ProcessBuoyancy | not identical, but nothing has to prove it (unproven.py) | passed, if its replay does |
| `630879dd2d46eff303ea41603573b95cf30cbdb8` | refactor(PedPhysics): simplify CPed::ProcessBuoyancy | not identical, but nothing has to prove it (unproven.py) | passed, if its replay does |
| `46f66220dac3d9174c9bf171a8d95f96070a1efe` | refactor(PedPhysics): simplify CPed::ProcessEntityCollision | not identical, but HurtByLanding put back, with /O1 /Ob1, not the played build: 1 of 1 files differ after preprocessing, 2 functions probed; src/peds/PedPhysics.cpp: the same with 1 other settings of VC_PED_PORTS | passed, if its replay does |
| `2a63f5c16e9bd49ab4872ca4d751d7a4d9bc36a2` | refactor(PedPhysics): simplify CPed::ProcessEntityCollision | not identical, but StandOnGround put back, with /Ob1, not the played build: 1 of 1 files differ after preprocessing, 2 functions probed; src/peds/PedPhysics.cpp: the same with 1 other settings of VC_PED_PORTS | passed, if its replay does |
| `01cde2a121c4667e147a1d7abc385837ff2f62fb` | refactor(PedPhysics): simplify CPed::ProcessEntityCollision | not identical, but StandOnStoredGround put back, with /Ob1, not the played build: 1 of 1 files differ after preprocessing, 2 functions probed; src/peds/PedPhysics.cpp: the same with 1 other settings of VC_PED_PORTS | passed, if its replay does |
| `a44201828d142abd9447962d244c0f73e3f67833` | refactor(Frontend): simplify CMenuManager::Draw | not identical, but runs execute all its 25 changed or added lines | passed, if its replay does |
| `24695778b24ab82ca577615fb055f5fb8cb519b1` | refactor(Frontend): simplify CMenuManager::Draw | not identical, but runs execute all its 57 changed or added lines | passed, if its replay does |
| `52985c5ee2570f36edf19b96a7510126702297ea` | refactor(Frontend): simplify CMenuManager::Draw | not identical, but runs execute all its 57 changed or added lines | passed, if its replay does |
| `26ed7aeb0b4ea89a32950ac7afc036993a867425` | refactor(Frontend): simplify CMenuManager::Draw | not identical, but runs execute all its 21 changed or added lines | passed, if its replay does |
| `a4c2abf0d18255940fba4482c578504f4849ddfc` | refactor(Frontend): simplify CMenuManager::Draw | not identical, but runs execute all its 11 changed or added lines | passed, if its replay does |
| `85df5b1d64c3f89eb04922ee572e1ffaa762c589` | refactor(Frontend): simplify CMenuManager::Draw | not identical, but runs execute all its 17 changed or added lines | passed, if its replay does |
| `2e2233664628e6f47383d17fc14db78644c67b1b` | refactor(PedWaitState): simplify CPed::Wait | not identical, but runs execute all its 19 changed or added lines | passed, if its replay does |
| `35d7850963c8fe39cc3361ecf940aa0dfb263886` | refactor(PedWaitState): simplify CPed::Wait | not identical, but runs execute all its 22 changed or added lines | passed, if its replay does |
| `28c0a6e6ed90205bf6517e1f99bae07accd33cb0` | refactor(PedFlee): simplify CPed::Flee | not identical, but runs execute all its 31 changed or added lines | passed, if its replay does |
| `a835dfca76fa362ebfe70a37813d502f0b7c8256` | refactor(FrontendControllerSetup): simplify FindHoveredPart | not identical, but nothing has to prove it (unproven.py) | passed, if its replay does |
| `8ff070f8959f3386ab4d8d8604f7f0d367bd2c28` | refactor(Frontend): simplify CMenuManager::DrawControllerSetupScreen | not identical, but CMenuManager::StartPageWithName put back, with no other options, not the played build: 1 of 1 files differ after preprocessing, 2 functions probed | passed, if its replay does |
| `34d1ce68ff776309a4414901ba696748720c1584` | refactor(Radar): split src/core/RadarDrawBlips.cpp off | identical code | passed |
| `bf7a62d8285f37859c48d0d9ac1206dfd331fa07` | refactor(EmergencyPed): split src/peds/EmergencyPedMedic.cpp off | identical code | passed |
| `25e28b8ece68d87878ce43a2a214ece3ae4d0b6f` | refactor(PedStartExitCar): split src/peds/PedExitCarRoom.cpp, src/peds/PedExitCarRoom.h off | identical code | passed |
| `86b57faea0e8e04bc7e2e7061934eb4edade4a9e` | refactor(HudDraw): split src/renderer/HudNames.cpp, src/renderer/HudNames.h off | identical code | passed |
| `f2bc58f0c44157b21b163463284aabb2a5551903` | refactor(PedPhysics): simplify CPed::ProcessEntityCollision | identical code | passed |
| `debb4c9e089e0d4f7b347bbd01d40fd1b738b8bf` | refactor(GlassPane): split src/renderer/GlassWindow.cpp off | identical code | passed |
| `2f3d10de6af291ed41aca47a0663a70029b299ac` | refactor(VehicleDamage): split src/vehicles/VehicleInflictDamage.cpp off | identical code | passed |
| `c416773b41813467c153b07db9535ea33e077904` | refactor(PedInCar): simplify CPed::PedSetInCarCB | identical code | passed |
| `5c5b3c6c6103d9d2470202fb1269beec46bd6dd7` | refactor(PedWaitState): simplify CPed::Wait | identical code | passed |
| `1a64522ba2fd385d91da6a66fd1e7036ba5b2fa4` | refactor(Heli): split src/vehicles/HeliCatalina.cpp, src/vehicles/HeliCatalina.h off | identical code | passed |
| `ca25762d601d57307072e41f90b3a3b9dbc115cb` | refactor(Frontend): simplify CMenuManager::DrawControllerSetupScreen | identical code | passed |
| `f86b69df0a8fd528e3c345502cd0a197911c447f` | refactor(Plane): split src/vehicles/PlanePath.cpp, src/vehicles/PlanePath.h off | identical code | passed |
| `bdfa3e623c0e947d008b56c535864396f6ed45d5` | refactor(World): split src/core/WorldGround.cpp off | identical code | passed |
| `cafcf5de71e2f482f24285c70693dc28aca26203` | refactor(ZoneCullIndices): split src/core/ZoneCullHidden.cpp off | identical code | passed |
| `8d7b03a6df8092134b50da5ac9dcbfbf776d0a0d` | refactor(PedFall): simplify CPed::Fall | identical code | passed |
| `38a9175649fa71a7524ff25b8aec737b7c881bc0` | refactor(Ped): simplify InitFlags | identical code | passed |
| `8df14867ed700b3ac2f7f4c6b331c528548efa4d` | refactor(FrontendProcess): simplify CMenuManager::SwitchMenuOnAndOff | identical code | passed |
| `c47e47b2b9482601149af4957c5a6cd920dc3b09` | refactor(Frontend): simplify CMenuManager::PrintMap | identical code | passed |
| `1753a1d3778bb610047e7d861309c507425025dd` | refactor(eax-util): split src/audio/eax/eax-interpolate.cpp off | identical code | passed |
| `1be5369723545d6161be5dc8f4af3d1900cd1384` | refactor(CarAI): split src/control/CarAIMission.cpp, src/control/CarAIMission.h off | identical code | passed |
| `255a4c66deb4843a1c991a67476fad7b713ef728` | refactor(Script4Objects): split src/control/Script4AreaChecks.cpp off | identical code | passed |
| `713991af224d49ef652f63289dad05e778b1f40f` | refactor(Script4Objects): split src/control/Script4ShortPhoneMessages.cpp off | identical code | passed |
| `5565607ad0e14ec095605e722a073aa5174b5769` | refactor(main): split src/core/mainEvents.cpp off | identical code | passed |
| `8afaf3ac664730dba0b627558d38866c31d560bc` | refactor(Frontend): simplify CMenuManager::Process | identical code | passed |
| `a0c41d5c6536489b54aca5638a11b46f38843e09` | refactor(Frontend): simplify CMenuManager::Process | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..5d489129535e8ba81d30870fbbc55836631fedae` | 928 commits | all 188 runs, merged with master only | passed |
