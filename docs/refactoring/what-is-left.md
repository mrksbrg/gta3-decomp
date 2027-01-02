# What holds back the files below 10

## Rules that wait for the owner (2 January 2027)

None of these is on. Don't make steps that need one. Every step would still play all test games. 99 files are below 10 after round 129, and 94 will be if round 130 passes: 25 of them would reach 10 with these rules (23 without numbers 15 and 16), 8 would rise but not to 10, 3 have a waiting rule whose gain is not measured, `ZoneCullPoints.cpp` needs no new rule, and for 57 no waiting rule brings them to 10.

| No. | Rule | Files and scores | Proof | Risk |
|---|---|---|---|---|
| 1 | A step that only changes how values are handed to a function may be proven by a comparing program | `StreamingRequest`, `WorldGround`, `ZoneCullHidden`, `PedFight`, `re3DebugMenu`, `FrontendOptionActions`, `FrontendInput`: 9.68 to 10 | program with 85 of 100 planted faults found, second reader | low; two programs are not written yet, and `re3DebugMenu` has only been read |
| 2 | A planted fault that changes nothing leaves the count, if the reason is written down and the second reader confirms it | `ParticleMgr` 9.38, `CarPreRender` 9.33, `PickupText` 8.27, all to 10 | the same program, and a confirmed reason for every missed fault | medium: a wrong reason would hide a weak program. No help for `Quaternion` (only 9 faults can be planted) |
| 3 | The check tells same-named functions in two classes apart | `WorldVerticalLine`, `WorldLineOfSight` 9.68 to 10 (expected); `FrontEndControlsOnOff`, `Slider`, `Choice`, `Pictured`, `TwoLines` 9.38 to 9.68 | text check, after planted faults | low; the test driver has to learn the new form for the first two |
| 4 | The check may follow a call that stands inside a macro | `Frontend.cpp` 9.38 to 9.68 | text check | low |
| 5 | Calls that left out a value may write the default value | `WorldLineOfSightClear` 9.38 to 10 (expected) | text check | very low |
| 6 | An argument that changes something may stay outside the new struct | `MessageInsertNumber` 9.68 to 10 | text check of the order | low |
| 7 | `#define` lines may move in front of their function (rule P) | `PadReconcile` 8.81 to 10 | the macros stay word for word, the written-out code is the same | low |
| 8 | An `#if` may stand in a new helper inside another `#if` | `MemoryCardNewest` 7.54 to 10 | text check, second reader | medium: only a PS2 build has this code, so nothing here compiles or plays it |
| 9 | Labels in a row become a range | `Script.h` 9.58 to 10 | every number tried | very low |
| 10 | What nobody uses goes | `GenericGameStorage`, `ColPoint.h` 9.68 to 10; `MemoryCardSave` 9.68 to 10 (expected) | compiled in every setting, read for the PS2 | low; a first draft of `ColPoint.h` missed a call |
| 11 | A struct for two functions with a few calls that are not proven yet | `CamMotion`, `EventList` 9.68 to 10 | text check, second reader for those calls | low to medium: one call stands in `FireInstantHit`, where the original may read an unset value |
| 12 | A test takes the character instead of the text and the place | `PedTypeLoad` 9.68 to 10 | comparing program | very low |
| 13 | A function that a macro writes for several types becomes one template | `debugmenu.cpp` 8.41 to 9.68 | comparing program | low |
| 14 | Unused parts go and the rest goes into a struct with pointers | `VehiclePhysics` 9.38 to 9.68 | comparing program | low to medium: two calls are only read |
| 15 | Empty cases of a switch go | `CarAIMission` 9.63 to 10 | text check | no change for the game, but the code says less. **Advised against** |
| 16 | A call in `FireInstantHit` may change without identical machine code | `WeaponImpact` 9.68 to 10 | reading and games | high: the original reads an unset value there, so any change can alter what the player sees. **Advised against** |

Not measured: `MemoryCardFiles` (9.50) and `MemoryCardWrite` (9.48) need a moved block that gives back a variable; `FrontendOptionTexts` (9.38) needs moved `#define` lines or a template.

Of the 57 files, 42 have only long argument lists or plain numbers as arguments. 15 of these were looked at, and no honest way was found: the values don't belong together, something outside fixes the form, or the loss only moves into the header. The other 15 files have other findings.

State: 2027-01-01 13:06, `campaign/win-115`, which passed round 115. 181 files of `src/` are below 10 and miss **122.0 points** together; about 937 are at 10. After round 80, on 2026-12-30, it was 333 files and 281.4 points. The test driver is not counted. Sorted by lane win; some files would fit in two groups.

| what stops them | files | points | note |
|---|---:|---:|---|
| Drafts that are known to help | 6 | 3.3 | they are on `campaign/win-try-*`; `CamDebugView.cpp` gets to 9.38 only, `SceneEditCommand.cpp` to 9.68 |
| A hard function or twins are left | 61 | 51.5 | new ideas, file by file; the largest part of what is missing |
| Only arguments, plain numbers, or the file as a whole | 60 | 24.3 | some of the functions are fixed by the graphics library, the original or the test driver; not checked file by file yet |
| PS2 or memory card code | 21 | 20.9 | new steps in code that only a PS2 build compiles wait for the owner |
| A wider rule, or another yes of the owner | 21 | 16.4 | the questions are listed below, under the older parts |
| Files of lane lap2, whose computer is offline | 12 | 5.7 |  |

**Drafts that are known to help** (6 files)

`core/CamDebugView.cpp` 9.05, `control/SceneEditCommand.cpp` 9.26, `core/CamLook.cpp` 9.38, `control/Script5CollectiveLocateCar.cpp` 9.68, `control/Script5CollectiveLocateChar.cpp` 9.68, `control/Script5CollectiveLocatePlayer.cpp` 9.68

**A hard function or twins are left** (61 files)

`audio/AudioLogicPed.cpp` 7.65, `skel/glfw/glfw.cpp` 8.00, `weapons/WeaponInstantHit.cpp` 8.05, `extras/ini.h` 8.19, `entities/PhysicalImpact.cpp` 8.20, `core/PadRead.cpp` 8.23, `control/PickupText.cpp` 8.27, `extras/debugmenu.cpp` 8.41, `peds/Ped.h` 8.49, `skel/realpath.cpp` 8.68, `peds/PedFightStrike.cpp` 8.73, `core/FileLoaderObjectTypes.cpp` 8.80, `core/FrontEndControls.cpp` 8.81, `core/StreamingDelete.cpp` 8.81, `core/ZoneCullPoints.cpp` 8.81, `entities/PhysicalForces.cpp` 8.81, `core/GameTidyModels.cpp` 8.84, `core/FrontendController.cpp` 8.87, `core/CamFollowPed.cpp` 8.88, `core/CamFree.cpp` 8.97, `control/ScriptDebugCommands.cpp` 8.99, `audio/SampleManagerStart.cpp` 9.03, `audio/sampman_milesPlay.cpp` 9.09, `control/Script5CollectiveObjective.cpp` 9.09, `audio/PolRadioSuspect.cpp` 9.10, `renderer/SpecialFXLights.cpp` 9.13, `collision/CollisionModels.cpp` 9.14, `save/PCSave.cpp` 9.22, `core/WorldLineOfSightClear.cpp` 9.24, `collision/CollisionTestLine.cpp` 9.29, `core/ControllerDefaults.cpp` 9.30, `core/PoolsSaveVehicles.cpp` 9.32, `audio/sampman_milesMP3List.cpp` 9.37, `skel/casepath.cpp` 9.37, `audio/AudioLogicPedTalk.cpp` 9.38, `collision/CollisionLineBox.cpp` 9.38, `collision/CollisionVertical.cpp` 9.38, `control/PickupEffects.cpp` 9.38, `core/PadCamera.cpp` 9.38, `core/StreamingDeleteByView.cpp` 9.38, `math/Quaternion.cpp` 9.38, `peds/PedWayAround.cpp` 9.38, `core/StreamingConvertObject.cpp` 9.43, `core/Pad.h` 9.44, `save/GenericGameStorageFix.cpp` 9.46, `audio/AudioLogicFrontEnd.cpp` 9.51, `core/WorldLineOfSight.cpp` 9.53, `vehicles/CarGenProcess.cpp` 9.53, `control/CarAIMission.cpp` 9.63, `audio/AudioLogicScriptPlaces.cpp` 9.66, `peds/PopulationInCar.cpp` 9.68, `audio/sampman_milesStreams.cpp` 9.84, `audio/sampman_oal.cpp` 9.84, `control/Record.cpp` 9.84, `core/CamAim.cpp` 9.84, `core/CamCarWeeCar.cpp` 9.84, `core/CameraCutscene.cpp` 9.84, `core/CdStream_posix.cpp` 9.84, `core/ControllerSettingsFile.cpp` 9.84, `renderer/Renderer.cpp` 9.84, `rw/TexRead.cpp` 9.84

**Only arguments, plain numbers, or the file as a whole** (60 files)

`extras/debugmenu.h` 9.09, `core/FrontEndControlsChoice.cpp` 9.38, `core/FrontEndControlsOnOff.cpp` 9.38, `core/FrontEndControlsPictured.cpp` 9.38, `core/FrontEndControlsSlider.cpp` 9.38, `core/FrontEndControlsTwoLines.cpp` 9.38, `core/Frontend.cpp` 9.38, `core/Frontend.h` 9.38, `core/re3.cpp` 9.38, `extras/frontendoption.cpp` 9.38, `renderer/FluffMessages.cpp` 9.38, `renderer/ParticleMgr.cpp` 9.38, `renderer/PointLights.cpp` 9.38, `renderer/Sprite.cpp` 9.38, `renderer/Sprite2d.cpp` 9.38, `vehicles/VehiclePhysics.cpp` 9.38, `audio/eax/eax-interpolate.cpp` 9.68, `collision/ColPoint.h` 9.68, `collision/CollisionSphereTriangle.cpp` 9.68, `control/PathSwitch.cpp` 9.68, `control/Pickup.cpp` 9.68, `control/Script5CollectiveLocate.cpp` 9.68, `core/AnimViewer.cpp` 9.68, `core/CamCarHeight.cpp` 9.68, `core/CamFreeHelpers.cpp` 9.68, `core/CameraFollow.cpp` 9.68, `core/EventList.cpp` 9.68, `core/FileMgr.cpp` 9.68, `core/FrontendButtons.cpp` 9.68, `core/FrontendControllerSetup.cpp` 9.68, `core/FrontendInput.cpp` 9.68, `core/FrontendOptionActions.cpp` 9.68, `core/FrontendOptionValues.cpp` 9.68, `core/FrontendPlayerSetup.cpp` 9.68, `core/General.h` 9.68, `core/MenuScreensCustom.cpp` 9.68, `core/StreamingRequest.cpp` 9.68, `core/WorldGround.cpp` 9.68, `core/WorldLineOfSightSectors.cpp` 9.68, `core/WorldVerticalLine.cpp` 9.68, `core/ZoneCullHidden.cpp` 9.68, `core/re3DebugMenu.cpp` 9.68, `entities/PhysicalMovable.cpp` 9.68, `entities/PhysicalWallImpact.cpp` 9.68, `extras/postfx.cpp` 9.68, `fakerw/fake.cpp` 9.68, `math/maths.h` 9.68, `objects/ParticleObjectAdd.cpp` 9.68, `peds/PedFight.cpp` 9.68, `peds/PedIK.cpp` 9.68, `peds/PedTypeLoad.cpp` 9.68, `renderer/Coronas.cpp` 9.68, `renderer/Sprite2dVertices.cpp` 9.68, `rw/NodeName.cpp` 9.68, `rw/TxdStore.cpp` 9.68, `save/GenericGameStorage.cpp` 9.68, `skel/crossplatform.cpp` 9.68, `text/MessageInsertNumber.cpp` 9.68, `weapons/Weapon.cpp` 9.68, `weapons/WeaponImpact.cpp` 9.68

**PS2 or memory card code** (21 files)

`core/skyfs.c` 6.86, `save/MemoryCardNewest.cpp` 7.54, `rw/TexturePools.cpp` 7.55, `rw/MemoryHeap.cpp` 7.58, `rw/RwPS2AlphaTest.cpp` 7.74, `rw/RwMatFX.cpp` 8.83, `save/MemoryCardIcons.cpp` 9.12, `save/MemoryCardFileTable.cpp` 9.36, `collision/CollisionLineModel.cpp` 9.38, `save/MemoryCardSlots.cpp` 9.38, `save/MemoryCardGameFolder.cpp` 9.39, `core/mainPS2.cpp` 9.43, `save/MemoryCardWrite.cpp` 9.48, `save/MemoryCardFiles.cpp` 9.50, `collision/CollisionLine.cpp` 9.68, `collision/CollisionVerticalTriangle.cpp` 9.68, `save/Date.cpp` 9.68, `save/DatePopulate.cpp` 9.68, `save/MemoryCard.cpp` 9.68, `save/MemoryCardSave.cpp` 9.68, `audio/AudioLogicVehicle.cpp` 9.84

**A wider rule, or another yes of the owner** (21 files)

`skel/win/win.cpp` 7.72, `audio/AudioActive.cpp` 8.15, `core/FrontendStats.cpp` 8.59, `peds/PedLineUp.cpp` 8.59, `core/PadReconcile.cpp` 8.81, `audio/AudioLogicVehicleOneShots.cpp` 8.87, `core/FrontendTriggers.h` 9.24, `vehicles/CarPreRender.cpp` 9.28, `control/ReplayInterpolation.cpp` 9.38, `core/FrontendOptionTexts.cpp` 9.38, `core/Frontend_PS2.cpp` 9.38, `control/SceneEditPlay.cpp` 9.39, `core/CameraTrainNodes.cpp` 9.52, `control/Script.h` 9.58, `audio/AudioLogicScriptOneShot.cpp` 9.66, `core/CamMotion.cpp` 9.68, `core/PadMouse.cpp` 9.68, `core/mainSplash.cpp` 9.68, `extras/custompipes.cpp` 9.68, `skel/glfw/glfwGameStates.cpp` 9.68, `vehicles/CarRender.cpp` 9.68

**Files of lane lap2, whose computer is offline** (12 files)

`renderer/ParticleUpdate.cpp` 8.33, `renderer/WaterLevelRender.cpp` 9.23, `renderer/ParticleInitialise.cpp` 9.51, `math/VuVector.cpp` 9.68, `renderer/MBlur.cpp` 9.68, `renderer/ParticleAdd.cpp` 9.68, `renderer/ShadowsPermanent.cpp` 9.68, `renderer/ShadowsStatic.cpp` 9.68, `renderer/ShadowsStore.cpp` 9.68, `renderer/WaterLevelFind.cpp` 9.68, `text/Pager.cpp` 9.68, `renderer/WaterLevelVisibility.cpp` 9.84

## Plain numbers: how far each file is from the limit

`python tools/refactoring/plainnumbers.py FILE` shows the parameters that count. The finding goes when a file has 10 or fewer of them, or when they are at most 30 % of all. A struct for two values that belong together takes two away. Only where they do belong together; an `int` that becomes an `int32` is no step.

| file | score | plain numbers | of all | about so many have to go | the only finding |
|---|---:|---:|---:|---:|---|
| `collision/CollisionLineModel.cpp` | 9.38 | 13 | 43 | 1 | no |
| `control/Script5CollectiveLocateCar.cpp` | 9.68 | 12 | 30 | 2 | yes |
| `control/Script5CollectiveLocatePlayer.cpp` | 9.68 | 12 | 30 | 2 | yes |
| `control/Script5CollectiveLocateChar.cpp` | 9.68 | 14 | 30 | 4 | yes |
| `core/FrontendOptionValues.cpp` | 9.68 | 17 | 43 | 5 | yes |
| `extras/custompipes.cpp` | 9.68 | 18 | 46 | 5 | yes |
| `core/FrontendOptionActions.cpp` | 9.68 | 19 | 47 | 5 | yes |
| `control/Pickup.cpp` | 9.68 | 21 | 54 | 5 | yes |
| `renderer/FluffMessages.cpp` | 9.38 | 16 | 16 | 6 | no |
| `rw/TxdStore.cpp` | 9.68 | 16 | 19 | 6 | yes |
| `core/WorldGround.cpp` | 9.68 | 17 | 26 | 7 | yes |
| `core/FrontendInput.cpp` | 9.68 | 17 | 36 | 7 | yes |
| `core/FrontendPlayerSetup.cpp` | 9.68 | 18 | 34 | 8 | yes |
| `audio/SampleManagerStart.cpp` | 9.03 | 25 | 54 | 9 | no |
| `core/MenuScreensCustom.cpp` | 9.68 | 20 | 33 | 10 | yes |
| `core/FrontEndControlsPictured.cpp` | 9.38 | 23 | 44 | 10 | no |
| `core/FrontEndControlsOnOff.cpp` | 9.38 | 22 | 37 | 11 | no |
| `renderer/PointLights.cpp` | 9.38 | 24 | 44 | 11 | no |
| `peds/PedIK.cpp` | 9.68 | 29 | 62 | 11 | yes |
| `core/FrontEndControlsSlider.cpp` | 9.38 | 31 | 67 | 11 | no |
| `core/StreamingRequest.cpp` | 9.68 | 22 | 32 | 12 | yes |
| `core/ZoneCullHidden.cpp` | 9.68 | 22 | 33 | 12 | yes |
| `control/PathSwitch.cpp` | 9.68 | 25 | 46 | 12 | yes |
| `vehicles/VehiclePhysics.cpp` | 9.38 | 29 | 60 | 12 | no |
| `core/FrontendControllerSetup.cpp` | 9.68 | 23 | 33 | 13 | yes |
| `core/AnimViewer.cpp` | 9.68 | 24 | 39 | 13 | yes |
| `control/Script5CollectiveLocate.cpp` | 9.68 | 26 | 46 | 13 | yes |
| `core/CamCarHeight.cpp` | 9.68 | 28 | 51 | 13 | yes |
| `core/CameraFollow.cpp` | 9.68 | 24 | 35 | 14 | yes |
| `core/ZoneCullPoints.cpp` | 8.81 | 25 | 38 | 14 | no |
| `renderer/WaterLevelRender.cpp` | 9.23 | 34 | 68 | 14 | no |
| `core/FrontendButtons.cpp` | 9.68 | 39 | 82 | 15 | yes |
| `core/FrontEndControlsChoice.cpp` | 9.38 | 31 | 52 | 16 | no |
| `renderer/Sprite.cpp` | 9.38 | 37 | 71 | 16 | no |
| `skel/glfw/glfw.cpp` | 8.00 | 40 | 79 | 17 | no |
| `extras/frontendoption.cpp` | 9.38 | 30 | 42 | 18 | no |
| `core/Frontend.cpp` | 9.38 | 60 | 142 | 18 | no |
| `entities/PhysicalForces.cpp` | 8.81 | 36 | 60 | 19 | no |
| `core/FrontEndControlsTwoLines.cpp` | 9.38 | 37 | 60 | 20 | no |
| `renderer/Sprite2d.cpp` | 9.38 | 41 | 73 | 20 | no |
| `core/FrontEndControls.cpp` | 8.81 | 42 | 68 | 22 | no |
| `extras/debugmenu.cpp` | 8.41 | 43 | 69 | 23 | no |
| `core/CamFreeHelpers.cpp` | 9.68 | 69 | 155 | 23 | yes |
| `peds/PedFight.cpp` | 9.68 | 54 | 84 | 29 | yes |
| `core/CamFollowPed.cpp` | 8.88 | 64 | 112 | 31 | no |
| `core/re3.cpp` | 9.38 | 59 | 82 | 35 | no |
| `core/FileMgr.cpp` | 9.68 | 62 | 79 | 39 | yes |

## Older: round 80

State: 2026-12-30 20:50, `master` at 39be78a61 (round 80). 1082 files of `src/` have a score, **749 of them 10**. The other 333 miss **281.4 points** together (10 minus the score, summed over the files); after round 69 it were 426 files and 387.1 points. The test driver is not counted. Round 81 is not in these numbers.

## Short list: what could bring the most

**(a) Refusals that a tool can stop making, no question to the owner needed**

| what | files | gain | state |
|---|---|---:|---|
| Steps with several random numbers in one expression are made on Windows, where `drawn.py` or identical code shows their order | `CarBuoyancy.cpp`, `ObjectDamage.cpp` | up to 2.84 | lane win has both files now; lane mac's estimate is 10 for each |
| Recipe X and a static member function: `Steer(...)` in the member function is `CCarCtrl::Steer(...)` in the new one | `CarCtrlSteerMission.cpp` | 0.56 | repaired on 30 December; the type `CarControls` stands outside the class and was never the cause |
| Recipe A and a function that stands twice, once for each graphics library, with the same parameters | `screendroplets.cpp` (`RenderIndexedPrimitive_UV2`) | 0.32 | waits, since it opens one file only; `NewDrop`, with its default values, needs no repair |

**(b) Ideas that need the owner's yes**

| idea | files | gain | risk |
|---|---|---:|---|
| Steps in code that no computer of ours compiles, checked by the text checks alone | `skyfs.c`, `MemoryHeap.cpp`, `TexturePools.cpp`, `RwPS2AlphaTest.cpp`, `RwMatFX.cpp`, `mainPS2.cpp`, and the `#if defined(PS2)` halves of `MemoryCard*.cpp` | up to 11.4 for the first five, 4.1 for `mainPS2.cpp`; the third part is not counted | high: a mistake may stay for good, since nothing builds or plays the code. A typing mistake would break a build that nobody here makes |
| Steps in `WinMain` without identical machine code. Its `message` may be read before it is set, so they are refused | `win.cpp` 5.81 | up to 4.2; no draft shows how much | middle: every game starts through it, but the end of the game and a lost window have to be tried by hand |
| The relaxed rules that lanes mac and lap2 use (`trial.py`: moved returns, left-out code) for lanes lap1 and win too | 102 files | not known; it has to be tried | **decided on 30 December: yes, from now on** |
| Recipe A with a cast in the braces, when it casts to exactly the parameter's old type | `Pager.cpp`, `MBlur.cpp`; two calls in the shadow files | 0.32, and 0.32 more if two other functions in `MBlur.cpp` follow | **decided on 30 December: yes, from now on**; a draft brings `Pager.cpp` to 10 |
| Taking out code that is never compiled | `CarInput.cpp` 9.36 | up to 0.64 | low for the game; the code is gone from the source |

## What CodeScene still reports

992 findings in 333 files; none in a file at 10. Most stand for one function, some for a whole file.

| finding | how many | files |
|---|---:|---:|
| Excess Number of Function Arguments | 215 | 99 |
| Complex Method | 214 | 173 |
| Bumpy Road Ahead | 149 | 118 |
| Code Duplication | 112 | 27 |
| Large Method | 94 | 84 |
| Primitive Obsession | 65 | 65 |
| Deep, Nested Complexity | 54 | 45 |
| Complex Conditional | 54 | 27 |
| Overall Code Complexity | 22 | 22 |
| String Heavy Function Arguments | 8 | 8 |
| Lines of Code in a Single File | 3 | 3 |
| Brain Method | 2 | 2 |

| lane, by `backlog.csv` of 20:40 | files below 10 | findings | missing points | files below 9 |
|---|---:|---:|---:|---:|
| mac | 152 | 361 | 107.5 | 29 |
| lap1 | 59 | 190 | 65.8 | 22 |
| lap2 | 74 | 226 | 51.1 | 17 |
| win | 43 | 177 | 45.5 | 13 |
| nobody's | 5 | 38 | 11.4 | 5 |

## The files below 9, and what holds each back

86 files miss 163.0 points. The findings are those of the scoring tool, in short.

**One or two hard functions; the drafts that we know of were refused or did not raise the score, or nobody found a way yet** (36 files, 60.6 points)

| file | score | lane | findings |
|---|---:|---|---|
| `collision/CollisionModels.cpp` | 5.97 | lap1 | brain method `ProcessColModels`; bumpy `ProcessColModels`; nested `ProcessColModels`; long `ProcessColModels`; arguments `ProcessColModels` |
| `collision/CollisionVertical.cpp` | 6.52 | lap1 | brain method `ProcessVerticalLine`; bumpy `ProcessVerticalLine`; nested `ProcessVerticalLine`; long `ProcessVerticalLine`; arguments `ProcessVerticalLine` |
| `peds/PedInterests.cpp` | 7.52 | lap1 | bumpy `LookForInterestingNodes`; nested `LookForInterestingNodes`; whole file complex; complex `LookForInterestingNodes`; long `LookForInterestingNodes` |
| `core/CamHeight.cpp` | 7.57 | mac | bumpy `ProcessSpecialHeightRoutines`, `RaiseCamForVehicles`; nested `ProcessSpecialHeightRoutines`; complex `ProcessSpecialHeightRoutines`, `RaiseCamForVehicles`; long `ProcessSpecialHeightRoutines` |
| `core/FrontendController.cpp` | 7.68 | lap1 | bumpy `PrintController`; complex `PrintController`; long `PrintController` |
| `skel/win/winVideo.cpp` | 7.77 | win | bumpy `psSelectDevice`; nested `psSelectDevice`; complex `psSelectDevice`; condition `psSelectDevice`; long `psSelectDevice` |
| `fakerw/fake.cpp` | 7.95 | win | complex `RwRenderStateSet`, `RwRenderStateGet`, `RwStreamOpen`; arguments `RwFrameRegisterPlugin`, `RwImageFindRasterFormat`, `RwIm2DVertexSetIntRGBA` and 8 more |
| `peds/PedLineUp.cpp` | 8.03 | lap1 | bumpy `LineUpPedWithCar`; nested `LineUpPedWithCar`; complex `LineUpPedWithCar`; long `LineUpPedWithCar` |
| `peds/PedThreats.cpp` | 8.08 | lap1 | bumpy `LookForEnemy`; nested `LookForEnemy`; complex `LookForEnemy`; arguments `LookForPedToFear`, `LookForDriverToFear` |
| `core/PadRead.cpp` | 8.14 | mac | bumpy `Update`; nested `Update`; complex `Update`; long `Update` |
| `audio/AudioActive.cpp` | 8.15 | mac | bumpy `ProcessActiveQueues`; nested `ProcessActiveQueues`; complex `ProcessActiveQueues`; long `ProcessActiveQueues` |
| `core/FrontendOptionActions.cpp` | 8.19 | lap1 | whole file complex; complex `DoActionOfOption`; long `DoActionOfOption`; plain numbers |
| `peds/PedFightStrike.cpp` | 8.20 | mac | bumpy `FightStrike`; nested `FightStrike`; whole file complex; complex `FightStrike`; long `FightStrike` |
| `peds/Ped.h` | 8.23 | lap1 | condition `RemoveWeaponWhenEnteringVehicle`; long `operator new` |
| `collision/CollisionLineModel.cpp` | 8.31 | lap1 | bumpy `ProcessLineOfSight`; complex `ProcessLineOfSight`; long `ProcessLineOfSight`; arguments `ProcessLineOfSight` |
| `core/CamFree.cpp` | 8.43 | mac | bumpy `Process_FollowCar_SA`; whole file complex; complex `Process_FollowCar_SA`; long `Process_FollowCar_SA` |
| `peds/PedFight.cpp` | 8.46 | mac | bumpy `AttackWithNextMove`; nested `AttackWithNextMove`; complex `AttackWithNextMove`; long `AttackWithNextMove`; plain numbers |
| `collision/CollisionSphere.cpp` | 8.54 | lap1 | bumpy `ProcessSphereTriangle`; complex `ProcessSphereBox`, `ProcessSphereTriangle`; long `ProcessSphereTriangle`; arguments `ProcessSphereTriangle` |
| `core/General.h` | 8.54 | lap1 | bumpy `GetATanOfXY`, `GetRadianAngleBetweenPoints`; complex `GetATanOfXY`; twins `LimitAngle`, `LimitRadianAngle`; plain numbers |
| `core/re3.cpp` | 8.54 | win | twins `ReadIniIfExists`; plain numbers; texts as arguments |
| `core/FrontendStats.cpp` | 8.59 | lap1 | bumpy `ConstructStatLine`; complex `ConstructStatLine`; long `ConstructStatLine` |
| `core/MenuScreensCustom.cpp` | 8.61 | lap1 | bumpy `DetectJoystickDraw`; nested `DetectJoystickDraw`; complex `DetectJoystickDraw` |
| `vehicles/CarDoorAnim.cpp` | 8.64 | lap1 | whole file complex; complex `ProcessOpenDoor` |
| `audio/AudioLogicVehicleEngine.cpp` | 8.65 | mac | bumpy `ProcessPlayersVehicleEngine`; nested `ProcessPlayersVehicleEngine`; complex `ProcessPlayersVehicleEngine`; long `ProcessPlayersVehicleEngine` |
| `core/GameTidyModels.cpp` | 8.71 | win | bumpy `MoveAtomicMemory`, `MoveRwObjectMemory`, `TidyUpModelInfo`; complex `MoveAtomicMemory`, `MoveColModelMemory` |
| `collision/CollisionLineBox.cpp` | 8.72 | lap1 | bumpy `ProcessLineBox`; complex `ProcessLineBox`; long `ProcessLineBox` |
| `vehicles/CarPreRender.cpp` | 8.76 | mac | complex `ShowSiren`, `PreRender`, `ShowSirenOrSign`; long `ShowSiren`; plain numbers |
| `core/FrontEndControls.cpp` | 8.81 | lap1 | twins `Draw`; arguments `AddText`, `AddPicture`; plain numbers |
| `core/PadReconcile.cpp` | 8.81 | mac | complex `ReconcileTwoControllersInput`; condition `ReconcileTwoControllersInput` |
| `core/CameraProcess.cpp` | 8.83 | mac | bumpy `Process`; complex `Process`; long `Process` |
| `core/FrontendBackground.cpp` | 8.87 | lap1 | bumpy `DrawFrontEnd`; twins `DrawPageOfScreen`, `DrawCurrentScreen`, `FindSpriteOfPageBefore` and 1 more; long `DrawFrontEndNormal` |
| `core/CamFollowPed.cpp` | 8.88 | mac | bumpy `Process_FollowPed`; complex `Process_FollowPed`; long `Process_FollowPed`; plain numbers |
| `control/ScriptDebug.cpp` | 8.89 | mac | whole file complex; complex `LogInput` |
| `skel/win/winMessages.cpp` | 8.89 | win | whole file complex; complex `MainWndProc`; long `MainWndProc` |
| `core/PadCheats.cpp` | 8.92 | mac | complex `AddToCheatString`; long `AddToCheatString`; texts as arguments |
| `skel/events.cpp` | 8.97 | mac | whole file complex; complex `SetNamedKey` |

**Not compiled on Windows, or only in code that the played build leaves out** (14 files, 33.9 points)

| file | score | lane | findings |
|---|---:|---|---|
| `skel/glfw/glfw.cpp` | 3.53 | mac | file too long; bumpy `psSelectDevice`, `CommandLineToArgv`, `initkeymap` and 1 more; nested `psSelectDevice`, `checkKeyPresses`; whole file complex; complex `psSelectDevice`, `WinMain`, `InitialiseLanguage` and 5 more; condition `psSelectDevice`, `CheckMemoryCardAtStartUp`, `StartPlayingGame` and 5 more; long `WinMain`, `initkeymap`, `psSelectDevice` and 1 more; arguments `keypressCB` |
| `core/mainPS2.cpp` | 5.87 | win | bumpy `TheGame`; nested `TheGame`; whole file complex; complex `TheGame`; condition `TheGame`; long `GameInit`, `TheGame`, `SystemInit` |
| `core/skyfs.c` | 6.86 | - | bumpy `skyFread`, `trySkyFopen`, `SkyPostProcessFilename` and 1 more; nested `skyFread`; whole file complex; complex `skyFseek`, `skyFread`, `trySkyFopen` and 2 more; condition `skyFread`, `skyFseek`; long `trySkyFopen`, `skyFread` |
| `rw/TexturePools.cpp` | 7.55 | - | nested `ReleaseTexture`; complex `ReleaseTexture`; condition `ReleaseTexture`, `CreateTexture`; arguments `CreateTexture` |
| `rw/MemoryHeap.cpp` | 7.58 | - | bumpy `Malloc`, `ParseHeap`; whole file complex; complex `Malloc`, `Realloc`; condition `RegisterMemPointer`; twins `RegisterMalloc`, `RegisterFree`; long `Malloc` |
| `rw/RwPS2AlphaTest.cpp` | 7.74 | - | bumpy `_rxD3D8DualPassRenderCallback`; nested `_rxD3D8DualPassRenderCallback`; complex `_rxD3D8DualPassRenderCallback`; long `_rxD3D8DualPassRenderCallback` |
| `audio/SampleManagerStart.cpp` | 7.86 | mac | bumpy `_FindMP3s`, `_ResolveLink`; nested `_ResolveLink`, `_FindMP3s`; complex `_FindMP3s`, `_ResolveLink`, `FindStreamLengths`; condition `FindStreamLengths`; long `_FindMP3s`; plain numbers |
| `skel/realpath.cpp` | 8.06 | mac | bumpy `realpath`; nested `realpath`; complex `realpath`; condition `realpath`; long `realpath` |
| `audio/oal/stream.cpp` | 8.23 | mac | bumpy `Decode`, `CWavFile`; nested `Decode`; complex `Decode`, `CWavFile` |
| `core/PoolsSaveVehicles.cpp` | 8.26 | mac | bumpy `CountMissionVehicle`, `SaveMissionVehicle`; whole file complex; complex `SaveMissionVehicle`, `CountMissionVehicle` |
| `extras/debugmenu.cpp` | 8.41 | win | bumpy `IsTriggered`; complex `IsTriggered`, `processInput`; condition `IsTriggered`; plain numbers |
| `core/RadarMapClip.cpp` | 8.52 | mac | bumpy `LineRadarBoxCollision`, `ClipRadarPoly`; nested `ClipRadarPoly`; complex `ClipRadarPoly`, `LineRadarBoxCollision` |
| `audio/sampman_oal.cpp` | 8.81 | mac | bumpy `StartStreamedFile`, `InitialiseChannel`; nested `StartStreamedFile`; complex `StartStreamedFile` |
| `rw/RwMatFX.cpp` | 8.83 | - | bumpy `_rwD3D8AtomicMatFXRenderCallback`; complex `_rwD3D8AtomicMatFXRenderCallback`, `_rpMatFXD3D8AtomicMatFXEnvRender_ps2`; arguments `_rpMatFXD3D8AtomicMatFXEnvRender_ps2` |

**Files of lane lap2, whose computer is offline with steps that are not pushed** (17 files, 24.1 points)

| file | score | lane | findings |
|---|---:|---|---|
| `entities/PhysicalImpact.cpp` | 8.06 | lap2 | bumpy `ApplyCollision`; nested `ApplyCollision`; complex `ApplyCollision`; long `ApplyCollision` |
| `audio/sampman_milesMP3List.cpp` | 8.08 | lap2 | bumpy `_FindMP3s`, `CheckShortcutOrLength`; nested `_ResolveLink`, `_FindMP3s`; complex `_FindMP3s`; long `_FindMP3s` |
| `control/PickupText.cpp` | 8.27 | lap2 | nested `RenderPickUpText`; complex `RenderPickUpText`; long `RenderPickUpText` |
| `entities/PhysicalSectorList.cpp` | 8.28 | lap2 | bumpy `ProcessCollisionSectorList`; nested `ProcessCollisionSectorList`; complex `ProcessCollisionSectorList`; long `ProcessCollisionSectorList` |
| `renderer/ParticleUpdate.cpp` | 8.33 | lap2 | bumpy `Update`; nested `Update`; complex `Update` |
| `audio/sampman_miles.cpp` | 8.36 | lap2 | bumpy `Initialise`; nested `LookForAudioDisc`, `Initialise`; complex `Initialise`; long `Initialise` |
| `core/WorldTestSphere.cpp` | 8.39 | lap2 | bumpy `TestSphereAgainstWorld`; nested `TestSphereAgainstSectorList`, `TestSphereAgainstWorld`; complex `TestSphereAgainstWorld`; arguments `TestSphereAgainstWorld`, `TestSphereAgainstSectorList` |
| `core/StreamingDeleteByView.cpp` | 8.54 | lap2 | twins `DeleteBehindCameraRowByRow`, `DeleteNotInFrustumRowByRow`, `DeleteFromFarthestColumn` and 7 more |
| `renderer/SpecialFXLights.cpp` | 8.66 | lap2 | bumpy `Render`; complex `Render`; long `Render`; arguments `RegisterOne` |
| `core/FileLoaderObjectTypes.cpp` | 8.80 | lap2 | bumpy `LoadObjectTypes`; nested `LoadObjectTypes`; complex `LoadObjectTypes` |
| `core/StreamingDelete.cpp` | 8.81 | lap2 | twins `DeleteFarAwayRwObjectsInColumn`, `DeleteFarAwayRwObjectsInRow`, `DeleteRwObjectsLeftInTheEast` and 5 more |
| `core/ZoneCullPoints.cpp` | 8.81 | lap2 | twins `PickPointsAtX`, `AddTestPointsAtX`, `PickPointsAtY` and 3 more; plain numbers |
| `entities/PhysicalForces.cpp` | 8.81 | lap2 | bumpy `ApplyFriction`; complex `ApplyFriction`; arguments `ApplyTurnForce`, `ApplyFrictionTurnForce`, `ApplySpringCollision`; plain numbers |
| `audio/sampman_milesStreams.cpp` | 8.88 | lap2 | bumpy `StartStreamedFile`; nested `StartStreamedFile`, `GetStreamedFilePosition`; complex `StartStreamedFile` |
| `renderer/ParticleMgr.cpp` | 8.90 | lap2 | complex `LoadParticleLine`; long `LoadParticleLine` |
| `entities/PhysicalSectorsAdd.cpp` | 8.93 | lap2 | bumpy `Add`; nested `Add`; complex `Add` |
| `core/WorldLineOfSightClear.cpp` | 8.99 | lap2 | bumpy `IsRowClear`, `GetIsLineOfSightClear`; complex `GetIsLineOfSightClear`; arguments `GetIsLineOfSightClear` |

**Lane lap1 has drafts, not pushed yet** (5 files, 15.6 points)

| file | score | lane | findings |
|---|---:|---|---|
| `core/Frontend.cpp` | 4.56 | lap1 | bumpy `Draw`; nested `Draw`; whole file complex; complex `Draw`; condition `Draw`; long `Draw`; arguments `DisplaySlider`; plain numbers |
| `peds/PedWalkAround.cpp` | 4.67 | lap1 | bumpy `SetDirectionToWalkAroundObject`, `SetIntervalOfChecks`; nested `SetDirectionToWalkAroundObject`; whole file complex; complex `SetDirectionToWalkAroundObject`, `LocalPosForWalkAround`; condition `LocalPosForWalkAround`, `SetDirectionToWalkAroundObject`; long `SetDirectionToWalkAroundObject`; arguments `LocalPosForWalkAround` |
| `peds/PedDamage.cpp` | 7.87 | lap1 | bumpy `InflictDamage`; whole file complex; complex `InflictDamage`, `InjureBodyPart`; long `InflictDamage`; arguments `InflictDamage` |
| `core/FrontendControllerBound.cpp` | 8.51 | lap1 | bumpy `DrawControllerBound`; nested `DrawControllerBound`; complex `DrawControllerBound`; plain numbers |
| `core/FrontendButtons.cpp` | 8.83 | lap1 | bumpy `ProcessButtonPresses`; complex `ProcessButtonPresses`; condition `MoveUpOrDown`; plain numbers |

**A long `switch` over sounds; no table and no split of its cases has raised the score so far** (5 files, 9.2 points)

| file | score | lane | findings |
|---|---:|---|---|
| `audio/AudioLogicScriptObject.cpp` | 7.36 | mac | complex `ProcessLoopingScriptObject`; long `ProcessLoopingScriptObject` |
| `audio/AudioLogicPed.cpp` | 7.65 | mac | complex `ProcessPedOneShots`; long `ProcessPedOneShots` |
| `audio/PolRadioSuspect.cpp` | 8.36 | mac | complex `SetupSuspectLastSeenReport`; long `SetupSuspectLastSeenReport` |
| `audio/AudioLogicFrontEnd.cpp` | 8.55 | mac | complex `ProcessFrontEnd`; long `ProcessFrontEnd` |
| `audio/AudioLogicVehicleOneShots.cpp` | 8.87 | mac | complex `ProcessVehicleOneShot`; long `ProcessVehicleOneShot` |

**A variable may be read before it is set, or random numbers share an expression: only identical code counts** (4 files, 9.0 points)

| file | score | lane | findings |
|---|---:|---|---|
| `skel/win/win.cpp` | 5.81 | win | bumpy `WinMain`, `CommandLineToArgv`; nested `WinMain`; whole file complex; complex `WinMain`, `CommandLineToArgv`; condition `ShowMemoryCardMenus`, `WinMain`; long `WinMain`, `psInitialize` |
| `weapons/WeaponInstantHit.cpp` | 8.05 | mac | bumpy `FireInstantHit`; complex `FireInstantHit`; long `FireInstantHit`; arguments `Find3rdPersonCamTargetVectorFromCachedVectors`, `ShowUziShot`, `ShowColtShot` |
| `vehicles/CarBuoyancy.cpp` | 8.25 | mac | bumpy `ProcessBuoyancy`; nested `ProcessBuoyancy`; whole file complex; complex `ProcessBuoyancy`; long `ProcessBuoyancy` |
| `objects/ObjectDamage.cpp` | 8.91 | mac | bumpy `ObjectDamage`; complex `ObjectDamage`; condition `ObjectDamage`; long `ObjectDamage` |

**The PS2 menu and the memory card: they compile with PS2_MENU, and no game plays them** (4 files, 6.9 points)

| file | score | lane | findings |
|---|---:|---|---|
| `save/MemoryCardNewest.cpp` | 7.54 | win | bumpy `FindMostRecentFileName`; nested `FindMostRecentFileName`; complex `FindMostRecentFileName`; condition `FindMostRecentFileName`; long `FindMostRecentFileName` |
| `core/FrontendTriggers.h` | 7.78 | win | file too long; bumpy `PrintStatLine`, `TriggerSaveZone_FormatCard`, `TriggerSaveZone_DeleteSaveGame` and 1 more; condition `PrintStatLine`; twins `AddTextsInCar1`, `AddTextsInCar2`, `AddTextsInCar3` and 3 more |
| `core/Frontend_PS2.cpp` | 8.81 | win | file too long; complex `ShowBestStunt`; condition `ReadWarningInput` |
| `save/MemoryCard.cpp` | 8.97 | win | whole file complex; complex `Ascii2Sjis` |

**The checks can't read the code (templates, operators, functions inside a class)** (1 files, 3.7 points)

| file | score | lane | findings |
|---|---:|---|---|
| `extras/ini.h` | 6.26 | win | bumpy `getLazyOutput`, `operator>>`; nested `getLazyOutput`, `operator<<`; complex `getLazyOutput`, `operator>>`, `operator<<`; condition `getLazyOutput`; long `getLazyOutput`; plain numbers; texts as arguments |

## Older: what held them back, as of round 66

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

## Twelve ideas that would widen the checks

The owner allowed the first nine on 2026-12-30, from now on. Each is switched on when its check refuses planted faults; until its commit stands at the top of the results files, it is off. The last three, on `#if` branches without the word-by-word comparison, on a moved `return` in a helper with variables of its own and on a constant table that moves to file level, the owner allowed later on the same day. One more, a test driver that takes the old and the new form of a call, is done since 2026-12-30. The points are what the files miss, so the most that an idea could bring, unless a draft is named.

- **On since 2026-12-30 16:12.** **A split that declares an existing function in its new header.** Recipe S may move functions, but a new line that declares a function which stayed in the old file, or which many files define their own line for, is refused for lane win. `step.py` would check that the line says the same as the function itself, as it already does for lanes mac and lap2. Reach: `Frontend_PS2.cpp` 8.81 could be cut by topic into parts between 9.1 and 10, about 1 point; the same rule stood in the way of a few earlier splits.
- **On since 2026-12-30 16:12.** **Recipe A with a `const T &` as a value of the struct.** Today a function that gets a reference can't have it packed, because the struct would hold a copy. The copy differs from the reference in one case: the function, or something it calls, changes the object while the function still reads the reference. Then the old code sees the new value and the copy keeps the old one. So the check would have to show that nothing writes to the object before the last read, or refuse; and a type like `CMatrix`, whose copy is more than its numbers, stays refused. Reach: 32 files with such a function in the groups of lane win and the files it may borrow; in 18 of them (7.6 points) long argument lists are the only finding. Most of the references are colours, vectors and rectangles.
- **On since 2026-12-30 14:29.** **Recipe L where the last cases run on into `default: break`.** The table leaves these values out and the function does nothing for them, as before. Today the check refuses any case that runs on. Reach: 10 functions in 9 files; one file belongs to lane win (`CarCtrlSpawnClasses.cpp`), the others to lane lap2.
- **On since 2026-12-30 14:29.** **Recipe L in a function that returns nothing and has several loops.** The check refuses a row that ends with a bare `return;` there, because it can't tell which loop is meant to end. Drafted: `CarDoorAnim.cpp` 8.64 to 9.53, 0.89 points. No other file is known.
- **On since 2026-12-30 14:29.** **Recipe L with functions of another class,** as in `(cam->*row.process)(...)`. Today a row may hold a plain function, or a function of the object that the `switch` itself belongs to; the check doesn't know the class of another object. Drafted by lane mac on `campaign/mac-try-313` (bd34186aa; compiled with clang, not played): `ControllerKeyDown.cpp` and `ControllerKeyJustDown.cpp` 8.77 to 10, `CamProcess.cpp` 8.31 to 9.53, 3.68 points together.
- **On since 2026-12-30 16:12.** **`const T &` and `T const &` as the same type, and a check that reads the class of an object.** Both only let the scripts read more code; neither changes what a step may do. Reach: part of the 11 files (8.8 points) under "The checks can't read the code"; not worked out file by file.
- **On since 2026-12-30 16:12.** **Recipe V with a field of another object as a value,** such as `node.pos.x`. Today a value of the struct has to be a plain variable, a number or a call whose type the check knows; for a field it would have to find out the type of the field first, which is close to reading the class of an object. Met by lane lap1 in `PedCar.cpp`, 8.81 to 10 with it, 1.19 points. No other file has been looked for.
- **On since 2026-12-30 16:12.** **Recipes V and R with a struct that has an `#if` inside.** The check takes the struct apart again to compare, and it reads one list of fields. With an `#if` it would have to do so once for each setting. Met by lane lap1 in `Frontend.cpp`, 5.8 to about 7 with it, about 1.2 points. No other file has been looked for.
- **On since 2026-12-30 16:12.** **A small function in a split-off file that was rewritten from its first to its last line.** `splits.py` finds the place of a function in the original by the lines that are still the same. Where none is left, it says "no line of … is as it was in the original" and the step is refused. The check would have to go by the name of the function instead, or by the commits in between. Met in `CarDoorAnim.cpp` (8.64 now), the same file as above; with it, that draft for 0.89 points still needs the idea about bare `return;` too. No other file is known.
- **On since 2026-12-30 17:38.** **Recipes V and R in a function whose `#if` branches the played build leaves out, without the word-by-word comparison there.** Today two checks look at such a branch: the recipe's own check, which compares the logic for every way to choose the `#if` lines, and a second one that wants the same words. The second one refuses a step that is right. The idea is to rely on the first alone. Tried on 2026-12-30 with 2,814 planted faults in 15 steps: it let 12 through. Five were a real gap in `logic.py`, which is closed ("A write that outlives the function" in the playbook). Seven change nothing in the program: five move only a comment, two move a declaration over an `#ifdef`, which then doesn't compile in one setting. Faults under `#if 0`, which no build compiles, get through as well. So the first check looks good enough now, but nothing would stand behind it. Reach: `PedDamage.cpp` 6.59. No other file has been looked for.
- **On since 2026-12-30 17:38.** **A moved `return` in a helper that declares variables of its own.** The relaxed rule for moved returns, in use for lanes mac and lap2, takes no such helper today. The check would have to show that none of these variables is still needed after the call. Met by lane mac: `PhysicalImpact.cpp` 8.06 to 8.45. No other file has been looked for.
- **On since 2026-12-30 17:38.** **A constant table that moves out of its function to file level.** The rows stay word for word; only the place of the table and of its struct changes, because its length is all that keeps the function too long. Today's recipes really refuse it: L, W, T, V and R find nothing that they know, and `logic.py` can't follow a loop over a table that stands elsewhere (asked on 2026-12-30). The check would have to show that every value of a row is a constant or the address of a global, so that it is the same whenever it is worked out, that the table is `static const` before and after, and that its name means nothing else in the file. Met by lane mac: `ParticleInitialise.cpp` 9.51 to 10 (`campaign/mac-try-314`; clang makes the same machine code and data). No other file has been looked for.

**Waiting for the owner, off until then:**

Five recipe drafts of lane mac, judged on 2026-12-31 by lane win. All are off. None overlaps the drafts B (*Both Halves*) and I (*Start Value First*), which were not adopted. For each of them a trial check was
written, to see whether a tool can tell right from wrong; it compares texts, and it would have to be written out as a tool with tests before the recipe is on.

| draft | gain | compiles on Windows | risk | trial check |
|---|---|---|---|---|
| **Z, Look the Row Up** (`campaign/mac-try-319`): Recipe L for a `switch` with more code behind it | 2.28, 2 files | yes | low: only constants move | reads `AudioLogicFrontEnd.cpp`; 423 of 423 planted mistakes refused (48 more swapped two rows or two assignments, which changes nothing) |
| **AA, Ask for the Group First** (`campaign/mac-try-320`): `IsOneOf` for the largest group of case labels | 2.46, 7 files; 1.18 in the three where the `switch` goes | yes, all 7 files | low: the lines of the group stay word for word | reads all seven; 138 of 138 refused (10 more took away a `break;` that ends the `switch`) |
| **Y, Write the Goto Out** (`campaign/mac-try-318`): Recipe L for a `switch` whose cases share their end through a `goto` | 2.48, 1 file | yes, but the first step gives other machine code | low: only constants move | writes the 26 jumps out by itself and compares the old text with the finished table, in one step; 930 of 930 refused |
| **U, One Walk, Many Tests** (`campaign/mac-try-317`): copies of a loop become one template with a lambda | 2.36, 4 files | yes | middle: a value that was read anew in each round may be read once, and a new kind of code (templates with lambdas) comes in | reads `GaragesTest.cpp` (0.62), 25 of 25 refused; it can't read the other three as they are |
| **BB, Row Table for the Start of a Text** (`campaign/mac-try-321`): Recipe L for a chain of `strncmp` | 0.80, 1 file | yes, and the played build has it: `GTA_PS2_STUFF` is on in `config.h`, other than the draft says | low: texts and the names of the cheats move, word for word | reads the old chain and the new table by themselves and compares pairs, order and `#ifdef` lines; 195 of 195 refused |

- **BB:** recommended, as a part of Recipe L, although it serves one file only (`PadCheats.cpp`, 9.20 to 10). The check has to allow the `#define` of the comparison to go, and only when nothing else uses it; the loop is compared word for word with one form. A game that types each
  cheat would test it; `cheats` in the driver may do that already.
- **Z:** recommended. The check has to put the fields of the row in place of the constants of each case and compare what every label sets, start values in front of the `switch` included; the rest of the `switch` has to stay word for word. It must
  refuse a case that reads a variable, a row that leaves a value open, and a label that stands in both places. `PolRadioSuspect.cpp` needs its colours in a function of their own first (Recipes E and R), as a step of its own.
- **AA:** recommended for the three files where the `switch` goes (`ControllerTextKeyboard.cpp`, `events.cpp`, `CarCtrlChooseModel.cpp`). In the other four an `if` in front of a `switch` over the same value is better for the score than for the
  reader. The check must refuse a case that runs on into another one, a value that is a call, and a `break` inside the group.
- **Y:** recommended, but as a part of Recipe L and not as a step before it. Written out by hand, the first step does not give the same machine code with Visual C++, so nothing would prove it. The trial check needs no such step: it puts the shared
  lines in the place of each `goto`, and reads a value that was set to a constant just before as that constant. It must refuse a jump out of the `switch` or from inside a block, and shared lines that hold anything but plain statements up to a
  `break;`. `AudioLogicPed.cpp` (7.65) might follow later.
- **U:** recommended only as far as a check can put the template back into each caller and find the old words again. That is `GaragesTest.cpp` now; `ZoneCullEntityVisibility.cpp` (0.62) looks possible. The two streaming files need more than that.

- **Recipe A with a cast in the braces, when it casts to exactly the parameter's old type.** Braces don't take a value of another number type without a cast, while a plain argument is converted silently. The step would write that conversion out, as `(uint32)red`, and the value stays the same. The check would have to show that the cast names the old type of that very parameter, and that the field of the struct has it too; every other cast stays refused. Met by lane lap2 on 2026-12-30 in two functions: `CPager::AddMessageWithNumber` (int32 to uint16; the only finding in `Pager.cpp`, so 9.68 to 10) and `CMBlur::MotionBlurRender` (int to uint32; one of three functions with too many arguments in `MBlur.cpp`, 9.68, so it takes the other two as well to reach 10). Two more cases: the calls of `CShadows::StoreShadowToBeRendered` and of `CShadows::StoreStaticShadow`, which stay as they are until this is decided. No other function has been looked for.

**Ideas of the lanes that a rule or a check stops** (collected 2026-12-31 from `mac-blockers.md` and from what lane lap1 said; lane lap2 has none):

| Idea | Gain | What stops it | Who decides |
|---|---|---|---|
| `glfw.cpp`: the video mode, and the command line, each as a file of its own | 4.30 to 5.15, and 4.61 | four names are also in `win.cpp`, so they can't lose their `static`; no build compiles both files | a check: it may know which files are never built together. No wider rule |
| `glfw.cpp`: the keyboard as a file of its own | about 0.5 | `initkeymap` is there twice, once in each half of an `#if` | a check: the same declaration under both halves. No wider rule |
| `CollisionModels.cpp`: helpers for the vector unit | part of 5.97 to 7.63 | the brackets of `#ifdef FIX_BUGS` hide that each loop sets its `j` first | a check. No wider rule |
| `CollisionModels.cpp`: two more helpers | part of the same | they need a struct with a reference field | the owner; not recommended, as such a struct can change its caller's values unseen |
| `CamHeight.cpp`, `WeaponFire.cpp` | 7.57 to 9.53 at most, 9.39 to 10 | `colPoint` and `fired` may be read before they are set, so each step needs identical code | a person has to read the functions; the rule stays |
| `winMessages.cpp`, `WM_SIZE` with Recipe X | 9.09 to 9.38 | its case uses `static BOOL noMemory = FALSE;` of `MainWndProc`, and nothing else does | the owner; recommended, if narrow: a static variable of a plain type with a constant start value may move with the cases when no line outside them names it. It is set before the program starts, so it keeps its value wherever it stands |
| `PedProcess.cpp`, `DriveInCar` | not measured | the block would give back three pointers and whether to go on, four values | no wider rule, probably: Recipe R with the three pointers in a struct and `--trial return` for the two `return false`. To be tried by lane lap1; the struct has to be read only where every path has set it |
| `ControllerConfig.cpp`, `UpdateJoyButtonState`; `PadMouseUpdate.cpp`, `UpdateMouse`: a helper for the `#else` half of an `#if` | 9.84 to 10, 9.45 to 9.84 | the helper has to stand under the condition of its caller, word for word, and an `#else` has none | a check. No wider rule, as a helper under its caller's own condition is allowed already: `#if !(A)` for the `#else` of `#if A`. Not for `#elif`, where several conditions hold together |
| `FrontendOptionTexts.cpp`: one template for two loops over tables with different kinds of rows | 9.38 to 10 | a template is a new kind of code, as in draft U | the owner, together with U; not recommended for a single file |
| `FrontendStats.cpp`: `return 0;` inside the macros `STAT_LINE` | part of 8.59 | the macro leaves the function where nobody sees it | the owner; not recommended: writing the macros out first would be a rule of its own |
| `ExplosionAdd.cpp` | 9.22 to 9.52 | several random numbers in one expression | lane win can compare it on Windows. No wider rule |
| `FrontendTriggers.h`: the header becomes a `.cpp` file of its own, with a header of prototypes | 9.24 to 10 for the file itself; it also opens six splits that take `Frontend_PS2.cpp` from 9.09 to 10 in a draft | it is over 1000 lines of functions, and Recipe S only cuts pieces off a `.cpp` file | the owner. A check would have to prove three things: `Frontend_PS2.cpp` is the only file that includes it, all names keep their linkage, and everything that is built before `main` is built in the same order. The code is only compiled with `PS2_MENU`, so no game plays it |

## Older: the files, as of round 66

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
