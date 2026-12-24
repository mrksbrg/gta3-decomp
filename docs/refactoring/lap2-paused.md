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

## Other reasons

| File | What stops it |
| --- | --- |
| `src/collision/Collision.cpp`, `CollisionLine.cpp`, `CollisionVertical.cpp` | the code stands in the `#else` of `VU_COLLISION`, which the checks do not see into |
| `src/renderer/HudAfterFade.cpp`, `src/audio/MusicManager.cpp`, `src/audio/AudioActive.cpp`, `src/text/MessageText.cpp`, `src/peds/PedLineUp.cpp`, `src/weapons/BulletInfo.cpp` | long functions with `#ifdef` blocks inside; code is not moved into or out of those |
| `src/weapons/Explosion.cpp` | the members are private, and helpers that take their values one by one count as a new problem |
| `src/renderer/Fluff.cpp` | several loops that look alike; the file has to be split first |
| `src/peds/PedObjective.cpp` | the large functions wait until a series of steps can be larger |
| `src/entities/PhysicalImpact.cpp` and other callers with many arguments | long argument lists wait for the mutation results |
| `src/vehicles/VehicleDamage.cpp` | the doors compile differently when their four blocks become one |
