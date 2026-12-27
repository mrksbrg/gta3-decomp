# What stops the six lowest files of lane mac

Written 2026-12-27, largest gain first. "Never run" counts code lines that no known run executes (`covregions-newer.json.gz`).
The gains are scores of drafts that compile on the Mac; where nothing was drafted, it says so.

| File | Now | What stops it | What would open it | Gain |
|---|---|---|---|---|
| `Garages.cpp` | 2.97 | `CGarage::Update` draws random numbers, so on a Mac `step.py` refuses every step in it (tried 2026-12-27, series mac-169). 66 of its 486 lines are never run | A Windows computer makes the series: cases mission, collect cars, collect specific cars, hide-out, respray and bomb shop, whole, then a split to `GaragesPlayer.cpp`. For the other garage types a test game that uses script-opened garages and the garage that waits for one car | 2.97 to 5.54, new file 3.73. With all nine garage types about 6.7 |
| `Script6.cpp` | 4.26 | Further helpers lower the file (it has too many branches as a whole), so whole cases have to move to a new file. Pull request 39 changes this file. Splitting it between its two functions is stopped by a PS2 `#if` that spans both | Pull request 39 in master; then a series of whole cases and a split. Never run: 22 of 473 lines in commands 1000 to 1099, 73 of 415 in 1100 to 1199 (chase car, end-of-game tune, collision loading with a screen, random police officer in an area, change of a remote model) | about 4.26 to 5.43 |
| `Script5Locate.cpp` | 4.45 | `Z` and `dZ` are not set in the 2D commands but would be passed on, so only identical code counts. 59 of 479 lines are never run | `identical.py` on Windows for the draft that shares the area test (campaign/mac-try-293) | drafted at 4.09 to 4.83, before later steps brought the file to 4.45 |
| `CameraControl.cpp` | 4.42 | `CCamera::CamControl` is one function of about 500 lines, and further helpers lower the file. A split is not allowed: the helpers are static and `CamControl` uses all of them. 112 of 507 lines are never run | A rule for splitting static helpers of one caller. Runs with: a garage with a second door, stairs, the fixed syphon and special modes, the cinema camera, standard controls, a tunnel in a large vehicle | not drafted |
| `CarUpdate.cpp` | 4.90 | The same: every further helper lowers the file, and the static helpers of `ProcessControl` stop the split. 130 of 466 lines are never run | The same rule. Runs with: hydraulics of the Yardie car, an ignition bomb, burst tyres, the ice-cream van's tune, the RC car, the flying cheat, the eastern edge of the map | not drafted |
| `Script5Collective.cpp` | 4.47 | The whole file stands in `#ifdef GTA_SCRIPT_COLLECTIVE`, which `GTA_PC_11` leaves off, so no run can reach it. Since 2026-12-27 03:06 it is compared with the switch on, but only on Windows; on a Mac `step.py` refuses the steps | `identical.py` on Windows. Lane mac took seven steps back on 2026-12-27 and puts them on a draft branch: 6f936e3ed, c50ab62ea, 72d7eae84, a8b190bd1, de2646332, befc4b861, 90d63d823 (the last one was never compared) | 4.47 to 5.13 |

## Tools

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
