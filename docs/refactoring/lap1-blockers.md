# Lane lap1: what stops the files below 10

As of 31 December, evening. One line per refusal: the file, its score now, its score with the draft, the exact message of the tool, and what would help. The drafts with a name in the last
column are patches in [`lap1-drafts`](lap1-drafts), against the branch that brings this table; none of them is in `src/`.

"None" as help means that no check stands in the way: the draft lowers the score, or there is no idea yet.

## A check or a rule stops a draft that raises the score

| File | Now | With the draft | Message, or rule | What would help | Draft |
|---|---|---|---|---|---|
| `core/FrontendBackground.cpp` | 9.38 | 10 (Recipe D: one function draws the page of the screen in both menus, two equal helpers become one) | "DrawCurrentScreen is gone", also from `logic.py` | a repair of `samewords.py` and `logic.py`: write a static helper out in the old text when the new text has it no longer. The bodies differ in the name of the parameter only | `FrontendBackground.patch` |
| `peds/PedWalkAround.cpp` | 9.66 | 10 (Recipe X: four of the eight places go into a function of their own) | "LocalPosAtOtherCorner is not static, or gives back another type" | a repair of `cppscan.py`: the head of the old function has its `{` in the same line, so the return type in the line above is not read as part of it. A step that only moves the `{` stops in the same way: "outside functions `CVector` became ``" | `PedWalkAround.patch` |
| `peds/PedCollisions.cpp` | 9.84 | 10 (Recipe D: three functions under `#ifdef VC_PED_PORTS` repeat three of the other version) | not asked: the draft takes away three `#ifdef VC_PED_PORTS` with what stands in them, and `guard.py` refuses each directive that is gone | the repair above, and a rule for an `#if` whose whole content goes | `PedCollisions.patch` |
| `core/MenuScreensCustom.cpp` | 8.61 | 9.68 (nine steps, Recipes E and G, the same for the joystick half and the pad half; one half alone gives 8.58) | the call stands under `#elif defined XINPUT`; `sameif.py` wants a new function under the same line, and `wrapped.py` allows no `#elif` around new functions | a repair: a new function under `#if A` / `#elif B` of its own, with only new functions in it | `MenuScreensCustom.patch` |
| `extras/custompipes.cpp` | 9.68 | 10 (Recipe A, one struct for the row and the column in a table of values) | "custompipes.h:40: a new member function may not be virtual" | a wider rule: a virtual function with the same change in every class that has it | `custompipes.patch` |
| `skel/win/winVideo.cpp` | 9.84 | 10 (Recipe G: leave `ChooseModeAtStart` at once for the default mode) | "not the same words: ChooseModeAtStart, line 566: `` became `useDefault TRUE`", and `logic.py` cannot follow it | a repair of `logic.py`: the same condition around the whole of both sides of an `#if` becomes one early return in front of it | `winVideo.patch` |
| `peds/PedLineUp.cpp` | 8.59 | 8.91 (Recipes X and W for the animations at the door) | "CPed::LineUpPedWithCar: no switch that stands by itself" | a wider Recipe X: a switch inside an `if`. A second draft with Recipe R gives 9.50; `vehAnim` and `zBlend` have no start value there | `PedLineUp.patch` |
| `save/MemoryCardFiles.cpp` | 9.20 | 9.50 (Recipe V, then D twice: the second try to open a file goes into one function) | with the struct inside the new `#if !defined(PS2)`: "MemoryCardFiles.cpp:51 is outside functions and no plain declaration: #if !defined(PS2)"; with the struct in front of it: "`FileToOpen` stands outside the `#ifndef PS2` that all its uses are under; put it there" | a repair: `sameif.py` asks for a struct inside the `#if`, and the check of the evidence does not take one there | `MemoryCardFiles.patch` |
| `skel/win/winMessages.cpp` | 9.68 | 10 (Recipe X) | the size step of Recipe X is approved and not switched on yet | wait for the switch | `winMessages.patch` |
| `peds/PopulationInCar.cpp` | 9.55 | 9.68 (Recipe Z) | Recipe Z is approved and not switched on yet | wait for the switch | `PopulationInCar.patch` |
| `peds/PlayerProcessStates.cpp` | 9.39 | 10 (Recipe AA, two steps) | Recipe AA is approved for three other files only | the owner's yes for this file | `PlayerProcessStates.patch` |
| `peds/PedSetEntityObjective.cpp` | 9.60 | 9.66 with Recipe G, 10 with Recipe AA behind it | for Recipe G: "not the same words: IsObjectiveRepeated, line 79: `true` became ``"; for Recipe AA the same as above | a repair of `samewords.py` for `if(E) return true; break;` in front of `return false;`, and the owner's yes for this file | `PedSetEntityObjective.patch` |
| `objects/ObjectDamage.cpp` | 9.68 | 10 (Recipe A, one struct for place and height) | "a CVector would be a copy now, and something may change it" | a wider rule: a field `const CVector *` for a parameter `const CVector &` | |
| `core/FrontendOptionTexts.cpp` | 9.38 | not scored again | "FindNameOfMap, line 109: `tMapName map` became `Row row`" | a template for two types of row: the owner's decision | |
| `core/FrontendStats.cpp` | 8.59 | not scored | the macros of `ConstructStatLine` hold a `return 0;` | a rule for a `return` inside a macro: the owner's decision | |
| `peds/PedProcess.cpp` | 9.84 | 10 | `DriveInCar` would give back four values | the owner's decision | |
| `peds/PedDamage.cpp` | 9.68 | not scored again | "CPed::InflictDamage: did `do FindAnimOfHit ( direction , dieAnim )`, now `do FindAnimOfHit ( hit__direction , dieAnim )`" | `logic.py`: a field of a new struct handed on as a value | |
| `peds/PedInterests.cpp` | 9.68 | not scored | no start value for the effect and its matrix (Recipe R) | the same | |
| `save/MemoryCard.cpp` | 9.68 | 10 | `stmp` may be read before it is set, so it may not be handed on (`Ascii2Sjis`) | identical code only | |

## Closed until the owner decides

| File | Now | Why | Draft |
|---|---|---|---|
| `save/MemoryCardNewest.cpp` | 7.54 | nothing compiles the halves under `#if defined(PS2)`; five steps in the other half alone give 7.06, since the PS2 half repeats everything | |
| `save/MemoryCardIcons.cpp` | 9.12 | the same halves | |
| `save/MemoryCardGameFolder.cpp` | 9.39 | the same halves; two drafts give 9.38, so they bring nothing yet | |
| `save/MemoryCardWrite.cpp` | 9.48 | the same halves | |
| `save/MemoryCardFileTable.cpp` | 9.36 | the same half in `PopulateCardFlags`, and five arguments | |
| `skel/win/win.cpp` | 7.72 | `WinMain`: "not the same code in src/skel/win/win.cpp: HandleParameters is new; WinMain differs". No game compares it, so only identical code counts | |
| `core/mainSplash.cpp` | 9.68 | the same reason: steps without identical code in what `WinMain` calls | |
| `extras/postfx.cpp`, `extras/screendroplets.cpp` | 9.68 | the calls of `CPostFX::Render` come from closed files | |

## A function that no tool sees

| File | Now | Why | What would help |
|---|---|---|---|
| `extras/debugmenu.cpp` | 8.41 | functions written by a macro stay refused | `cppscan.py` reads them |
| `extras/debugmenu.h` | 9.09 | the same | the same |
| `peds/Ped.h` | 8.49 | the scorer reads the rest of the file as one long `operator new` | none here: a wrong reading of the file |
| `extras/ini.h` | 8.19 | 8.56 with one helper, but `auto` gives it a private type, and no compiled code shows a helper of a header to be the same | Recipe R for a struct in a header |

## Too many arguments, or numbers as arguments

The file loses points for functions with five arguments or more, or because many arguments of the whole file are plain numbers. The recipes that take arguments away need a caller that the lane may change.

| File | Now | What is left |
|---|---|---|
| `core/WorldLineOfSight.cpp` | 9.38 | 11 to 15 arguments; "reach FAIL" for one struct, since the test driver calls it |
| `core/FrontEndControls.cpp` | 8.81 | five to ten arguments; the calls stand in menu files of lane win |
| `core/FrontEndControlsChoice.cpp`, `...OnOff.cpp`, `...Pictured.cpp`, `...Slider.cpp`, `...TwoLines.cpp` | 9.38 | the same |
| `core/Frontend.cpp`, `core/Frontend.h` | 9.38 | `DisplaySlider` has six |
| `extras/frontendoption.cpp`, `core/re3.cpp`, `core/re3DebugMenu.cpp` | 9.38, 9.38, 9.68 | five and more; texts and numbers |
| `save/MemoryCardSlots.cpp` | 9.38 | two alike functions; one for both would need five arguments |
| `save/MemoryCardSave.cpp` | 9.68 | five arguments, called in a macro |
| `peds/PedInvestigate.cpp` | 9.68 | five arguments; the test driver calls it |
| `peds/PedIK.cpp` | 9.68 | 13 of 32 numbers would have to go |
| `core/FrontendInput.cpp` | 9.68 | 7 of 18 |
| `core/FrontendOptionActions.cpp` | 9.68 | 6 of 20 |
| `core/FrontendOptionValues.cpp` | 9.68 | 4 of 18 |
| `core/FrontendPlayerSetup.cpp` | 9.68 | 6 of 18 |
| `core/FrontendControllerSetup.cpp` | 9.68 | 14 of 24 |
| `core/FrontendButtons.cpp` | 9.68 | 11 of 39 |
| `fakerw/fake.cpp` | 9.68 | eleven functions of the RenderWare interface with five and six arguments |
| `peds/PedTypeLoad.cpp` | 9.68 | texts as arguments: 6 of 14 |
| `core/General.h` | 9.68 | mathematics on plain numbers |

## No idea that raises the score yet

| File | Now | Tried |
|---|---|---|
| `core/FrontendController.cpp` | 8.87 | every draft with Recipes D, E and R is lower; one struct for the places: "did `do TEXT_L1_Y_VEH = 3.0f + TEXT_L1_Y`", so the order of the values changes |
| `audio/sampman_milesPlay.cpp` | 9.09 | six alike functions. Recipe G alone stays at 9.09; so do six helpers for the 2D half with or without the variable `b2d`. After two of the six the score shows 9.38, only because the other four then look different, so that is no gain |
| `audio/sampman_milesStreams.cpp` | 9.84 | two nested blocks in `PlayMP3s`; each gives back "done", "failed" or "go on" |
| `audio/sampman_milesMP3List.cpp` | 9.37 | "not the same code in src/audio/sampman_milesMP3List.cpp: _FindMP3s differs" |
| `collision/CollisionLineBox.cpp` | 9.38 | Recipes D and M: 9.09 |
| `peds/PedWayAround.cpp` | 9.38 | four alike functions; joined conditions, early returns and a name for "one of two corners is blocked" all stay at 9.38 |
| `renderer/ParticleMgr.cpp` | 9.38 | the mean complexity of the file; five small functions more give 8.81 |
