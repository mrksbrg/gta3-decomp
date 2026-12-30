# What holds back the files below 10

State: 2026-12-30 10:05, commit `03d02d660` (round 69). 1071 files of `src/` have a score, 645 of them 10. The other 426 miss 387.1 points together (10 minus the score, summed over the files). The test driver is not counted.

## What CodeScene still reports

1233 findings in 426 files; none in a file at 10. Most stand for one function, some for a whole file.

| finding | how many | files |
|---|---:|---:|
| Complex Method | 310 | 249 |
| Excess Number of Function Arguments | 228 | 105 |
| Bumpy Road Ahead | 184 | 142 |
| Code Duplication | 126 | 32 |
| Large Method | 124 | 110 |
| Primitive Obsession (whole file) | 76 | 76 |
| Complex Conditional | 68 | 36 |
| Deep, Nested Complexity | 62 | 52 |
| Overall Code Complexity (whole file) | 41 | 41 |
| String Heavy Function Arguments (whole file) | 7 | 7 |
| Lines of Code in a Single File (whole file) | 4 | 4 |
| Brain Method | 3 | 3 |
| **all** | **1233** | **426** |

| lane, as divided on 2026-12-30 at 10:05; many files went from lane win to other lanes later that day | files below 10 | findings | missing points |
|---|---:|---:|---:|
| win | 225 | 651 | 179.2 |
| mac | 93 | 256 | 79.6 |
| lap1 | 52 | 193 | 64.3 |
| lap2 (the scripts) | 51 | 95 | 52.5 |
| nobody's | 5 | 38 | 11.4 |

## What holds them back, as of round 66

**This part is older:** 2026-12-30 00:10, commit `cf0c74dfb`, 427 files with 411.8 points. The lanes named in it are those of that time.

Each file stands once, under what holds back most of it. Lane win sorted 226 files by hand, its own and those it may borrow, from the scores' findings and from the steps that were refused, so a file may need a second thing as well. The points are what is missing today, not a promise: a yes seldom brings all of them.

| what holds back | files | missing points | what would help |
|---|---:|---:|---|
| Files of lane lap2, which rests and may have drafts there | 179 | 164.5 | That lane goes on, or lane win may take these too |
| One hard function is left. Drafts were refused, did not raise the score, or were not found yet | 55 | 50.7 | Nothing we know; more drafts, or a new recipe |
| A long `switch`: Recipe X (a switch over several functions) | 36 | 35.0 | In use since round 66, 10 files higher by it. In the others the `switch` holds a `goto`, a macro or a value the parts would share, stands inside an `if`, or belongs to a resting lane |
| Functions with 5 or more arguments. Not started, or refused because of what is handed over (a reference, a value the function changes) or because of who calls it | 51 | 24.9 | For `const T &` handed over as a value: yes or no to the wider Recipe A. The others: more drafts |
| Files of lane lap1, with drafts that are not pushed | 12 | 24.4 | That lane goes on, or gives its drafts back |
| The PS2 menu and the memory card, as of round 68 (the sums below are still those of round 66: 3 files, 18.4 points). No game plays them, but they compile with PS2_MENU. Split into 25 files since, 6 of them 10 | 19 | 15.4 | Declarations of existing functions in a split, see the ideas; for the code of the PS2 itself, a compiler that takes it |
| Files of lane mac, most of them not compiled on Windows | 12 | 21.8 | That lane goes on |
| No known run gets to the lines, or the played build leaves them out | 7 | 13.8 | New test games; for left-out code, whether it may go |
| Too many plain numbers as arguments, but each function has fewer than 5 | 31 | 12.3 | A new recipe: a struct for 2 to 4 values that belong together |
| Files that do not compile here, so only our text checks would notice a mistake: MemoryHeap.cpp stops at a size check (`HeapBlockDesc` must have 16 bytes), skyfs.c at an `#error`, TexturePools.cpp because `d3d8.h` is missing, RwPS2AlphaTest.cpp and RwMatFX.cpp at names of another RenderWare. Tried with the one setting turned that leaves each file out | 5 | 11.4 | Whether they are part of the goal without a compiler |
| The checks can't read the code: calls like `clocks[0].Init(…)`, where two classes have a function of one name; arguments with a default value; functions written inside a class; a case that runs on into `default` | 11 | 8.8 | Whether the checks may be widened to read these |
| Twins that Recipe M can't join | 9 | 8.1 | Nothing we know |
| The start and the window of the game on Windows. No run compares them | 3 | 8.1 | Trying the start by hand after each step |
| The test driver calls the function, or its callers stand in files of lanes that rest | 10 | 7.8 | The driver takes both forms since 2026-12-30. Only `GlassWindow.cpp` can go on with that; the callers of the others stand in files of lanes lap1 and lap2 too |
| A `switch` that calls another function in each case: Recipe L with functions | 3 | 1.7 | In use since round 66; little is left to gain with it |
| **all** | **427** | **411.8** | |

## Eleven ideas that would widen the checks

The owner allowed the first nine on 2026-12-30, from now on. Each is switched on when its check refuses planted faults; until its commit stands at the top of the results files, it is off. The last two, on `#if` branches without the word-by-word comparison and on a moved `return` in a helper with variables of its own, still wait for the owner. One more, a test driver that takes the old and the new form of a call, is done since 2026-12-30. The points are what the files miss, so the most that an idea could bring, unless a draft is named.

- **A split that declares an existing function in its new header.** Recipe S may move functions, but a new line that declares a function which stayed in the old file, or which many files define their own line for, is refused for lane win. `step.py` would check that the line says the same as the function itself, as it already does for lanes mac and lap2. Reach: `Frontend_PS2.cpp` 8.81 could be cut by topic into parts between 9.1 and 10, about 1 point; the same rule stood in the way of a few earlier splits.
- **Recipe A with a `const T &` as a value of the struct.** Today a function that gets a reference can't have it packed, because the struct would hold a copy. The copy differs from the reference in one case: the function, or something it calls, changes the object while the function still reads the reference. Then the old code sees the new value and the copy keeps the old one. So the check would have to show that nothing writes to the object before the last read, or refuse; and a type like `CMatrix`, whose copy is more than its numbers, stays refused. Reach: 32 files with such a function in the groups of lane win and the files it may borrow; in 18 of them (7.6 points) long argument lists are the only finding. Most of the references are colours, vectors and rectangles.
- **Recipe L where the last cases run on into `default: break`.** The table leaves these values out and the function does nothing for them, as before. Today the check refuses any case that runs on. Reach: 10 functions in 9 files; one file belongs to lane win (`CarCtrlSpawnClasses.cpp`), the others to lane lap2.
- **Recipe L in a function that returns nothing and has several loops.** The check refuses a row that ends with a bare `return;` there, because it can't tell which loop is meant to end. Drafted: `CarDoorAnim.cpp` 8.64 to 9.53, 0.89 points. No other file is known.
- **Recipe L with functions of another class,** as in `(cam->*row.process)(...)`. Today a row may hold a plain function, or a function of the object that the `switch` itself belongs to; the check doesn't know the class of another object. Drafted by lane mac on `campaign/mac-try-313` (bd34186aa; compiled with clang, not played): `ControllerKeyDown.cpp` and `ControllerKeyJustDown.cpp` 8.77 to 10, `CamProcess.cpp` 8.31 to 9.53, 3.68 points together.
- **`const T &` and `T const &` as the same type, and a check that reads the class of an object.** Both only let the scripts read more code; neither changes what a step may do. Reach: part of the 11 files (8.8 points) under "The checks can't read the code"; not worked out file by file.
- **Recipe V with a field of another object as a value,** such as `node.pos.x`. Today a value of the struct has to be a plain variable, a number or a call whose type the check knows; for a field it would have to find out the type of the field first, which is close to reading the class of an object. Met by lane lap1 in `PedCar.cpp`, 8.81 to 10 with it, 1.19 points. No other file has been looked for.
- **Recipes V and R with a struct that has an `#if` inside.** The check takes the struct apart again to compare, and it reads one list of fields. With an `#if` it would have to do so once for each setting. Met by lane lap1 in `Frontend.cpp`, 5.8 to about 7 with it, about 1.2 points. No other file has been looked for.
- **A small function in a split-off file that was rewritten from its first to its last line.** `splits.py` finds the place of a function in the original by the lines that are still the same. Where none is left, it says "no line of … is as it was in the original" and the step is refused. The check would have to go by the name of the function instead, or by the commits in between. Met in `CarDoorAnim.cpp` (8.64 now), the same file as above; with it, that draft for 0.89 points still needs the idea about bare `return;` too. No other file is known.
- **Recipes V and R in a function whose `#if` branches the played build leaves out, without the word-by-word comparison there.** Today two checks look at such a branch: the recipe's own check, which compares the logic for every way to choose the `#if` lines, and a second one that wants the same words. The second one refuses a step that is right. The idea is to rely on the first alone. Tried on 2026-12-30 with 2,814 planted faults in 15 steps: it let 12 through. Five were a real gap in `logic.py`, which is closed ("A write that outlives the function" in the playbook). Seven change nothing in the program: five move only a comment, two move a declaration over an `#ifdef`, which then doesn't compile in one setting. Faults under `#if 0`, which no build compiles, get through as well. So the first check looks good enough now, but nothing would stand behind it. Reach: `PedDamage.cpp` 6.59. No other file has been looked for.
- **A moved `return` in a helper that declares variables of its own.** The relaxed rule for moved returns, in use for lanes mac and lap2, takes no such helper today. The check would have to show that none of these variables is still needed after the call. Met by lane mac: `PhysicalImpact.cpp` 8.06 to 8.45. No other file has been looked for.

## The files

**Files of lane lap2, which rests and may have drafts there** (179 files, 164.5 points)

`control/Script6.cpp` 4.50, `collision/CollisionVertical.cpp` 6.45, `peds/PedDamage.cpp` 6.59, `vehicles/CarPreRender.cpp` 6.70, `control/Script3Commands600.cpp` 7.39, `control/Script3Commands700.cpp` 7.42, `control/ScriptCommands0.cpp` 7.43, `control/ScriptCommands100.cpp` 7.44, `core/CamHeight.cpp` 7.45, `control/Script4.cpp` 7.49, `control/Script4Commands900.cpp` 7.53, `control/Script3.cpp` 7.55, `control/Script2Commands400.cpp` 7.74, `peds/PedFightStrike.cpp` 7.89, `peds/PedFightHitRunning.cpp` 7.90, `control/Script4CarPark.cpp` 7.92, `peds/CivilianAI.cpp` 7.96, `control/Script2.cpp` 8.04, `entities/PhysicalImpact.cpp` 8.06, `control/ScriptCommands200.cpp` 8.07, `audio/sampman_milesMP3List.cpp` 8.08, `core/PadRead.cpp` 8.14, `core/CamProcess.cpp` 8.20, `collision/CollisionLineModel.cpp` 8.22, `core/ControllerTextKeyboard.cpp` 8.26, `control/PickupText.cpp` 8.27, `renderer/WaterLevelRender.cpp` 8.27, `entities/PhysicalSectorList.cpp` 8.28, `audio/sampman_miles.cpp` 8.31, `audio/PolRadioChannel.cpp` 8.33, `control/Garages.cpp` 8.34, `audio/PolRadioSuspect.cpp` 8.36, `core/CamFree.cpp` 8.42, `core/PadCheats.cpp` 8.46, `peds/PedFight.cpp` 8.46, `control/Script5CollectiveLocate.cpp` 8.51, `control/ScriptDebug.cpp` 8.64, `core/ControllerKeyDown.cpp` 8.77, `core/ControllerKeyJustDown.cpp` 8.77, `control/Script5CollectiveLocateChar.cpp` 8.80, `core/ControllerButtons.cpp` 8.81, `core/PadReconcile.cpp` 8.81, `entities/PhysicalForces.cpp` 8.81, `math/Quaternion.cpp` 8.81, `peds/CopPatrol.cpp` 8.81, `core/ControllerActionType.cpp` 8.82, `core/CameraProcess.cpp` 8.83, `audio/sampman_milesStreams.cpp` 8.88, `core/CamFollowPed.cpp` 8.88, `peds/CivilianPed.cpp` 8.89, `vehicles/CarHydraulics.cpp` 8.90, `entities/PhysicalSectorsAdd.cpp` 8.93, `control/PickupGoods.cpp` 9.02, `core/CamDebugView.cpp` 9.05, `audio/sampman_milesVolume.cpp` 9.07, `core/StreamingRequest.cpp` 9.07, `audio/sampman_milesPlay.cpp` 9.09, `control/Phones.cpp` 9.09, `control/PickupEffects.cpp` 9.09, `control/Record.cpp` 9.09, `control/Script5CollectiveObjective.cpp` 9.09, `core/CamPed.cpp` 9.09, `core/PadMenu.cpp` 9.09, `vehicles/CarBodywork.cpp` 9.10, `control/Script5Collective.cpp` 9.11, `core/CameraCutscene.cpp` 9.14, `core/CameraTrainNodes.cpp` 9.15, `animation/Bones.cpp` 9.18, `control/CarAIMission.cpp` 9.18, `core/ControllerJoyButtons.cpp` 9.20, `renderer/Weather.cpp` 9.23, `control/Script5Save.cpp` 9.24, `core/CamCarHeight.cpp` 9.24, `control/GaragesControl.cpp` 9.26, `control/SceneEditCommand.cpp` 9.26, `control/GaragesDoorModels.cpp` 9.28, `control/Script5CollectiveLocateCar.cpp` 9.29, `control/Script5CollectiveLocatePlayer.cpp` 9.29, `control/Script5LocateChar.cpp` 9.29, `core/ControllerDefaults.cpp` 9.30, `control/GaragesSetup.cpp` 9.31, `core/PadReadPS2.cpp` 9.31, `control/Script5Locate.cpp` 9.35, `vehicles/CarInput.cpp` 9.36, `audio/sampman_milesBanks.cpp` 9.38, `control/CarAIDestination.cpp` 9.38, `control/GaragesTest.cpp` 9.38, `control/Pickup.cpp` 9.38, `control/SceneEditPlayCommands.cpp` 9.38, `core/Cam.cpp` 9.38, `core/CamLook.cpp` 9.38, `core/ControllerSettingOrder.cpp` 9.38, `core/PadCamera.cpp` 9.38, `core/PadCar.cpp` 9.38, `core/PadOnFoot.cpp` 9.38, `entities/PhysicalMovable.cpp` 9.38, `vehicles/PlaneCesna.cpp` 9.38, `control/SceneEditPlay.cpp` 9.39, `control/Script5PadState.cpp` 9.39, `control/Script5AngledArea.cpp` 9.40, `control/CarAIWanted.cpp` 9.41, `core/CameraControlGarage.cpp` 9.41, `core/CameraObbe.cpp` 9.41, `core/CamAim.cpp` 9.43, `control/Script5LocateCharNearChar.cpp` 9.44, `core/CameraObbeTime.cpp` 9.44, `core/Pad.h` 9.44, `control/Script5AreaChar.cpp` 9.45, `control/Script5LocateCarOnly.cpp` 9.45, `core/PadMouseUpdate.cpp` 9.45, `control/Script5LocatePlayerNearChar.cpp` 9.47, `control/PhoneCalls.cpp` 9.48, `control/Script5Area.cpp` 9.48, `control/Script5AreaPlayer.cpp` 9.48, `control/Script5LocateCharNearCar.cpp` 9.50, `control/Script5LocateCharNearObject.cpp` 9.50, `core/CameraTransition.cpp` 9.50, `core/ControllerKeys.cpp` 9.50, `core/WantedReport.cpp` 9.50, `control/Script5LocatePlayerNearCar.cpp` 9.52, `control/ScriptCoordinates.cpp` 9.52, `audio/sampman_milesChannels.cpp` 9.53, `control/PhonesSave.cpp` 9.53, `core/CameraFollow.cpp` 9.53, `core/ControllerSettingsFile.cpp` 9.53, `entities/PhysicalWallImpact.cpp` 9.53, `control/PickupObject.cpp` 9.55, `control/Script.cpp` 9.58, `core/ControllerTextCommandKeys.cpp` 9.58, `control/Script2CharAsPassenger.cpp` 9.60, `control/Script5AngledAreaChecks.cpp` 9.60, `control/Script5AreaCharChecks.cpp` 9.60, `control/Script5AreaChecks.cpp` 9.60, `control/Script5LocateJudge.cpp` 9.60, `control/Script5LocateJudgeChar.cpp` 9.60, `control/ScriptCommands200Long.cpp` 9.60, `control/ScriptCreateChar.cpp` 9.60, `core/WantedCrimes.cpp` 9.60, `core/ControllerMenuButtons.cpp` 9.63, `core/ControllerReleaseButton.cpp` 9.63, `peds/PedFightMoves.cpp` 9.63, `vehicles/CarRender.cpp` 9.66, `audio/RadioStation.cpp` 9.68, `control/CarAISiren.cpp` 9.68, `control/GaragesDoorPointers.cpp` 9.68, `control/GaragesHideOut.cpp` 9.68, `control/Script2Sound.cpp` 9.68, `control/Script3Commands700Long.cpp` 9.68, `control/Script4PedsAndCars.cpp` 9.68, `control/Script5Debug.cpp` 9.68, `control/Script5DebugDraw.cpp` 9.68, `control/Script5LocateCar.cpp` 9.68, `control/ScriptParameters.cpp` 9.68, `core/CamCar.cpp` 9.68, `core/CamFreeHelpers.cpp` 9.68, `core/CamTopDown.cpp` 9.68, `core/CameraControlHelpers.cpp` 9.68, `core/CameraFade.cpp` 9.68, `core/CameraSound.cpp` 9.68, `core/ControllerButtonsDriving.cpp` 9.68, `core/ControllerText.cpp` 9.68, `core/Pad.cpp` 9.68, `core/PadMouse.cpp` 9.68, `core/Wanted.cpp` 9.68, `peds/CopAI.cpp` 9.68, `peds/PedFightHit.cpp` 9.68, `peds/PedInvestigate.cpp` 9.68, `peds/PedInvestigateEvent.cpp` 9.68, `renderer/WaterLevelFind.cpp` 9.68, `audio/sampman_milesReverb.cpp` 9.84, `control/GaragesTouchOthers.cpp` 9.84, `control/Script5.cpp` 9.84, `core/CamCarObscured.cpp` 9.84, `core/CamCarWeeCar.cpp` 9.84, `core/CameraPs2Transition.cpp` 9.84, `core/ControllerConfig.cpp` 9.84, `peds/CopPursuit.cpp` 9.84, `peds/PedHitByCar.cpp` 9.84, `renderer/WaterLevelVisibility.cpp` 9.84

**One hard function is left** (55 files, 50.7 points)

`collision/CollisionModels.cpp` 5.97, `core/FrontendBackground.cpp` 7.32, `peds/PedInterests.cpp` 7.52, `peds/PedLineUp.cpp` 8.03, `weapons/WeaponInstantHit.cpp` 8.05, `audio/AudioActive.cpp` 8.15, `renderer/ParticleUpdate.cpp` 8.22, `peds/Ped.h` 8.23, `vehicles/CarBuoyancy.cpp` 8.25, `collision/CollisionSphere.cpp` 8.54, `vehicles/CarDoorAnim.cpp` 8.64, `audio/AudioLogicVehicleEngine.cpp` 8.65, `core/GameTidyModels.cpp` 8.71, `collision/CollisionLineBox.cpp` 8.72, `core/mainEvents.cpp` 8.79, `core/FileLoaderObjectTypes.cpp` 8.80, `collision/CollisionTestLineBox.cpp` 8.81, `core/GameTidy.cpp` 9.09, `core/RadarSprites.cpp` 9.09, `peds/PedAfterExit.cpp` 9.09, `save/GenericGameStorageHelpers.cpp` 9.13, `vehicles/Transmission.cpp` 9.16, `weapons/BulletSniper.cpp` 9.16, `save/GenericGameStorage.cpp` 9.17, `save/PCSave.cpp` 9.22, `core/Timer.cpp` 9.24, `collision/CollisionTestLine.cpp` 9.29, `core/StreamingConvertObject.cpp` 9.36, `animation/FrameUpdate.cpp` 9.38, `audio/eax/eax-range.cpp` 9.38, `renderer/FluffDigitalClock.cpp` 9.38, `collision/TempColModels.cpp` 9.39, `rw/TexRead.cpp` 9.43, `peds/PedAlignToCar.cpp` 9.45, `audio/AudioLogicMissionPlay.cpp` 9.51, `peds/PedTypeLoad.cpp` 9.51, `vehicles/CarGenProcess.cpp` 9.53, `vehicles/CarHeadlights.cpp` 9.53, `vehicles/CarLights.cpp` 9.53, `core/mainMemory.cpp` 9.55, `weapons/ProjectileAdd.cpp` 9.57, `audio/RadioDisplay.cpp` 9.58, `weapons/WeaponInfo.cpp` 9.58, `peds/EmergencyPedMedic.cpp` 9.63, `weapons/ExplosionUpdate.cpp` 9.66, `control/CarCtrlChooseModel.cpp` 9.68, `control/CarCtrlModels.cpp` 9.68, `control/CarCtrlPath.cpp` 9.68, `peds/PedCloseCarDoor.cpp` 9.68, `peds/PedExitCarRoom.cpp` 9.68, `save/Date.cpp` 9.68, `weapons/WeaponMelee.cpp` 9.68, `audio/AudioLogicVehicle.cpp` 9.84, `core/FileLoaderModels.cpp` 9.84, `core/FileLoaderObjectModels.cpp` 9.84

**A long `switch`** (36 files, 35.0 points)

`core/FrontendControllerBound.cpp` 6.90, `audio/AudioLogicScriptObject.cpp` 7.36, `audio/AudioLogicPed.cpp` 7.65, `skel/win/winInput.cpp` 8.04, `core/FrontendOptionActions.cpp` 8.13, `core/FrontendInput.cpp` 8.33, `vehicles/HandlingMgr.cpp` 8.52, `audio/AudioLogicFrontEnd.cpp` 8.55, `core/FrontendStats.cpp` 8.59, `peds/PedObjective.cpp` 8.77, `audio/AudioLogicVehicleOneShots.cpp` 8.87, `renderer/ParticleMgr.cpp` 8.90, `objects/ObjectDamage.cpp` 8.91, `audio/AudioLogicScriptOneShot.cpp` 9.00, `control/CarCtrlSpawn.cpp` 9.18, `peds/PedSetObjective.cpp` 9.26, `audio/AudioLogic.cpp` 9.28, `vehicles/VehicleInflictDamage.cpp` 9.36, `objects/ParticleObjectAdd.cpp` 9.38, `control/ReplayInterpolation.cpp` 9.38, `peds/PlayerProcessStates.cpp` 9.39, `peds/PedObjectiveTarget.cpp` 9.39, `weapons/WeaponFire.cpp` 9.39, `control/CarCtrlSteerMission.cpp` 9.44, `peds/PedSetEntityObjective.cpp` 9.44, `control/CarCtrlSpawnClasses.cpp` 9.47, `control/ReplayRecord.cpp` 9.48, `renderer/ParticleInitialise.cpp` 9.51, `peds/PopulationInCar.cpp` 9.55, `control/Script.h` 9.58, `vehicles/HeliCatalina.cpp` 9.60, `control/CarCtrlSteerPhysics.cpp` 9.66, `core/FrontendOptionValues.cpp` 9.68, `renderer/EntityLights.cpp` 9.68, `peds/PopulationAddPed.cpp` 9.68, `audio/AudioLogicExplosions.cpp` 9.68

**Functions with 5 or more arguments** (51 files, 24.9 points)

`fakerw/fake.cpp` 7.95, `renderer/SpecialFXLights.cpp` 8.66, `core/WorldLineOfSight.cpp` 9.09, `extras/debugmenu.h` 9.09, `renderer/Sprite.cpp` 9.09, `extras/postfx.cpp` 9.19, `core/WorldLineOfSightClearSectors.cpp` 9.24, `collision/CollisionVerticalTriangle.cpp` 9.36, `control/PathSearch.cpp` 9.38, `core/WorldFindInCubeSectors.cpp` 9.38, `extras/frontendoption.cpp` 9.38, `renderer/Clouds.cpp` 9.38, `renderer/ShadowsStatic.cpp` 9.38, `renderer/Sprite2d.cpp` 9.38, `text/MessageInsertNumber.cpp` 9.38, `vehicles/Cranes.cpp` 9.38, `vehicles/VehiclePhysics.cpp` 9.38, `renderer/Renderer.cpp` 9.53, `audio/eax/eax-interpolate.cpp` 9.68, `collision/ColPoint.h` 9.68, `collision/ColTriangle.cpp` 9.68, `collision/CollisionLine.cpp` 9.68, `control/DarkelStart.cpp` 9.68, `control/PathWander.cpp` 9.68, `control/Remote.cpp` 9.68, `core/EventList.cpp` 9.68, `core/Placeable.cpp` 9.68, `core/WorldFind.cpp` 9.68, `core/WorldFindColliding.cpp` 9.68, `core/WorldFindInCube.cpp` 9.68, `core/WorldLineOfSightSectors.cpp` 9.68, `core/WorldVerticalLine.cpp` 9.68, `core/Zones.cpp` 9.68, `core/main.cpp` 9.68, `core/obrstr.cpp` 9.68, `extras/screendroplets.cpp` 9.68, `math/VuVector.cpp` 9.68, `renderer/Glass.cpp` 9.68, `renderer/MBlur.cpp` 9.68, `renderer/ShadowsEntity.cpp` 9.68, `renderer/ShadowsPermanent.cpp` 9.68, `renderer/ShadowsStore.cpp` 9.68, `renderer/Sprite2dVertices.cpp` 9.68, `rw/NodeName.cpp` 9.68, `save/DatePopulate.cpp` 9.68, `text/Pager.cpp` 9.68, `vehicles/Boat.cpp` 9.68, `weapons/Weapon.cpp` 9.68, `weapons/WeaponImpact.cpp` 9.68, `weapons/WeaponProjectile.cpp` 9.68, `weapons/WeaponSpread.cpp` 9.68

**Files of lane lap1, with drafts that are not pushed** (12 files, 24.4 points)

`core/Frontend.cpp` 4.31, `peds/PedWalkAround.cpp` 4.67, `peds/PedThreats.cpp` 6.99, `core/FrontendButtons.cpp` 7.33, `peds/PedProcess.cpp` 8.07, `core/General.h` 8.54, `peds/PedWaitState.cpp` 8.75, `peds/PedCar.cpp` 8.81, `peds/PedInAir.cpp` 9.09, `core/Frontend.h` 9.38, `core/templates.h` 9.84, `peds/PedCollisions.cpp` 9.84

**The PS2 menu and the memory card** (19 files, 15.4 points, after round 68)

`save/MemoryCardNewest.cpp` 7.54, `core/FrontendTriggers.h` 7.78, `core/Frontend_PS2.cpp` 8.81, `save/MemoryCard.cpp` 8.97, `save/MemoryCardIcons.cpp` 9.12, `save/MemoryCardFiles.cpp` 9.20, `save/MemoryCardSave.cpp` 9.23, `save/MemoryCardFileTable.cpp` 9.36, `core/FrontendPs2Buttons.cpp` 9.38, `core/FrontendPs2Draw.cpp` 9.38, `core/FrontendPs2Input.cpp` 9.38, `save/MemoryCardSlots.cpp` 9.38, `save/MemoryCardGameFolder.cpp` 9.39, `core/FrontendPs2Icons.cpp` 9.47, `save/MemoryCardWrite.cpp` 9.48, `save/MemoryCardLoad.cpp` 9.56, `save/MemoryCardCheck.cpp` 9.68, `save/MemoryCardFolders.cpp` 9.68, `save/MemoryCardStartUp.cpp` 9.84

**Files of lane mac, most of them not compiled on Windows** (12 files, 21.8 points)

`skel/glfw/glfw.cpp` 3.16, `skel/events.cpp` 6.69, `audio/SampleManagerStart.cpp` 7.86, `skel/realpath.cpp` 8.06, `audio/oal/stream.cpp` 8.23, `modelinfo/ModelIndices.h` 8.55, `skel/casepath.cpp` 8.73, `audio/sampman_oal.cpp` 8.81, `skel/crossplatform.cpp` 9.09, `core/CdStream_posix.cpp` 9.51, `skel/skeleton.cpp` 9.66, `extras/custompipes_gl.cpp` 9.84

**No known run gets to the lines, or the played build leaves them out** (7 files, 13.8 points)

`core/mainPS2.cpp` 5.87, `core/FrontendController.cpp` 7.68, `core/PoolsSaveVehicles.cpp` 8.26, `extras/debugmenu.cpp` 8.41, `core/RadarMapClip.cpp` 8.52, `core/MenuScreensCustom.cpp` 8.61, `core/FrontEndControls.cpp` 8.81

**Too many plain numbers as arguments, but each function has fewer than 5** (31 files, 12.3 points)

`core/re3.cpp` 8.54, `peds/PopulationAdd.cpp` 9.36, `core/FileLoaderObjects.cpp` 9.38, `core/FileLoaderScene.cpp` 9.38, `renderer/FluffMessages.cpp` 9.38, `audio/oal/aldlist.cpp` 9.68, `control/CarCtrlSteer.cpp` 9.68, `control/CarCtrlSteerPedals.cpp` 9.68, `control/CarCtrlWeaveAngle.cpp` 9.68, `control/PathLinks.cpp` 9.68, `control/PathPrepare.cpp` 9.68, `control/PathRoadEnds.cpp` 9.68, `control/PathSwitch.cpp` 9.68, `control/Restart.cpp` 9.68, `core/AnimViewer.cpp` 9.68, `core/FileMgr.cpp` 9.68, `core/FrontendControllerSetup.cpp` 9.68, `core/FrontendPlayerSetup.cpp` 9.68, `core/WorldCallOffChase.cpp` 9.68, `core/ZoneCullHidden.cpp` 9.68, `core/mainSplash.cpp` 9.68, `core/re3DebugMenu.cpp` 9.68, `extras/custompipes.cpp` 9.68, `math/maths.h` 9.68, `peds/PedIK.cpp` 9.68, `rw/TxdStore.cpp` 9.68, `vehicles/CarSuspension.cpp` 9.68, `vehicles/CraneMove.cpp` 9.68, `vehicles/HeliUpdate.cpp` 9.68, `vehicles/Train.cpp` 9.68, `weapons/ProjectileInfo.cpp` 9.68

**Files that do not compile here, so only our text checks would notice a mistake** (5 files, 11.4 points)

`core/skyfs.c` 6.86, `rw/TexturePools.cpp` 7.55, `rw/MemoryHeap.cpp` 7.58, `rw/RwPS2AlphaTest.cpp` 7.74, `rw/RwMatFX.cpp` 8.83

**The checks can't read the code** (11 files, 8.8 points)

`extras/ini.h` 6.26, `core/FrontEndControlsChoice.cpp` 9.38, `core/FrontEndControlsOnOff.cpp` 9.38, `core/FrontEndControlsPictured.cpp` 9.38, `core/FrontEndControlsSlider.cpp` 9.38, `core/FrontEndControlsTwoLines.cpp` 9.38, `peds/PedAI.cpp` 9.53, `renderer/FluffScrollBar.cpp` 9.53, `audio/AudioLogicScriptPlaces.cpp` 9.66, `renderer/FluffClocks.cpp` 9.68, `renderer/FluffDigitalClockInit.cpp` 9.68

**Twins that Recipe M can't join** (9 files, 8.1 points)

`core/StreamingDeleteByView.cpp` 8.54, `core/StreamingDelete.cpp` 8.81, `core/ZoneCullPoints.cpp` 8.81, `core/WorldGround.cpp` 9.09, `rw/VisibilityVehicles.cpp` 9.09, `control/Replay.cpp` 9.38, `core/FrontendOptionTexts.cpp` 9.38, `core/ZoneCullEntityVisibility.cpp` 9.38, `renderer/HudNames.cpp` 9.38

**The start and the window of the game on Windows** (3 files, 8.1 points)

`skel/win/win.cpp` 5.50, `skel/win/winVideo.cpp` 7.77, `skel/win/winMessages.cpp` 8.67

**The test driver calls the function, so its arguments can't change** (10 files, 7.8 points)

`core/WorldTestSphere.cpp` 8.39, `core/WorldLineOfSightClear.cpp` 8.48, `renderer/GlassWindow.cpp` 9.09, `weapons/ExplosionAdd.cpp` 9.22, `control/PathSearchNodes.cpp` 9.38, `renderer/PointLights.cpp` 9.38, `text/MessageNumbers.cpp` 9.38, `renderer/Coronas.cpp` 9.53, `renderer/ParticleAdd.cpp` 9.68, `vehicles/CarGen.cpp` 9.68

**A `switch` that calls another function in each case** (3 files, 1.7 points)

`audio/AudioLogicPedTalkGang.cpp` 9.38, `audio/AudioLogicPedTalk.cpp` 9.38, `audio/AudioLogicPedCommentSfx.cpp` 9.53
