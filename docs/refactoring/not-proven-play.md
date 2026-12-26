# What to play by hand

Written by `tools/refactoring/unproven.py` from `not-proven.csv`: 35 steps that neither a test nor the compiler shows to be right.
The riskiest come first. If the game crashes or does something odd, `python tools/refactoring/unproven.py --in FUNCTION` names the
steps in that function or file, and `git revert COMMIT` takes one back.

## 1. Missions

Play a few missions on each island from start to end, fail one, and start taxi, vigilante, ambulance and fire engine missions. Look at the texts and the timers.

- risk 37: `CRunningScript::ProcessCommands800To899`, `CExplosion::TestForExplosionInArea` in `Script4.cpp`, f9c21b3a48, compared only by eye
- risk 33: `CheckForProjectileInArea`, `CRunningScript::ProcessCommands700To799`, `CProjectileInfo::IsProjectileInRange` in `Script3Commands700.cpp`, 0f1a5e13cb, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400.cpp`, 1744d3250c, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400Cases.cpp`, 1744d3250c, compared only by eye
- risk 27: `CPathFind::SwitchPedRoadsOffInArea`, `CRunningScript::ProcessCommands500To599` in `Script3.cpp`, 64cc11d2e4, compared only by eye
- risk 25: `CPathFind::MarkRoadsBetweenLevelsInArea`, `MarkRoadsBetweenLevels` in `Script6.cpp`, 4bcb8ffe4c, compared only by eye
- risk 25: `CPathFind::PedMarkRoadsBetweenLevelsInArea`, `MarkPedRoadsBetweenLevels` in `Script6.cpp`, e44e57728a, compared only by eye

## 2. Weapons

Shoot every weapon at people, cars, walls, water and glass, from near and far, from a car, and with the sniper rifle. Throw grenades and Molotov cocktails, fire a rocket, and burn things with the flamethrower.

- risk 37: `CRunningScript::ProcessCommands800To899`, `CExplosion::TestForExplosionInArea` in `Explosion.cpp`, f9c21b3a48, compared only by eye
- risk 33: `CheckForProjectileInArea`, `CRunningScript::ProcessCommands700To799`, `CProjectileInfo::IsProjectileInRange` in `ProjectileInfo.cpp`, 0f1a5e13cb, compared only by eye
- risk 16: `CBulletInfo::Update`, `PlaySoundOfBulletHit` in `BulletInfo.cpp`, 879a3a1aa9
- risk 14: `CWeapon::FireInstantHitFromCar`, `PlaySoundOfHit` in `WeaponCar.cpp`, d59f220ec7
- risk 13: `CWeapon::FireMelee`, `KnockDownVictim` in `WeaponMelee.cpp`, e0f1729c38
- risk 2: `CWeapon::DoBulletImpact`, `HitVictim` in `WeaponImpact.cpp`, a54924375f

## 3. The player on foot

Walk, run until out of breath, jump, aim, shoot, change weapons, look around in first person, use the sniper rifle, the rocket launcher and the flamethrower, and target people with lock-on.

- risk 31: `CPlayerPed::EvaluateNeighbouringTarget`, `CPlayerPed::FindNextWeaponLockOnTarget` in `PlayerTarget.cpp`, 75479b96ec, compared only by eye
- risk 27: `CPlayerPed::EvaluateTarget`, `CPlayerPed::FindWeaponLockOnTarget` in `PlayerTarget.cpp`, d59318b5e1, compared only by eye
- risk 25: `CPlayerPed::ProcessPlayerWeapon`, `TurnOrPointWithCamera` in `PlayerWeapon.cpp`, ec4af1a80b, compared only by eye

## 4. Where people and cars go

Follow a car and somebody on foot for a few minutes on each island. Let a mission's car drive to its goal.

- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `PathSwitch.cpp`, 1744d3250c, compared only by eye
- risk 29: `CBridge::Init`, `SwitchLinkLights`, `CPathFind::SetLinksBridgeLights` in `PathSwitch.cpp`, ffa37d5e02, compared only by eye
- risk 27: `CPathFind::SwitchPedRoadsOffInArea`, `CRunningScript::ProcessCommands500To599` in `PathSwitch.cpp`, 64cc11d2e4, compared only by eye
- risk 25: `IsStrictlyInsideArea`, `CPathFind::MarkRoadsBetweenLevelsInArea`, `CPathFind::PedMarkRoadsBetweenLevelsInArea` in `PathSwitch.cpp`, 1d63eac7f4, compared only by eye
- risk 25: `CPathFind::MarkRoadsBetweenLevelsInArea`, `MarkRoadsBetweenLevels` in `PathSwitch.cpp`, 4bcb8ffe4c, compared only by eye
- risk 25: `CPathFind::PedMarkRoadsBetweenLevelsInArea`, `MarkPedRoadsBetweenLevels` in `PathSwitch.cpp`, e44e57728a, compared only by eye
- risk 1: `CPedPath::AddBlockade`, `BlockNodeUnderEntity` in `PathPedRoute.cpp`, 1b9525a2f8

## 5. Cranes

Bring a car to the crane in Portland harbour (emergency vehicles) and to the military crane, and watch the junk yard's crane crush a car.

- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneMove.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneUpdate.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `Cranes.cpp`, 56aaa938c9, compared only by eye
- risk 1: `CCrane::Update`, `MustUpdate` in `CraneUpdate.cpp`, 020812fb6f

## 6. Traffic and police cars

Watch traffic at lights and on bridges, block a street, drive against the traffic. Get two to six stars in a car, with road blocks, the FBI and tanks. Wait at the lift bridge to Shoreside Vale.

- risk 29: `CBridge::Init`, `SwitchLinkLights`, `CPathFind::SetLinksBridgeLights` in `Bridge.cpp`, ffa37d5e02, compared only by eye

## 7. People in the street

Walk through a crowd in each part of the city, push people, shoot in the air, drive on the pavement, look at people who chat, phone and look at a fire. Take a follower or an escort along in a mission.

- risk 19: `CPed::CollideWithPed`, `BumpWhileWalking` in `PedCollide.cpp`, c69e86ee4e, compared only by eye
- risk 17: `CPed::SetObjective`, `GoesThereAlready` in `PedSetObjective.cpp`, f54e871cec, compared only by eye
- risk 15: `CPed::CollideWithPed`, `GiveWayOrGoAround` in `PedCollide.cpp`, c0814d79ee, compared only by eye
- risk 1: `CPed::GetNextPointOnRoute`, `IsRouteComplete` in `PedRoute.cpp`, b82f573fca

## 8. Things that fall and break

Knock over lamp posts, bins, boxes, hydrants and fences, push cars, throw grenades against walls, and stand on something that moves.

- risk 17: `CPhysical::ApplyFriction`, `ApplyFrictionBetweenPeds` in `PhysicalForces.cpp`, 93e8cad118, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionBetweenObjects` in `PhysicalForces.cpp`, 436a4cd8bd, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionOfPedOnObject` in `PhysicalForces.cpp`, 8751b8d429, compared only by eye
- risk 13: `CPhysical::ProcessShiftSectorList`, `ShiftApart` in `PhysicalShift.cpp`, 83fd48a0da
- risk 9: `CPhysical::ProcessCollisionSectorList_SimpleCar`, `CollideAndRub` in `PhysicalSimpleCar.cpp`, d9bbe9eca6

## 9. Getting in and out of cars

Get in on both sides, steal cars with a driver and with passengers, get out while it rolls, on its roof, beside a wall and in water. Take a taxi, a bus, a van with sliding doors and a boat. Let somebody pull you out.

- risk 17: `CPed::PedAnimAlignCB`, `StartOpeningDoor` in `PedAlignToCar.cpp`, e9971085be, compared only by eye
- risk 5: `CPed::PedAnimDoorCloseCB`, `SitDownOrMoveOver` in `PedCloseCarDoor.cpp`, 14a9973a2e

## 10. Fighting on foot

Hit, kick and shoot people with every weapon, also when they lie on the ground, crouch or run away. Let gangs fight each other. Shoot off a head and an arm, run people over.

- risk 16: `CPed::InflictDamage`, `FindAnimOfHitOnFloor` in `PedDamage.cpp`, 3578f6b445

## 11. Driving and damage

Drive a small car, a truck and a sports car: brake, handbrake, jump, roll over, drive into water, over people and into walls until doors, bonnet and bumpers fall off, until it burns and explodes. Lose a wheel, use horn and siren.

- risk 15: `CAutomobile::PreRender`, `SmokeFromMiddleWheel` in `CarPreRender.cpp`, 3d1620de19
- risk 7: `CAutomobile::PreRender`, `ShowLights` in `CarPreRender.cpp`, 12f2bf1e0d

## 12. People who attack, guard and rob

Start a fight in gang territory, let a mugger rob somebody and you, do a mission with a guard or an escort, and hide behind a car while you are shot at.

- risk 10: `DucksOnTheSpot`, `DucksOrStaysDucked` in `PedKillObjective.cpp`, ea1183f97c
- risk 1: `CPed::KillOnFoot`, `TakesCoverFromTarget` in `PedKillObjective.cpp`, d54ebf7312

## 13. What the city looks like

Drive round each island by day and by night, in rain and fog. Look at lights, shadows, reflections, water, signs that move, the stadium's text, and at things that appear late or vanish.

- risk 7: `CWaterLevel::Initialise`, `IsWaterPointBlocked` in `WaterLevel.cpp`, 5c61ebb6c3
