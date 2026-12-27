# What to play by hand

Written by `tools/refactoring/unproven.py` from `not-proven.csv`: 153 steps that neither a test nor the compiler shows to be right.
The riskiest come first. If the game crashes or does something odd, `python tools/refactoring/unproven.py --in FUNCTION` names the
steps in that function or file, and `git revert COMMIT` takes one back.

## 1. Menus and keys

Go through every page of the menu with keyboard, mouse and controller, change keys and every option, load, save and delete a game, look at the map and the statistics. Try a few cheats.

- risk 41: `CPad::GetCarGunFired`, `CPad::CarGunJustDown`, `IsGunButton` in `PadCar.cpp`, 923b78151b, compared only by eye
- risk 41: `CPad::GetExitVehicle`, `CPad::ExitVehicleJustDown`, `IsExitButton` in `PadCar.cpp`, fb32231e93, compared only by eye
- risk 30: `CPad::GetPedWalkLeftRight`, `CPad::GetPedWalkUpDown`, `CPad::GetAnalogueUpDown`, `WalkWith` in `PadOnFoot.cpp`, ec43b467c2
- risk 29: `CPad::GetCarGunUpDown`, `CPad::GetCarGunLeftRight`, `TurnGunWith` in `PadCar.cpp`, 69d676fdf2
- risk 27: `CPad::GetBrake`, `CPad::GetAccelerate`, `PressPedal` in `PadCar.cpp`, ebf8061ad2
- risk 24: `CPad::GetSteeringLeftRight`, `CPad::GetSteeringUpDown`, `SteerWith` in `PadCar.cpp`, d9d134c17d

## 2. Missions

Play a few missions on each island from start to end, fail one, and start taxi, vigilante, ambulance and fire engine missions. Look at the texts and the timers.

- risk 38: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharObjRunToCoord` in `Script3.cpp`, afe023f996, compared only by eye
- risk 37: `CRunningScript::ProcessCommands800To899`, `CExplosion::TestForExplosionInArea` in `Script4.cpp`, f9c21b3a48, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400.cpp`, 1744d3250c, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400Cases.cpp`, 1744d3250c, compared only by eye
- risk 27: `CPathFind::SwitchPedRoadsOffInArea`, `CRunningScript::ProcessCommands500To599` in `Script3.cpp`, 64cc11d2e4, compared only by eye
- risk 25: `CPathFind::MarkRoadsBetweenLevelsInArea`, `MarkRoadsBetweenLevels` in `Script6.cpp`, 4bcb8ffe4c, compared only by eye
- risk 25: `CPathFind::PedMarkRoadsBetweenLevelsInArea`, `MarkPedRoadsBetweenLevels` in `Script6.cpp`, e44e57728a, compared only by eye
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnCharToFaceChar` in `Script3.cpp`, 12fe2e70e0
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharHealth` in `Script3.cpp`, ad734fc1fa
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnPlayerToFaceChar` in `Script3.cpp`, c3d1e034a5
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnCharToFacePlayer` in `Script3.cpp`, e61c76e532
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CharLookAtCharAlways` in `Script3.cpp`, 6a05f83973
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::PlayerLookAtCharAlways` in `Script3.cpp`, a453998e22
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::StopPlayerLooking` in `Script3.cpp`, ff55a20702
- risk 20: `CTheScripts::LoadAllScripts`, `FindInvisibleEntity` in `Script5.cpp`, 9bd593dd28
- risk 20: `CTheScripts::SaveAllScripts`, `SaveInvisibilitySettings` in `Script5.cpp`, f334dc6fe7
- risk 20: `CRunningScript::CollectiveInAreaCheckCommand`, `DecideByVehicle` in `Script5Collective.cpp`, c34b201a03
- risk 20: `CRunningScript::ProcessCommands200To299`, `StoreVehiclePlayerIsIn` in `ScriptCommands200.cpp`, 0d9ca471d8
- risk 19: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CheckCharTouchingObjectOnFoot` in `Script3.cpp`, 2053ab94e7
- risk 19: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CheckPlayerTouchingObjectOnFoot` in `Script3.cpp`, f34d1dde90
- risk 17: `CRunningScript::ProcessCommands500To599`, `CRunningScript::GetCharHealth` in `Script3.cpp`, 0a2ad88cc4
- risk 17: `CTheScripts::LoadAllScripts`, `LoadInvisibilitySettings` in `Script5.cpp`, fb6b748a78, compared only by eye
- risk 16: `CTheScripts::LoadAllScripts`, `FindSwappedBuilding` in `Script5.cpp`, 48d41f3e5d
- risk 15: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetPlayerHealth` in `Script3.cpp`, 8dfd11e014
- risk 11: `CRunningScript::ProcessCommands500To599`, `CRunningScript::StopCharLooking` in `Script3.cpp`, 12ef5c485f
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::LoadSpecialCharacter` in `Script3.cpp`, 77b47df752
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharObjGotoCoordOnFoot` in `Script3.cpp`, 8de07ca11d
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::GetPlayerChar` in `Script3.cpp`, bc4ca37ea8
- risk 7: `CTheScripts::AddPedsInAreaToCollective` in `Script5Collective.cpp`, 7707b01512
- risk 1: `CRunningScript::ProcessCommands900To999`, `IsHelpTextSkippedWithMouse` in `Script4Commands900.cpp`, 5d6a79f552

## 3. Weapons

Shoot every weapon at people, cars, walls, water and glass, from near and far, from a car, and with the sniper rifle. Throw grenades and Molotov cocktails, fire a rocket, and burn things with the flamethrower.

- risk 37: `CRunningScript::ProcessCommands800To899`, `CExplosion::TestForExplosionInArea` in `Explosion.cpp`, f9c21b3a48, compared only by eye
- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `ExplosionAdd.cpp`, c328cb3127, compared only by eye
- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `ExplosionUpdate.cpp`, c328cb3127, compared only by eye
- risk 25: `CWorld::SetPedsOnFire`, `SetSurroundingsOnFire` in `ExplosionUpdate.cpp`, df946260a6, compared only by eye
- risk 16: `CBulletInfo::Update`, `PlaySoundOfBulletHit` in `BulletInfo.cpp`, 879a3a1aa9
- risk 14: `CWeapon::FireInstantHitFromCar`, `PlaySoundOfHit` in `WeaponCar.cpp`, d59f220ec7
- risk 13: `CWeapon::FireMelee`, `KnockDownVictim` in `WeaponMelee.cpp`, e0f1729c38
- risk 2: `CWeapon::DoBulletImpact`, `HitVictim` in `WeaponImpact.cpp`, a54924375f

## 4. The camera

Use every view in a car, a boat and on foot, look left, right and behind, drive into a tunnel and under a bridge, aim, and watch a cutscene and the cinematic view.

- risk 34: `CPad::CycleCameraModeUpJustDown`, `CPad::CycleCameraModeDownJustDown`, `IsCameraModeButton` in `PadCamera.cpp`, 6b3c1efddc, compared only by eye
- risk 29: `CPad::SniperZoomIn`, `CPad::SniperZoomOut`, `IsZoomButton` in `PadCamera.cpp`, 8f0342213d
- risk 9: `CCamera::CamControl`, `SetTransitionBetaToFollowPed` in `CameraControl.cpp`, dc5d5d4824
- risk 6: `CCamera::CamControl`, `IsTargetNearBombShop` in `CameraControl.cpp`, 5e3bea7e05
- risk 5: `CCamera::CamControl`, `WantsNextCarZoom` in `CameraControl.cpp`, f25ad00f0f
- risk 4: `CCamera::CamControl`, `ProcessObbeCam` in `CameraControl.cpp`, 24414d8ad7
- risk 4: `CCamera::CamControl`, `StartTransitionIfAllowed` in `CameraControl.cpp`, 62e4d5decf
- risk 4: `CCamera::CamControl`, `CheckDisabledGarageCam` in `CameraControl.cpp`, d65eaabb9a
- risk 2: `CCamera::CamControl`, `CheckJumpCutInBombShop` in `CameraControl.cpp`, 149daeaace
- risk 2: `CCamera::CamControl`, `KeepPedZoomInRange` in `CameraControl.cpp`, 2343e9041a
- risk 2: `CCamera::CamControl`, `CheckFightCam` in `CameraControl.cpp`, 2b6e763847
- risk 2: `CCamera::CamControl`, `WaitIfPlayerIsTooFar` in `CameraControl.cpp`, 6d0dfe2f86
- risk 2: `CCamera::CamControl`, `KeepCarZoomInRange` in `CameraControl.cpp`, 82237a1aa0
- risk 2: `CCamera::CamControl`, `NeedsJumpCutForIceCreamVan` in `CameraControl.cpp`, 98992b823a
- risk 2: `CCamera::CamControl`, `IsBigVehicleInTunnel` in `CameraControl.cpp`, d7f37a8963
- risk 1: `CCamera::CamControl`, `IsTargetInFrontOfPlayer` in `CameraControl.cpp`, 2d8bacd644
- risk 1: `StartTransitionOfScript`, `IsScriptInterruptingTransition` in `CameraControl.cpp`, 9e90083279
- risk 1: `CCamera::CamControl`, `IsAimingInFirstPerson` in `CameraControl.cpp`, ad6fc489f4

## 5. The player on foot

Walk, run until out of breath, jump, aim, shoot, change weapons, look around in first person, use the sniper rifle, the rocket launcher and the flamethrower, and target people with lock-on.

- risk 31: `CPlayerPed::EvaluateNeighbouringTarget`, `CPlayerPed::FindNextWeaponLockOnTarget` in `PlayerTarget.cpp`, 75479b96ec, compared only by eye
- risk 27: `CPlayerPed::EvaluateTarget`, `CPlayerPed::FindWeaponLockOnTarget` in `PlayerTarget.cpp`, d59318b5e1, compared only by eye
- risk 25: `CPlayerPed::ProcessPlayerWeapon`, `TurnOrPointWithCamera` in `PlayerWeapon.cpp`, ec4af1a80b, compared only by eye

## 6. Where people and cars go

Follow a car and somebody on foot for a few minutes on each island. Let a mission's car drive to its goal.

- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `PathSwitch.cpp`, 1744d3250c, compared only by eye
- risk 27: `CPathFind::SwitchPedRoadsOffInArea`, `CRunningScript::ProcessCommands500To599` in `PathSwitch.cpp`, 64cc11d2e4, compared only by eye
- risk 25: `IsStrictlyInsideArea`, `CPathFind::MarkRoadsBetweenLevelsInArea`, `CPathFind::PedMarkRoadsBetweenLevelsInArea` in `PathSwitch.cpp`, 1d63eac7f4, compared only by eye
- risk 25: `CPathFind::MarkRoadsBetweenLevelsInArea`, `MarkRoadsBetweenLevels` in `PathSwitch.cpp`, 4bcb8ffe4c, compared only by eye
- risk 25: `CPathFind::PedMarkRoadsBetweenLevelsInArea`, `MarkPedRoadsBetweenLevels` in `PathSwitch.cpp`, e44e57728a, compared only by eye
- risk 1: `CPedPath::AddBlockade`, `BlockNodeUnderEntity` in `PathPedRoute.cpp`, 1b9525a2f8

## 7. Cranes

Bring a car to the crane in Portland harbour (emergency vehicles) and to the military crane, and watch the junk yard's crane crush a car.

- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneMove.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneUpdate.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `Cranes.cpp`, 56aaa938c9, compared only by eye
- risk 20: `CCrane::Update`, `LookForCarToPickUp` in `CraneUpdate.cpp`, cc7d64e57a
- risk 1: `CCrane::Update`, `MustUpdate` in `CraneUpdate.cpp`, 020812fb6f

## 8. Bumping into things, fire, explosions

Walk and drive into walls, stairs, slopes, fences and other cars, shoot at them from far and near, set people and cars on fire, and blow several cars up at once.

- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `WorldExplosion.cpp`, c328cb3127, compared only by eye
- risk 25: `CWorld::SetPedsOnFire`, `SetSurroundingsOnFire` in `WorldExplosion.cpp`, df946260a6, compared only by eye
- risk 20: `CWorld::ShutDown`, `FlushListsOfSector` in `World.cpp`, 63266937a0

## 9. Helicopters

Get three to six stars, let the police helicopter find you with its light and shoot it down. Do the missions with a helicopter (the Catalina ones at the end).

- risk 27: `UpdateHeliOfMission`, `CHeli::UpdateHelis` in `HeliUpdate.cpp`, c7f0ca8cf7, compared only by eye
- risk 1: `CHeli::UpdateHelis`, `IsTimeToBurst` in `HeliUpdate.cpp`, 55facf0e9d

## 10. Smoke, sparks, water

Look at smoke, steam, sparks, blood, rain, skid marks and flying paper, by day and by night, and use the fire engine's water cannon.

- risk 23: `SplashWheelWater`, `AddRainSplash` in `ParticleUpdate.cpp`, a9f583a1c7
- risk 17: `SplashRaindrop` in `ParticleUpdate.cpp`, 6b12227e0c
- risk 2: `CWaterCannon::PushPeds`, `PushPedsInBox` in `WaterCannon.cpp`, a59b959b88

## 11. Loading, and time

Start a new game, load a saved one, start again without leaving, and drive from island to island at full speed. Let a whole day pass.

- risk 23: `ChooseGangsOfZone`, `AddGangIf` in `StreamingTraffic.cpp`, 5ad911311f
- risk 2: `CStreaming::DeleteRwObjectsBehindCamera`, `DeleteRwObjectsWestOrEast` in `StreamingDelete.cpp`, ff17199397
- risk 2: `CStreaming::ProcessLoadingChannel`, `IsVehicleTooMany` in `StreamingLoad.cpp`, 82ff95be22
- risk 1: `DeleteRwObjectsWestOrEast`, `DeleteBehindCameraRowByRow` in `StreamingDelete.cpp`, 9c31d138cf
- risk 1: `DeleteRwObjectsWestOrEast`, `DeleteNotInFrustumRowByRow` in `StreamingDelete.cpp`, b4465c16c9

## 12. Sound

Listen to every radio station and change it, to engines, sirens, horns, steps, shots, crashes, people who speak, the police radio, rain and thunder, the sound in the menu, and a mission's speech.

- risk 21: `cAudioManager::SetupCrimeReport`, `AddPlaceInZone` in `PolRadio.cpp`, 6417f1a59b, compared only by eye
- risk 17: `CStream::Update`, `RestartTrack` in `StreamPlayback.cpp`, d3d0ecd5cd
- risk 16: `CStream::Update`, `ReadBufferCounts` in `StreamPlayback.cpp`, a9c7e80475, compared only by eye
- risk 15: `cAudioManager::ProcessSawMillLoop`, `cAudioManager::ProcessShopLoop`, `cAudioManager::ProcessPlaceLoop` in `AudioLogicScriptPlaces.cpp`, b3c0a70c89
- risk 15: `CStream::Open`, `IsFileOpen` in `stream.cpp`, 48cce6a0d1, compared only by eye
- risk 14: `cAudioManager::ProcessBridge`, `PlayBridgeSounds` in `AudioLogicWorld.cpp`, 32de2b4efc
- risk 5: `cSampleManager::StartStreamedFile`, `IsMp3PlayerJustStarted` in `sampman_oal.cpp`, c4a3463a64
- risk 3: `cMusicManager::GetRadioInCar`, `IsRadioSilent` in `RadioStation.cpp`, 81bd8b2f69
- risk 0: `cAudioManager::GetPimpTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalk.cpp`, f6827c7392
- risk 0: `cAudioManager::GetBlackProjectFemaleOldTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalkDistrict.cpp`, 14d7e0cd88
- risk 0: `cAudioManager::GetBlackProjectFemaleYoungTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, 1b8557f21f
- risk 0: `cAudioManager::GetChinatownMaleYoungTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, 5c2c4118e5
- risk 0: `cAudioManager::GetLittleItalyMaleTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, 69cb217d25
- risk 0: `cAudioManager::GetChinatownMaleOldTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, 7385c7ef4f
- risk 0: `cAudioManager::GetChinatownFemaleYoungTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, 9a06e2488a
- risk 0: `cAudioManager::GetChinatownFemaleOldTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, b2a9619237
- risk 0: `cAudioManager::GetLittleItalyFemaleOldTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, cdf4b66f1d
- risk 0: `cAudioManager::GetLittleItalyFemaleYoungTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, d883b970d2
- risk 0: `cAudioManager::GetWhiteBusinessFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, 105318086f
- risk 0: `cAudioManager::GetBlackFatFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, 3fe44acb0b
- risk 0: `cAudioManager::GetWhiteFatFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, 8506f3eebb
- risk 0: `cAudioManager::GetWhiteCasualFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, 89f4d29a01
- risk 0: `cAudioManager::GetBlackCasualFemaleTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalkFemale.cpp`, 96a70ef84e
- risk 0: `cAudioManager::GetSupermodelFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, abe85b4591
- risk 0: `cAudioManager::GetFemaleNo3TalkSfx` in `AudioLogicPedTalkFemale.cpp`, b39c52c078
- risk 0: `cAudioManager::GetBlackFemaleProstituteTalkSfx` in `AudioLogicPedTalkFemale.cpp`, c8d91704d8
- risk 0: `cAudioManager::GetScumFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, d1476e2847
- risk 0: `cAudioManager::GetBlackBusinessFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, d4c4bbe694
- risk 0: `cAudioManager::GetStudentFemaleTalkSfx` in `AudioLogicPedTalkFemale.cpp`, f07bf65aa0
- risk 0: `cAudioManager::GetMafiaTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalkGang.cpp`, 19064788c5
- risk 0: `cAudioManager::GetColumbianTalkSfx` in `AudioLogicPedTalkGang.cpp`, 7deba4cee8
- risk 0: `cAudioManager::GetTriadTalkSfx` in `AudioLogicPedTalkGang.cpp`, 98f4aa9b8c
- risk 0: `cAudioManager::GetYardieTalkSfx` in `AudioLogicPedTalkGang.cpp`, fa3f86f529
- risk 0: `cAudioManager::GetBusinessMaleOldTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalkMale.cpp`, 18b318e6cc
- risk 0: `cAudioManager::GetStudentMaleTalkSfx` in `AudioLogicPedTalkMale.cpp`, 2c9c6d089a
- risk 0: `cAudioManager::GetSupermodelMaleTalkSfx` in `AudioLogicPedTalkMale.cpp`, 5570bd0345
- risk 0: `cAudioManager::GetBusinessMaleYoungTalkSfx` in `AudioLogicPedTalkMale.cpp`, 71d2e86bba
- risk 0: `cAudioManager::GetNormalMaleTalkSfx` in `AudioLogicPedTalkMale.cpp`, 94bb14ec4d
- risk 0: `cAudioManager::GetScumMaleTalkSfx` in `AudioLogicPedTalkMale.cpp`, b6f403635a
- risk 0: `cAudioManager::GetCasualMaleOldTalkSfx` in `AudioLogicPedTalkMale.cpp`, da733709e5
- risk 0: `cAudioManager::GetBlackFatMaleTalkSfx` in `AudioLogicPedTalkMale.cpp`, e002925557
- risk 0: `cAudioManager::GetSalvatoreTalkSfx` in `AudioLogicPedTalkSpecial.cpp`, 0bede34287
- risk 0: `cAudioManager::GetEightBallTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalkSpecial.cpp`, bacf23fe2b
- risk 0: `cAudioManager::GetWhiteWorkerMaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, 0afc018407
- risk 0: `cAudioManager::GetWhiteConstructionWorkerTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalkWorker.cpp`, 206576e149
- risk 0: `cAudioManager::GetHospitalFemaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, 6f0810661c
- risk 0: `cAudioManager::GetWhiteDockerMaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, 8194097adf
- risk 0: `cAudioManager::GetBlackDockerMaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, 919b95b150
- risk 0: `cAudioManager::GetStewardMaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, 98687e44cf
- risk 0: `cAudioManager::GetBlackWorkerMaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, aca04a49cb
- risk 0: `cAudioManager::GetBlackConstructionWorkerTalkSfx` in `AudioLogicPedTalkWorker.cpp`, ae88288515
- risk 0: `cAudioManager::GetHospitalMaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, c8d5edcf18
- risk 0: `cAudioManager::GetStewardFemaleTalkSfx` in `AudioLogicPedTalkWorker.cpp`, cf6f5a1304

## 13. What the city looks like

Drive round each island by day and by night, in rain and fog. Look at lights, shadows, reflections, water, signs that move, the stadium's text, and at things that appear late or vanish.

- risk 20: `CWaterLevel::RemoveIsolatedWater`, `IsIsolatedWater` in `WaterLevel.cpp`, 0c64d1ad51, compared only by eye
- risk 7: `CWaterLevel::Initialise`, `IsWaterPointBlocked` in `WaterLevel.cpp`, 5c61ebb6c3
- risk 6: `CEntity::ProcessLightsForEntity`, `IsNight` in `Coronas.cpp`, 20c110535a

## 14. People in the street

Walk through a crowd in each part of the city, push people, shoot in the air, drive on the pavement, look at people who chat, phone and look at a fire. Take a follower or an escort along in a mission.

- risk 19: `CPed::CollideWithPed`, `BumpWhileWalking` in `PedCollide.cpp`, c69e86ee4e, compared only by eye
- risk 17: `CPed::SetObjective`, `GoesThereAlready` in `PedSetObjective.cpp`, f54e871cec, compared only by eye
- risk 15: `CPed::CollideWithPed`, `GiveWayOrGoAround` in `PedCollide.cpp`, c0814d79ee, compared only by eye
- risk 1: `CPed::GetNextPointOnRoute`, `IsRouteComplete` in `PedRoute.cpp`, b82f573fca

## 15. Things that fall and break

Knock over lamp posts, bins, boxes, hydrants and fences, push cars, throw grenades against walls, and stand on something that moves.

- risk 17: `CPhysical::ApplyFriction`, `ApplyFrictionBetweenPeds` in `PhysicalForces.cpp`, 93e8cad118, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionBetweenObjects` in `PhysicalForces.cpp`, 436a4cd8bd, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionOfPedOnObject` in `PhysicalForces.cpp`, 8751b8d429, compared only by eye
- risk 13: `CPhysical::ProcessShiftSectorList`, `ShiftApart` in `PhysicalShift.cpp`, 83fd48a0da
- risk 9: `CPhysical::ProcessCollisionSectorList_SimpleCar`, `CollideAndRub` in `PhysicalSimpleCar.cpp`, d9bbe9eca6

## 16. Getting in and out of cars

Get in on both sides, steal cars with a driver and with passengers, get out while it rolls, on its roof, beside a wall and in water. Take a taxi, a bus, a van with sliding doors and a boat. Let somebody pull you out.

- risk 17: `CPed::PedAnimAlignCB`, `StartOpeningDoor` in `PedAlignToCar.cpp`, e9971085be, compared only by eye
- risk 5: `CPed::PedAnimDoorCloseCB`, `SitDownOrMoveOver` in `PedCloseCarDoor.cpp`, 14a9973a2e

## 17. Fighting on foot

Hit, kick and shoot people with every weapon, also when they lie on the ground, crouch or run away. Let gangs fight each other. Shoot off a head and an arm, run people over.

- risk 16: `CPed::InflictDamage`, `FindAnimOfHitOnFloor` in `PedDamage.cpp`, 3578f6b445

## 18. Driving and damage

Drive a small car, a truck and a sports car: brake, handbrake, jump, roll over, drive into water, over people and into walls until doors, bonnet and bumpers fall off, until it burns and explodes. Lose a wheel, use horn and siren.

- risk 15: `CAutomobile::PreRender`, `SmokeFromMiddleWheel` in `CarPreRender.cpp`, 3d1620de19
- risk 7: `CAutomobile::PreRender`, `ShowLights` in `CarPreRender.cpp`, 12f2bf1e0d

## 19. How people move

Look at people who walk, run, fight, fall, sit in cars and get up, and at a cutscene.

- risk 15: `FrameUpdateCallBackWithVelocityExtractionNonSkinned`, `AddCurrentTranslation2d` in `FrameUpdate.cpp`, fdf8f46a52, compared only by eye

## 20. People who attack, guard and rob

Start a fight in gang territory, let a mugger rob somebody and you, do a mission with a guard or an escort, and hide behind a car while you are shot at.

- risk 10: `DucksOnTheSpot`, `DucksOrStaysDucked` in `PedKillObjective.cpp`, ea1183f97c
- risk 1: `CPed::KillOnFoot`, `TakesCoverFromTarget` in `PedKillObjective.cpp`, d54ebf7312

## 21. Saving

Save in each of the eight places, load each, load a broken file, and delete one. After loading, look at time, weapons, cars in the garage and missions.

- risk 10: `GenericSave`, `MakeSaveName` in `GenericGameStorage.cpp`, 43e9957534

## 22. Text and signs on the screen

Look at money, stars, weapon, clock, zone and car names, help texts, long mission texts, the pager and the timers, in two languages. Watch the credits.

- risk 1: `IsKeyToken`, `IsJapaneseKeyToken` in `MessageInsert.cpp`, a45ad7675e
