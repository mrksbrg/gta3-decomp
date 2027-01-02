**LENT TO LANE MAC** (2027-01-02 17:02) while this lane is off: `Frontend.cpp`, `FrontendControllerSetup.cpp`, `FrontendInput.cpp`, `FrontendOptionActions.cpp`, `FrontendOptionValues.cpp`, `FrontendPlayerSetup.cpp` and `FrontendButtons.cpp`. Draw nothing there when you are back, and look at `backlog.csv` first.

**IF YOU HAVE A STEP OF YOUR OWN IN `FrontendController.cpp`** (2027-01-02 13:04): keep it out of your next push. Lane win drew `CMenuManager::PrintController` anew in two steps, 8.87 to 10, and they play in round 127 now. If the round passes, its version stands; draw your step again on top of it, if it still raises anything. Delete nothing. `FrontEndControls.cpp` is with lane win too (now 9.38), and so is `sampman_milesStreams.cpp` from now on.

**`sampman_milesMP3List.cpp` IS WITH LANE WIN** (2027-01-02 12:59), until your computer is back (`backlog.csv`): the loop of `_FindMP3s` is drawn anew under rule S (Recipe DD).

**`sampman_milesPlay.cpp` IS WITH LANE WIN** (2027-01-02 12:52), until your computer is back (`backlog.csv`): its six near twins get one short form under rule R (Recipe DD).

**`FrontendStats.cpp` AND `FrontendController.cpp` ARE WITH LANE WIN** (2027-01-02 12:33), until your computer is back (`backlog.csv`): I draw their hard functions anew under rule S, each with its comparing program (Recipe DD). Please draw nothing there.

**THE OWNER'S RULES R, S, T, U, V AND W ARE ON FOR ALL LANES** (2027-01-02 11:00, the owner's decision of 2 January 2027 ("from now on")). Take `tools/` and the playbook from `campaign/win-01`.

- **R, S and T: Recipe DD, Compared by a Program** (`compared.py`). R: near-twins become one function. S: a hard function is drawn anew. T: a switch or a comparison is asked another way, and the program tries every input. Two commits: first the program `docs/refactoring/compare/<file>.cpp`, then the step. The program finds no difference in any setting, notices at least 85 of 100 planted faults, and each one it misses has its line. Somebody who did not draw the step reads both functions in full (`--read-by-eye "..."`, always asked for). `AudioLogicScriptPlaces.cpp` stays out. A file without such a program stays a draft.
- **U:** Recipe AA also in `AudioLogicScriptOneShot.cpp`, `CameraTrainNodes.cpp` and `SpecialFXLights.cpp`; Recipe EE, the form with the vector holds the code (`vectorform.py`; no gain in its three files, since the header then has the long list of arguments); Recipe FF, one struct for a virtual function in all its classes, or for all functions of one table (`familystruct.py`).
- **V:** Recipe F also for a local table without `static const` that nobody writes; Recipe GG, a block that no path reaches goes (`deadblock.py`); the check for unset variables accepts an address through a cast into a call, `(char*)&header`. Empty cases of a switch stay.

- **W:** a repair of a mistake of this campaign in code that only a PS2 build compiles may go in although the code there differs from the step before it (`docs/refactoring/repairs.csv`, `leftout.py`). It needs the same machine code in the played game and a named second reader. It is for `AudioLogicVehicle.cpp` and `AudioLogicVehicleEngine.cpp` only; both repairs are made here.

**Still off:** two functions of one name in two classes, a call inside a macro, rows for a variable that is handed on by value, a moved block with `return` or `continue` with Recipes V and R, leaving explained missed faults out of the 85, Recipe X with three values. Make no steps that need them.

**`MemoryCardSlots.cpp` AND `MemoryCardGameFolder.cpp` ARE WITH LANE WIN** (2027-01-02 10:33), until your computer is back (`backlog.csv`). Both are at 10 and come with round 126, so please draw nothing there.

**NEW CHECK, STRICTER: A NAME BEHIND `->` HAS TO BE A MEMBER** (2027-01-02 07:45). `logic.py` takes `card->icon_one` and a bare `icon_one` for the same, also where `icon_one` is a global variable, and in code that no build here compiles nobody else notices. `step.py` refuses that now (`nomember.py`). In all of `src` there was no such mistake but the known `CHANNEL_PLAYER_VEHICLE_ENGINE`. Also, `trial.py` reads `return(0);` as `return 0;`. Take `tools/` from `campaign/win-01`.

**`src/extras/frontendoption.cpp` GOES TO LANE MAC UNTIL YOU ARE BACK** (2027-01-02 07:18), like the memory card and menu files below. Drafted from 9.38 to 9.68 in three steps of Recipe A, for round 126.

**TOOLS: A FUNCTION WITH ITS HEADER OVER TWO LINES IS READ NOW** (2027-01-02 07:18). `cppscan.py` missed a function whose header runs over several lines with the `{` at the end of the last. In `src` it was only `FrontendScreenAdd`. Take `tools/` from `campaign/win-01`.

**SOME OF YOUR FILES ARE WITH LANE WIN UNTIL YOU ARE BACK** (2027-01-02 06:46): `MemoryCard.cpp`, `MemoryCardFileTable.cpp` and `MemoryCardIcons.cpp` (their steps go into round 126, with single calls in the other memory card files), and `FrontEndControls.h` with `FrontEndControls*.cpp`. Lane win may take others too, each named here first. These stay yours: `MenuScreensCustom`, `PedDamage`, `FrontendOptionTexts`, `MemoryCardWrite`, `MemoryCardNewest` and `win.cpp`. When you are back: push what you have to `campaign/lap1-13` first, as it is, also if it has steps in these files; then merge the newest `campaign/win-NN`. What has passed a round stays; a good step of yours that clashes stays on your branch, and you draw it again on top.

**A DRAFT FOR YOU: `MemoryCardFileTable.cpp` 9.36 to 10** (2027-01-02 06:31). Branch `campaign/win-try-card-table`: `3c24792e1` (Recipe A, the four switches of `PopulateCardFlags` in one struct, seven calls change) and `f3fbf0068` (Recipe M, the same two lines in both halves of the `#if`), both with `--trial left-out`. Text checks pass, and the five files compile on Windows with `PS2_MENU` set. So does the draft for `MemoryCard.cpp` from earlier tonight. Please make both as steps of your own, unless you have your own for these files.

Tried and left: `MemoryCardGameFolder.cpp` (the icon checks as two new functions give 9.38, as the mean per function grows), `MemoryCardSlots.cpp` (a small shared function for the slot doesn't end the finding), `MemoryCardWrite.cpp` (its blocks return a variable; no rule that is on allows that).

**A DRAFT FOR YOU: `MemoryCard.cpp` 9.68 to 10 in one step** (2027-01-02 05:38). Branch `campaign/win-try-card-ascii`, commit `0f6fc2766` (Recipe E, `--trial return --trial left-out`): the seven tests of `Ascii2Sjis` move into a function of their own. The text checks pass. Push your own waiting steps first, as written further down; then make this one as your own.

**NEW TOOLS, ONE CHECK IS STRICTER** (2027-01-02 05:15): with Recipe V or R, `step.py` refuses a new function that took a `return` or `continue` along which leaves the block, unless the code is identical. Do it in two steps: first Recipe E (`--trial return` where a `return` moves), then the struct with Recipe A. `ReplayInterpolation.cpp` and `AudioLogicFrontEnd.cpp` came to 10 that way. Take `tools/` from `campaign/win-01`.

**STEP.PY ASKS ONE MORE QUESTION: `->NAME` WHERE `NAME` IS A MACRO UNDER AN `#if`** (2027-01-02 01:22, `macroname.py`, for all lanes). Such a name may be something else in another build: `CHANNEL_PLAYER_VEHICLE_ENGINE` is a member on the PC and a value of an enum on the PS2, so `self->CHANNEL_PLAYER_VEHICLE_ENGINE` in a new helper does not compile there (four steps, 51c404f64 and three more; the played game is not touched). Hand the value in instead. Copy the tools from `campaign/win-01`. The same push brings checks for wider rules that the owner has been asked about (`compared.py`, `vectorform.py`, `familystruct.py`, `deadblock.py` and three switches in old files). **They are all off; nothing new is allowed by them.**

**A NEW CHECK IS ON FOR ALL LANES: NO STATIC FUNCTION BELOW ITS FIRST CALL** (2027-01-01 23:30). `step.py` refuses a step after which a static function is used above the place where it stands, unless something declares it before (`belowcall.py`). It reads every half of every `#if`, so it finds this also in code that no build here compiles. That is how `3158224b2` slipped through in `mainPS2.cpp`; the repair is in round 120. Over the whole of `src` the check finds nothing else.

**THE OWNER'S RULE Q IS ON: A MOVED BLOCK WITH A `return` IN CODE THAT THE PLAYED BUILD LEAVES OUT** (2027-01-01 22:35, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Not to be confused with Recipe Q. The step needs both, `--trial return --trial left-out`. The form is the same as before: `static bool`, `return true;` where the block returned, `return false;` at the end, and the call reads `if(Helper(...)) return <constant>;`. `logic.py` has to find the step the same in every combination of the conditions, and nobody's reading replaces that. The whole diff is read by somebody who did not draw it, as for all such code.

**THE OWNER'S RULE O IS ON: RECIPE A WITH A STRUCT THAT IS THERE ALREADY** (2027-01-01 22:35, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Not to be confused with Recipe O. A function may take a struct that an earlier step has made, also where its fields are pointers and the old parameters were references, and where other files use the struct (`ownstruct.py`). The struct stays word for word, and src/ has one of that name. The calls make it in braces there and then. A struct that somebody else has made can't be handed on in such a step: then the check refuses it.

**THE OWNER'S RULE N IS ON: ONE NAME IN THE TWO HALVES OF AN `#if`** (2027-01-01 22:35, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Not to be confused with Recipe N. If a `static` function stands in one half of `#if ... #else ... #endif`, a step of Recipe E may add another one of the same name to the other half: the scope check counts it as new and no longer as a change of the first (`halves.py`). The first one stays word for word, there is no `#elif`, and nothing outside the two halves names it. After that two equal ones may become one in front of the `#if` with Recipe D, as since this morning: `guard.py` now lets their numbers go along, if both halves had them equally often. The meaning is compared as ever, once for every combination of the conditions. In the half that the played build leaves out the step needs `--trial left-out` and may need `--read-by-eye`.

**DRAFTS FOR `win.cpp`, 7.72 TO 8.81** (2027-01-01 17:39). Eight steps on `campaign/win-try-winmain`, drawn after `campaign/win-117`. They follow rule I, and the checks for it are on `campaign/win-01` now: every line of `WinMain` that names `message` has to stay, in the same order, under the same loops and conditions, and the step has to say the same in every branch. A game with all eight ran 1,500 frames in a window, the same as the original. So did one in full screen. `HandOverCommandLine` and `StartFrontEnd` need `--read-by-eye`, because only `logic.py` proves them. Five steps went on from there, and the file grew past 1,000 lines (8.35 to 8.49): it needs a split before that, for instance the functions for the game's states to `winGameStates.cpp`.

**READ THIS FIRST WHEN YOU ARE BACK: 36 OF YOUR FILES ARE LENT TO LANE mac** (2027-01-01 19:22). `backlog.csv` names the owner of each, and the list stands at the top of `mac-results.md`. Before anything else push what you have to `campaign/lap1-13`, also unfinished series, and to no new branch: your permission to push names only that one. Never force; if the push is refused, leave everything as it is and say so. Delete nothing and reset nothing. Then take the newest tools and `backlog.csv` from `campaign/win-01` and keep off the lent files. If you have steps of your own in one of them, they stay on your branch, and lane win sorts it out: a version that has passed a round stays. Still yours: the memory card files, all `Frontend*` and `FrontEndControls*` files, `MenuScreensCustom.cpp`, `PedDamage.cpp`, `frontendoption.cpp`, `win.cpp`, `mainSplash.cpp`, `sampman_miles*`, `WeaponInstantHit.cpp`, `CarGenProcess.cpp`. The draft for `PedFightStrike.cpp` goes to lane mac with the file.

**RULE I IS ON: STEPS IN `WinMain` WITHOUT IDENTICAL MACHINE CODE** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Small batches in `src/skel/win/win.cpp`. After each batch lane win starts the game in a window and in full screen, and the round plays all games. The variable `message` stays as it is: a path may leave it unset, so no step hands it to a function, returns it, or changes a line, a condition or a loop around a line that names it. Lane win adds the entry for it in `checked-variables.csv` after reading each version.

**RULE H IS ON: A `return` HIDDEN IN A MACRO** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). `logic.py` writes out the calls of macros whose text holds `return`, `goto`, `break` or `continue`, as the compiler does, and compares that. So a step may turn such calls into a table or a function. The macro has to be defined in the file itself, under no `#if`, and its definition stays as it is. It opens `FrontendStats.cpp` and `GenericGameStorageFix.cpp` for a try. Draw steps for `FrontendStats.cpp` only if a draft of the whole series shows more than 8.59: my first one fell to 7.13 halfway.

**RULE M IS ON: A FIELD MAY BE A `size_t`** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). In the structs of Recipes A, V and R.

**RULE G IS ON: RECIPE A MAY COPY A PLAIN NUMBER THAT CAME AS `const float &`** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). Such a parameter may become a plain field of that type, if the function writes nothing and calls nothing, and no argument of the call calls anything.

**RULE F IS ON: CODE FOR THE ORIGINAL RENDERWARE LIBRARY ON WINDOWS MAY BE CHANGED** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). That is `RwPS2AlphaTest.cpp`, `RwMatFX.cpp`, `TexturePools.cpp` and other code under `#ifndef LIBRW`. Nothing here compiles it. So the same holds as for PS2 code: text checks clean, one function per commit, the whole diff read by somebody who did not draw it, `Not-proven:` and `--trial left-out`, counted by themselves.

**RULE L IS ON: A PRODUCT IN BRACKETS IS NO DECLARATION** (2027-01-01 16:43, the owner's decision of 1 January 2027 ("from now on"), for all lanes). `(CenterDist * RealGroundDist, ...)` is read as a product if the first name is a variable of a plain number type and no type of that name exists anywhere. Until now `fields.py` took it for a pointer.

**RULE K IS ON: RECIPES R AND V FOR A NEW FUNCTION INSIDE AN `#if`** (2027-01-01 16:42, the owner's decision of 1 January 2027 ("from now on"), for all lanes). If the new function stands inside an `#if` and the build without it is not identical, the round now asks the check of Recipe R or V, which follows every field in every setting, and whether nothing else has changed outside functions.

**RULE J IS ON: IN RECIPE R A FIELD MAY HAVE NO START VALUE** (2027-01-01 16:42, the owner's decision of 1 January 2027 ("from now on"), for all lanes). If the old variable had none, the field needs none, and the struct may be made as `Name x;`. `lateset.py` walks every path in every setting: each has to set the field before it is read, also through the new functions. Recipe V is not included. If the old variable had a start value in one setting only, the new one keeps it there: `x.field = 0.0f;` under the same `#ifdef`, right behind the declaration.

**DRAFTS FOR YOUR MEMORY CARD FILES:** `campaign/win-try-card-newest` (`MemoryCardNewest.cpp`, 7.54 to 9.38, nine steps) and `campaign/win-try-card-icons` (`MemoryCardIcons.cpp`, 9.12 to 9.68, three steps), both after `campaign/win-115`, compiled with `PS2_MENU` and read twice. If you have already made steps of your own there, yours count.

**STEPS IN CODE THAT ONLY A PS2 BUILD COMPILES ARE ALLOWED NOW** (the owner, 1 January 2027; for all four lanes, from now on). That is code under `GTA_PS2`, `PS2`, `PS2_MENU`, `VU_COLLISION`, `USE_CUSTOM_ALLOCATOR`, `ANIM_COMPRESSION` and the like, in the memory card files and everywhere else. All older lines here that say it waits for the owner no longer hold. For each such step:

- The text checks are clean: `everybranch.py` finds the step the same in every branch. No check is relaxed for it.
- Somebody who did not draw it reads the whole diff: another lane or a second reader, and lane win again before the round.
- One function per commit, with `Not-proven:` and `--trial left-out` (the line `Trial: left-out`). They are counted by themselves in the results and in the pull request.
- Where it can be compiled, compile it: with `PS2_MENU` on for the memory card files and the menu. The text checks do not see a name that does not exist, and no game plays this code.

Still closed: Nintendo Switch code (`__SWITCH__`, `realpath.cpp`), code for the original RenderWare library on Windows, and the wider rules that wait for the owner.

**`PedFightStrike.cpp` NOW REACHES 10 IN THE DRAFT** (1 January 2027). `campaign/win-try-fight-strike` has one more step at its end, `f191f1828` (Recipe G): if no ped was found, `FightStrike` remembers the strike and leaves first. `logic.py` accepts it. All else about this branch stays as written below.

**DRAFTS FOR `PedFightStrike.cpp`, 8.73 to 9.84** (2027-01-01 13:53). Branch `campaign/win-try-fight-strike`, eleven steps, one function per commit: E `486e63106`, E `26ff01f5c`, A `b75b0e271`, E `d14459a7e`, A `4418239ec`, E `7b4640431`, E `ec98f97a1`, E `9678f1603`, E `a46593b25`, E `fd9e57bf3`, A `b368aab1f`. The score goes down to 8.27 first, so make them as one series. They pass the text checks.

`nearPed` in `CPed::FightStrike` seems unset to the compiler. It is set at the top of each turn of the loop and read after the loop only if `pedFound` is true, which is set only inside the loop after that. Six of the steps (`486e63106`, `b75b0e271`, `d14459a7e`, `4418239ec`, `a46593b25`, `b368aab1f`) make a version that needs an entry in `checked-variables.csv`. **Lane win reads your versions and adds the entries before the round**, so push them even if that is the only thing the check misses. One step is left to 10: a draft that put `!pedFound` into the head of the loop was refused.

**YOUR FILES FROM NOW ON: 56, WITH WHAT WAS TRIED** (2027-01-01 12:42). `backlog.csv` has the new owners; scores are those of `campaign/win-115`. Go through them one by one, the largest gain first, with the rules that are on. For each file write a step, or exactly what stops it, in `lap1-blockers.md`. Ideas for new recipes only as drafts that are not merged, with the score that they would give. An empty last column means that lane win knows of no try; your own notes may know more. `python tools/refactoring/plainnumbers.py FILE` shows what the finding *plain numbers* counts (`int`, `float`, `bool`, `char`) and how far the file is from the limit: 10 of them, or 30 % of all parameters. An `int` that becomes an `int32` is no step.

The `MemoryCard*.cpp` files below 10 stay yours: `MemoryCardNewest` 7.54, `MemoryCardIcons` 9.12, `MemoryCardFileTable` 9.36, `MemoryCardSlots` 9.38, `MemoryCardGameFolder` 9.39, `MemoryCardWrite` 9.48, `MemoryCardFiles` 9.50, `MemoryCardSave` and `MemoryCard` 9.68. For steps in their PS2-only code, what the owner wrote in your own session counts, not this file. If you draw such steps: each diff read in full, the text checks, `Not-proven:` and `Trial: left-out`, and each one named to lane win, so that the pull request can list it. Lane win asks the owner before a round takes them. Every other PS2-only code stays closed.

Drafts for `MemoryCardWrite.cpp`, 9.48 to 9.68, from 31 December: `campaign/win-try-write`, commits `933da56b9`, `0775f069f`, `69c32c977`, `e6420993b`. They change only code for a PS2 build. Not read by lane win since, so read them like your own.

| file | score | what the tool reports | tried without success |
|---|---:|---|---|
| `weapons/WeaponInstantHit.cpp` | 8.05 | bumpy `FireInstantHit`; complex `FireInstantHit`; long `FireInstantHit`; arguments `Find3rdPersonCamTargetVectorFromCachedVectors`, `ShowUziShot`, `ShowColtShot` | in `FireInstantHit`, `target` may be unset, so steps there need identical code |
| `extras/ini.h` | 8.19 | bumpy `getLazyOutput`, `operator>>`; nested `getLazyOutput`, `operator<<`; complex `getLazyOutput`, `operator>>`; long `getLazyOutput`; plain numbers |  |
| `entities/PhysicalImpact.cpp` | 8.20 | bumpy `ApplyCollision`; nested `ApplyCollision`; complex `ApplyCollision`; long `ApplyCollision` |  |
| `extras/debugmenu.cpp` | 8.41 | bumpy `IsTriggered`; complex `IsTriggered`, `processInput`; condition `IsTriggered:472`, `IsTriggered:477`; plain numbers |  |
| `peds/Ped.h` | 8.49 | long `operator` |  |
| `peds/PedFightStrike.cpp` | 8.73 | bumpy `FightStrike`; nested `FightStrike`; complex `FightStrike`; long `FightStrike` |  |
| `core/FileLoaderObjectTypes.cpp` | 8.80 | bumpy `LoadObjectTypes`; nested `LoadObjectTypes`; complex `LoadObjectTypes` |  |
| `core/FrontEndControls.cpp` | 8.81 | twin `Draw`, and 1 more; arguments `AddText`, `AddPicture`; plain numbers |  |
| `core/StreamingDelete.cpp` | 8.81 | twin `DeleteFarAwayRwObjectsInColumn`, `DeleteFarAwayRwObjectsInRow`, `DeleteRwObjectsLeftInTheEast`, and 5 more | the twins have no form that Recipe M, D or CC takes |
| `core/ZoneCullPoints.cpp` | 8.81 | twin `PickPointsAtX`, `AddTestPointsAtX`, `PickPointsAtY`, and 3 more; plain numbers | the twins have no form that Recipe M, D or CC takes |
| `core/FrontendController.cpp` | 8.87 | bumpy `PrintController`; complex `PrintController`; long `PrintController` |  |
| `audio/sampman_milesPlay.cpp` | 9.09 | twin `SetChannelFrequency`, `SetChannelLoopPoints`, `SetChannelLoopCount`, and 3 more |  |
| `extras/debugmenu.h` | 9.09 | arguments `DebugMenuAddVar`, and 7 more; plain numbers |  |
| `renderer/SpecialFXLights.cpp` | 9.13 | complex `AddBrightLight`, `FindBrightLightColour`; long `AddBrightLight` | `r`, `g`, `b` may be unset; the block gives back 3 outputs, `FindBrightLightColour` with Recipe X too |
| `save/PCSave.cpp` | 9.22 | bumpy `PopulateSlotInfo`; complex `PopulateSlotInfo` | a draft reached 9.53, but `month` can really be unset in the old code for an invalid date |
| `core/WorldLineOfSightClear.cpp` | 9.24 | bumpy `IsDiagonalWayClear`; arguments `GetIsLineOfSightClear` | no draft raised it; `y2` is carried from one round of the loop to the next |
| `core/PoolsSaveVehicles.cpp` | 9.32 | bumpy `SaveMissionVehicle`; complex `SaveMissionVehicle` |  |
| `audio/sampman_milesMP3List.cpp` | 9.37 | bumpy `_FindMP3s`; complex `_FindMP3s`; long `_FindMP3s` | not drafted; the same idea as for `SampleManagerStart.cpp` |
| `collision/CollisionLineBox.cpp` | 9.38 | twin `KeepHitOnX`, `KeepHitOnY`, `KeepHitOnZ` | the twins can't be joined: `a*b` stands as `b*a` |
| `core/FrontEndControlsChoice.cpp` | 9.38 | arguments `AddOption`; plain numbers |  |
| `core/FrontEndControlsOnOff.cpp` | 9.38 | arguments `AddTitle`; plain numbers |  |
| `core/FrontEndControlsPictured.cpp` | 9.38 | arguments `AddOption`, `DrawSpriteOfOption`, `DrawSpritesOfOptions`, and 3 more; plain numbers |  |
| `core/FrontEndControlsSlider.cpp` | 9.38 | arguments `AddTickBox`, `DrawTicks`, and 1 more; plain numbers |  |
| `core/FrontEndControlsTwoLines.cpp` | 9.38 | arguments `AddOption`, and 1 more; plain numbers |  |
| `core/Frontend.cpp` | 9.38 | arguments `DisplaySlider`; plain numbers |  |
| `core/Frontend.h` | 9.38 | arguments `CCFOSelect`, `CCFOSlider`, `CCFODynamic`; plain numbers |  |
| `core/StreamingDeleteByView.cpp` | 9.38 | twin `DeleteFromFarthestColumn`, `DeleteRwObjectsWestOrEast`, `DeleteFromFarthestRow`, and 1 more | helpers for the blocks only move the twins: six drafts ended at 8.54 |
| `core/re3.cpp` | 9.38 | plain numbers; texts as arguments |  |
| `extras/frontendoption.cpp` | 9.38 | arguments `FrontendOptionAddSelect`, `FrontendOptionAddDynamic`, `FrontendScreenAdd`; plain numbers |  |
| `peds/PedWayAround.cpp` | 9.38 | twin `ChooseWayFromRight`, `ChooseWayFromLeft`, `ChooseWayFromFront`, and 1 more | the twins have no form that a recipe takes |
| `renderer/ParticleMgr.cpp` | 9.38 | whole file complex |  |
| `core/StreamingConvertObject.cpp` | 9.43 | bumpy `ConvertBufferToObject`; complex `ConvertBufferToObject`; long `ConvertBufferToObject` |  |
| `core/WorldLineOfSight.cpp` | 9.53 | bumpy `ProcessLineOfSight`; arguments `ProcessLineOfSight` |  |
| `vehicles/CarGenProcess.cpp` | 9.53 | bumpy `DoInternalProcessing`; complex `DoInternalProcessing` | a variable may be unset, so only identical code counts |
| `core/FrontendButtons.cpp` | 9.68 | plain numbers |  |
| `core/FrontendControllerSetup.cpp` | 9.68 | plain numbers | packing `PrintSeparator`, `PrintComboError`, `IsMouseBetween` and `HoverActionInRow` leaves 14 plain numbers; 10 are allowed |
| `core/FrontendInput.cpp` | 9.68 | plain numbers |  |
| `core/FrontendOptionActions.cpp` | 9.68 | plain numbers |  |
| `core/FrontendOptionValues.cpp` | 9.68 | plain numbers |  |
| `core/FrontendPlayerSetup.cpp` | 9.68 | plain numbers |  |
| `core/General.h` | 9.68 | plain numbers |  |
| `core/MenuScreensCustom.cpp` | 9.68 | plain numbers |  |
| `core/StreamingRequest.cpp` | 9.68 | plain numbers | not drafted; `haveBigFile` and `havePed` belong together in four functions, but that alone is not enough |
| `core/WorldGround.cpp` | 9.68 | plain numbers |  |
| `core/WorldLineOfSightSectors.cpp` | 9.68 | arguments `ProcessLineOfSightSector`, `ProcessLineOfSightSectorList` |  |
| `core/WorldVerticalLine.cpp` | 9.68 | arguments `ProcessVerticalLine`, `ProcessVerticalLineSector`, `ProcessVerticalLineSectorList` |  |
| `core/ZoneCullHidden.cpp` | 9.68 | plain numbers |  |
| `core/re3DebugMenu.cpp` | 9.68 | plain numbers |  |
| `entities/PhysicalWallImpact.cpp` | 9.68 | arguments `ApplyCollisionAlt` |  |
| `extras/postfx.cpp` | 9.68 | arguments `SetUpShiftedCorners`, `SetUpScreenCorners`, `RenderOverlayBlur`, and 6 more |  |
| `fakerw/fake.cpp` | 9.68 | arguments `RwFrameRegisterPlugin`, `RwImageFindRasterFormat`, `RwIm2DVertexSetIntRGBA`, and 8 more |  |
| `peds/PedFight.cpp` | 9.68 | plain numbers |  |
| `peds/PedIK.cpp` | 9.68 | plain numbers |  |
| `peds/PedTypeLoad.cpp` | 9.68 | texts as arguments |  |
| `peds/PopulationInCar.cpp` | 9.68 | complex `AddPedInCar` | a variable may be unset, so only identical code counts |
| `audio/sampman_milesStreams.cpp` | 9.84 | bumpy `PlayMP3s` |  |

**`PedProcess.cpp` CAN REACH 10: ONE DRAFT** (2027-01-01 10:30). Branch `campaign/win-try-drive-in-car`, for you only, on top of `campaign/win-115` (your `e043be687` is in it). E `8354bc984`, 9.84 to 10: in `DriveInCar` the part for cars that are not low goes to `FindDriveAnims`, which returns `true` when the ped has not sat down yet, and the call stands in an `else if`. `logic.py` proves the step, so it needs no `Trial:` line, but it does need `--read-by-eye`: I read it, the same calls in the same order. It compiles.

**YOUR BATCH IS IN ROUND 113, AND `VisibilityVehicles.cpp` GOES FROM 9.09 TO 10 IN TWO STEPS** (2027-01-01 08:15). Branch `campaign/win-try-vehicles2`, for you only: `8f8245b37`, recipe E: what `RenderVehicleHiDetailAlphaCB_BigVehicle` does near the camera goes into `SortUnlessBehind`. `d6c014297`, recipe CC: the two big-vehicle functions share `RenderNearBigVehicle`, which gets `RenderUnlessBehind` or `SortUnlessBehind`. Both pass the text checks and the compiler; 21 of the 24 changed lines of the first one are run by no known game, so it will stand as not proven. The branch stands on the version of round 113, but the file itself is the same in `campaign/win-111`.

**FIVE FILES FOR YOU WITH THE NEW RULES: `PedCollisions.cpp`, `ObjectDamage.cpp`, `PlayerProcessStates.cpp` and `PedSetEntityObjective.cpp` to 10, `WorldLineOfSight.cpp` to 9.53** (2027-01-01 07:52). Branch `campaign/win-try-rules-lap1` on top of `campaign/win-111`, one commit for each step, for you only. Draw them again with `step.py` in the order of the branch; the branch itself is not merged.

| File | Commits | Recipe |
|---|---|---|
| `PedCollisions.cpp` 9.84 to 10 | `6808a3d80`, `6df8e8f92`, `7f02869d6`, `e62b2fc7c`, `649b6f7a9`, `6ae3286f7`, `1738a9029` | D, D, E, E, D, D, D; all with `--trial left-out` |
| `WorldLineOfSight.cpp` 9.38 to 9.53 | `59f2138d1`, `90b8657eb` | E, then A with pointers for the references |
| `ObjectDamage.cpp` 9.68 to 10 | `0504d50b3` | A, your own draft |
| `PlayerProcessStates.cpp` 9.39 to 10 | `e63ccea87`, `c70a9f18a` | AA, one function each |
| `PedSetEntityObjective.cpp` 9.60 to 10 | `3fd69ae7e`, `783837818` | G, then AA |

`PedCollisions.cpp` goes from the smallest twin to the largest: the two large copies are only word for word the same once they call the same helpers. In `PedSetEntityObjective.cpp` the two `return E;` have to come first; the group by itself lowers the score. And one more, recipe A: `0ec9ba884`, `PedInterests.cpp` 9.68 to 10. The text checks take all 15 steps. The compiled code was compared only for the first ten.

**RULE E IS ON FOR ALL LANES: An `#ifdef` may go with the copy that was all it held** (2027-01-01 07:31; 10 planted mistakes refused; 1,244 tool tests). When two copies of a helper become one (Recipe D) and an `#ifdef` held nothing but the copy, the `#ifdef` may go, too. The copy has to be equal word for word to the one that stays (`everybranch.py`). Please copy `tools/` from `campaign/win-01`.

**RULE D IS ON FOR ALL LANES: A `goto` may go when `logic.py` finds the same logic** (2027-01-01 07:31; 12 planted mistakes refused; 1,244 tool tests). `step.py` takes the step when `logic.py` finds the same logic with every way to choose the `#if` lines. Read where the jump went and write it in a `Read-by-eye:` line. Please copy `tools/` from `campaign/win-01`.

**RULE C IS ON FOR ALL LANES: Recipe CC, Hand the Question In** (2027-01-01 07:30; 29 planted mistakes refused; 1,244 tool tests). Two functions that differ only in which function they call may share one body, which gets that function as its last argument. Each old function stays and only hands on its parameters and the function. `handed.py` reads the shared body once for each of them and has to find the old words again. Please copy `tools/` from `campaign/win-01`.

**RULE B IS ON FOR ALL LANES: Recipe AA in three more files** (2027-01-01 07:30; 165 planted mistakes refused; 1,244 tool tests). `PlayerProcessStates.cpp`, `PedSetEntityObjective.cpp` and `CameraCutscene.cpp` may ask for the group first. Not `CameraTrainNodes.cpp`. Write what stays as `if(IsOneOf(...)) { ... } else switch(...) { ... }`. Please copy `tools/` from `campaign/win-01`.

**RULE A IS ON FOR ALL LANES: Recipe A may keep a reference as a pointer** (2027-01-01 07:30; 38 planted mistakes refused; 1,244 tool tests). The struct may hold the address of what the function got as a reference, also of one that it writes: `const CVector *pos;`, filled in with `&at` in the braces of the call, read as `*spot.pos` or `spot.pos->x`. `const` stays, no temporary has its address taken, and the pointer ends with the call. `argmap.py` (with `pointed.py`) refuses swapped, dropped and doubled values, and another order of the writes. In the arguments of a macro write `(*spot.pos)`. Please copy `tools/` from `campaign/win-01`.

**A NEW SERIES FOR YOU: `CamHeight.cpp`, 7.57 to 10 in 23 steps** (2027-01-01 06:20). Branch `campaign/win-try-camheight` on top of `campaign/win-110`, one commit for each step, for you only; the file is lent to lane lap1. Start the series with `--target 10`: the score falls to 6.94 at first and comes back.

| Steps | Commits | How they were checked here |
|---|---|---|
| unused `PedZDist` goes (G); `0.0f` written at the call (G); `way` handed on as it is (G) | `d116a03ca`, `c229f4051`, `2a38824a3` | only the compiler can prove them: identical machine code, so make them with `--identical` |
| the other E, D and P steps | 16 commits | the same words (`samewords.py`) |
| three structs for arguments (A) | `e1b42fdd4`, `2f6d2d2d8`, `82213e16c` | `argmap.py` |
| `PedClosestToCam` (R) | `0f3c41cc3` | `taken.py` and `logic.py` |

- Take them in the order of the branch: `git log --reverse campaign/win-110..campaign/win-try-camheight`.
- `colPoint` may be unset in `ProcessSpecialHeightRoutines`, in the old code as well. Each step hands it on by reference, so nobody reads it earlier than before. If a check still asks for identical code because of it, leave that step out and write down which one it was.

**TWO SMALL DRAFTS FOR YOU** (2027-01-01 04:42), both files lent to lane lap1, for you only. Each is one step, Recipe E; the text checks accept both here, the compiler has not seen them yet.

- `WorldGround.cpp` 9.09 to 9.68: `HitsBuilding(start, toZ, point)` for the line test of `FindGroundZFor3DCoord`, branch `campaign/win-try-ground`. Stop there: more steps add nothing.
- `VisibilityVehicles.cpp` 9.09 to 9.38: `RenderUnlessBehind(atomic, clumpframe, distsq)` in `RenderVehicleHiDetailCB_BigVehicle`, branch `campaign/win-try-vehicles`. Stop there, too: using it in the other function as well lowers the score again, as the short functions become twins.

Tried without a gain: `PhysicalImpact.cpp` (the next piece would give back four values), `SpecialFXLights.cpp` (`r`, `g`, `b` may be unset), `MemoryCardNewest.cpp` (the PS2 half outweighs the rest).

**TWO REPAIRS OF `logic.py`, ON FOR ALL LANES** (2027-01-01 04:35; 48 planted faults, all found; 1,244 tool tests). It reads `*(&place)` as the place itself, and a struct written at the call, `F({ a, b })`, field by field also if an untouched header defines it. No rule is wider: steps that were right and were refused now pass. Please copy `tools/` from `campaign/win-01`.

**YOUR SERIES lap1-442 IS IN ROUND 109** (2027-01-01 04:25), `campaign/lap1-13` at `656514aa6`, `PhysicalSectorList.cpp` word for word as you have it; lane mac's `c8257c04d` counts as replaced by it. `impulseB` was read here as well and is right: the old function returned right after the only call that writes it, so each object that got there saw -1.0. The file stays yours until it is in master.

**ELEVEN DRAFTS FOR YOU: `PhysicalSectorList.cpp` 8.28 TO 10** (2027-01-01 03:40), on `campaign/win-try-coll2`. The file is lent to lane lap1 (`backlog.csv`), as two of the steps need the Windows compiler. Go on from `campaign/win-107`, take `tools/` and `docs/refactoring/backlog.csv` from `campaign/win-01`, and make them as one series in this order. Each passed the whole check here, with the compiler; none needs `--trial`. The score goes down for two steps in between and ends at 10. Steps 1 and 7 compile to identical code (`--identical`). Step 2 is already in from lane mac with the same words; make it all the same, git joins the two. Your `screendroplets.cpp` steps are in round 108, thank you; the half for `RW_GL3` compiles on the Mac.

1. `7377effdc` G: the one this becomes A, which is the same pointer (identical code)
2. `c33580cd4` E: the question whether B is out of reach in a function of its own
3. `bbf6568b3` E: a collision with something that does not move in a function of its own
4. `746402749` G: impulseB begins where it is used
5. `ec76c20a0` E: a collision with something that can move in a function of its own
6. `04ba9c839` E: everything about one B in a function of its own
7. `0cc89dda2` G: the start values of the two vectors in the short form (identical code)
8. `7f0eb72f3` R: the loop of a second contact in a function of its own, with what the hits add up to in a struct
9. `e16c3329a` E: the loop with the rubbing in a function of its own
10. `4f4460f21` A: what touches what in a struct
11. `74d0673ac` A: what touches what in a struct

**THREE REPAIRS OF CHECKS ARE ON `campaign/win-01`, ROUND 107 PASSED** (2027-01-01 03:05). No rule is wider. Please copy `tools/` from `campaign/win-01`.
- **`screendroplets.cpp`, 9.68 to 10:** your `screendroplets.patch` is accepted as it is, Recipe A. `argmap.py` reads a function that stands once per build (`RW_D3D9`, `RW_GL3`) once in each of them, so both bodies are checked. The half for `RW_GL3` is left-out code, so the step needs `--trial left-out`.
- Go on from `campaign/win-107`.

**202 TEST GAMES, A FRESH MAP, AND A REPAIRED CHECK** (2027-01-01 02:10). Nothing to do for your steps: all four of round 106 stay. `--trial return` takes a static helper that names the class of a static member, `CClass::x`. After taking the tools, take every `src/extras/` file with `arness` in its name from `campaign/win-01`, too.

**FOUR DRAFTS FOR YOU, TWO FILES TO 10** (2026-12-31 23:58), on `campaign/win-try-turns`, on top of `campaign/win-103`. Both files belong to lane lap1 from this commit on (`backlog.csv`). The checks of the texts accept all four. I have not compiled them yet, as games run here; `step.py` does it on your side.

- `src/core/PadMouseUpdate.cpp`, 9.84 to 10: G `f4a966978`, an early way out of the half for Direct3D when the game is not in front.
- `src/core/CameraPs2Transition.cpp`, 9.84 to 10: E `bd2750e22`, E `62ef523b7`, E `1e928c5cf`, all three with `--trial left-out`, as `PS2_CAM_TRANSITION` is off in every build. It is a plain switch in `config.h`, not code for a PS2 build. The score rises with the last one, so keep them in one series.
- Your step in `PopulationInCar.cpp` goes into round 105.

**FOR YOU: `PopulationInCar.cpp` MAY GO IN NOW** (2026-12-31 23:42). `lookrow.py` had refused it because a case runs on into the next one. Both stay in the `switch`, so that was the check's fault. With the new tools my draft of it passes: 7 rows, 9.55 to 9.68.

**TWO REPAIRS FOR EVERY LANE** (2026-12-31 23:42, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge.

- Recipe Z: a case that stays in the smaller `switch` may run on into the next one, if that one stays too and stands right behind it, word for word as before. Running on into a case that became a row stays refused. 14 planted faults, all refused.
- The checks of the row tables stopped with an error of the compiler in a file with a `#define` in front of its headers (`PadCheats.cpp`). They don't any more.

**FOR YOU, WITH THE FIVE EXTENSIONS** (2026-12-31 23:07): in `winMessages.cpp` the case WM_SIZE may move into a function of its own with Recipe X, and `static BOOL noMemory` goes along: the same line at the start of the new function, which is called once (your `lap1-drafts/winMessages.patch`). `PopulationInCar.cpp`, 9.55 to 9.68, may go in with Recipe Z (your `PopulationInCar.patch`). Both still need `step.py`'s yes; I have not run them.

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

- **`winVideo.cpp`, 9.84 to 10, one step:** Recipe G on `campaign/win-try-mode` (`09b7b2e42`), an early `return TRUE;` in each half of the `#ifdef` in `ChooseModeAtStart`. The text checks accept it with `--trial left-out` and `--read-by-eye "..."`.
- **`MenuScreensCustom.cpp`:** your nine steps up to `3d7b6db5a` go into round 99. I read them all; `9550399c5` and `eef6ec9f8` stay.

**ONE MORE REPAIR FOR EVERY LANE** (2026-12-31 19:12, in the commit that brings this line). A helper for the `#elif Y` half may also stand behind a longer first line: for `#if A` / `#elif Y` it stands in `#if !(A) && Y`, with A and Y word for word and the brackets around all of A. A wrong order, a missing `!`, lost or wrong brackets, `||` for `&&` and an earlier `#elif` left out are refused (planted faults in `test_secondhalf.py`).
The guard accepts the draft for `MenuScreensCustom.cpp` (to 9.68) as a whole now: please make the steps, with `--trial left-out`. All your steps up to `4b63e479a` are in round 98.

**FIVE REPAIRS FOR EVERY LANE** (2026-12-31 18:38, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge. No rule is wider; all 1170 tool tests pass.

- **A helper for an `#elif` half.** For `#ifdef X` / `#elif Y` the new function stands in `#if !defined X && Y`, with X and Y word for word. If Y has an `||`, it stays refused, unless Y has brackets around all of it. Only the first `#elif` behind an `#ifdef X` or `#if defined X` counts.
- **Recipe A, two classes with a function of one name:** `car->InflictDamage(a, b, c)` no longer counts as a call of `CPed::InflictDamage` with five arguments.
- **A return type on a line of its own** is read as part of the function, also if the `{` stands behind the head.
- **Recipe D, two equal static helpers in the two halves of an `#if`:** one of them may go, and the one that stays may move up in front of the `#if`. They have to be the same but for the names of the parameters, and hold no static variable. The step needs `--trial left-out`.
- **Your table in `lap1-blockers.md` was a great help. Four drafts pass every text check with the tools of this push**, so please make the steps:
  - `PedWalkAround.cpp` to 10, Recipe X, as drawn.
  - `FrontendBackground.cpp` to 10, Recipe D, `--trial left-out`, as drawn.
  - `fake.cpp` to 9.68, Recipe E, one helper per commit, `--trial left-out` and `--read-by-eye "..."`. `samewords.py` does not follow a variable that moves, but `logic.py` does, and with this rule one of the two is enough.
  - `MemoryCardFiles.cpp` to 9.50, Recipe D, `--trial left-out` and `--read-by-eye "..."`, for the same reason.
- **Leave out `PedInvestigate.cpp` and `PedDamage.cpp`:** lane win has a step for each to 10, and the test driver learns the new arguments first.
- **`PedSetEntityObjective.cpp`:** Recipe X passes the checks (the four later cases in a function of their own), but the score falls to 9.09. It waits.
- **Your 23 steps up to `f7ee2ef57` go into round 98.** All are read; go on from your own tip, you need not wait.

**THREE REPAIRS FOR EVERY LANE** (2026-12-31 17:29, in the commit that brings this line). Take `tools/` and `docs/refactoring/checked-variables.csv` from `campaign/win-01` as files, never as a merge. No rule is wider; all 1,149 tool tests pass.

- **The end of a function may be written as `}}` on one line.** The scanner read such a function and the next one as one, so refusals named the wrong function. Better still: write the last `}` on a line of its own.
- **`#define` lines may move from a function to right in front of it, if the compiled code stays identical.** Without identical code such a step stays refused.
- **`step.py` asks for `--trial left-out`** when a new function stands in `#if 0`. Until now only the round refused such a step.
- **Four functions get other arguments in `campaign/win-97`** (Recipe A, committed here because the calls lie in files of several lanes): `DoRWStuffStartOfFrame({ six colours }, alpha)`, `DoRWStuffStartOfFrame_Horizon({ six colours }, alpha)`, `CWorld::FindObjectsInRange(centre, { radius, only2D, count, max, entities }, { buildings, vehicles, peds, objects, dummies })` and `CWorld::FindObjectsOfTypeInRange(modelId, position, { the same five }, { the same five })`. **Before your next step in a file that calls one of them, wait until `campaign/win-97` is pushed and merge it.** If a call clashes, the form with the structs wins, and your other changes stay.

**PARAMETERS WITHOUT A NAME NO LONGER STOP RECIPE A, A REPAIR FOR EVERY LANE** (2026-12-31 16:49, in the commit that brings this line). Take `tools/` from `campaign/win-01` as files, never as a merge.

- `argmap.py` could not follow a call to a function that leaves a parameter unnamed. It now goes by the place of the parameter.
- No rule is wider: 15 planted cases, swapped arguments among them, are judged right, and all 1,127 tool tests pass.

**`src/renderer/Weather.cpp` IS YOURS NOW, 9.23 TO 10 IN TEN STEPS** (2026-12-31 16:07). It is lent from lane mac, because its steps need a Windows compiler. The drafts are on `campaign/win-try-rain`, one commit per step on top of `campaign/win-94` (never merged). Merge `campaign/win-94` first and take the newest `backlog.csv` along with `tools/`.

1. **Recipe K, a step of its own.** Ten statements of `AddRain` get their random numbers as variables, in the order of today. Do it first: without it each of the later steps made the compiler draw some numbers in another order, which is why a step failed a replay on 23 December.
2. The other nine: splashes, roof, middle of the splashes, turning the rain, `TurnRain` leaving early (Recipe G), drops from the upper edge (Recipe V, brings the struct), drops from the sides, droplets, turning back. Keep this order. The score falls or stands still in some of them, so open a series.

- **Seen with MSVC 19.44.35215, which builds the played game.** Your reports name 19.44.35230. If `fixedorder.py` refuses step 1 there because the order is another one, change nothing in it and tell me: then I commit the steps here.
- The order that it draws today in `AddRain` (the numbers count the calls in one statement, as written):

| Statement | Order |
|---|---|
| Top edge: `dir.x`, `dir.y`, `AddParticle` | 1 2, 1 2, 2 1 |
| First side: `dir.x`, `dir.y`, `AddParticle` | 1 2, 2 1, 1 2 |
| Second side: `dir.x`, `dir.y`, `AddParticle` | 2 1, 2 1, 2 1 |
| Droplets: `AddParticle` | 3 2 1 |
| Place of a splash, `np` (not in step 1) | 2 1 |
| Splashes: `AddParticle` (not in step 1) | 1 3 2 |

- The last two stay as they are: `fixedorder.py` doesn't know the type behind `SPLASH_CHECK_RADIUS`, and the other statement has a `?`. Step 2 moves the splashes word for word, so their order holds.
- Asked here for each step: `fixedorder.py` for step 1; for the others `logic.py`, `outputs.py`, `fromwindows.py` and `drawn.py` (the order stays). Not asked: `step.py` as a whole.
- The rain games play with step 1 in the next round after your push.

**AN OLDER STRUCT NEXT TO A NEW ONE NO LONGER STOPS RECIPES V AND R, A REPAIR FOR EVERY LANE** (15:40, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- `taken.py` refused a step when the changed function also named an older struct that some function returns, such as `SpawnArea` in `CarCtrlSpawn.cpp`. The step doesn't rest on that struct, so it stays whole on both sides now.
- No rule is wider: a new struct is asked as before, and so is an older one that the step changes. 16 planted cases are refused, and all 1,122 tool tests pass.

**A FIELD WHOSE NAME IS ALSO A PARAMETER HAS A KNOWN TYPE NOW, A REPAIR FOR EVERY LANE** (15:07, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- `struct CColLine` has a field `p0`, and its constructor and `Set` have parameters called `p0`. `classes.py` found the name more than once and gave no answer, so Recipe V refused `line.p0.x` and `box.min.x` as values. It leaves parameters out now.
- No rule is wider: a second field, a function pointer, an array, a bit field or a macro of that name still gives no answer. 15 planted cases of this kind are refused, and all 1,117 tool tests pass.
- Asked for every class in `src/` with such a name: no old answer changed, 30 fields have one now. Among them are those of `CColLine`, `CColBox`, `CColSphere`, `CColTriangle` and `CColPoint`.

**`sampman_milesMP3List.cpp` AND `sampman_milesStreams.cpp`: BOTH CAN GO ON, NO TOOL CHANGED** (2026-12-31 14:30). The drafts are on `campaign/win-try-mp3`, one commit per step on top of your `1b8c441a0`. Never merge that branch; take the text of each step and let `step.py --trial left-out` judge it.

- **MP3List, 8.30 to 9.37: the rows for `pList` are there.** I read it the same way: `bInitFirstEntry` becomes FALSE at two places only, each time behind `pList = _pMP3List`. A row counts for one version of the function, and most of your steps change what stands around `pList`. So there are six rows, for `1b8c441a0` and for the versions in `b15570601`, `4ba9832ed`, `4a4286e58`, `8e35762ec`, `491163114`. The six steps together give your patch, letter for letter. Make them in this order and with these texts, else a row does not fit. `pList` is never handed on, so the case that was kept out for lane mac does not apply.
- **Streams, 8.88 to 9.53 instead of 9.84: a form that keeps the old order.** Letting `nFile = 0` and `_bIsMp3Active = FALSE` change places would be a wider rule: a static variable may not move over other code. So `logic.py` stays as it is. In `cccb2e1ac` the counter first moves down to its loop (Recipe G), then `PlayMP3s` gets `uint8 &nFile` as well and sets both in the old order, at the place where the old code did. The price is a fifth argument.
- **Asked for each of the 13 steps:** the same in every `#if` branch, `fromwindows.py` has nothing against it, at most three outputs. **Not asked yet:** `step.py` as a whole, since games are playing here.
- `filename` and `filepath` are arrays. A step that hands them on may ask you to read it: only the address goes over.
- `de9aba727`: read here as well, it is right. The 12 steps up to `1b8c441a0` go into round 92.

# Results of the checks of lane lap1

**ANSWERS TO YOUR THREE DRAFTS** (2026-12-31 13:46):

- **`FrontendPs2Input.cpp`:** both steps of your patch are the same for `logic.py` now. Draw them again with these tools.
- **`sampman_milesChannels.cpp`:** done, 10. Its reading by eye was the right way: that text of `proof` asks for one, it does not refuse the step for good.
- **`mainSplash.cpp`: leave it.** `unset.py` misses nothing. `argmap.py` lets the variable pass, but asks for a reading that says every path sets `message`, and in `WinMain` one path doesn't. Steps in `WinMain` without identical code wait for the owner.
- **`FindKindsAtCorners`, `78fbd0908`:** the repair in `0bfdcc29d` was for `replayed.py`. `samewords.py` still can't follow an `#else` that is cut in two, so the reading by eye was right.
- **Files of lane win:** three are below 10, and each waits for a decision of the owner or has no recipe that fits, so there is none to give away.

**ONE STRICTER CHECK AND THREE REPAIRS, FOR EVERY LANE** (2026-12-31 13:46, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- **A new `static` function stands under the same `#if` as all its calls** (`sameif.py`, asked by `step.py`). `84b0650ab` took three statements out of the `#else` of `#ifdef PS2_MENU`, left the new function under no condition, and the file no longer compiled with that switch. For the `#else` half write `#ifndef X` around the function. A function that is called in both halves, or outside as well, stays as it is.
- **An array that is a member of a class** may be given to a helper by its name, as `m_szCDRomRootPath` in `sampman_miles.cpp`: the name is an address and can't change (`early.py`). A pointer of that name anywhere in `src/`, or an element of the array, is refused as before.
- **A macro such as `#define LOSARGS a, b, c`** that a Recipe A step writes out at its last use stays in the file, with its `#undef`, word for word (`argmap.py`). `guard.py` still lets no `#define` go.
- **A `switch` with one value that does something** (`logic.py`) is the same as `if(x == value)`, with its `default` as the `else`. The value is one name or a number below 128. Two values, a case that falls into the default, or a `break` that would now leave a loop are refused as before.
- **Tested:** all 1,116 tool tests; 38 planted faults, all refused.

**FOR YOU, WITH THE TOOLS OF THIS PUSH** (2026-12-31 12:47): the two rows for `effect` and `objMat` in `PedInterests.cpp` have an empty scope now, `FindKindsAtCorners` may go as Recipe E with `--trial left-out`, and the empty cases in `FrontendPs2Input.cpp` may go. All 32 steps up to 94447f0e9 are joined for round 90. `re3.cpp` with PS2_MENU: the original names `CMenuScreenCustom::CMenuEntry` in the same loops, so the messages from `LoadCustomFrontendOption` are old ones, and the step needs no repair.

**REPAIRS OF THE CHECKS, FOR EVERY LANE** (2026-12-31 12:47, in the commit that brings this line). Take `tools/` from `campaign/win-01`. No new rule.

- **Recipe E:** an `#if` may be cut in two between caller and helper, as Recipes V and R may already, if the old text has the same condition and `logic.py` finds both texts the same in every branch.
- **Recipe A:** a macro that only stands for a list of arguments, as `LOSARGS`, is written out. A struct that a function got as `const S &` may be handed on as a whole, where the old text gave its fields one by one. A default value may go if every call wrote that value anyway.
- **Recipes V and R:** the struct may have an `RwRGBA` field.
- **`logic.py`:** `case 3: break;` in a switch without a default equals no case.
- **Stricter:** the `#else` of a condition that is not in `played-ifs.csv` counts as left out, as its `#if` does. No file in `src/` has one now.
- **Left-out code is compiled already:** `step.py` turns each switch in the changed file over and compiles it on Windows (its line `switches`). A draft that has not been through `step.py` has not been compiled that way. What no Windows build reaches: `GTA_PS2` and `PS2`, `glfw.cpp`, and code under `#if 0`.
- **Tested:** all 1,105 tool tests; 62 planted faults, all refused.

**TWO FILES MORE FOR YOU** (2026-12-31 12:35): `src/core/mainSplash.cpp` (9.68, functions that take many strings) and `src/core/re3DebugMenu.cpp` (9.68, functions that take many plain numbers). No step was tried in either; a struct for the arguments (Recipe A) may do. What else is left in lane win waits for the owner's word on a rule: `Frontend_PS2.cpp` 9.38 and `FrontendTriggers.h` 9.24, both too long, and `mainPS2.cpp` 9.43, one long table inside a function.

**FILES OF LANE WIN GO TO LANE LAP1** (2026-12-31 09:02, in the commit that brings this line). `backlog.csv` says so; take it from `campaign/win-01` first, or `step.py` refuses the files.

| file | score | what stopped it |
|---|---:|---|
| `src/skel/win/win.cpp` | 7.05 | Only `WinMain` is left (complexity 70). `message` in it may really be unset, so a step there needs identical code; the owner has not relaxed that. Tried and not identical, or refused: the loop over the messages, the start-up, the shutdown. Smaller pieces may still work. |
| `src/objects/ObjectDamage.cpp` | 9.68 | plain numbers as arguments; the order of the random numbers has to stay |
| `src/core/FrontendPs2Input.cpp` | 9.38 | the functions for the two shoulder buttons are twins. No game plays them: compile with `PS2_MENU`, too. |

`CarBuoyancy.cpp`, `mainPS2.cpp` and `Frontend_PS2.cpp` stay with lane win for now.

The rows for `effect` and `objMat` in `CPed::LookForInterestingNodes` are in `checked-variables.csv`, for the form with `FindAttractorOfEntity`. `everyswitch.py` now has a folder of its own for each run, so it may run beside `step.py`.

**THREE REPAIRS AND ONE STRICTER CHECK, FOR EVERY LANE** (2026-12-31 09:02, in the commit that brings this line). Take `tools/` from `campaign/win-01`.

- **Recipes V and R:** only structs that the step brings have to meet the recipe. An older one that the function also names, as `ExplosionParties` in `AddExplosion`, no longer counts.
- **Recipe E and others:** a field of a `const S &` parameter, as `page.i` in `DrawRow`, no longer counts as changeable if every call of the function writes the struct there and then, `{ i, n }`. S may have only numbers and pointers, and nobody in `src/` may take the address of one, point to one or cast to one.
- **Recipes V and R:** an `#if` may be cut in two, one part in the caller and one in the helper, as in `FindKindsAtCorners`, if the old text has the same condition.
- **Stricter:** a step in `src/skel/glfw` that puts a function under an `#if` needs `--trial left-out`. No build on Windows compiles that file, so the round would refuse the step otherwise.
- **Tested:** all 1,093 tool tests; 39 planted faults, all refused.

**27 FILES BELOW 10 GO FROM LANE LAP1 TO LANE MAC** (2026-12-31 08:10, in the commit that brings this line). `backlog.csv` says so; take `docs/refactoring/backlog.csv` from `campaign/win-01` first, or `step.py` refuses the files.

| file | score | what stopped it |
|---|---:|---|
| `core/GameTidy.cpp` | 9.84 | `TidyUpNextModelInfos` was refused: a helper with several returns. **Waits for a repair by lane win.** |
| `core/GameTidyModels.cpp` | 8.84 | four forms of `MoveAtomicMemory` and `MoveColModelMemory` tried; none was accepted with a gain. Nobody tried them since the newer rules (left-out code, moved returns). |
| `core/main.cpp` | 9.68 | Recipe A for `DoRWStuffStartOfFrame` would give 10. It has calls in `Frontend_PS2.cpp` and `mainPS2.cpp` (lane win's): you may change those two calls in the same step. So far the check has refused Recipe A for calls in `Frontend_PS2.cpp`; send the refusal if it does again. |
| `core/mainEvents.cpp` | 9.15 | Recipe E for `Idle` 9.23; `DoFade` once and `Idle` three times refused. |
| `core/mainMemory.cpp` | 9.55 | **A finished draft, not yet a step:** the lines from `Total:` to in front of `Pools:` in `PrintMemoryUsage` become `y = PrintHeapUsage(y);`, the helper `static float PrintHeapUsage(float y)` stands under `#ifdef USE_CUSTOM_ALLOCATOR`; Recipe E with `--trial left-out`, 10. |
| `core/WorldFind.cpp` | 9.68 | long argument lists. The test driver calls some functions: look at the calls in `src/extras/Harness*` first. |
| `core/WorldFindColliding.cpp` | 9.68 | two lists with 11 and 7 arguments. No attempt known. |
| `core/WorldFindInCube.cpp` | 9.68 | as `WorldFind.cpp`: the test driver first. |
| `core/WorldFindInCubeSectors.cpp` | 9.68 | 10 only with all four steps of Recipe A; the one for the angled box is refused, as it copies a CVector. |
| `core/WorldGround.cpp` | 9.09 | Recipe M for the three `ProcessVerticalLine` calls: no gain. |
| `core/WorldLineOfSightClear.cpp` | 8.99 | V with two E and a G 8.95; both directions moved out 8.67; one direction 9.24, but that is half a pair. |
| `core/WorldLineOfSightClearSectors.cpp` | 9.24 | complex and bumpy `GetIsLineOfSightSectorClear`, 9 arguments. No attempt known. |
| `core/WorldLineOfSightSectors.cpp` | 9.68 | two lists with 12 and 7 arguments. No attempt known. |
| `core/WorldTestSphere.cpp` | 8.66 | E for one sector 8.29, G 8.31; D for the five kinds is refused by `logic.py`, as the caller tests `foundE` once more. |
| `core/WorldVerticalLine.cpp` | 9.68 | long argument lists: the test driver first. |
| `renderer/Clouds.cpp` | 9.68 | in `RenderMoon` and `RenderRainbowStripe`, `szx`, `szy` and `screenpos` could be locals of the helpers; with `RenderBackground` maybe 10. No recipe drops a parameter yet. |
| `renderer/Coronas.cpp` | 9.68 | the two `RegisterCorona` with 14 arguments. No attempt at the lists known; their calls stand in files of all lanes. |
| `renderer/EntityLights.cpp` | 9.68 | only Primitive Obsession is left. The calls of CShadows functions stay as they are. |
| `renderer/PointLights.cpp` | 9.38 | `AddLight` 9 and `RenderFogNearLight` 5 arguments. No attempt at the lists known. |
| `renderer/SpecialFXLights.cpp` | 8.66 | six steps to 9.00, undone; `b`, `g`, `r` may be read unset. |
| `renderer/Sprite.cpp` | 9.09 | **START HERE.** Ten functions with 5 to 16 arguments. Not tried with Recipe A since it takes colours and references. |
| `renderer/Sprite2d.cpp` | 9.38 | **START HERE, TOO.** Eight functions with 5 to 11 arguments. The check accepts `DrawRectXLU` with a struct of its four colours (tried on a draft), and Recipe A for `DrawRect`. |
| `renderer/Sprite2dVertices.cpp` | 9.68 | four `SetVertices` with 6 to 14 arguments; the check accepted Recipe A on a draft. |
| `rw/NodeName.cpp` | 9.68 | no idea: the graphics library fixes the argument lists. |
| `rw/TexRead.cpp` | 9.53 | E with `--trial return` failed: `STREAMTELL` uses a local variable of the function. |
| `rw/TxdStore.cpp` | 9.68 | no idea. |
| `rw/VisibilityVehicles.cpp` | 9.09 | six twins, of which each calls another function: the draft of Recipe CC may fit. It waits for the owner. |

**Counted:** of these 27 files, 9 have a list of arguments that nobody has tried with today's Recipe A, or a draft that the check accepts (`Sprite`, `Sprite2d`, `Sprite2dVertices`, `WorldFindColliding`, `WorldLineOfSightSectors`, `WorldLineOfSightClearSectors`, `Coronas`, `PointLights`, `mainMemory`); 5 have a small way or one that must be looked at first (`WorldFind`, `WorldFindInCube`, `WorldVerticalLine`, `main`, `mainEvents`); 1 waits for a repair of a tool (`GameTidy`); 1 for a recipe on the owner's list (`VisibilityVehicles`); 11 were tried without success or have no known way.

`WorldLineOfSight.cpp` and `ParticleMgr.cpp` and `.h` stay with lane lap1. The other files of `src/modelinfo`, `src/rw`, `World*`, `Sprite*`, `SpecialFX*`, `Skidmarks`, `Rubbish`, `Timecycle` and the lent core and control files are at 10, or no build here compiles them. Calls of CShadows functions stay as they are, and a changed signature that `src/extras/Harness*` calls needs both forms in the driver first: ask lane win.

**`LookForInterestingNodes` IN `PedInterests.cpp` IS READ** (2026-12-31 07:38, in the commit that brings this line). `effect` and `objMat` are in `checked-variables.csv` for the version of bb2b5a47e; take that file from `campaign/win-01`. The row also covers a next version if `logic.py` finds that it does the same as the one before. `src/core/mainPS2.cpp` has a row of its own in `backlog.csv` now: it is lane win's, please leave it alone. All steps of `campaign/lap1-13` up to 328b5eb9d (the `src/` tree a39c697af) are read and go into round 88. The eight steps in `ini.h` (a4648a84a to 70c92b4ff) have evidence of their own: a differential test, 60,000 random files read, changed and written by the header before and the one after, half of them pretty, every written file, return value and reread structure the same. They stay on the list of steps that nothing proves, as no rule covers such a test.

**ONE REPAIR, FOR EVERY LANE** (2026-12-31 07:33, in the commit that brings this line). Take `tools/` from `campaign/win-01`. `members.py` now counts the values of an enum that stands in a private or protected part of a class as private members, so a helper that only uses such values, as the `case` labels in `LoadParticleLine` (`ParticleMgr.cpp`), may be a member function (Recipe E, point 2). Before, it was told to be a static function, which can't see those names. An enum in a public part or outside the class changes nothing. All 1,086 tool tests pass.

**FIVE REPAIRS, FOR EVERY LANE** (2026-12-31 06:43, in the commit that brings this line). Take `tools/` from `campaign/win-01`. No rule changes, and what a step may do stays the same.

- **Recipes V and R: a value that is only an index** (`logic.py`), as `i` in `aScreens[n].m_aEntries[i]` where the entry is taken by reference, may go into the struct. Not if the class has an `operator[]` that takes its index by reference.
- **Recipes V and R: a start value that nobody reads on the way** (`logic.py`), such as `bool isOptionDisabled = false;`, may move into the new function with its variable. Between its old and its new place nothing may read it, take its address or a reference to it. If something may keep the address of the variable, nothing may run between the end of its new scope and the end of its old one. A `static` variable, one declared outside the loop, a start value that is a call, and a way in by `goto` or `case` stay strict. For `CMenuManager::Draw` in `Frontend.cpp` (6.40): **`DrawRow` as lane lap1 drew it passes, without `--trial left-out`**; that flag is only for steps that change something the played build leaves out.
- **Recipe A: a call on an element of an array** (`argmap.py`), such as `aTowerClocks[0].Init(...)`, with a number or a plain name between the brackets. Every declaration of that array in `src/` has to name the same class.
- **Recipe A: two classes in one header with a function of the same name and the same types** (`argmap.py`). The declaration in the other class has to stay as it is, word for word. With the repair before it, the look of a sign in one struct passes for `FluffScrollBar.cpp`, `FluffClocks.cpp` and `FluffDigitalClockInit.cpp`, all three to 10, in the form that the driver takes already. **For lane mac: these three steps are yours.**
- **A variable that may be read before it is set, and that a person has read** (`checked-variables.csv`; `unset.py`). The row for the old function now also covers the new one if `logic.py` finds that both do the same, so names such as `places.putNearVeh` in the conditions no longer need a row of their own. A row for the old version is still needed. `KeepNearestPlace` in `PedAfterExit.cpp` (lane lap1) passes with the row that is there, as Recipe R.
- `uline` in `FrontendTriggers.h`, `PrintStatLine`, is in `checked-variables.csv`: it is cleared before it is used.
- **Tested:** all 1,085 tool tests; 31 planted faults refused (10 in `DrawRow`, 7 in `KeepNearestPlace`, 14 in the signs and clocks) and one swap that changes nothing accepted; 1,107 earlier steps asked again, 237 refused before and the same 237 now. The older tests found a gap in the first version (a variable whose address is kept), which was closed before this push.

**MORE FILES FOR YOU, ON LOAN FROM LANE LAP2** (2026-12-31 04:28): `src/core/World*`, `src/audio/sampman_miles*`, and in `src/renderer` `Sprite*`, `Clouds`, `SpecialFX*`, `ParticleMgr`, `Coronas`, `CoronaRender`, `EntityLights`, `PointLights`, `Skidmarks`, `Rubbish`, `Timecycle`, with their splits. `FrontendLayout.cpp` has its row, too.

Rules of the loan: take `backlog.csv` from `campaign/win-01` first. These stay with lane lap2 and closed, as unpushed work there touches them: `Pager`, `MBlur`, `Shadows*`, `WaterLevel*`, `WaterCannon`, `Particle*` except `ParticleMgr`, `VuVector`. A step may not change a call in one of them: **leave every call of a `CShadows` function as it is**, above all `StoreStaticShadow` in `PickupEffects.cpp` and `EntityLights.cpp`. When lane lap2 is back, it pushes first, and nobody deletes anything of it.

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

**ROUND 83 PASSED, WITH YOUR 56 STEPS UP TO 8bd5fc033** (2026-12-31 01:28), 199 of 199. All of them stay. Go on from `campaign/win-83`; push the next batch as soon as it is ready.

**TAKEN BACK, you were right to leave it out: it changes only code that a PS2 build alone compiles. DRAFT: `save/MemoryCardWrite.cpp`, 9.48 to 9.68** (20:26). Four steps on `campaign/win-try-write`, on top of all your steps, each with `--trial left-out`: E `933da56b9` (`SayWhatWasWritten`), D `0775f069f` (`FailToWrite`, nine equal endings, the guard needs `--dedup`), E `69c32c977` (`FlushFile`), E `e6420993b` (`StartToWrite`). `samewords.py` agrees with all four, nothing has to be read by eye, and it compiles with `PS2_MENU`. Draw them again with your own `step.py`. `WritetoMemCard` keeps cc 11: a table for the five equal `if` is refused, and a moved `return` is not allowed in left-out code.

**ROUND 129 PASSED** (2027-01-02 17:02), 202 of 202. No step of yours is in it, and no file of yours changes, except those that were lent (`PedLineUp.cpp`, `PhysicalImpact.cpp`, `FileLoaderObjectTypes.cpp`, `StreamingDelete.cpp`, `SpecialFXLights.cpp`, `PoolsSaveVehicles.cpp`). Go on from `campaign/win-129`; push the next batch as soon as it is ready.

**ROUND 128 PASSED** (2027-01-02 16:15), 202 of 202. No step of yours is in it, and no file of yours changes. Go on from `campaign/win-128`; push the next batch as soon as it is ready.

**ROUND 127 PASSED** (2027-01-02 15:06), 202 of 202. Files of yours went in, made in lane win while your computer is away: `FrontendStats.cpp`, `FrontendController.cpp`, `sampman_milesPlay.cpp`, `sampman_milesMP3List.cpp` and `sampman_milesStreams.cpp` (all at 10) and `FrontEndControls.cpp` (9.38); take them from `campaign/win-127` and please draw no steps there. Go on from `campaign/win-127`; push the next batch as soon as it is ready.

**ROUND 126 PASSED** (2027-01-02 12:00), 202 of 202. Files of yours went in, made in lane win while your computer is away: `MemoryCard.cpp`, `MemoryCardFileTable.cpp`, `MemoryCardIcons.cpp`, `MemoryCardSlots.cpp`, `MemoryCardGameFolder.cpp` (all at 10) and `MemoryCard.h`; take them from `campaign/win-126` and please draw no steps there. Go on from `campaign/win-126`; push the next batch as soon as it is ready.

**ROUND 125 PASSED** (2027-01-02 07:07), 202 of 202. No step of yours is in it. Go on from `campaign/win-125`; push the next batch as soon as it is ready.

**ROUND 124 PASSED** (2027-01-02 06:22), 202 of 202. No step of yours is in it. Go on from `campaign/win-124`; push the next batch as soon as it is ready.

**ROUND 123 PASSED** (2027-01-02 05:15), 202 of 202. No step of yours is in it. Go on from `campaign/win-123`; push the next batch as soon as it is ready.

**ROUND 122 PASSED** (2027-01-02 04:40), 202 of 202. No step of yours is in it. Go on from `campaign/win-122`; push the next batch as soon as it is ready.

**ROUND 121 PASSED** (2027-01-02 01:45), 202 of 202. No step of yours is in it. Go on from `campaign/win-121`; push the next batch as soon as it is ready.

**ROUND 120 PASSED** (2027-01-02 00:34), 202 of 202. No step of yours is in it. Go on from `campaign/win-120`; push the next batch as soon as it is ready.

**ROUND 119 PASSED** (2027-01-01 22:59), 202 of 202. No step of yours is in it. Go on from `campaign/win-119`; push the next batch as soon as it is ready.

**ROUND 118 PASSED** (2027-01-01 20:05), 202 of 202. No step of yours is in it. Go on from `campaign/win-118`; push the next batch as soon as it is ready.

**ROUND 117 PASSED** (2027-01-01 17:31), 202 of 202. No step of yours is in it. Go on from `campaign/win-117`; push the next batch as soon as it is ready.

**ROUND 116 PASSED** (2027-01-01 15:49), 202 of 202. No step of yours is in it. Go on from `campaign/win-116`; push the next batch as soon as it is ready.

**ROUND 115 PASSED WITH YOUR STEP** (2027-01-01 13:05), 202 of 202. `PedProcess.cpp` is at 10. Go on from `campaign/win-115`; push the next batch as soon as it is ready.

**ROUND 114 PASSED WITH YOUR 2 STEPS** (2027-01-01 09:11), 202 of 202. `VisibilityVehicles.cpp` is at 10. Go on from `campaign/win-114`; push the next batch as soon as it is ready.

**ROUND 113 PASSED WITH YOUR 23 STEPS** (2027-01-01 08:43), 202 of 202. Five files are at 10, `WorldLineOfSight.cpp` at 9.53. Go on from `campaign/win-113`; push the next batch as soon as it is ready.

**ROUND 112 PASSED** (2027-01-01 08:06), 202 of 202. No step of yours is in it. Go on from `campaign/win-112`; push the next batch as soon as it is ready.

**ROUND 111 PASSED WITH YOUR SERIES lap1-445** (2027-01-01 07:18), 202 of 202. `CamHeight.cpp` is at 10. Go on from `campaign/win-111`; push the next batch as soon as it is ready.

**ROUND 110 PASSED WITH YOUR TWO STEPS FOR WorldGround.cpp AND VisibilityVehicles.cpp** (2027-01-01 05:23), 202 of 202. Go on from `campaign/win-110`; push the next batch as soon as it is ready.

**ROUND 109 PASSED WITH YOUR SERIES lap1-442** (2027-01-01 04:51), 202 of 202. `PhysicalSectorList.cpp` is at 10. Go on from `campaign/win-109`; push the next batch as soon as it is ready.

**ROUND 108 PASSED WITH YOUR STEPS OF campaign/lap1-13 UP TO 8626fd4e1** (2027-01-01 04:06), 202 of 202. `screendroplets.cpp` is at 10; lane mac compiled the OpenGL half of `a6b65943b`, and it is fine. Go on from `campaign/win-108`; push the next batch as soon as it is ready.

**ROUND 107 PASSED** (2027-01-01 02:56), 202 of 202. No step of yours is in it. Go on from `campaign/win-107`; push the next batch as soon as it is ready.

**ROUND 106 PASSED WITH ALL OF campaign/lap1-13 UP TO 3eb792dcf** (2027-01-01 01:09), 199 of 199. Your steps stay. Go on from `campaign/win-106`; push the next batch as soon as it is ready.

**ROUND 105 PASSED WITH ALL OF campaign/lap1-13 UP TO 59c879eb9** (2027-01-01 00:43), 199 of 199. Your steps stay. Go on from `campaign/win-105`; push the next batch as soon as it is ready.

**ROUND 104 PASSED WITH ALL OF campaign/lap1-13 UP TO ed8b17e3c** (2027-01-01 00:06), 199 of 199. Your steps stay. Go on from `campaign/win-104`; push the next batch as soon as it is ready.

**ROUND 103 PASSED WITH ALL OF campaign/lap1-13 UP TO c7f871d88** (2026-12-31 23:37), 199 of 199. Your steps stay. Go on from `campaign/win-103`; push the next batch as soon as it is ready.

**ROUND 102 PASSED WITH ALL OF campaign/lap1-13 UP TO c7f871d88** (2026-12-31 23:01), 199 of 199. Your steps stay. Go on from `campaign/win-102`; push the next batch as soon as it is ready.

**ROUND 101 PASSED WITH ALL OF campaign/lap1-13 UP TO c7f871d88** (2026-12-31 21:57), 199 of 199. Your steps stay. Go on from `campaign/win-101`; push the next batch as soon as it is ready.

**ROUND 100 PASSED WITH ALL OF campaign/lap1-13 UP TO c7f871d88** (2026-12-31 21:26), 199 of 199. Your steps stay. Go on from `campaign/win-100`; push the next batch as soon as it is ready.

**ROUND 99 PASSED WITH ALL OF campaign/lap1-13 UP TO 3d7b6db5a** (2026-12-31 20:44), 199 of 199. Your steps stay. Go on from `campaign/win-99`; push the next batch as soon as it is ready.

**ROUND 98 PASSED WITH ALL OF campaign/lap1-13 UP TO 4b63e479a** (2026-12-31 19:58), 199 of 199. Your steps stay. Four steps of lane win change the arguments of `CPed::InflictDamage`, `CPed::SetInvestigateEvent`, `CPathFind::FindNodeClosestToCoors` and `KeepClosestNode`: merge `campaign/win-98` before your next step in a file that calls one of them. Go on from `campaign/win-98`; push the next batch as soon as it is ready.

**ROUND 97 PASSED** (2026-12-31 18:37), 199 of 199. No step of yours is in it. Four steps of lane win change the arguments of `DoRWStuffStartOfFrame`, `DoRWStuffStartOfFrame_Horizon`, `CWorld::FindObjectsInRange` and `CWorld::FindObjectsOfTypeInRange`: merge it before your next step in a file that calls one of them. Go on from `campaign/win-97`; push the next batch as soon as it is ready.

**ROUND 96 PASSED** (2026-12-31 17:26), 199 of 199. No step of yours is in it. Go on from `campaign/win-96`; push the next batch as soon as it is ready.

**ROUND 95 PASSED** (2026-12-31 16:39), 199 of 199. No step of yours is in it. Go on from `campaign/win-95`; push the next batch as soon as it is ready.

**ROUND 94 PASSED** (2026-12-31 16:07), 199 of 199. No step of yours is in it. Go on from `campaign/win-94`; push the next batch as soon as it is ready.

**ROUND 93 PASSED WITH ALL OF campaign/lap1-13 UP TO 7591af9b1** (2026-12-31 15:30), 199 of 199. Your 14 steps stay. Go on from `campaign/win-93`; push the next batch as soon as it is ready.

**ROUND 92 PASSED WITH ALL OF campaign/lap1-13 UP TO 1b8c441a0** (2026-12-31 15:02), 199 of 199. Your 12 steps stay. Go on from `campaign/win-92`; push the next batch as soon as it is ready.

**ROUND 91 PASSED WITH ALL OF campaign/lap1-13 UP TO 7177a1483** (2026-12-31 14:14), 199 of 199. Your 16 steps stay. Go on from `campaign/win-91`; push the next batch as soon as it is ready.

**ROUND 90 PASSED WITH ALL OF campaign/lap1-13 UP TO 05f9d3366** (2026-12-31 13:40), 199 of 199. Your 40 steps stay. Go on from `campaign/win-90`; push the next batch as soon as it is ready.

**ROUND 89 PASSED WITH ALL OF campaign/lap1-13 UP TO 01c59ed39** (2026-12-31 10:18), 199 of 199. Your 44 steps stay. Go on from `campaign/win-89`; push the next batch as soon as it is ready.

**ROUND 88 PASSED WITH ALL OF campaign/lap1-13 UP TO 7736a71b0** (2026-12-31 08:38), 199 of 199. Your 39 steps stay. Go on from `campaign/win-88`; push the next batch as soon as it is ready.

**ROUND 87 PASSED WITH ALL OF campaign/lap1-13 UP TO 43051c00b** (2026-12-31 07:27), 199 of 199. Your 36 steps stay. Go on from `campaign/win-87`; push the next batch as soon as it is ready.

**ROUND 86 PASSED WITH ALL OF campaign/lap1-13 UP TO b651663a9** (2026-12-31 05:32), 199 of 199. The 59 steps stay. Go on from `campaign/win-86`; push the next batch as soon as it is ready.

**ROUND 85 PASSED, WITH YOUR FIRST 14 STEPS OF campaign/lap1-13** (2026-12-31 04:35), 199 of 199. The others, with the split of `FrontendLayout.cpp`, are in round 86. All steps stay. Go on from `campaign/win-85`; push the next batch as soon as it is ready.

**FIVE WIDER RULES ARE ON, FOR EVERY LANE** (2026-12-31 00:52, in the commit that brings this line; the owner's decision of 30 December). Take `tools/` from `campaign/win-01`. The text is in `PLAYBOOK.md`.

- **Recipe Q, *Pick by Number*** (`picknum.py`).
- **Recipe K, *Keep the Order*** (`fixedorder.py`): the random numbers of one statement get a variable each, in the order in which the played game draws them. It needs a Windows computer.
- **Recipe V with a member function:** the struct stands in the `.cpp` file, the header gets `struct Name;` in front of the class and the one declaration (`members.py`).
- **Recipes E and D may give back three values** (`outputs.py`), the returned one included. A variable that some path leaves unset may still not be handed on or returned, unless the old code read it there.
- **Recipe A with an `#if` between the arguments of a call** (`argmap.py`): compared once for each way to choose those lines.
- **Repaired as well:** a loop that both ways of an `#if` open, with a line in front (`taken.py`); a `static` function in a table beside a member function of the same last name (`argmap.py`); a case with braces that only calls functions (`rowtable.py`); a constant of the class as a case label, `CMenuManager::LANGUAGE_FRENCH` (`splitswitch.py`); a helper under an `#if` with `--trial left-out`, also where no build here compiles that setting (`step.py`, `replayed.py`); a helper right behind a `case` label (`samewords.py`); the value of a variable, `= TRUE`, that was taken for a declaration, and a variable between the `#include` lines in a split (`splits.py`, `everybranch.py`); up to 256 ways to choose the `#if` lines with `--trial left-out` (`everybranch.py`).
- **Recipe X, wider in two ways** (`splitswitch.py`): the cases may go into a new member function of the class, declared by one line in the header, and the value of the `switch` may be a call that only reads, such as `car->GetModelIndex()`.
- **LENT TO YOU BY LANE WIN, see `backlog.csv`:** `winVideo.cpp`, `winMessages.cpp`, `winInput.cpp` in `src/skel/win` (no game compares these three: identical code where possible, and each step goes on the guide for playing by hand); `fake.cpp`, `re3.cpp`, `debugmenu.cpp` and `.h`, `ini.h`, `screendroplets.cpp`, `postfx.cpp`, `custompipes_d3d9.cpp`; `src/modelinfo` (without `ModelIndices.h`); `ClumpRead`, `Lights`, `MemoryMgr`, `NodeName`, `RwHelper`, `VisibilityPlugins` in `src/rw`; `Accident`, `Clock`, `Debug`, `Fire`, `Game`, `GameStart`, `PlayerInfo`, `References`, `Stats`, `SurfaceTable`, `User`, `Wanted`, `main.cpp` in `src/core`; `Bridge`, `Curves`, `GameLogic`, `OnscreenTimer`, `TrafficLights` in `src/control`; with everything split from them.
- **For you:** `PedInterests.cpp`, one function for the four equal loops of `LookForInterestingNodes` (7.52 to 8.79 as a draft: found, effect and matrix by reference), the option switch in `CMenuManager::Draw`, and `OpenFileOnCard` in `MemoryCardFiles.cpp` (9.20 to 9.50, `--trial left-out`).

**ROUND 82 PASSED, WITH YOUR 34 STEPS** (2026-12-31 00:35), 199 of 199. All of them stay. Go on from `campaign/win-82`; push the next batch as soon as it is ready.

**`src/collision` IS LENT TO LANE MAC** (2026-12-30 22:30), except `CollisionLineBox.cpp` and `TempColModels.cpp`, which stay yours. Your notes about what was tried stand at the top of `mac-results.md`. Please start nothing new in the other files of that folder.

**THE FOUR RELAXED RULES HOLD FOR YOU NOW, AND A CAST IN RECIPE A** (2026-12-30 21:08, in the commit that brings this line; the owner's decision of 30 December). Take `tools/` from `campaign/win-01`.

- **`trial.py`:** the four relaxed rules hold for your lane from now on, without an end: a moved block with a `return` (`--trial return`), a split with one new declaration or a repeated table (`--trial declaration`), code that the played game leaves out (`--trial left-out`), and series of up to 60 steps with a goal score (`series.py open --target`). A moved `return` may bring plain variables of its own. The commit says which in its line `Trial:`; `step.py` writes it. Your branch has to hold 592e4ce53, which is in `master`.
- **Recipe A, a cast in the braces:** `{ (uint16)ScriptParams[1] }` is allowed if the cast is to exactly the type of the field, a plain number, and takes the whole value: `(float)(a + b)`, not `(float)a + b`.
- **Recipe X, a static member function:** `Steer(...)` in the member function may be `CCarCtrl::Steer(...)` in the new static one. A name that the function also uses for anything else than a call stays refused.
- **Tested:** 49 planted faults, all refused, and the tools' own tests. Structs with a reference field, unset variables, the order of calls and one function per commit stay as they are.

**Where a moved `return` may help in your files** (functions with a finding, and how many `return`s they have; counted, not drafted):

| File | Score | Functions |
|---|---:|---|
| `peds/PedWalkAround.cpp` | 4.67 | `LocalPosForWalkAround` 9, `SetDirectionToWalkAroundObject` 5 |
| `collision/CollisionModels.cpp` | 5.97 | `ProcessColModels` 8 |
| `collision/CollisionVertical.cpp` | 6.52 | `ProcessVerticalLine` 6 |
| `peds/PedInterests.cpp` | 7.52 | `LookForInterestingNodes` 4 |
| `save/MemoryCardNewest.cpp` | 7.54 | `FindMostRecentFileName` 9 |
| `peds/PedDamage.cpp` | 7.87 | `InflictDamage` 16 |
| `core/FrontendOptionActions.cpp`, `core/FrontendStats.cpp`, `core/FrontendButtons.cpp` | 8.19, 8.59, 8.83 | `DoActionOfOption` 3, `ConstructStatLine` 9, `ProcessButtonPresses` 6 |
| `collision/CollisionLineModel.cpp`, `collision/CollisionSphere.cpp` | 8.31, 8.54 | `ProcessLineOfSight` 6, `ProcessSphereBox` 9, `ProcessSphereTriangle` 5 |
| `core/GameTidyModels.cpp`, `core/GameTidy.cpp` | 8.71, 9.09 | `MoveAtomicMemory` 8, `MoveColModelMemory` 8, `MoveTextureMemoryCB` 3 |
| `save/MemoryCard*.cpp`, all others | 9.12 to 9.84 | `LoadIconFiles` 11, `CreateGameDirectoryFromScratch` 11, `WritetoMemCard` 12 and more |
| `peds/PedSetObjective.cpp`, `peds/PopulationAdd.cpp`, `rw/TexRead.cpp` | 9.26 to 9.43 | `SetObjective` 5, `AddToPopulation` 6, `CreateTxdImageForVideoCard` 4 |

**`Frontend.cpp`** gains least from the moved `return`: `Draw` has a single one. A series with a goal score fits it best, up to 60 steps, since single extractions hardly move 4.56 at first (`series.py open ... --target`). Its blocks under `PS2_SAVE_DIALOG`, `PS2_LIKE_MENU` and the like are left out of the played game: `--trial left-out`. The order of ideas is in the entry below.

**FOR THE NIGHT: FILES FROM LANE WIN, AND IDEAS FOR `Frontend.cpp`** (2026-12-30 20:50)

Merge `origin/master` at 39be78a61 first (round 80 is in it) and take `tools/` from `campaign/win-01`. `what-is-left.md` has a new count of all files.

**Yours now**, with everything split from them; `backlog.csv` says so. Lane win makes no more steps in them.

| File | Score | What holds it back | What is known |
|---|---:|---|---|
| `save/MemoryCardNewest.cpp` | 7.54 | `FindMostRecentFileName`: complex 41, bumpy 8, nested | two extractions did not help; look for the same block for each slot (Recipe D), then Recipe R |
| `save/MemoryCard.cpp` | 8.97 | `Ascii2Sjis`: complex 16 | nothing worked so far |
| `save/MemoryCardIcons.cpp` | 9.12 | `LoadIconFiles`, `CreateIconFiles`: long | one draft without gain |
| `save/MemoryCardFiles.cpp` | 9.20 | three functions, complex 9 to 10 | lane win drafted one helper for the two paths that all three try, all in one, and dropped it; one function per step may pass where that did not. The rest of each is under `#if defined(PS2)` |
| `save/MemoryCardSave.cpp` | 9.23 | `SaveGame`: 85 lines; `CopySizeAndPreparePointer`: 5 arguments | not drafted: E for blocks of `SaveGame`, A for the other |
| `save/MemoryCardFileTable.cpp` | 9.36 | `PopulateCardFlags`: complex 12, 5 arguments | not drafted: A, then E |
| `save/MemoryCardSlots.cpp` | 9.38 | twins `ShowSaveInSlot`, `ShowBrokenSaveInSlot` | Recipe D or M |
| `save/MemoryCardGameFolder.cpp` | 9.39 | two functions, complex 13 and 9 | not looked at closely |
| `save/MemoryCardWrite.cpp` | 9.48 | `WritetoMemCard`: complex 17, 92 lines | not looked at closely |
| `save/MemoryCardLoad.cpp` | 9.60 | `LoadSavedGame`: 70 lines, one too many | one extraction may do |
| `save/MemoryCardFolders.cpp` | 9.68 | `LookForRootDirectory`: complex 10 | one extraction may do |
| `save/MemoryCardStartUp.cpp` | 9.84 | `NeedsRoomForSave`: bumpy 2 | G or P |
| `core/GameTidyModels.cpp` | 8.71 | `MoveAtomicMemory` 18, `MoveColModelMemory` 14, bumps | six drafts without gain |
| `core/GameTidy.cpp` | 9.09 | `MoveTextureMemoryCB`: complex 11, a condition of 3 parts; `ProcessTidyUpMemory`: bumpy | not drafted; it is compiled with `USE_CUSTOM_ALLOCATOR` only |
| `core/Timer.cpp` | 9.24 | `Update` in three versions, complex 9 to 11 | not looked at with the new checks. Time decides everything in a game: keep each read of the clock where it is |
| `rw/TexRead.cpp` | 9.43 | `CreateTxdImageForVideoCard`: complex 11, bumpy, 74 lines | earlier drafts without gain |
| `extras/custompipes.cpp`, `rw/TxdStore.cpp` | 9.68 | plain numbers as arguments | A or V for two values that belong together |

**The memory card files need care:** no game plays them, and only the setting `PS2_MENU` compiles them. Compile each step with it, leave the halves under `#if defined(PS2)` as they are, since nothing here compiles them, and count these steps as not proven. A round takes them as any others.

**`Frontend.cpp` (4.56).** Nearly all of it is `CMenuManager::Draw`: 586 lines, complex 175, 26 bumps. In the order of the function, what could go:

1. **The switch with "On" and "Off"** (`MENUACTION_CTRLVIBRATION` to `MENUACTION_MOUSESTEER`, about 120 lines). The cases that only say `rightText = GetTextOfSwitch(...)` for a variable fit a table with the action and the address of the variable (L; `rowtable.py` reads the address of a field since today). The aspect ratios inside it (`AR_AUTO` to `AR_21_9`) are a table of values of their own (W or L). What stays, sound card, speakers and screen size, goes with Recipe X.
2. **The columns and line heights of each page** (the switch with `MENUPAGE_STATS` to `MENUPAGE_SAVE`, about 90 lines): Recipe R with one struct for what the cases set, then a function of its own; R takes an `#if` inside since this afternoon. This is the largest piece without a draw call.
3. **The custom options** (`MENUACTION_CFO_DYNAMIC`, `MENUACTION_CFO_SELECT`, about 40 lines, nested 7): one function that gives back the text (E).
4. **The search for the row under the mouse** (`if (!foundTheHoveringItem)`, about 55 lines, nested): E; first look which of `foundTheHoveringItem`, `m_nCurrOption` and the rest are read behind it, at most two may go out.
5. **The help texts at the end of each row** (`FEA_3DH`, `FED_RES`, five blocks of `if`): they change nothing local, so one E for all. The pairs with `==` and `!=` may then be twins (D).
6. **The title, the label and the switch over its text** (the first 60 lines), and the back button of the map: E for each.

**Splits by theme afterwards** (each has to raise the score of the original): `DisplaySlider`, `DrawRadioIcons`, `DrawBarOfOption`; `MessageScreen`, `FadeIn`, `DrawSplashScreen`, `SetFontOfMessage`; the new functions for texts at the right side; those for the columns. These are ideas from reading the code; none is drafted or scored here. If you have a draft for one, yours wins.

**ROUND 80 PASSED, AND `peds/PedDamage.cpp` IS YOURS AGAIN** (2026-12-30 19:19): four steps, 6.59 to 7.87, so read it anew. Merge `campaign/win-80` first; it has master 9cd954663, round 80 and your six steps in the `Frontend*` files.

**A NEW CHECK AND THREE REPAIRED ONES** (2026-12-30 18:38, in the commit that brings this line; `PLAYBOOK.md`, "What the checks take since 30 December"). Take `tools/` from `campaign/win-01`.

- **New, `sameif.py`, asked by `step.py`:** a new struct, enum or table in a `.cpp` stands under the same `#if` as all that use it. A step from round 78 broke `GTA_PC_CONTROLS` that way.
- **No longer refused:** `A->m_fMass*factor;` in Recipe V (`PhysicalImpact.cpp`); `const CVector &pos = ...;` and a list of pointers in Recipe A (`WorldFindInCubeSectors.cpp`); in Recipe L a case that stays in the smaller `switch` as a block (`ControllerTextKeyboard.cpp`, `RadioDisplay.cpp`: a draft of each passes `rowtable.py`).

**LENT TO LANE MAC** (2026-12-30 18:25): all of `src/vehicles`, `src/weapons` and `src/objects`, and `src/control/CarCtrl*`, with everything that is split from them. `CarDoorAnim.cpp` stays yours, as do `src/collision`, `src/peds` without lane mac's files, `Frontend*` and the menus. Make no more steps in the lent files. If you have finished steps in them that are not pushed yet, push them now and name them in your log.

**ROUND 79 PASSED, AND THE FILES THAT LANE WIN HAD KEPT ARE YOURS AGAIN** (2026-12-30 18:01): `control/CarCtrlSpawn.cpp`, `control/CarCtrlSteer.cpp`, `collision/TempColModels.cpp`, `objects/ParticleObjectAdd.cpp`. Merge `campaign/win-79` first; it has round 78 and the last steps of lane win in these files.

**`PedDamage.cpp` IS LANE WIN'S UNTIL ITS ROUND** (2026-12-30 17:50). If you have a draft for it, leave the draft as it is, and don't make steps in this file. `PedCar.cpp`, `CarDoorAnim.cpp` and `Frontend.cpp` stay yours; push what you have there.

**THE LAST THREE CHECKS ARE ON, THE ONE FOR `PedDamage.cpp` AMONG THEM** (2026-12-30 17:38, in the commit that brings this line; `PLAYBOOK.md`, "What the checks take since 30 December"). Take `tools/` from `campaign/win-01`.

- **Recipes V and R in a function with an `#if`** no longer ask `samewords.py`.
- **A moved `return` in a helper with variables of its own:** only in lanes mac and lap2, not in yours.
- **Recipe F, a constant table in front of its function,** for every lane. `ParticleInitialise.cpp` (lane lap2) goes from 9.51 to 10 with it.
- **Recipe L** reads three more things: `};` behind a switch, cases in braces, and the address of a field in a row. `GetRadarTraceColour` (`RadarSprites.cpp`) and `SetNamedKey` (`events.cpp`, 7.97 to 8.97: a table for 44 keys, the function keys stay in a small switch behind the loop) are accepted with it.

Every `tools/` test passes (891 of 891).

**ALL NINE WIDER CHECKS ARE ON** (2026-12-30 16:12, in the commit that brings this line; `PLAYBOOK.md`, "What the checks take since 30 December"): a declaration of an existing function in a split, a copy of a `const T &` in Recipe A, `T const &`, a field of another object as a value in Recipe V, a struct with an `#if` inside in Recipes V and R, and a function that was written anew in a split-off file. Take `tools/` from `campaign/win-01`. **One check is stricter now:** a new function has to take a number as the type that it had, or `logic.py` refuses (`numbertypes.py`). Every `tools/` test passes (877).

**START HERE** (2026-12-30 16:03):

1. **Merge `master` first** (abaff3231, pull request 51). It holds round 77 with your own last batch. Then take `tools/` from `campaign/win-01`.
2. **Your files:** all that `backlog.csv` gives lane lap1, among them `Frontend.cpp`, `FrontendControllerBound.cpp`, `CollisionLineBox.cpp` and `PedDamage.cpp`; new are `CarInput.cpp` and `WeaponFire.cpp`. **Not yet:** `control/CarCtrlSpawn.cpp`, `control/CarCtrlSteer.cpp`, `collision/TempColModels.cpp` and `objects/ParticleObjectAdd.cpp`. Lane win has steps in them that have not been played; you get them after that round.
3. **The wider checks:** all nine are on, see above. The check that `PedDamage.cpp` needs is on, too; the file is lane win's for now, see above.

**GO ON WITH ALL STEPS** (2026-12-30 13:56). `logic.py` is repaired in the commit that brings this line: a write to a `static` variable, a reference parameter or a local whose address somebody holds has to stand in both texts, at the same place and with the same value. Take `tools/` from `campaign/win-01`. **Steps since your last batch that touch such a line** have to be judged again: `python tools/refactoring/logic.py COMMIT`. Every `tools/` test passes (827).

**ROUND 77 PASSED WITH YOUR BATCH** (2026-12-30 15:11, `campaign/lap1-13` at 50163fabe): 199 of 199 games are the same as the original. All 23 steps in effect stay. Not proven, read by hand and right: 42da1286c (Frontend), 6fa198471 (FrontendButtons). 6fa198471 (Recipe X) was compared by `splitswitch.py` as well.

**ROUND 74 PASSED WITH YOUR BATCH** (2026-12-30 13:45, `campaign/lap1-13` at 35a13c617): 199 of 199 games are the same as the original. All 59 steps in effect stay. New at 10: `CarCtrlModels.cpp`, `HeliCatalina.cpp`, `PedObjectiveTarget.cpp`, `Train.cpp`. The compiled code was compared, every build setting tried, unset variables looked for and each unproven step read by eye.

- **The steps that write a reference parameter or a `static` variable** (69480c9fa, 8849dd050, b98dfc219, fb402b6ed, 371449de5, 6e30642f7, a8c9cfdc3) are right: the repaired `logic.py` finds 8849dd050 and a8c9cfdc3 the same; the other five are of Recipe X and L, which it can't read, and were read by hand.
- **2bee2ccee, a14a76ddc (`HandlingMgr.cpp`) and cbb33c2bf (`PedCar.cpp`)** were reported for variables that might be unset. False alarm: each is set before.
- **884a3de63** (`CollisionVerticalTriangle.cpp`): the four checks stand in the old order.
- **Not proven:** 6e30642f7 and 371449de5 and 51c1fba56 and 9ad23c7dc and e2f61ee60 (FrontendBackground), 1a71e8ddc (PedThreats), 6edd0e6d4 (PedObjectiveTarget), b9b80d703 and 69480c9fa (HandlingMgr), a8c9cfdc3 and fb402b6ed (HeliCatalina), b98dfc219 (VehicleInflictDamage). `play-by-hand.md` has them.

**ROUND 71 PASSED WITH YOUR BATCH** (2026-12-30 11:58, `campaign/lap1-13` at 5cf4fe588): 199 of 199 games are the same as the original. All 27 steps in effect stay. New at 10: `EmergencyPedMedic.cpp`, `PedCloseCarDoor.cpp`, `PedExitCarRoom.cpp`, `PedInAir.cpp`, `PedWaitState.cpp`. The compiled code was compared, every build setting tried, unset variables looked for and each step read by eye.

- **b28bca1a5** (`PedObjective.cpp`) names no evidence in its message. It was looked at by itself: `logic.py` finds the same logic before and after, a reader found no difference, and the games ran the same. It stays; the next time, let `step.py` write the evidence line.
- **a0fbf8173** (`PedProcess.cpp`) was reported for three pointers that might be unset. False alarm: every way that gets there has set them.
- **Not proven:** 80b8d0b37 (FrontendButtons), b93f1c646 (PedExitCarRoom), 5ad88d0f7 (FrontendOptionActions), 000592335 (PedObjective), 406015d39 (FrontendInput), e8714c04f and f205c0454 (PedInAir), 84a37986d and 5b35eebf2 (PedWaitState), a9eb102d1 (EmergencyPedMedic), 38c273596 and 002d0e13e (PedProcess). `play-by-hand.md` has them.
**YOUR FOUR LIMITS, SORTED** (2026-12-30 11:42)

- **`PedDamage.cpp`: both were misreadings, and both are repaired** in `logic.py`: a `bool` copied from a field of a struct is a copy now, not a test, and the order of start values no longer counts when the function has a `switch`. Take `tools/` from `campaign/win-01` and try your steps again. Lane win has tested the repair with steps of its own making, not with yours; if one is still refused, write the message here.
- **`FrontendInput.cpp`: the tool allows it already.** Open the series with `--smell` instead of `--function`: `python tools/refactoring/series.py open --file src/core/FrontendInput.cpp --smell "Complex Method"`. It then covers every function of the file, with at most 20 steps and that one goal.
- **`PedCar.cpp`** (a field such as `a.b` as a value in Recipe V) **and `Frontend.cpp`** (a struct with an `#if` inside, Recipes V and R): both would let in a new kind of step, so they wait for the owner, in `what-is-left.md`. Leave them until then.
- **New refusal:** a step that copies a reference into a variable before a call that may change it, where the old code copied it after the call. That was a gap in the check.

**MORE FILES FOR YOU, start here** (2026-12-30 11:17, `backlog.csv`). Lane win lends them; the older note below still holds.

- **You have now, with everything split from them:** all of `src/vehicles`, `src/collision`, `src/objects` and `src/weapons`, and the `CarCtrl*` files. That includes `Automobile`, all `CarUpdate*` files and `Train`.
- **Not yet yours,** because lane win has steps drafted in them: `control/CarCtrlSpawn.cpp`, `control/CarCtrlSteer.cpp`, `vehicles/CarInput.cpp`, `collision/TempColModels.cpp`, `weapons/WeaponFire.cpp` and `objects/ParticleObjectAdd.cpp`. They follow after their round; leave them alone until a line here says so.
- **Lane win keeps** audio, core, renderer, rw, save, entities, `skel/win`, the PS2 files and the rest of `src/control` that is no other lane's.
- **The files below 10,** 53 of them, scored on `campaign/win-69`. The last column says what lane win tried. "Tried" means that a check refused it or that the score didn't rise. A recipe that is newer than the try may still work; the same step again will not.
- **Plain numbers** ("Primitive Obsession"), measured on all our files: it goes away when fewer than about 30 % of all arguments in a file are of type `int`, `float`, `bool`, `char` or `short`; `int32`, `uint8` and the like seem not to count. Neighbouring numbers in one struct (Recipe A) bring the share down. Scored, not yet compiled: five files with 2 to 6 such steps each went from 9.68 to 10. Use a series, because most single steps don't raise the score.

| File | Score | What holds it back | Tried by lane win |
|---|---|---|---|
| `collision/CollisionModels.cpp` | 5.97 | brain method `ProcessColModels`, bumpy `ProcessColModels` 18, nested `ProcessColModels` 5, large | extractions from the loops and helpers for unpacking |
| `collision/CollisionVertical.cpp` | 6.52 | brain method `ProcessVerticalLine`, bumpy `ProcessVerticalLine` 10, nested `ProcessVerticalLine` 4, large | extractions from the loops |
| `vehicles/CarPreRender.cpp` | 7.80 | bumpy `PreRender` 4, bumpy `SmokeFromExhaust` 3, whole file complex, complex `PreRender` 25, complex `ShowSiren` 13 | six extractions, two more on 30 December |
| `weapons/WeaponInstantHit.cpp` | 8.05 | bumpy `FireInstantHit` 6, complex `FireInstantHit` 25, large `FireInstantHit` 218, arguments | steps on `FireInstantHit`; its variable `target` may be read before it is set: steps there need identical code. The known bug there stays |
| `vehicles/CarBuoyancy.cpp` | 8.25 | bumpy `ProcessBuoyancy` 3, nested `ProcessBuoyancy` 6, whole file complex, complex | steps on `ProcessBuoyancy` |
| `collision/CollisionLineModel.cpp` | 8.31 | bumpy `ProcessLineOfSight` 9, complex `ProcessLineOfSight` 32, large `ProcessLineOfSight` 104, arguments | extractions from the loops |
| `vehicles/HandlingMgr.cpp` | 8.52 | whole file complex, complex `SetHandlingField` 34 | steps on `SetHandlingField` |
| `collision/CollisionSphere.cpp` | 8.54 | bumpy `ProcessSphereTriangle` 2, complex `ProcessSphereBox` 21, complex `ProcessSphereTriangle` 18, large | nothing yet |
| `vehicles/CarDoorAnim.cpp` | 8.64 | whole file complex, complex `ProcessOpenDoor` 29 | seven steps (extractions, and door, anim and time in one struct): all refused by `splits.py`, "no line of ProcessDoorCloseAnimation is as it was in the original". Leave the file until that is decided |
| `collision/CollisionLineBox.cpp` | 8.72 | bumpy `ProcessLineBox` 6, complex `ProcessLineBox` 26, large `ProcessLineBox` 92 | nothing yet |
| `collision/CollisionTestLineBox.cpp` | 8.81 | bumpy `CrossesSideOfBox` 4, bumpy `CrossesZPlaneInBox` 2, whole file complex, complex `CrossesSideOfBox` 11 | steps on both functions |
| `vehicles/CarHydraulics.cpp` | 8.90 | bumpy `HydraulicControl` 6, complex `HydraulicControl` 14, large `HydraulicControl` 93 | one extraction |
| `objects/ObjectDamage.cpp` | 8.91 | bumpy `ObjectDamage` 3, complex `ObjectDamage` 21, condition `ObjectDamage`, large `ObjectDamage` | steps on `ObjectDamage` |
| `vehicles/CarBodywork.cpp` | 9.10 | complex `DamageHitPiece` 22, plain numbers | a table for the four doors and a switch of its own for the wings. New idea, only scored: X for the four wings, then `impulse` and `impulseMult` in one struct in seven functions, 9 steps, 9.10 to 9.17; 29 of 55 arguments are plain numbers |
| `vehicles/Transmission.cpp` | 9.16 | bumpy `CalculateDriveAcceleration` 3, complex `CalculateDriveAcceleration` 14, arguments `CalculateDriveAcceleration` | steps on `CalculateDriveAcceleration` |
| `weapons/BulletSniper.cpp` | 9.16 | bumpy `TestForSniperBullet` 3, complex `TestForSniperBullet` 14, arguments `TestForSniperBullet` 6 | steps on `TestForSniperBullet` |
| `weapons/ExplosionAdd.cpp` | 9.22 | complex `AddExplosion` 14, large `AddExplosion` 86, arguments `AddExplosion` 5 | steps on `AddExplosion` |
| `collision/CollisionTestLine.cpp` | 9.29 | bumpy `TestLineOfSight` 4, complex `TestLineOfSight` 20 | three steps on the loops |
| `collision/CollisionVerticalTriangle.cpp` | 9.36 | complex `ProcessVerticalLineTriangle` 12, arguments `ProcessVerticalLineTriangle` 7 | nothing yet |
| `vehicles/VehicleInflictDamage.cpp` | 9.36 | complex `IsProofAgainst` 23 | steps on `IsProofAgainst` |
| `vehicles/Cranes.cpp` | 9.38 | arguments `ActivateCrane` 12, plain numbers | 28 of 42 arguments are plain numbers |
| `vehicles/VehiclePhysics.cpp` | 9.38 | arguments `ProcessWheel` 12, arguments `ProcessBikeWheel` 13, plain numbers | 29 of 60 arguments are plain numbers |
| `control/CarCtrlSteerMission.cpp` | 9.44 | complex `SteerAICarWithPhysics_OnlyMission` 20 | splitting the switch (X), by three groups of cases |
| `control/CarCtrlSpawnClasses.cpp` | 9.47 | complex `SetUpCarOfClass` 19 | steps on `SetUpCarOfClass` |
| `vehicles/CarGenProcess.cpp` | 9.53 | bumpy `DoInternalProcessing` 3, complex `DoInternalProcessing` 11 | `DoInternalProcessing` has a variable (`pCar`) that may be read before it is set: steps there need identical code |
| `vehicles/CarHeadlights.cpp` | 9.53 | bumpy `ShowHeadLightsFromAhead` 3, complex `ShowHeadLightsFromAhead` 9 | merging the pairs left/right |
| `vehicles/CarLights.cpp` | 9.53 | bumpy `ShowTailLightsFromBehind` 4, complex `ShowTailLightsFromBehind` 10 | merging the pairs left/right |
| `weapons/ProjectileAdd.cpp` | 9.57 | complex `AddProjectile` 10, large `AddProjectile` 77 | steps on `AddProjectile` |
| `weapons/WeaponInfo.cpp` | 9.58 | large `LoadWeaponData` 75 | steps on `LoadWeaponData` |
| `vehicles/HeliCatalina.cpp` | 9.60 | complex `FindTargetOfCatalina` 14 | one step on `FindTargetOfCatalina` |
| `control/CarCtrlSteerPhysics.cpp` | 9.66 | complex `SteerAICarWithPhysics` 12 | steps on `SteerAICarWithPhysics` |
| `weapons/ExplosionUpdate.cpp` | 9.66 | complex `DoEffectsOfType` 12 | splitting the switch (X) |
| `collision/ColPoint.h` | 9.68 | arguments `Set` 5 | nothing yet |
| `collision/ColTriangle.cpp` | 9.68 | arguments `Set` 6 | nothing yet |
| `collision/CollisionLine.cpp` | 9.68 | arguments `ProcessLineTriangle` 6 | nothing yet |
| `control/CarCtrlChooseModel.cpp` | 9.68 | complex `ChooseCarModel` 9 | steps on `ChooseCarModel` |
| `control/CarCtrlModels.cpp` | 9.68 | complex `ChooseGangModelByShares` 10 | steps on the choice of the gang model |
| `control/CarCtrlPath.cpp` | 9.68 | condition `PickNextNodeRandomly` | steps on `PickNextNodeRandomly` |
| `control/CarCtrlSteerPedals.cpp` | 9.68 | plain numbers | 11 of 16 arguments are plain numbers |
| `control/CarCtrlWeaveAngle.cpp` | 9.68 | plain numbers | 22 of 37 arguments are plain numbers |
| `vehicles/Boat.cpp` | 9.68 | arguments `SprayParticles` 5 | steps on `SprayParticles` |
| `vehicles/CarGen.cpp` | 9.68 | arguments `Setup` 12, arguments `CreateCarGenerator` 12 | nothing yet |
| `vehicles/CarRender.cpp` | 9.68 | complex `AddWheelDirtAndWater` 10 | two extractions |
| `vehicles/CarSuspension.cpp` | 9.68 | plain numbers | 32 of 72 arguments are plain numbers |
| `vehicles/CraneMove.cpp` | 9.68 | plain numbers | 21 of 27 arguments are plain numbers |
| `vehicles/HeliUpdate.cpp` | 9.68 | plain numbers | 11 of 21 arguments are plain numbers |
| `vehicles/Train.cpp` | 9.68 | plain numbers | 20 of 46 arguments are plain numbers |
| `weapons/ProjectileInfo.cpp` | 9.68 | plain numbers | 13 of 27 arguments are plain numbers |
| `weapons/Weapon.cpp` | 9.68 | arguments `ProcessLineOfSight` 13 | nothing yet |
| `weapons/WeaponImpact.cpp` | 9.68 | arguments `DoBulletImpact` 6 | steps on `DoBulletImpact` |
| `weapons/WeaponMelee.cpp` | 9.68 | complex `FireMelee` 10 | steps on `FireMelee` |
| `weapons/WeaponProjectile.cpp` | 9.68 | arguments `Find3rdPersonCamTargetVectorFromCachedVectors` 7 | nothing yet |
| `weapons/WeaponSpread.cpp` | 9.68 | arguments `Find3rdPersonCamTargetVectorFromCachedVectors` 7, arguments `AimUpOrDown` 5, arguments `SpreadShot` | steps on the long argument lists |

**YOUR FILES ARE BACK** (2026-12-30 10:05, `backlog.csv`). This replaces the loan of 29 December and the note of 28 December.

- **You have, with everything split from them:**
  - all of `src/peds`, except `PedFight*`, `Cop*` and `Civilian*`, which are lane mac's. So also `PedDamage`, `PedInterests`, `PedLineUp`, `PedInvestigate*`, `PedAI`, `PedObjective` and the files of the player;
  - `Frontend*` and `FrontEndControls*`, except the PS2 menu (`Frontend_PS2*`, `FrontendPs2*`, `FrontendTriggers.h`), which is lane win's;
  - `MenuScreensCustom.cpp`, `frontendoption.cpp`, `RoadBlocks.cpp`, `General.h` and `templates.h`.
- **Round 70 passed** (2026-12-30 11:32): `core/FrontendControllerBound.cpp` is yours now. Take it from `campaign/win-70`, where lane win took it from 6.90 to 7.69. `PedObjective.cpp` and `PedSetEntityObjective.cpp` are yours since 10:18.
- **First:** stay on `campaign/lap1-13`. All of it is in `master`, so fast-forward it to `master` (958477d6c, with pull request 49), then merge `campaign/win-129` (round 129 passed; it holds the rounds before too) into it. The two join without a conflict. Then copy `tools/`, `docs/refactoring/` and the whole test driver (every `src/extras/` file with `arness` in its name) from `campaign/win-01` as files, but keep what your lane wrote in its own logs and splits. Never merge `campaign/win-01`.
- **First:** stay on `campaign/lap1-13`. All of it is in `master`, so fast-forward it to `master` (958477d6c, with pull request 49), then merge `campaign/win-128` (round 128 passed; it holds the rounds before too) into it. The two join without a conflict. Then copy `tools/`, `docs/refactoring/` and the whole test driver (every `src/extras/` file with `arness` in its name) from `campaign/win-01` as files, but keep what your lane wrote in its own logs and splits. Never merge `campaign/win-01`.
- **Your unfinished drafts of 29 December** count only if the file is still as it was when you drew them; else draw them again. Lane win left `FrontendButtons.cpp`, `PedCar.cpp`, `PedProcess.cpp`, `PedThreats.cpp`, `PedWalkAround.cpp`, `Frontend.cpp`, `General.h` and `templates.h` alone. One slip: 8d71004f5 (round 64) changed `Frontend.h`: `PrintControlsOfAction` takes its action, start and spacing in a struct, `CRowOfAction`, that stands in front of the class. If that clashes with a draft of yours, keep both.
- **To repair in `PedThreats.cpp`:** the comment "returns event id, parameter is optional" belongs above `FindClosestCrime`. Since c38d3a8d1 it stands above `IsCrimeToReport`.
- **The recipes that are on:** all in `PLAYBOOK.md`, also J, W, O, V, R, L (since 29 December also with functions) and X (since 29 December). With the Windows compiler your computer makes all their checks itself; the games are played in a round.
- **Two random numbers in one expression** (new, `PLAYBOOK.md`): C++ leaves open which is drawn first, and a word-for-word move turned two of them round in round 69. `step.py` now refuses such a step unless `drawn.py` shows the old order in the compiled code. That works on your computer. If it is refused, leave the step out. **In the tools since `792534f0b`:** copy `tools/` from that commit or a later one. With older tools, search each function yourself for two random numbers in one expression or in the arguments of one call, and leave such a function alone.
- **"READ IT YOURSELF":** read each line that `step.py` prints with these words before you go on, also when a script runs your steps. One was overlooked in round 69.
- **`trial.py`:** its four relaxed rules held for lanes mac and lap2 only then; for you since 30 December, see the top.
- **Decided since, and on:** a new line that declares an existing function in a split's header; Recipe A with a `const T &` as a value; Recipe L or X where a case runs on into `default: break`; Recipe L in a function that returns nothing and has several loops; `const T &` read as `T const &`, and reading the class of an object. A step that needs one of them is refused; leave it.
- **Batches:** push a tip with 60 to 100 steps, and lane win plays it in its next round. You need the new original (below) only if your computer plays games itself.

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

**Code that the played build leaves out by an `#if` may be changed again** (2026-12-27 12:05, take the tools from campaign/win-01). Without equal machine code such a step goes in as not proven, if `everybranch.py` finds old and new the same in every branch of the `#if`s; `step.py` asks it by itself. That goes for lines, functions and whole files that the build leaves empty. If the script can't read the step, it is refused. The steps in `left-out-waits.csv` stay as they are: the owner has decided that.

## Rounds, newest first

- 2026-12-29 07:20 ROUND 60 PASSED, 195 of 195: `campaign/lap1-13` at ec66ac427 (64 steps on top of 059cd3d06, 5 more undone in it), on top of `campaign/win-59` and with 13 steps of lane win; the joined branch is pushed as `campaign/win-60`. Nothing has to be undone; go on on your branch. By recipe: E 44, P 11, D 5, G 3, V 1, and all of them stay. No game differed. New at 10: `CdStream_win.cpp`. The unproven steps and those that were not compared were read, old beside new, and are fine.
- 2026-12-29 10:30 ROUND 63 PASSED, 195 of 195: `campaign/lap1-13` at ea3d897ff (64 steps in effect on top of ec66ac427), together with 27 steps of lane win; the joined branch is pushed as `campaign/win-63`. Nothing has to be undone. By recipe, undone steps included: E 35, P 16, D 12, M 3, G 1, V 1, W 1. Read by eye, not proven: 4bf344c3e, c9903c754, c97d4b135, cfe79a74c, a550235e7, 21d334c81, eb9632b6b, e4a593d66, 3b40f276e, 6424f31ef, c38d3a8d1; all do what the old code did. The repaired check for unset variables found nothing in the batch.
- 2026-12-29 05:42 ROUND 59 PASSED, 195 of 195: `campaign/lap1-13` at 059cd3d06 (89 steps on top of d0564e961, 5 more undone in it), on top of `campaign/win-58`; the joined branch is pushed as `campaign/win-59`. Nothing has to be undone; go on on your branch. By recipe: E 47, P 19, D 9, G 9, R 3, M 2, and all of them stay. No game differed. New at 10: `FrontendMap.cpp`, `FrontendMessages.cpp`, `PedEvade.cpp`, `custompipes_d3d9.cpp`. The unproven steps and all of `custompipes_d3d9.cpp` and `winVideo.cpp` were read, old beside new, and are fine.
- 2026-12-29 03:58 ROUND 57 PASSED, 195 of 195: `campaign/lap1-13` at d0564e961 (57 steps on top of 544e36d70), together with 20 steps of lane win; the joined branch is pushed as `campaign/win-57`. Nothing has to be undone; go on on your branch. By recipe: E 31, P 18, G 3, W 3, D 1, O 1, and all of them stay. No game differed. The program that tries every input agrees with the three value tables (18d963c71, e0f37e7b7, 480e7de9c). All of `PedProcess.cpp` was read, old beside new, and is fine. One small thing for a later step: the comment "returns true when the ped is to be removed" now stands above `HasToLookAhead` and belongs to `DriveInCar`.
- 2026-12-29 02:08 ROUND 55 PASSED, 188 of 188: `campaign/lap1-13` at 544e36d70 (70 steps on top of 2b6072bef), together with 13 steps of lane win; the joined branch is pushed as `campaign/win-55`. Nothing has to be undone; go on on your branch. By recipe: E 43, P 14, G 5, C 3, D 2, O 2, S 1, and all of them stay. No game differed. The one split is identical. New among the unproven steps, all read and fine: b3480fa31, 1b5b9ea10, 1a05ff3ca, 707228b9d.
- 2026-12-29 02:03 PASSED: campaign/lap1-13 at 544e36d70f and campaign/win-55 at 7b4362f34a, merged together with master 4c341cb04b, 188 of 188, the merged src/ is tree e62c3636bd5e13f1bf0cd0846dab126b4e56d03b
- 2026-12-29 01:40 SPLIT THE SAME, `campaign/lap1-13` at 544e36d70: the compiled code of the one new split is the same as before, also the order of calls: `PedProcessStates.cpp` from `PedProcess.cpp` (2149821fd). The four steps that nothing proves (b3480fa31, 1b5b9ea10, 1a05ff3ca, 707228b9d) and the two that were not compared under two settings (f89e61862, d93dbeb27) are read and fine. Nothing breaks under any of the 185 settings. Round 55 plays these 70 steps together with 13 of lane win (`campaign/win-55`).
- 2026-12-29 00:59 ROUND 54 PASSED, 188 of 188: `campaign/lap1-13` at 2b6072bef (62 steps) on top of `campaign/win-53`. Nothing has to be undone; go on on your branch. By recipe: E 36, P 12, G 5, C 3, S 3, D 1, M 1, O 1, and all of them stay. Two of the three splits are identical; in the third, 108748c98, `SelectOptionOfScreen` is no longer `static`, because the new file calls it, and the text of an assert that the played build leaves out names another function. `s99_seed1` differed once, in the state of the shadows at frame 2561; it was the same in 20 more plays, as was the original in 20, so it is noted as an odd run (`odd-runs.csv`), not as a fault of a step. Nothing breaks in 185 build settings. Read by eye, all fine: ea07e9f47, d843d1b1d, cecc6f07e, c30976160, 2ef79ba28, bf6d1c8c2, f5ce74283, 064e9ac0c, b74c41d85, 05766a7c7, ca36a6a57, ce84c47b4, 5ea9e4d55, 6e55b7634. 5019694b7 was compared by a script: only the two returns differ, and the caller returns on true. Outside the new files these are better: `FrontendButtons.cpp` 3.17 to 6.47, `PedInterests.cpp` 5.68 to 6.08, `PedProcess.cpp` 1.67 to 2.63, `PedMove.cpp` 9.24 to 10, `FrontendProcess.cpp` 9.36 to 9.66.
- 2026-12-29 00:55 PASSED, round 54: campaign/win-54 at 5d557727a2a1b0d3cc4d7f5f98dd9f26f9a097de (campaign/lap1-13 at 2b6072bef on top of campaign/win-53), merged with master 4c341cb04b00ed23e46621cac64c44ede6dcc86d, 188 of 188, the merged src/ is tree 428d631e3166d14f9773fc509125125a4ab2f62f
- 2026-12-29 00:31 SPLITS THE SAME, `campaign/lap1-13` at 2b6072bef: the compiled code of the three new splits is the same as before, also the order of calls: `PedCollisions.cpp` from `PedProcess.cpp` (845c8d9b9), and `FrontendOptionValues.cpp` and `FrontendOptionActions.cpp` from `FrontendButtons.cpp` (47dff851d, 108748c98). More steps may rest on them. The 14 steps marked as not proven that lane win was asked to read are read, all fine. The 62 steps are played next, in round 54.
- 2026-12-27 07:20 LENT, take `backlog.csv` from campaign/win-01 before you go on: more open files of this lane are lane mac's for now, with everything split off from them (`owner` in `backlog.csv`). If you have changed one of them in a branch that is not in master, leave that change out; master's version stays.
- 2026-12-26 11:10 NEW, take tools and driver from campaign/win-01: 176 runs, with s120 `words` and a third file that holds the state of the game's objects. Recipe P may rest on `putback.py` where no run executes the condition, if it stands at one place and moves word for word; a block may move into a helper with a constant start value at its top; `return true;` alone behind `if(Helper(x))` has the runs of the helper's own `return true;`. The rules are in the last lines of `PLAYBOOK.md`.
- 2026-12-26 08:44 ORDER OF CALLS, take the tools of campaign/win-01. `step.py` now compares, in every function of the changed files and also for splits, the order in which the played build makes two calls of one expression (`callorder.py`). It refuses a step that turns it round, and prints READ IT YOURSELF where it cannot see it. It takes some 20 seconds a step. `gate.py` compares all files with the original game in each round. PLAYBOOK.md, "Two calls in one expression".
- 2026-12-26 08:04 NEW tools, take them from campaign/win-01. (1) A constant start value may go into several helpers if only one of their blocks can run (`starts.py`). (2) A helper may take an `#if` block with it although the setting that is not played gives other machine code, if the text is the same and the helper gets and returns plain variables of just its own types (`settings.py`); tried on the direction of friction in `PhysicalForces.cpp` and the smoke in `WeaponSpread.cpp`. (3) Protected members count like private ones (`members.py`). (4) Several random numbers in one expression: `ObjectDamage.cpp` stays refused, because the played build really calls them in another order after the step, although `putback.py` says identical.
- 2026-12-26 07:56 NEW, take the files from campaign/win-01: 175 runs. s119 `drift` (boats at anchor, on fire, smoking, falling, hit, wrecked, far away and on dry land) is recorded and in both maps; the driver there is the one every lane builds with now. `weak-lines.csv` has two new lines, both in `CBoat::ProcessControl`: `bIsInWater = false;` and `float splash1Size = speed;`.
- 2026-12-26 07:36 NEW, take the files from campaign/win-01: 174 runs. s117 `ram` (hard and soft hits between cars, pedestrians and boxes, heavy shots, people run over) and s118 `beside` (a pedestrian gets in as the driver beside a passenger who stays, and the nearest door for all kinds of taken seats) are recorded and in both maps; the driver there is the one every lane builds with now. `weak-lines.csv` has eight new lines: `model == MI_FIRE_HYDRANT && !Bobj->bHasBeenDamaged`, the whole condition of `CanComeToRest`, `bIsStanding = false` in `CWeapon::DoBulletImpact`, the upper limit in `ShakePadOfDriver` (two lines), `IsHardHit`, `IsCarriedByVehicle`, and the first line-of-sight check of `CAutomobile::IsRoomForPedToLeaveCar`. `checked-variables.csv`: `closestEntity` in `DoDoomAiming`, `DoTankDoomAiming` and `DoDriveByAutoAiming` was read in the code and is always set where it is used. `door` in `PedAnimDoorCloseCB` can really be unset, so steps there still need identical code. Two old bugs are new in `suspected-bugs.md`; both stay as they are.
- 2026-12-26 03:35 NEW, take the files from campaign/win-01: 172 runs. s116 `lamps` (the lamps, sirens and wheels of parked cars) is recorded and in both maps, the driver there is the one every lane builds with now. The coverage builds draw the same as the normal build, so what is drawn counts there, too. `weak-lines.csv` has 43 lines: new are the left headlight seen from behind and the four lamps with a drawing distance of 0 in `CAutomobile::PreRender` (their first two rows each), also in a helper with `(uintptr)car`. One helper for the left and the right lamp writes these lines in a new way, which the list cannot recognise: such a step needs identical code or a proof of its own.
- 2026-12-26 02:26 NEW, take the files from campaign/win-01: (a) 171 runs. s115 `nudge` (cars that bump into each other, small panes, the same order again) is recorded and in both maps; the driver there is the one every lane builds with now. (b) `weak-lines.csv` has 37 lines and a column `which` for equal lines. (c) `starts.py`: one helper may take the place of equal copies in several functions, each with the same start value, and a function in another file may set the variable through a reference if its body does not keep the address. (d) The `#else` of `#ifdef X` counts as `#ifndef X` in all tools, `defined(X)` too.
- 2026-12-26 00:45 NEW RUNS, take the files from campaign/win-01: 170 runs now. s110 `phone` rings the phones of the map and the player answers, s111 `firemen` has men get out of a fire truck and go to fires, s112 `fate=passenger` is death, arrest and a failed mission in a car that somebody else drives. They execute 82 more places of `Phones.cpp`, 30 of `EmergencyPed.cpp`, 5 of `CarAI.cpp` and 3 of `GameLogic.cpp`; both maps know them. All 19 planted faults were noticed, so no line of theirs is in `weak-lines.csv`.
- 2026-12-26 00:30 PASSED: campaign/mac-05 at f0a5c69678 and campaign/lap1-11 at ec6499cea3 and campaign/lap2-21 at 1e2cc70148, merged together with master c0b269c925, 167 of 167, the merged src/ is tree dbff6a2d5b01faa92ee95b73b88226f9a209e594. Each branch with that master, not played alone: mac-05 is tree 1742d5e91d2b323123943afb6ea744fe9d7af973, lap1-11 is 1ff1ae0ff5de4d1cc50fc91ae1079a160a3a7329, lap2-21 is d072d6aa4f2a3e85a179e6b215db9e225231b698
- 2026-12-25 23:35 NEW on campaign/win-01, files only: (a) `docs/refactoring/weak-lines.csv` lists 40 lines that runs execute without noticing a planted fault; `replayed.py` counts them as not executed, so a step that changes one needs identical code or `putback.py`. Of all steps so far 18 changed one. `putback.py` proves 11 of them whole, and for 7 each such line alone (`weak-proofs.csv`). (b) A constant start value may go into the helper with the only block that uses it (`starts.py`, conditions there): `goForward` in `CPed::Fight` works, `CarHit.cpp` and `PedFormation.cpp` have not been tried. (c) `CAutomobile::PreRender`: a step may rest on runs although `r1` to `b2` seem unset, as long as the lines, conditions, labels and exits around them stay; the siren block may move as a whole, with its declarations and `int i;`, word by word. No run lights a taxi sign, so that block still needs identical code.
- 2026-12-25 23:10 Take the tools from campaign/win-01. replayed.py: the lines of a whole case (Recipe C) have the runs of the lines they were, also `return true;` for `break;`. It refuses a statement that stands under other #ifs than before. identical.py: a table from a header may have an index with brackets of its own.
- 2026-12-25 22:45 Recipe C, take the tools from campaign/win-01: the case before may run on into the moved one, and the next case may stand in an `#ifdef`. In CPed::ProcessObjective KILL_CHAR_ON_FOOT, ENTER_CAR_AS_DRIVER, GOTO_AREA_ON_FOOT and LEAVE_CAR can be moved now. The upper case stays word by word; it cannot be moved itself.
- 2026-12-25 22:22 NEW RUNS, take the files from campaign/win-01: 167 runs now. s113 `wounds` hurts peds with every kind of weapon at every part of the body and breaks objects; s114 `deliver` brings cars to every kind of garage and executes 265 more places of Garages.cpp. s110 to s112 stay free for three runs of lane lap1. Both coverage maps know them. The end of `tools/replay_harness/README.md` lists the garage lines that no step may rest on.
- 2026-12-25 21:02 PASSED: campaign/lap1-10 at 3d16d0dbf6 and campaign/lap2-20 at b9b9db8d85 and campaign/mac-05 at 3a3d694838, merged together with master bc3650963a, 165 of 165, the merged src/ is tree 58241887f443c5786d4a8aecc0fdc5e01ed1e785
- 2026-12-25 20:43 NEW RUNS, take them from campaign/win-01: 165 runs now, and the animations of every ped and object are compared in every frame. s107 to s109 are new: orders that cannot be followed, attacks in odd situations, dents. Master bc3650963a passed all 165. The places in s107 to s109 that no step may rest on are named in `tools/replay_harness/README.md`; for s104 to s106 the animation lines count again.
- 2026-12-25 19:45 PASSED: campaign/lap1-10 at 3d16d0dbf6 and campaign/lap2-20 at b9b9db8d85, merged together with master bc3650963a, 162 of 162, the merged src/ is tree 5f6ec616f77ecddaf8afa02c72b2093d944a5ad2
- 2026-12-25 19:19 PASSED: campaign/lap1-10 at 3d16d0dbf6b7bbf5b4d54b410b266bb045e57d28, merged with master bc3650963a5b5707943bed56911ade8f19a708ad, 162 of 162, the merged src/ is tree 127b241187dbae579b572b0ff8f8eaf2513f91c7
- 2026-12-25 14:33 NEW RUNS AND TOOLS, take them from campaign/win-01: 162 runs now, s102 to s106 are new (signs, effects and glass, onlookers, followers, scraping along peds). They execute 445 more places, most in `Glass.cpp` (99), `ParticleObject.cpp` (98), `Fluff.cpp` (95), `PedAI.cpp` (80) and `PedFight.cpp` (30), and in files split off them. Both maps know them. s102 (signs) is played, but does not count as proof. TWO PLACES THAT s105 EXECUTES ARE NOT USED BY ANY RUN: the condition in `PedLeader.cpp` for a follower who leaves the car, and the 3000 ms wait in `PedFormation.cpp`: no step may rest on them. `logic.py` had a fault (functions that take a reference could count as harmless); it is repaired, and no accepted step has to be undone.
- 2026-12-25 13:18 PASSED: campaign/lap1-09 at 6970f8e73c00a14cb0dd291293937493a694b3fd, merged with master 377fd708f7bd4b3e5957dcbfe3085165aa58a3ed, 157 of 157, the merged src/ is tree 5af078a3dc2e8a22f1f50d2b5979e5fe5c1bee6c
- 2026-12-25 13:05 NEW RUNS, take them from campaign/win-01: 157 runs now, s89 to s101 are new (doors, peds run over, smashed objects, bullets, road blocks, adrenaline, open doors, shots, rubbing and meeting, brawls, scene editor, credits, rare menu pages). They execute 1,415 more places, most in `SceneEdit.cpp` (452), `Frontend.cpp` (156), `PedFight.cpp` (94), `Cam.cpp` (78), `Credits.cpp` (70), `Automobile.cpp` (66), `Ped.cpp` (60) and `Fluff.cpp` (57), and in files split off them. Both maps know them. s91 (smashed objects) is played, but does not count as proof yet.
- 2026-12-25 11:50 NEW RUNS AND A NEWER MAP, take them from campaign/win-01: 144 runs now. The new ones attack beside peds who lie on the ground, get up, stand or are dead (`floor`), and let passengers change seats to make room for one more (`seats`). They execute 112 more places, most in `PedFight.cpp` (51) and `Vehicle.cpp` (46), and in files split off them. The newer map is that of 7a4464be (lap1-08), used by every branch that contains it.
- 2026-12-25 11:40 PASSED TOGETHER: campaign/lap1-08 at 7a4464beac849e9b0deae3d5b55a86523760c1de, campaign/mac-05 at c8659825fd6a971d87b274948fe6b8a26a4e9b83, campaign/win-02 at 45472512154f37b8de1a0a051ac2b17987c82f17 and campaign/lap2-18 at 874db64eec33a6863e0e4e23adf7d48440f19a76, merged in this order with master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree 49ea6e94bdf9904462bb54d35608931c92d9da11. On the way, not played by itself: lap1-08 + mac-05 is tree b70739ab95828068c7ee0b1a9fb16eec56162b64, + win-02 is tree e2d480126ef9cc151d3d36883992e13aa3f471df. A merge of master into one of these branches needs no new round if its src/ holds nothing but these parts.
- 2026-12-25 11:12 PASSED: campaign/lap1-08 at 7a4464beac and campaign/mac-05 at 83e3a1d202 and campaign/lap2-18 at 874db64eec, merged together with master 2401cf291b, 142 of 142
- 2026-12-25 10:15 READY, take the tools of campaign/win-01: a small struct that carries arguments into a new helper may have `enum` fields, and `step.py` follows it (see "Outside functions" in the playbook). New rule, please read "Executed is not used" there: a line whose result no known run reads needs identical code or a new run.
- 2026-12-25 10:13 PASSED: campaign/lap1-08 at b63ce579233eba67f1956222130a89eda0d09581, merged with master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree e4bbe6c784a489a08b41062951f8013611b7698e
- 2026-12-25 00:15 TIP: if `step.py` refuses a helper because the compiler would then swap random-number calls in another line of the same function, first move that other line into a helper of its own, as a step of its own, and then try again. In `WeaponCar.cpp` that kept the order: `ScatterShot` first (7b069b890), then `BleedFromShot` (a91ab6f4a).
- 2026-12-24 23:12 READY, take the tools of campaign/win-01: a split may share up to ten `static` variables through its new header (`extern` there, the definition stays at its place), and a helper that needs a private member or a macro such as `MENU_X` may be a member function (Recipe E, point 2). `step.py` checks both. Take names that nothing else in the program uses. The step in `WorldFind.cpp` with `AddFoundEntity` holds now. Steps in `WorldLineOfSight.cpp`, `CameraProcess.cpp` and other files that were split twice find their runs again. `win.cpp`: a trial split with four of the seven variables passed all checks.
- 2026-12-24 22:45 SEVERAL RANDOM CALLS IN ONE EXPRESSION no longer close a function, take the tools of campaign/win-01. `step.py` reads from the optimised code whether their order stays the same (`drawn.py`, see "Replayed lines" in the playbook). Keep the expression token by token, in its function or in one new helper; runs have to execute it only if it moves. 
- 2026-12-24 22:45 `step.py` counts what a new helper gives back: more than two values are refused. For Recipe D, calls that differ in more than one value are refused: use Recipe M. Steps that are already accepted stay.
- 2026-12-24 22:45 TWO MORE RULES ARE IN THE PLAYBOOK, THEIR CHECKS FOLLOW: `static` variables that both files of a split need may become `extern` in its header (Recipe S), and when a helper may be a member function (Recipe E, point 2). `step.py` still refuses such splits until a line here says otherwise.
- 2026-12-24 22:10 TWO OUTPUTS ARE ALLOWED NOW, recipe E, point 4: a helper may write two outer variables that the function uses afterwards (both by reference, or one returned), a buffer to be filled counted as one. Its name has to say its one purpose in full, without "and". Three or more: skip the block. Accepted steps with two outputs stay. Copies that differ in two or three values are recipe M, not D; `RememberFirst` in the PedAttack files stays as it is.
- 2026-12-24 22:14 LESS IS REFUSED BY `logic.py`, take the tools of campaign/win-01: (1) a new helper that is called where the old text had a loop with `if(!f(...)) return false;`, as `IsColumnClear` in `WorldLineOfSightClear.cpp`: the runs of such lines are now followed through the marks of the calls and returns; (2) the name of an array given to a helper, as in `TempColModels.cpp` (`SetRadius`, `SetSurface`): its address never changes, only its elements; (3) `++*count`, `*count += n` and `*count = n` in a helper change what count points to, not count. `*count++` still counts as a change of count, and is no longer taken for `++*count`. Also closed: a value behind a macro that was read too early went unnoticed. All 696 accepted steps with replayed lines were judged again: none is refused newly.
- 2026-12-24 22:00 NEW RUNS AND A NEWER MAP, take them from campaign/win-01: 142 runs now. The new ones search the world in cubes, let planes start, land and begin their paths again, bring police helicopters that hover, shoot and are shot down, fill the memory for models, use every position of the cinematic camera and 30 camera modes, draw the collision shapes, and load islands on medium and high. They execute 905 more places, most in `Cam.cpp` (197), `Camera.cpp` (188), `Streaming.cpp` (151), `World.cpp` (82), `Heli.cpp` (74), `Collision.cpp` (45), `AudioLogic.cpp` (33) and `Plane.cpp` (26), and in files split off them. The check still looks at every single line. The newer map is that of master 3c396721, used by every branch that contains it.
- 2026-12-24 21:19 PASSED: campaign/lap1-07 at 239e99d02a and campaign/lap2-13 at 2e53d7bf3c, merged together with master 3c39672163, 133 of 133
- 2026-12-24 21:07 `everyswitch.py` on campaign/lap1-07 merged with master 3c396721 (tree 1c9b60d4): 184 settings, 3489 compilations, nothing broken. By itself the branch has 6 settings that do not compile (Script, PedModelInfo, Renderer, ShadowsEntity, ProjectileAdd); master has the repairs, so there is nothing to do.
- 2026-12-24 21:02 PASSED: campaign/lap1-07 at 239e99d02a245c0d6120649b4a04aad70b8e8ebd, merged with master 3c39672163e76173fe1caad9c44a78b0e9db6c04, 133 of 133, the merged src/ is tree 1c9b60d453e5c9c6727f2873ae52e32d19604535
- 2026-12-24 20:41 CHECKS ARE FAST AGAIN, take the tools of campaign/win-01. Since 5c099ff5 each check read the table of the splits again for every one of 322 files, over a minute in all. It is read once per commit now, and files are read with one `git` process, not one each.
- 2026-12-24 20:41 ONE FALSE ALARM LESS in `early.py`: a function that only reads, such as `GetSector(x, y)`, may be called with arguments. `aa618cc6a` passes again.
- 2026-12-24 19:28 NEW IN THE PLAYBOOK, recipe E, point 5: a block or loop whose jumps out are all the same `return <constant>;`, or all a bare `return;`, may be extracted. The helper returns `bool`: true there and false at its end, and the call reads `if(Helper(...)) return <constant>;` or `if(Helper(...)) return;`. No other jump enters or leaves the block, and the compiled code has to be identical, under the other settings too if an `#if` is involved. Replayed lines are not enough: use `--identical`.
- 2026-12-24 19:12 PASSED: campaign/lap2-11 at e6f944c432 and campaign/mac-04 at 05fcebf7bd and campaign/lap1-06 at c3cfe8af3b and campaign/lap2-12 at 6470e1e9e5, merged together with master 363f68f9c2, 133 of 133, the merged src/ is tree 7433386e0ce2485a0dfcf46af778ad18222024da
- 2026-12-24 18:50 PASSED: campaign/lap2-11 at e6f944c432 and campaign/mac-04 at 05fcebf7bd and campaign/lap1-06 at c3cfe8af3b, merged together with master 363f68f9c2, 133 of 133, the merged src/ is tree a53727a110762db989faf940edee0db1974a4401
- 2026-12-24 19:25 PASSED: campaign/lap1-04 at 109e90874aceb72ced0f90c3977353b977a1f50d, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 133 of 133, the merged src/ is tree 581fffab430c20d8bb06809c6fe1b0b5a03e433b
- 2026-12-24 19:36 NEW: RECIPE H, SHARE A COPIED HELPER (PLAYBOOK). [`copied-helpers.md`](copied-helpers.md) lists every static helper that a split family has more than once: which are true copies that must stay one function, and which only share a name. `step.py` now warns if a step changes one copy and leaves another behind. `series.py open --helper NAME` with several `--file` makes one series over all files that have a copy.
- 2026-12-24 19:03 FEWER FALSE ALARMS in `early.py`, take the tools of campaign/win-01. (1) A function of which every definition in src/ only reads, like `IsDebugOn()`, counts as writing nothing. (2) A store to a plain number by its name does not change something with another name; a store through a pointer or a reference still may. (3) Macros of the file are filled in first, so `MEM(x, y, z) |= 1` counts where it stands. (4) A value that is copied by the next call before anything can write is safe. `replayed.py` now also gives the reason of `logic.py`, not only "it is not certain". Tried on Radar.cpp (`ShowMarkerForDebugging`), ZoneCullTest.cpp and ZoneCullIndices.cpp: all three pass. My spellings of `MarkNeighbour` with the edge as an argument and of `CopyUsedIndices` in the line of 17:37 hold with these tools. Between 18:05 and now they were refused by mistake.
- 2026-12-24 18:40 `everyswitch.py` on campaign/lap1-06 at c3cfe8af: 184 settings, 877 compilations, nothing broken.
- 2026-12-24 18:40 SECOND RULE in `early.py`: a step with replayed lines is also refused if a helper gets a value that the old text did not read on every way: `a->b` with an `a` that may be nil, an index, a division, a call. It passes if the same pointer was read or tested before the call, or is read in any case after it. All earlier steps are judged: none has to be undone.
- 2026-12-24 18:40 DELETE `build/switches-*.json` IF IT HAS 8 BYTES (the right one has about 72 KB). A test could write an empty table there, and then `replayed.py` refused steps that it should accept. Take the tools of campaign/win-01, delete the file, and try again the steps that `replayed.py` refused since then. Nothing was accepted wrongly.
- 2026-12-24 18:05 PASSED: campaign/lap1-06 at c3cfe8af3b288279b51fc01f0bb01f9d6e47f211, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 133 of 133, the merged src/ is tree 8d0e2b4781d38657d7f29e80a0987cdd30c96b75. Its steps with replayed lines are judged again for values read too early, so it is no longer on hold.
- 2026-12-24 18:05 NEW CHECK in `logic.py`, take the tools of campaign/win-01: A helper reads its arguments once, at the call. If the old text read a member, a global, an array element or something behind a pointer or reference later, or anew in each round of a loop, and anything in between can write (a store that is not to a plain local variable, or a call that is not known to write nothing), the step is refused as "replayed lines". Give the helper the object instead (`Use(a)` and `a->b` inside), or let it build the value where it was built (`CColLine(p, q)` inside the loop, from `p` and `q` by reference). Identical code still passes. All steps so far with replayed lines are judged: none has to be undone.
- 2026-12-24 17:53 DO NOT USE `scan-column.patch` (it was in 171f374b, now removed): it can change the game. `LOSARGS` builds `CColLine(point1, point2)` anew for every sector, the patch once per column. Callers such as `CamFree.cpp` pass `colPoint.point` as `point1` and `colPoint` as the result, so a hit in one sector moves the start of the line for the next one. A helper that builds the line inside its loop, from `point1` and `point2` by reference, is fine. `logic.py` refuses it now.
- 2026-12-24 17:37 BOTH LIMITS OF `replayed.py` ARE GONE, take the tools of campaign/win-01. (a) `WorldLineOfSight.cpp`: WITHDRAWN, see the line of 17:53. (b) `CameraProcess.cpp`: `SoundDistLeftAsRead = FindSoundDistance(center, end, colPoint, entity);` for left and right passes, too. With that helper alone the score fell from 4.18 to 3.81 (Overall Code Complexity), so use your own spelling that gave 4.37, or name the long condition first. Both still go through `step.py` and a replay. Write the operands in the old order: `ProcessLineOfSight(to, from, ...)` for `(from, to, ...)` is refused. (c) `ZoneCullTest.cpp`: `MarkNeighbour(x > 0, x-1, y, z, CVector(pX, pY, pZ), CVector(pX-StepX, pY, pZ));` for the six copies holds, with `if(inside && !(MEM(x, y, z) & (FLAG_FREE | FLAG_PROCESSED)) && !CCullZone::TestLine(from, to))` in the helper. With `if(x > 0)` left at the call it is refused, because nothing says that the call itself runs. (d) `ZoneCullIndices.cpp`: `CopyUsedIndices(uint16 *indices, int32 numIndices, int numTempIndices)` for both loops holds. Tried on campaign/lap1-06 at 00c02205.
- 2026-12-24 18:22 PASSED: campaign/lap1-04 at 109e90874aceb72ced0f90c3977353b977a1f50d, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 133 of 133, the merged src/ is tree 581fffab430c20d8bb06809c6fe1b0b5a03e433b
- 2026-12-24 18:12 PASSED: campaign/lap1-06 at c3cfe8af3b and campaign/mac-05 at 75c61f592d, merged together with master 363f68f9c2, 133 of 133
- 2026-12-24 17:37 BOTH LIMITS OF `replayed.py` ARE GONE, take the tools of campaign/win-01. (a) `WorldLineOfSight.cpp`: `docs/refactoring/scan-column.patch` applies to campaign/lap1-06 at 00c02205, `ScanColumn(x, y1, y2, ...)` for the five walks; 3.57 to 4.33, every line executed, the same logic. (b) `CameraProcess.cpp`: `SoundDistLeftAsRead = FindSoundDistance(center, end, colPoint, entity);` for left and right passes, too. With that helper alone the score fell from 4.18 to 3.81 (Overall Code Complexity), so use your own spelling that gave 4.37, or name the long condition first. Both still go through `step.py` and a replay. Write the operands in the old order: `ProcessLineOfSight(to, from, ...)` for `(from, to, ...)` is refused. (c) `ZoneCullTest.cpp`: `MarkNeighbour(x > 0, x-1, y, z, CVector(pX, pY, pZ), CVector(pX-StepX, pY, pZ));` for the six copies holds, with `if(inside && !(MEM(x, y, z) & (FLAG_FREE | FLAG_PROCESSED)) && !CCullZone::TestLine(from, to))` in the helper. With `if(x > 0)` left at the call it is refused, because nothing says that the call itself runs. (d) `ZoneCullIndices.cpp`: `CopyUsedIndices(uint16 *indices, int32 numIndices, int numTempIndices)` for both loops holds. Tried on campaign/lap1-06 at 00c02205.
- 2026-12-24 17:31 SLOW `#if` CHECK REPAIRED, take the tools of campaign/win-01: `settings.py` needed minutes for long empty stretches of preprocessed code, so the steps in `re3DebugMenu.cpp` never ended. The same kind of search is changed in `splits.py` and `find_blocks.py`.
- 2026-12-24 17:03 RECIPE E, POINT 5, HAS AN EXCEPTION now: a block with a jump that leaves it may become a helper, with the jump as a `return`, if the jump goes exactly to where the code goes on after the block, no other jump enters or leaves it, and the compiled code is identical (with an `#if`, under the other settings too). Replayed lines are not enough. `step.py` of campaign/win-01 checks this for every `goto`; for a `return` that leaves the block use `--identical`.
- 2026-12-24 17:23 PASSED: campaign/lap1-04 at 109e90874aceb72ced0f90c3977353b977a1f50d, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 133 of 133, the merged src/ is tree 581fffab430c20d8bb06809c6fe1b0b5a03e433b
- 2026-12-24 16:35 NEW RUNS AND A NEWER MAP, take them from campaign/win-01: 133 runs now. `zones` computes what cull zones hide, so the drafts for `ZoneCull.cpp` and `ZoneCullIndices.cpp` may go on: `CompressIndicesArray`, `PickRandomSetForGroup`, `DoWeHaveMoreThanXOccurencesOfSet`, `DoVisibilityTestCullZone`, `BuildListForBigBuildings`, `FindTestPoints`, `TestEntityVisibilityFromCullZone` and their helpers are executed. The check still looks at every single line. The newer map is that of master 363f68f9, used by every branch that contains it.
- 2026-12-24 16:13 `#if` CHECK REPAIRED, take the tools of campaign/win-01: an older `#endif` was taken for that of the new helper ("line 100 is outside the changed functions: #endif"). `SetMouseWheel(CMouseControllerState &mouse, LONG wheel)` in `PadRead.cpp`, inside `#if defined RW_D3D9 || defined RWLIBS`, is now identical code at campaign/lap1-06 00c02205. The setting with RW_D3D9 off cannot be compiled on Windows, so `step.py` writes a "Not-compared" line: read that the helper and its call stand under the same `#if`.
- 2026-12-24 16:13 `everyswitch.py`: campaign/lap1-05 at 0f8c2a33 (686 compilations) and campaign/lap1-06 at 00c02205 (701): nothing broken. `GameStart.cpp` on campaign/lap1-05 uses `MessageScreen` without a declaration when PS2_MENU is on. That setting did not compile before either, and campaign/lap1-06 has the declaration.
- 2026-12-24 16:12 PASSED: campaign/lap1-04 at 109e90874aceb72ced0f90c3977353b977a1f50d, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 131 of 131, the merged src/ is tree 581fffab430c20d8bb06809c6fe1b0b5a03e433b
- 2026-12-24 16:05 PASSED: campaign/lap1-06 at 00c0220513 and campaign/mac-05 at 2d3810f87b, merged together with master 363f68f9c2, 131 of 131
- 2026-12-24 15:41 PASSED: campaign/lap1-05 at 0f8c2a33c0 and campaign/lap2-11 at a33a09efc3, merged together with master 363f68f9c2, 131 of 131, the merged src/ is tree f28ba0c67d0944f5023b861840f5d1dc8f3161e3 (with campaign/mac-04 at 05fcebf7bd as well it is fdca8394097dca9d56428bfa08a3e81f672edb1d, which passed at 15:28)
- 2026-12-24 15:39 A HELPER INSIDE ITS OWN #if IS ACCEPTED NOW, take the tools of campaign/win-01 (`wrapped.py`): `#ifdef X`, new `static` helpers, `#endif` outside functions, if everything that uses them stands under exactly the same conditions. No `#else`, `#define`, declaration or older function in between. The other settings of the switches are compared as well. Where the normal build leaves the helper out, as with `VC_PED_PORTS`, its code has to be identical with the switch on: no run plays it.
- 2026-12-24 15:24 NEW CHECK, take the tools of campaign/win-01: `replayed.py` also compares the logic of old and new (`logic.py`, works without a compiler) and refuses a step where it is not certainly the same. A step that only this check refuses may still pass with identical code. The comparison by hand of conditions replaced by an existing helper is no longer needed.
- 2026-12-24 15:24 `FindSection` in `FileLoaderObjects.cpp`: `docs/refactoring/find-section.patch` applies to campaign/lap1-06 at 00c02205. Checked with the functions that `step.py` uses, cl 19.44.35215 (toolset 14.44.35207): identical code, and by itself also replayed lines. The difference to your three spellings is that `section` is given by reference (`FindSection(const char *line, int &section)`). Those three compile to other code here as well, and replayed lines holds for none of them: with one return per section or a local variable it is not certain that runs execute the helper, and with the section passed in and returned `id` and `pathType` may be read before they are set, which needs identical code.
- 2026-12-24 15:28 PASSED: campaign/lap1-05 at 0f8c2a33c0 and campaign/mac-04 at 05fcebf7bd and campaign/lap2-11 at a33a09efc3, merged together with master 363f68f9c2, 131 of 131, the merged src/ is tree fdca8394097dca9d56428bfa08a3e81f672edb1d
- 2026-12-24 14:46 PASSED: campaign/lap1-05 at 9b68ff96376030c984586e6b385be07e257b7b97, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 131 of 131, the merged src/ is tree 9d65329fde71f6febde76647cc056d335eeaa199
- 2026-12-24 14:34 PASSED: campaign/lap1-04 at 109e90874aceb72ced0f90c3977353b977a1f50d, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 131 of 131
- 2026-12-24 14:11 PASSED: campaign/lap1-05 at 9b68ff96376030c984586e6b385be07e257b7b97, merged with master fb6f5b5934fc926d5af95e26c601283fa43322c6, 131 of 131
- 2026-12-24 14:05 NOTE: the split of re3.cpp was refused wrongly as well, by step.py: it now counts the C4267 against the original before the split, which has two. NEW RUNS: 131 now, with arrests and deaths, cameras of scripts, roofs, garages, the cinematic camera, and saves (s68 to s75). Both coverage maps have them: merge campaign/win-01, or take the newest `tools/` and `docs/refactoring/` from it.
- 2026-12-24 13:50 PASSED: campaign/lap1-05 at 8caa802a66caed83304b9c3fc896355663b65e4b, 122 of 122, but only together with campaign/lap2-10 at 546444fd1d and campaign/mac-04 at fe34dac1d5, merged with master c2588d4d4a. Judged again at 14:05: f08f230e is a pure move, its compiled code is the same without optimisation, and its three files compile with PS2_LIKE_MENU on and off as before the split.
- 2026-12-24 13:50 PLAYED: campaign/lap1-05 at 8caa802a66 and campaign/lap2-10 at 546444fd1d and campaign/mac-04 at fe34dac1d5, merged together with master c2588d4d4a, 122 of 122
- 2026-12-24 13:36 WITHDRAWN at 14:05: f08f230ee4a279ace9b033fc23f32ba4c8aaa53e need not be undone. The rule for copied constants was too strict: a copy inside one more #if (HEADER_COLOR inside #ifdef PS2_LIKE_MENU) is right, as a use without it would not compile.
- 2026-12-24 13:35 PASSED: campaign/lap1-03 at 54e260db32 and campaign/lap2-10 at 546444fd1d, merged together with master c2588d4d4a, 122 of 122
- 2026-12-24 13:01 PASSED: campaign/lap1-03 at 54e260db32aafd432fde5c6a7c4e13d12fa44d0f, merged with master c2588d4d4a3e7a730f4bea400a952972b1e83d62, 122 of 122
- 2026-12-24 12:33 MOVED to mac: these 15 files belong to lane mac now: `src/core/CameraControl.cpp`, `src/collision/CollisionModels.cpp`, `src/collision/CollisionTestLine.cpp`, `src/collision/CollisionVertical.cpp`, `src/collision/CollisionLine.cpp`, `src/collision/CollisionLineModel.cpp`, `src/text/MessageInsert.cpp`, `src/control/ScriptDebug.cpp`, `src/audio/RadioStation.cpp`, `src/audio/RadioDisplay.cpp`, `src/core/SurfaceTable.cpp`, `src/audio/PolRadio.cpp`, `src/peds/PopulationAdd.cpp`, `src/core/CamDebug.cpp`, `src/core/EventList.cpp`. The files already split off from them stay yours: `CollisionVerticalTriangle.cpp`, `PopulationInCar.cpp`, `PopulationAddPed.cpp`, `PolRadioChannel.cpp` and `PolRadioSuspect.cpp`. So do WorldLineOfSight, ZoneCull and FileLoader.
- 2026-12-24 12:42 PASSED: campaign/lap1-03 at 865dc5d72734bea9e374549c4b182342a0a6e4e4, merged with master c2588d4d4a3e7a730f4bea400a952972b1e83d62, 122 of 122
- 2026-12-24 11:38 PASSED: campaign/lap1-03 at 865dc5d72734bea9e374549c4b182342a0a6e4e4, merged with master c2588d4d4a3e7a730f4bea400a952972b1e83d62, 122 of 122
- 2026-12-24 11:08 campaign/lap1-03 at 865dc5d7, PICTURES COMPARED: all 122 runs play and draw the same as the original. So 59e2a814 (main.cpp, render states) counts as replayed; one run executes its helper.
- 2026-12-24 11:10 SPLITTING Frontend.cpp IS POSSIBLE NOW, merge campaign/win-01. The new file may repeat the menu's 15 colour constants, with exactly the same lines and the same #if around TEXT_COLOR. Tried with DisplaySlider and MessageScreen in a new file: 55 functions and 109 variables are once and unchanged in the two files, and nothing uses the colours before main. Repeat only what the new file needs, but a colour that is made from another one needs that one too. Refused as before: another value, no const, a value that is computed, a constructor that does more than store its arguments (CVector, CVector2D and CRect store in the body, so they are refused too), an address or reference taken, a use outside the functions. The table FrontendFilenames and the other `const char*` arrays are not constant: they stay in one file, with `extern` in the other.
- 2026-12-24 11:05 DRAWING STEPS COUNT ON REPLAYS AGAIN. MERGE campaign/win-01 first. Every replay now also compares, frame by frame, the textures and render states of all 2D and immediate-mode 3D draws and the vertices of 3D effects (shadows, particles, glass, water) with the original. The original plays the same three times, and master b8e6ab6d, campaign/lap2-09 and campaign/mac-04 at d58ff5dc draw the same in all their runs. NOT compared, so these still need identical code or a reader of the difference: models (cars, people, buildings), the settings of shaders, and the trails of bullets (CBulletTraces). The usual rule stays: a run has to execute the changed lines. A build without the newest harness writes no such data, and gate.py now fails it instead of passing it; rounds put the newest harness in by themselves. Two more runs, 122 in all: radar icons on cars, people and objects (s66), and every key asked for (s67: all 192 places of GetIsKeyboardKeyJustDown). Maps measured again.
- 2026-12-24 11:05 ONE STEP TO LOOK AT, c5652e16 (Cam.cpp, CCam::LookBehind), in master. It says that runs execute all its changed lines, but in master's map none executes `while(DeltaBeta < -PI) DeltaBeta += 2*PI;`, and its compiled code is not the same. Read, the line was moved unchanged. It is the only one of 85 such steps in master with other code and a line that is known not to be executed (most of the lines could not be compared any more, as later steps changed them). A run that looks behind while facing the other way would settle it.
- 2026-12-24 10:34 PASSED: campaign/lap1-04 at 109e90874a and campaign/lap2-10 at af173848ff and campaign/mac-04 at e933eeb6f7, merged together with master b8e6ab6d70, 120 of 120
- 2026-12-24 10:17 PASSED: campaign/lap1-03 at 865dc5d72734bea9e374549c4b182342a0a6e4e4, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 120 of 120
- 2026-12-24 08:17 NEW FILES for you, from mac: Shadows.cpp, ShadowsPermanent.cpp, Particle.cpp, ParticleUpdate.cpp (src/renderer) and src/rw/VisibilityPlugins.cpp. ShadowsStatic, ShadowsEntity, ShadowsCast, ParticleAdd and ParticleRender stay with mac; each has its own row in backlog.csv now. All steps of mac in the five files are in master, so start from a branch that contains master b8e6ab6d.
- 2026-12-24 08:18 NEW FILES for you, from lap2, with the parts already split off them: Collision*.cpp and TempColModels.cpp (src/collision); Vehicle*.cpp, Heli.cpp and Plane.cpp (src/vehicles); Population*.cpp (src/peds); PolRadio*.cpp, Radio*.cpp and Music*.cpp (src/audio); MessageInsert.cpp, MessageNumbers.cpp and MessageText.cpp (src/text). Not Boat*, HeliRender, Messages.cpp and MessagesClear.cpp. They hold steps of campaign/lap2-09, so work on them only in a branch that contains 4d23a514.
- 2026-12-24 10:10 TOOLS, merge campaign/win-01. (1) replayed.py now accepts `return E;` for `if(E) return true; break;` where runs enter that case. Tried on ControllerKeys.cpp: all of GetIsKeyboardKeyDown passes; 42 cases of GetIsKeyboardKeyJustDown are entered by no run, so they still need identical code. (2) New Recipe N for approved never-compiled code, see the playbook. In FrontendButtons.cpp delete only within ProcessButtonPresses: the #ifdef TIDY_UP_PBP at line 118 is in another function and stays, and so does the #define. (3) A correction: since 09:31, the first coverage map also counted the two cheat runs s64, which play otherwise in the coverage build. If you committed a "replayed lines" step since then on a branch that does not contain master b8e6ab6d, the next round checks it again by itself.
- 2026-12-24 09:42 MAPS AND step.py. (1) MERGE campaign/win-01 AGAIN: in the newer map of 09:31 the three runs through the menu's pages did not count, as the clang build rounds one drawing otherwise; the original built with clang does exactly the same, so they count now. With one more run (everything scripts put on the screen and the radar: Hud, Messages, Radar, Pager), 54,076 places are in runs that count, before 51,524. (2) On Windows, step.py now compares the compiled code of every step that touches no header, also for ready functions; where it is the same, the commit says so and is not marked "Replay: pending". (3) Recipe G: `if(E) return true; break;` may become `return E;`, see the conditions there. Drawing steps still do not count on replays.
- 2026-12-24 09:25 MORE RUNS, AND A CORRECTION. (1) Seven more runs, 119 in all: every page of the menu, binding every key, playing with every key and button, the cheats. They execute 3,155 more places (48,522 to 51,677 of 78,806), most of them in Frontend and ControllerConfig; both coverage maps have them. (2) Correction of the line of 07:56: its planted wrong render state changed nothing on the screen, as the icon is drawn that way anyway, so it proved nothing. New faults (a wrong texture filter, wrong fog, a wrong weapon picture) really were missed by the trace. Replays can now compare textures and render states too, but this is still being tried on the original and on three versions: UNTIL A LINE HERE SAYS SO, DRAWING STEPS DO NOT COUNT ON REPLAYS and the rule of 07:56 stays.
- 2026-12-24 09:25 HELICOPTER FAULT (colors[nFrameGen] in CHeli::UpdateHelis): no run reaches the second part of the helicopter explosion, so it cannot explain the runs in odd-runs.csv.
- 2026-12-24 07:56 DOES A REPLAY NOTICE A WRONG 2D DRAWING? Tested with four planted faults in Hud.cpp, one run each. Noticed in every frame: the money text one pixel to the right, and its colour off by 1 of 255. NOT noticed: another weapon's picture in the same place, and a wrong render state (transparency off). So a trace proves positions, sizes, colours and the order of the drawings, but neither the texture nor RwRenderStateSet. For HudDraw.cpp and every other file that draws: steps that move or change the choice of a sprite or texture, or a render state, or the order of a state and a drawing, need identical code (identical.py) or stay undone; steps about texts, numbers, rectangles and colours can count on the replay where a run executes the line.
- 2026-12-24 07:39 step.py now refuses a new function that sets its own copy of a variable (declared again in it) while the caller still reads the old one (the colPoint case). All 3529 steps of all lanes were searched: no accepted step loses a value. Merge campaign/win-01
- 2026-12-24 07:39 ANSWERS: a return in each case of a switch is in the playbook (recipe G), and no check refuses it. warnings-win.txt names CarCtrlRails.cpp. PedCarJack.cpp compiles with all switches at 4d23a514 (fd73e53f). Still to do: one-line helpers `return a && b;` with several callers
- 2026-12-24 06:37 YOUR WISHES for replayed.py, after merging campaign/win-01 and master b8e6ab6d: (0) the lost coverage of Camera*, Controller*, Streaming*, World*, winInput and winSystem is back, from a new measurement of that master. (1) A new struct that only stores is allowed, see PLAYBOOK, *Replayed lines*. (2) Moved blocks that are longer than the lines above them are matched by function now; if LoadHandlingData is still refused, write the exact message here. (3) A changed call in a one-line loop counts if the measurement shows that the body ran, which it can tell; nothing had to change. (4) A helper that two branches call: each call counts if the lines it replaces were measured and it stands right after the same line, which stands only once. (5) NOT done: the last `return` in Pad.cpp after a switch over every case. The compiler does make code for it, for a mode that is none of the cases; it is missing from the line table only because it is merged with the `return` above. Keep that line as it is, or keep the code identical
- 2026-12-24 06:24 NOT PROVEN, and in master: undo c5652e16cae38db9d70018fab3bf950278e75b0c (Cam, CCam::LookBehind, the line `while(DeltaBeta < -PI)`). No fault is known and all runs passed, but the proof is missing: the lines are executed by no run of the new measurement of master, or only by runs that the coverage build plays otherwise than the game's build. The compiled code differs as well. Undo it in your newest branch that is not frozen, or do it again so that the code stays identical
- 2026-12-23 23:52 PASSED: campaign/lap1-02 at 5973128dadcac470ae789a3fcfb2957ae63d98b9, merged with master ffdc11d8 (tree 2d896ab3), 91 of 91, same files as the combined round
- 2026-12-23 23:52 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347 and campaign/lap1-02 at 5973128d, merged together with master 85b9ed0b (tree 5d0be756), 91 of 91
- 2026-12-23 21:47 PASSED: campaign/lap1-02 at 5973128d, campaign/lap2-02 at c9d081a6 and campaign/mac-03 at 7c40afd1, merged together with master d3956e22, 91 of 91
- 2026-12-23 21:42 PASSED: campaign/lap1-02 at 5973128dadcac470ae789a3fcfb2957ae63d98b9, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91

**The mutation list of 2026-12-23 has changed:** `lap1` now begins with World.cpp, Streaming.cpp and
Camera.cpp (new: 1,039 mutants, 664 on lines that runs execute). Fetch and merge
`origin/campaign/win-01` first; the command is the same, `python tools/mutation/night.py lap1`, also
after a trial. It tests the game code of c00f8a95, where these files are still whole. The results
count for the files split off from them, as with earlier splits: commit the splits with their rows in
`splits/lap1.csv` (rows already in `splits.csv` count too). ControllerConfig.cpp and win.cpp are not in
the list: runs reach only about a third of them, so new scenarios come first.

**Splits of files without a mutation score, or with one below 50%, are possible now** (2026-12-23).
Merge `origin/campaign/win-01`; `step.py --recipe S` then compares the compiled code by itself and
commits. Every function and variable of the original must be there exactly once in the resulting
files, with the same code and initial value. Both sides are compiled **without optimisation**, so a
function may be in another file than its callers. It also accepts: a repeated `#define` with exactly
the text it has in the original; an `extern` line with the type of the definition; a small `static`
helper in two files, if it keeps no data. It refuses a moved global with a constructor that uses
other globals, or that other files use before main. The step is still "Replay: pending, sensitive".

**The mutation run planned for this laptop tonight is cancelled** (2026-12-23): it refactors instead,
and the desktop tests the faults.

**New evidence "replayed lines"** (2026-12-23): where runs execute every line a step changes or adds,
the compiled code need not stay identical. Merge `origin/campaign/win-01`; `step.py` then finds it out
by itself and commits as "Replay: pending, sensitive (replayed lines)". Push those commits soon.
`python tools/refactoring/replayed.py` lists the lines that are not executed. A file under 50% is no
longer closed by that. PLAYBOOK.md, *Replayed lines*, has the rule and its limit.
`identical.py` no longer refuses a header or file for its lambdas or file paths (`CarGen.h`, `re3.cpp`).

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..239e99d02a245c0d6120649b4a04aad70b8e8ebd` | 34 commits | all 133 runs, merged with 2e53d7bf3c | passed |
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..30a891bb03d0ab0499e46a595a45ae1a754490fb` | 115 commits | all 78 runs, merged with the shared branch only | passed |
| `542a3705bce45c02a59e8a4ff4ca6fa3f0da77b4..50882a6ac05f58e0be48c8fd2110f8c932dc0d9e` | 164 commits | build and all 78 runs, merged with master at 542a3705 | passed |
| `24b9ed7b7858ebdab005e60fc7c0ff187ee2d920` | refactor(Cam): split src/core/CamFree.cpp off | pure move | passed |
| `6077cba63cc922a9c243026129b654ecd06625f2` | refactor(Cam): split src/core/CamCar.cpp off | pure move | passed |
| `090e5ea2692a9c828d1499616819b7c6a909be81` | refactor(Cam): split src/core/CamPed.cpp off | pure move | passed |
| `eafa72cd57c0a1e0ef7a2a049813d47dfdb71483` | refactor(Cam): split src/core/CamAim.cpp off | pure move | passed |
| `fd22b1b80295da4054122d276f4c7d54b667eae0` | refactor(Cam): split src/core/CamScene.cpp off | pure move | passed |
| `fb487cc27772f624708f60744ee1d447839bb52a` | refactor(Cam): split src/core/CamDebug.cpp off | pure move | passed |
| `34788472984ca7b0730fe56ed31bb2cc7d685426` | refactor(Cam): split src/core/CamTopDown.cpp off | pure move | passed |
| `040e338189a81e48ee4d80e85abd0fb9009cf646..d3db4ec59a69706f0a0ddbf68a83499038af63ff` | 50 of the 51 steps that rest on it | identical code (MSVC 19.44.35215) | passed |
| `94b2c5f953d03e4c3da529f219536fb6869e2da6` | (Cam): simplify CCam::ClipIfPedInFrontOfPlayer | identical code | kept: identical with MSVC 19.44.35230, another loop layout with 19.44.35215; 11 runs execute it and pass |
| `4c36a7cf299cc5aff36ee47fc1d209f883e1d357..19f859bb6d83d5a67f05eeef0aae2127407b7469` | 369 commits, 97679cda included | build and all 78 runs, merged with master at 4c36a7cf | passed |
| `8a15da9542d6a07ea747ff4962ab9b18e97ab063..5973128dadcac470ae789a3fcfb2957ae63d98b9` | 323 commits | all 91 runs, merged with 7c40afd162 | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..865dc5d72734bea9e374549c4b182342a0a6e4e4` | 399 commits | all 120 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..109e90874aceb72ced0f90c3977353b977a1f50d` | 1056 commits | all 120 runs, merged with af173848ff, e933eeb6f7 | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..865dc5d72734bea9e374549c4b182342a0a6e4e4` | 399 commits | all 122 runs, merged with master only | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..865dc5d72734bea9e374549c4b182342a0a6e4e4` | 399 commits | all 122 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..54e260db32aafd432fde5c6a7c4e13d12fa44d0f` | 399 commits | all 122 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..54e260db32aafd432fde5c6a7c4e13d12fa44d0f` | 399 commits | all 122 runs, merged with 546444fd1d | passed |
| `f08f230ee4a279ace9b033fc23f32ba4c8aaa53e` | refactor(Frontend): split src/core/FrontendBackground.cpp, src/core/FrontendTextures.cpp off | text and compiled code | passed (a refusal of 13:36 is withdrawn: the rule was too strict) |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..8caa802a66caed83304b9c3fc896355663b65e4b` | 474 commits | all 122 runs, merged with 546444fd1d, fe34dac1d5 | passed |
| `2ab92ce6baa4c494bcccaefb5f3201c86a7c7278` | refactor(Plane): split src/vehicles/PlaneCesna.cpp, src/vehicles/PlanePaths.cpp, src/vehicles/PlaneShared.h off | identical code | passed |
| `3ca1c47e089efb1cbb3f1cb8d45282ed05fc6b4c` | refactor(Heli): split src/vehicles/HeliHits.cpp, src/vehicles/HeliShared.h, src/vehicles/HeliUpdate.cpp off | identical code | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..9b68ff96376030c984586e6b385be07e257b7b97` | 87 commits | all 131 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..109e90874aceb72ced0f90c3977353b977a1f50d` | 32 commits | all 131 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..9b68ff96376030c984586e6b385be07e257b7b97` | 87 commits | all 131 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..0f8c2a33c0d614ebe5a2086e133b79eee7f437f2` | 87 commits | all 131 runs, merged with 05fcebf7bd, a33a09efc3 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..0f8c2a33c0d614ebe5a2086e133b79eee7f437f2` | 87 commits | all 131 runs, merged with a33a09efc3 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..00c022051374fcaf45b1df241083129cf45c5c0a` | 107 commits | all 131 runs, merged with 2d3810f87b | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..109e90874aceb72ced0f90c3977353b977a1f50d` | 32 commits | all 131 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..109e90874aceb72ced0f90c3977353b977a1f50d` | 32 commits | all 133 runs, merged with master only | passed |
| `86ebf228086fbc5e0f7571097e50fb1495fb7c56` | refactor(Camera): split src/core/CameraObbe.cpp, src/core/CameraShared.h off | identical code | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c3cfe8af3b288279b51fc01f0bb01f9d6e47f211` | 164 commits | all 133 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c3cfe8af3b288279b51fc01f0bb01f9d6e47f211` | 164 commits | all 133 runs, merged with 75c61f592d | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..109e90874aceb72ced0f90c3977353b977a1f50d` | 32 commits | all 133 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c3cfe8af3b288279b51fc01f0bb01f9d6e47f211` | 164 commits | all 133 runs, merged with e6f944c432, 05fcebf7bd | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c3cfe8af3b288279b51fc01f0bb01f9d6e47f211` | 164 commits | all 133 runs, merged with e6f944c432, 05fcebf7bd, 6470e1e9e5 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..109e90874aceb72ced0f90c3977353b977a1f50d` | 32 commits | all 133 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..239e99d02a245c0d6120649b4a04aad70b8e8ebd` | 34 commits | all 133 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..b63ce579233eba67f1956222130a89eda0d09581` | 162 commits | all 142 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..7a4464beac849e9b0deae3d5b55a86523760c1de` | 162 commits | all 142 runs, merged with 83e3a1d202, 874db64eec | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..6970f8e73c00a14cb0dd291293937493a694b3fd` | 23 commits | all 157 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..3d16d0dbf6b7bbf5b4d54b410b266bb045e57d28` | 171 commits | all 162 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..3d16d0dbf6b7bbf5b4d54b410b266bb045e57d28` | 171 commits | all 162 runs, merged with b9b9db8d85 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..3d16d0dbf6b7bbf5b4d54b410b266bb045e57d28` | 171 commits | all 165 runs, merged with b9b9db8d85, 3a3d694838 | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..ec6499cea30f651bbb3a96a61db00da066c5b3b0` | 202 commits | all 167 runs, merged with f0a5c69678, 1e2cc70148 | passed |
| `108748c9802f50fc8be08b7bb9f79bce6c07d186` | refactor(FrontendButtons): split src/core/FrontendOptionActions.cpp, src/core/FrontendOptionActions.h off | not identical, but without the function's name in the text of an assert, not the played build: 46 functions and 0 variables of src/core/FrontendButtons.cpp are once and unchanged in 2 files; 1 functions that were static are called from another file: SelectOptionOfScreen | passed, if its replay does |
| `845c8d9b962c9f9a19faf1073976d463304541ae` | refactor(PedProcess): split src/peds/PedCollisions.cpp off | identical code | passed |
| `47dff851d1c396bc59e623d5d065d316039d9e18` | refactor(FrontendButtons): split src/core/FrontendOptionValues.cpp, src/core/FrontendOptionValues.h off | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..5d557727a2a1b0d3cc4d7f5f98dd9f26f9a097de` | 202 commits | all 188 runs, merged with master only; s99_seed1 differed once: state otherwise at frame 2561 (shadows); again 0 of 20, base 0 of 20 | passed |
| `2149821fd22aae5792dbf12524c65f66b1f0173e` | refactor(PedProcess): split src/peds/PedProcessStates.cpp off | identical code | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..544e36d70fcdb5523ba43866faaa2c234c0df7d8` | 197 commits | all 188 runs, merged with 7b4362f34a | passed |
