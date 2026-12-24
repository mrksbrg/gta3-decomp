# What holds files of lane lap2 back

One line per file. Written by hand on 2026-12-24 from the refused steps of the nights before; a
file can move on as soon as its reason is gone. "Not executed" means that no replay runs the
lines, so a helper is only accepted when the compiled code stays identical.

## Scenarios that would help

| File | What stops it | Scenario that would help |
| --- | --- | --- |
| `src/vehicles/Boat.cpp` | `CBoat::ProcessControl` compiles differently with nearly every helper, and is not executed | the player drives a boat, also into waves and onto land |
| `src/weapons/WeaponCar.cpp` | `FireInstantHitFromCar` is not executed | the player shoots out of a car, to both sides |
| `src/weapons/WeaponSpread.cpp` | the shotgun's hits are not executed | shotgun shots at a ped, a cop, a car, a wall and an object |
| `src/weapons/WeaponImpact.cpp` | shots at dead peds, and peds knocked over, are not executed | shots at a body on the ground |
| `src/control/PathPedRoute.cpp` | `CalcPedRoute` is not executed | a ped that walks a route around an obstacle |
| `src/audio/PolRadio.cpp` | not executed | a wanted level, so that the police radio speaks |
| `src/audio/RadioStation.cpp` | switching the radio off is not executed | the player turns the radio through all stations and off |
| `src/vehicles/CarInput.cpp` | `HydraulicControl` is not executed | a car with hydraulics |
| `src/vehicles/Plane.cpp` | mostly not executed | a run near the airport, with planes that land and start |
| `src/vehicles/Heli.cpp` | mostly not executed | a high wanted level, until the helicopter comes |
| `src/peds/PopulationAdd.cpp` | cops with their weapons and gang members are not executed | streets with gangs, and with a wanted level |
| `src/peds/PedLeader.cpp` | peds that follow a leader into a car or in formation are not executed | a ped that follows the player on foot and into a car |
| `src/control/PathLinks.cpp` | the lines that read the data are not known to be executed | none; the lines run while the game loads |
| `src/renderer/Glass.cpp` | `GeneratePanesForWindow` is mostly not executed | a window that breaks in big panes, by an explosion and by a car |
| `src/weapons/BulletInfo.cpp` | hits of bullets are not executed | sniper shots at a ped, a car, a building and an object |
| `src/weapons/ProjectileInfo.cpp` | `Update` is mostly not executed | a rocket and a petrol bomb that hit something |
| `src/peds/PedGetInCar.cpp` | moving over to the driver's seat is not executed | getting in on the right side, with a driver who stays |
| `src/weapons/WeaponInstantHit.cpp` | two of the four guns are not executed | shots with the AK-47 and the M16 |
| `src/peds/PedCollide.cpp` | the rarer branches are not executed | peds that bump into cars and walls |
| `src/vehicles/VehicleFlying.cpp` | not executed | the player flies the Dodo and a toy helicopter |
| `src/peds/PedFormation.cpp` | peds that are moved next to their leader are not executed | a gang that follows the player around a corner |
| `src/peds/PedOpenCarDoor.cpp`, `src/peds/PedCloseCarDoor.cpp`, `src/peds/PedAlignToCar.cpp` | locked cars and cars that drive off are not executed | a ped that tries a locked car, and one whose car leaves |

## Other reasons

| File | What stops it |
| --- | --- |
| `src/collision/Collision.cpp`, `CollisionLine.cpp`, `CollisionLineModel.cpp`, `CollisionVertical.cpp`, `CollisionModels.cpp`, `CollisionTestLine.cpp` | the code stands in the `#else` of `VU_COLLISION`; the guard counts what each branch holds, so nothing can leave it |
| `src/renderer/HudAfterFade.cpp`, `src/audio/MusicManager.cpp`, `src/audio/AudioActive.cpp`, `src/text/MessageText.cpp`, `src/peds/PedLineUp.cpp`, `src/weapons/BulletInfo.cpp` | long functions with `#ifdef` blocks inside; code is not moved into or out of those |
| `src/renderer/Fluff.cpp` | several loops that look alike; the file has to be split first |
| `src/peds/PedObjective.cpp` | the large functions wait until a series of steps can be larger |
| `src/entities/PhysicalImpact.cpp` and other callers with many arguments | long argument lists wait for the mutation results |
| `src/vehicles/VehicleDamage.cpp` | the doors compile differently when their four blocks become one |
| `src/animation/FrameUpdate.cpp`, `src/peds/PlayerAnim.cpp`, `src/audio/MusicInGame.cpp`, `src/audio/RadioDisplay.cpp`, `src/text/MessageInsert.cpp`, `src/peds/PlayerWeapon.cpp`, `src/peds/PedRestoreObjective.cpp` | the next steps would need a new `#if` around a helper, which the checks refuse |
| `src/peds/PedCloseCarDoor.cpp` | one more helper brings the file to seven functions, and then its average complexity counts against it; it needs many steps at once, or a split |
| `src/vehicles/CarPreRender.cpp`, `src/objects/ObjectDamage.cpp`, `src/peds/PedFightHit.cpp` | expressions with several random numbers; the checks refuse every step in such a function that compiles differently |
| `src/peds/PedFight.cpp` | `Fight` chooses the next move in one block of 200 lines; a helper for the parts that only scripted fights use compiles differently, and no run executes them |
| `src/peds/PedStartFight.cpp`, `src/peds/PedFightStrike.cpp`, `src/peds/PedFormation.cpp` | what is left are conditions that only a comparison could name, and pairs of helpers that would look alike |
| `src/vehicles/Boat.cpp`, `src/vehicles/Heli.cpp`, `src/vehicles/Plane.cpp`, `src/renderer/Fluff.cpp` | a split is blocked by random numbers or by names that only this file knows |
| `src/entities/PhysicalSectors.cpp`, `src/peds/PedRoute.cpp` | every helper tried compiles differently, and no run is known to execute the lines |
