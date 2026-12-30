# What stops the lowest files of lane mac

**31 December: lane mac has nothing left that is accepted and makes the code better.** Since 22:30 it went once more through its files below 10 and the borrowed ones, for splits by theme and for blocks
that end with a return. The points below still wait, and so do the gaps under "Tools", first of all the one for `glfw.cpp` (3.53 to 6.66). Two notes:

- `CamHeight.cpp` (7.57 to 7.90 and 9.53, peds and vehicles in the way as a file of their own) needs identical code, since `colPoint` may be unset in `CCam::ProcessSpecialHeightRoutines`.
- Splits of `PadCar.cpp`, `PadOnFoot.cpp`, `PadCamera.cpp`, `CamLook.cpp`, `StreamingDelete.cpp`, `ZoneCullPoints.cpp` and `Script5CollectiveObjective.cpp` would show about 10 for both halves. They only put
  look-alike functions into two files, where the duplicates are no longer counted, so they are not made.

**Four more drafts of recipes, for the owner to decide** (31 December). None is merged, each has its text beside it in `docs/refactoring/recipe-draft-*.md`:

| Branch | Draft | Files | Gain |
|---|---|---|---|
| `campaign/mac-try-317` | U, near copies that differ in a call share one loop | `GaragesTest.cpp`, `ZoneCullEntityVisibility.cpp` 9.38 to 10; `StreamingDeleteByView.cpp` 8.54 to 9.38; `StreamingDelete.cpp` 8.81 to 9.09 | 2.36 |
| `campaign/mac-try-318` | Y, each `goto` of a `switch` written out, then Recipe L | `AudioLogicScriptObject.cpp` 7.36 to 9.84 | 2.48 |
| `campaign/mac-try-319` | Z, Recipe L with code behind the `switch` | `AudioLogicFrontEnd.cpp` 8.55 to 9.51; `PolRadioSuspect.cpp` 8.36 to 9.68 | 2.28 |
| `campaign/mac-try-320` | AA, a group of `case` labels becomes one question in front of the `switch` | `ControllerTextKeyboard`, `CarCtrlChooseModel`, `Script5AreaChecks`, `ScriptCoordinates`, `ExplosionUpdate` to 10; `CameraTrainNodes` to 9.84; `events` 8.97 to 9.38 | 2.46 |

Tried without a gain: `AudioLogicPed.cpp` with Y and Z and one function per sound (7.65 to at most 7.05, the parts look alike), and both halves of `CollisionModels.cpp` in files of their own
(5.97 to 6.33 and about 8.6, so the missing points only move).

**For lane win:** `campaign/win-82` and `campaign/win-01` have lost old lines in `splits.csv` (25), `identical-log/lap2.csv` (4,035) and `series-log/lap2.csv` (853), it seems by a copy of files in bb08ec535.
`campaign/mac-05` still has them all.

**30 December, 22:30: lane mac has no step left that the tools accept.** Its files below 10 were gone through once more, the borrowed ones too. What waits, besides the entries below:

1. **Recipe X with a new member function** (one new line in the header, as in Recipe C): `CExplosion::DoEffectsOfType` (`ExplosionUpdate.cpp`, 9.68 to 10, the draft is ready). `splitswitch.py` finds the cases
   the same word for word, but the new `static` function can't reach the private members. The same holds for `GiveToPlayer` of the pickups.
2. **Recipe X and `switch(car->GetModelIndex())`**: `ShowSirenOrSign` (`CarPreRender.cpp`, 9.04 to 9.28, the draft is ready). The value is a call that only reads one field, so to look twice gives the same.
3. **`car` in `CRunningScript::CreateRandomCarForCarPark`** (`Script4CarPark.cpp`, 9.53 to 9.84, the draft is ready): it is unset only for a motorbike, and the game has none. The step moves the loop
   that looks for a model and does not touch `car`. It needs an entry in `checked-variables.csv`.
4. **For lane win, one expression with two random numbers:** `CarRender.cpp`, the water at a wheel in `CAutomobile::AddWheelDirtAndWater` as a function of its own (Recipe E, 9.68 to 10). With `PC_PARTICLE`,
   as in the played game, only one of the two is left. Lane mac starts nothing new in that function.

`campaign/mac-try-316` has a draft of a new recipe for `PadCar.cpp` and `PadOnFoot.cpp` (9.38 to 10 each), for the owner to decide.

**30 December, 22:25: three wishes for the tools, and two more calls in two forms.**

1. **Recipe A and a function of the same last name in a table row.** `argmap.py` refuses a step when any file has a `static` function with the same last name as the
   member function and names it in a row: `SetZoneCarInfo` and `SetZonePedInfo` in `Script2.cpp`, `AddExplosion` in `Script3.cpp`, `SetMotionBlur` in `Script4.cpp`. The row means the
   static function, not the member. This holds back `Zones.cpp` (9.68 to 10), `ExplosionAdd.cpp` (9.22 to 9.52) and `CameraFade.cpp` (9.68 to 10); the drafts of the first two are ready.
2. **Recipe L and a case in braces.** `rowtable.py` compares the braces around a whole case, too. For the function keys in `GetTextOfSpecialKey` (`ControllerTextKeyboard.cpp`, 9.55 to 9.84)
   it takes only `if (functionKey.key == key) {{ ... }}`. The outer braces of a case declare nothing here and could be left out of the comparison.
3. **Two more calls for `BOTH_FORMS`**, after the four of 22:00: `CPhoneInfo::SetPhoneMessage_JustOnce` and `_Repeatedly` as `(phoneId, { msg1, ..., msg6 })`
   (`PhoneMessages.cpp`, 9.68 to 10), called in `HarnessCalls.cpp` and `HarnessPlace.cpp`; and `CDarkel::StartFrenzy` (`DarkelStart.cpp`, 9.68 to 10), called in `HarnessHud.cpp` and `HarnessRampages.cpp`.

**30 December, 22:00: a wish for `HarnessForms.h`, four calls in two forms (1.26 points together, three files to 10).**

The driver calls these four functions of lane mac's files in their old form only, so Recipe A can't pack their arguments. With `BOTH_FORMS` for them, as for `AddExplosion`, lane mac makes the steps in just this form:

- `CRemote::GivePlayerRemoteControlledCar({ x, y, z }, rot, model)`: `Remote.cpp` 9.68 to 10. Called in `HarnessPeople.cpp`.
- `CPad::StartShake_Distance(nDur, nFreq, { fX, fY, fZ })`: `Pad.cpp` 9.68 to 10. Called in `HarnessRampages.cpp`.
- `CTheCarGenerators::CreateCarGenerator({ x, y, z, angle }, { mi, color1, color2, force, alarm, lock, min_delay, max_delay })`: `CarGen.cpp` 9.68 to 10, together with `CCarGenerator::Setup`. Called in `HarnessPlace.cpp`.
- `CCranes::ActivateCrane({ fInfX, fSupX, fInfY, fSupY }, { fDropOffX, fDropOffY, fDropOffZ, fHeading }, { bIsCrusher, bIsMilitary }, { fPosX, fPosY })`: `Cranes.cpp` 9.38 to 9.68. Called in `HarnessYard.cpp`.

The scores are measured on a copy in which only the heads of the functions are changed.

**30 December, 21:35: one more file with random numbers for lane win, and two wishes.**

- **`CarPreRender.cpp`** (now 9.04): the antenna of the toy car in `CAutomobile::PreRender` as a function of its own (Recipe E, 9.28 on paper) has several random numbers in one
  expression, so only Windows can compare it. Lane mac starts nothing new in that function. Its other steps of today, `RollOnWheel`, `SkidWithWheel` and `BurnRubber`, are in the next push.
- **Recipe A and an `#if` between the arguments** (`PathSearch.cpp`, 9.68 to 10 on paper): two calls of `DoPathSearch` in `CarCtrlPath.cpp` choose one argument with
  `#ifdef FIX_PATHFIND_BUG` and `#else`. `argmap.py` counts both, so a struct for the other arguments is refused.
- **`fired` in `CWeapon::Fire`** (`WeaponFire.cpp`, 9.39 to 10 on paper) is on the list of variables that may be unset. If a person finds that it is always set, two more functions are possible there.

**30 December, 20:45: lane mac has work again**, in the borrowed files of `src/vehicles`, `src/weapons`, `src/objects` and `CarCtrl*`. The entry of 18:00 below is out of date;
its points 1 and 2 are solved, thank you. Two new things:

1. **Recipe X and a type inside a class** (`CarCtrlSteerMission.cpp`, 9.44 to 10 on paper): `splitswitch.py` refuses "controls arrives under another name or type". The old
   function is a member and says `const CarControls &`; the new static function has to say `const CCarCtrl::CarControls &`. It is the same type.
2. **Several random numbers in one expression**, which only Windows can compare: the pieces of an object in `ObjectDamage.cpp` (8.91 to 10 on paper) and the splash of
   a wheel in `CarBuoyancy.cpp` (8.25 to 10 on paper). `step.py` refuses the first step of each here. Drafts can go on a `campaign/mac-try` branch.

**30 December, 18:00: lane mac has no safe step left in its files, apart from what waits below.** All 90 files below 10 were reviewed again with the tools of 9cdb16837.
Three things would open more, largest gain first:

1. **`result` in `LocateCarCommand` and `LocateCharCommand`**, see the next entry: 9.45 and 9.29 to 10.
2. **Recipe L, three kinds of cases** that `rowtable.py` refuses with "a case runs on into the next one", although none does. They stay in the smaller switch
   behind the loop, so only their words have to stay the same:
   - a call, a `return` and a `break` nobody reaches, in braces: the function keys in `GetTextOfSpecialKey` (`ControllerTextKeyboard.cpp`, 9.05 to 9.25);
   - `if (...) return false;` in front of a value and a `break`: `USERTRACK` in `FindStationName` (`RadioDisplay.cpp`, 9.58 to 9.84);
   - a block with an `extern` line and an `if` that returns, under an `#ifdef`: `RADIO_OFF` in the same function.
3. **`CreateWaypointTexture` in `RadarSprites.cpp`** (9.38 to 10): undone again, because of its line under `#ifdef RW_GL3`. It stays out unless Windows can compare that setting.

**30 December, 17:40: `result` in two script functions.** The heights are checked now, thank you: ten files of `Script5` have come to 10 with that
(seven `Script5Locate*` files, `Script5AreaChar`, `Script5AreaPlayer` and `Script5AngledArea`). Two still need identical code, because `result` "may be
read before it is set": `LocateCarCommand` (`Script5LocateCarOnly.cpp`)
and `LocateCharCommand` (`Script5LocateChar.cpp`). It is always set there. `decided` starts as false; the one
place that makes it true sets `result` in the same block, and everywhere else `if (!decided)` begins with `result = false`. Entries for `result` in
`checked-variables.csv` would open `Script5LocateCarOnly` 9.45 to 10 and `Script5LocateChar` 9.29 to 10, all as drafted here today.

**30 December, 16:20: nine rows of `backlog.csv` stop `backlog.with_splits()`.** The rows of `sampman_milesChannels.cpp` and the eight other
files split from `sampman_miles.cpp` (new since 7a46baf14) have the file name as their task, not a number such as `G190a`. `with_splits()` then finds no
parent and stops with `StopIteration`. It only shows on a branch that has the nine files, so not on campaign/win-01 itself. They need `G190a` to `G190i`
and a number in the column `loc` too, which is empty: with the numbers alone it stops one step later (`ValueError`).

**30 December, 16:15: finished steps in files that went back to lane lap2.** Lane mac made these after dd2f3553f and before the files went back.
Please leave the three files alone until they have been played; lane mac starts no new step in them:

- `src/core/FileLoaderModels.cpp` (7f5b1b4fc, 9.84 to 10)
- `src/core/FileLoaderObjectModels.cpp` (3999e2655, 9.84 to 10)
- `src/renderer/FluffScrollBar.cpp` (c81ed3c33, 9.53 to 9.68)

**30 December, 15:00: the script files, and what opens the rest of them.** Lane mac works through the script files and the files lent since 14:13.
Four things would open more, largest gain first:

1. **`Z`, `dZ`, `infZ` and `supZ` in the `Locate...Command` and `...AreaCheckCommand` functions** (`Script5Locate*`, `Script5Area*`,
   `Script5CollectiveLocate`, `Script5AngledArea`). They are listed as unset, so only identical code counts, for every step in these
   functions, also for one that does not touch the heights. In the four functions read for this (`PlayerInAreaCheckCommand`,
   `LocateCharCommand`, `LocateCarCommand`, `LocateCharCarCommand`) the heights are set under `b3D` and read only under `b3D`.
   Entries in `checked-variables.csv` would open: `Script5LocateCar` 9.68 to 10, `Script5LocateCarOnly` 9.45 to 9.63, `Script5Locate` 9.35 to 9.63,
   `Script5LocateChar` 9.29 to 9.63, `Script5Area`, `Script5AreaChar` and `Script5AreaPlayer` to 9.53, `Script5CollectiveLocate` 8.51 to 9.16. These drafts
   leave the lines with the heights as they are. The other functions of the list have to be read first.
2. **Recipe L with pointers to members, for `SetNamedKey`** (`events.cpp`, 7.97): 56 cases that set one field each.
3. **An empty statement in `rowtable.py`.** `GetRadarTraceColour` (`RadarSprites.cpp`) has a `;` behind its switch, and only that differs from
   the table: "`; ; return c ;` became `; return c ;`".
4. **Recipe X with a value that a call gives.** Today the switch moves first to a function that gets the value (Recipe E), which works, but takes two steps.

Written 2026-12-27, last changed at 06:10, largest gain first. "Never run" counts code lines that no known run executes (`covregions-newer.json.gz`).
The gains are scores of drafts that compile on the Mac; where nothing was drafted, it says so.

| File | Now | What stops it | What would open it | Gain |
|---|---|---|---|---|
| `Garages.cpp` | 2.97 | `CGarage::Update` draws random numbers, so on a Mac `step.py` refuses every step in it (tried 2026-12-27, series mac-169). Lane lap2 has the file since 2026-12-27 04:51 | Lane lap2 makes the series on Windows | drafted: 2.97 to 5.54, new file 3.73. With all nine garage types about 6.7 |
| `Script6.cpp` | 4.26 | Further helpers lower the file, so whole cases have to move to a new file. A PS2 `#if` begins in `ProcessCommands1000To1099` and ends in `ProcessCommands1100To1199`, so `step.py` takes no case of either function as a whole one: "an #if without its #endif", "an #endif without its #if" (tried 2026-12-27, series mac-191 and mac-194). The same `#if` stops a split between the two functions | The check of whole cases looks only at the `#if` lines inside the case and the ones around it, not at the whole function. Never run: 22 of 473 lines in commands 1000 to 1099, 73 of 415 in 1100 to 1199 | estimated: 4.26 to 5.43, new file 7.41 |
| `Script5Locate.cpp` | 4.45 | `Z` and `dZ` are not set in the 2D commands but would be passed on, so only identical code counts. 59 of 479 lines are never run | `identical.py` on Windows for the draft that shares the area test (campaign/mac-try-293) | drafted at 4.09 to 4.83, before later steps brought the file to 4.45 |
| `CameraControl.cpp` | 5.30 | Split on 2026-12-27 by the new rule (9e5718a10, 4.42 to 5.30, new file 9.53). `CCamera::CamControl` stays one function of about 500 lines, and further helpers lower the file. 112 of its 507 lines are never run | Nothing until the split has passed. Runs with: a garage with a second door, stairs, the fixed syphon and special modes, the cinema camera, standard controls, a tunnel in a large vehicle | - |
| `CarUpdate.cpp` | 4.96 | One case moved to `CarUpdateCheat.cpp` (a975b36af). The split of the helpers of `ProcessControl` by the new rule waits until that split has passed. 130 of 466 lines are never run | The replay of a975b36af. Runs with: hydraulics of the Yardie car, an ignition bomb, burst tyres, the ice-cream van's tune, the RC car, the flying cheat, the eastern edge of the map | about 5.4 |
| `Script5Collective.cpp` | 4.47 | The whole file stands in `#ifdef GTA_SCRIPT_COLLECTIVE`, which `GTA_PC_11` leaves off, so no run can reach it. Windows found 4867b6089, 809c28c35, fa1c81c06, 224c6c7e8, 30968c086 and f1a3d49df of campaign/mac-try-294 identical, but on a Mac `step.py` still refuses them: "no kind of evidence" | The six commits made on Windows, or a way to tell `step.py` on a Mac what Windows compared | 4.47 to 4.99 |

## Tools

- **Splits of `glfw.cpp` (30 December).** Five themes would lift the file from 3.53 to 6.66: gamepads (new file 8.92), the states of the
  game (8.28), the keyboard (7.81), the video modes (7.22), start-up (9.38). `moved_whole()` in `everybranch.py` refuses every one of them:
  "TRUE is not declared as it is in the original". The names of `static RwBool ForegroundApp = TRUE;` contain the `TRUE` of its value, so a
  new file that says `TRUE`, `FALSE` or `false` seems to miss a declaration. Only the names in front of the `=` should count. Two more points:
  `_dwOperatingSystemVersion` is defined between the `#include` lines, so no header can follow "before all code"; and
  `_psInitializeVibration` stands once under `#ifdef __SWITCH__` and once under its `#else`, which a header may not declare twice.
- **Brackets in both halves of an `#if`.** `taken.py` and `copies.py` find the end of a function by counting the brackets of both halves.
  In `CCollision::ProcessColModels` the two `FIX_BUGS` versions of one call close one bracket too many, so all that follows looks as if
  it stood outside ("`i` can be read afterwards").
- **`argmap.py`** refuses a function whose definition leaves a parameter unnamed (`CColTriangle::Set`) or stands inside its struct
  (`CColPoint::Set`). Each step would take its file from 9.68 to 10.
- **A value that the `if` around the call sets.** In `if(GetVUresult(pnt, normal, dist)) if(dist < ...)` the helper gets `dist` after the call
  has set it, but `taken.py` says "before dist can change it". `CollisionVertical.cpp` would rise from 6.52 to 8.24.
- **Recipe V with a moved `return`.** `trial.py` says "the rule about blocks with a return is not for Recipe V". With it `PhysicalImpact.cpp`
  would rise from 8.20 to about 8.45: each of the four kinds of hit needs six values and ends with `return true`.

- **A field with an enum type on a Mac (30 December).** `is_enum()` in `replayed.py` asks `git grep -E` for `\s` and `\b`, which git on macOS
  doesn't know, so no enum is ever found and a new struct with such a field is refused ("no plain declaration: struct"). Seen with
  `ChooseNextSetting` in `ControllerSettingOrder.cpp`, Recipe A, 9.68 to 10. `[[:space:]]` and `([^A-Za-z0-9_]|$)` find the enum here.
- **`identical.py` on a Mac.** `Compiler` reads the compiler and its flags from the Visual Studio build log
  (`re3.tlog/CL.command.1.tlog`), preprocesses with `cl.exe` and compares COFF object files. For `glfw.cpp`, `crossplatform.cpp`,
  `custompipes_gl.cpp` and `CdStream_posix.cpp` it would need: the commands of the Mac build instead, `clang -E` for the text, a
  comparison of Mach-O object files that leaves out addresses and debug data, and a check that a planted change is noticed. Until
  then lane mac proves nothing there and leaves those files alone.
- **Copied helpers and Recipe A.** `IsOutsideArea` has copies in `CarCtrlPeds.cpp`, `CarCtrlTraffic.cpp` and `CarCtrlWeave.cpp`.
  `reach.py` wants all of them changed in one step. The draft for that is not through `step.py` yet; `argmap.py` may refuse "two functions of one name".

## Argument lists that stay long (27 December)

| File | Function | Why |
| --- | --- | --- |
| `ShadowsEntity.cpp` | `StoreCarLightShadow` | It writes to its color arguments, and Recipe A only lets a struct be read. |
| `ShadowsStatic.cpp` | `StoreStaticShadow` | The same; it is also called in `Coronas.cpp`, which lane lap2 is changing. The helpers of the file alone gain nothing. |
| `PointLights.cpp` | `AddLight` | Some callers draw random numbers, whose order only the Windows computer checks. |
| `SpecialFX.cpp` | `CreateFoamAroundObject` | It draws random numbers. |
| `screendroplets.cpp` | `NewDrop` | Its callers draw random numbers, and some leave out arguments with a default value. |
| `Clouds.cpp` | `RenderMoon`, `RenderRainbowStripe` | Two arguments are `float &`, which a struct may not hold. |
| `Sprite2d.cpp`, `EventList.cpp`, `ParticleAdd.cpp` | several | Functions of the same name with other arguments. |

## Files in work or with drafts (28 December, 08:50)

None of the 159 files that went to lane lap2 at 08:44 has a waiting draft or an open series here. The waiting drafts are for files
split from `Ped.cpp` (PedCar, PedInCar, PedInterests, PedPhysics, PedProcess, PedRadio, PedWaitState) and from `Frontend.cpp`
(FrontendButtons, FrontendList, FrontendPlayerSetup), and for `Frontend.cpp` itself. There is no waiting draft for the cars or for collision.

## Left to lane win, and answers to the note of 30 December

- **Two random numbers in one statement,** in the files that this lane has: `IsLuckyToStayUp` in `PedFightHitRunning.cpp`, and the two
  arguments for `UpdateCrusherShake` in `GaragesCrusher.cpp` (`ShakeCrusher`). No step is made there. A search for two random calls
  between two semicolons found no others in these files.
- **Extras off:** with `campaign/win-70` and master 50018d48f merged, clang compiled the 926 changed files that a Mac builds in every
  set of `switches.py`, against the original. Nothing fails that did not fail before; `mainEvents.cpp` is fine now.
- **`rowtable.py` and braces:** a case written as `case X: { return ...; break; }` is refused with "a case runs on into the next one".
  A table for the ten number keys of `GetTextOfSpecialKey` (`ControllerTextKeyboard.cpp`, 9.05 to 9.25) waits only for that.
- **A table with functions of another class:** `CPad::GetPad(...)->...` in the rows would take `ControllerKeyDown.cpp` and
  `ControllerKeyJustDown.cpp` from 8.77 to 10 and `CamProcess.cpp` from 8.31 to about 9.1. The rule allows only the class of the function.
