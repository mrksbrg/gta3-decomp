# What to play by hand

Written by `tools/refactoring/unproven.py` from `not-proven.csv`: 625 steps that neither a test nor the compiler shows to be right.
The riskiest come first. If the game crashes or does something odd, `python tools/refactoring/unproven.py --in FUNCTION` names the
steps in that function or file, and `git revert COMMIT` takes one back.

## 1. Missions

Play a few missions on each island from start to end, fail one, and start taxi, vigilante, ambulance and fire engine missions. Look at the texts and the timers.

- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script2.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script3Commands700.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script5Area.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script5Collective.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script5Locate.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `ScriptCommands0.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `ScriptCommands100.cpp`, aadbea54e3, compared only by eye
- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `Script5Debug.cpp`, ae74888928, compared only by eye
- risk 38: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddOneOffSound` in `Script2.cpp`, 6717922c92, compared only by eye
- risk 38: `CRunningScript::ProcessCommands500To599`, `CRunningScript::RestartCriticalMission` in `Script3.cpp`, 3f2f896ec9, compared only by eye
- risk 38: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharObjRunToCoord` in `Script3.cpp`, afe023f996, compared only by eye
- risk 38: `CRunningScript::ProcessCommands800To899`, `CRunningScript::GetRandomCarOfTypeInZone` in `Script4.cpp`, 5717c925e0, compared only by eye
- risk 36: `StoreVehiclePlayerIsIn`, `CRunningScript::ProcessCommands200To299`, `StoreVehicle` in `ScriptCommands200.cpp`, 18b403d098, compared only by eye
- risk 35: `CTheScripts::Process`, `UpdateMissionRetry` in `Script.cpp`, 16e332f9d2, compared only by eye
- risk 35: `CRunningScript::ProcessCommands1100To1199`, `FindClosestEntity` in `Script6.cpp`, d26655137e, compared only by eye
- risk 34: `CRunningScript::ProcessCommands500To599`, `CRunningScript::DrawCorona` in `Script3.cpp`, 7d02b99f6b, compared only by eye
- risk 31: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SetVisibilityOfClosestObjectOfType` in `Script4.cpp`, beb3034a9f, compared only by eye
- risk 31: `CRunningScript::PlayerInAngledAreaCheckCommand`, `CTheScripts::HighlightImportantAngledArea` in `Script5Area.cpp`, 9a02a2b020, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400.cpp`, 1744d3250c, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400Cases.cpp`, 1744d3250c, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `Script4Commands900.cpp`, d16f0000dc, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `Script4World.cpp`, d16f0000dc, compared only by eye
- risk 28: `CRunningScript::ProcessCommands900To999`, `CRunningScript::CreateRandomCarForCarPark` in `Script4Commands900.cpp`, 94950eaf2d
- risk 28: `CRunningScript::ProcessCommands100To199`, `CRunningScript::SetCarCoordinates` in `ScriptCommands100.cpp`, 490820cdb4
- risk 28: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CreateChar` in `ScriptCommands100.cpp`, acfb126be3
- risk 27: `CRunningScript::SlideObject`, `SlideTowards` in `Script4Objects.cpp`, 3d5ab5f450, compared only by eye
- risk 26: `CRunningScript::ProcessCommands800To899`, `CRunningScript::CreateRandomChar` in `Script4.cpp`, aee1dcca38, compared only by eye
- risk 26: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::LoadAndLaunchMissionInternal` in `Script6.cpp`, fe633c2573, compared only by eye
- risk 25: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CreatePickup` in `Script3.cpp`, 95fe3f6d74, compared only by eye
- risk 24: `CRunningScript::ProcessCommands1100To1199` in `Script6.cpp`, df9bd7b564, compared only by eye
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetGarageWithCarModel` in `Script3.cpp`, 0d9311fe4c
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnCharToFaceChar` in `Script3.cpp`, 12fe2e70e0
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharHealth` in `Script3.cpp`, ad734fc1fa
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnPlayerToFaceChar` in `Script3.cpp`, c3d1e034a5
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetTargetCarForMissionGarage` in `Script3.cpp`, cd96e1e894
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnCharToFacePlayer` in `Script3.cpp`, e61c76e532
- risk 23: `CRunningScript::ProcessCommands600To699` in `Script3Commands600.cpp`, 2f43ae431a
- risk 23: `CRunningScript::ProcessCommands700To799`, `TakePedForMission` in `Script3Commands700.cpp`, 8c58cf5094
- risk 23: `CRunningScript::SetCharObjRunToCoord`, `CRunningScript::SetCharObjGotoCoordOnFoot`, `SendPedToPointOfScript` in `Script3Peds.cpp`, 68c62cfc1e, compared only by eye
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::RotateObject` in `Script4.cpp`, 162ff4bba2
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::GetRandomCarOfTypeInArea` in `Script4.cpp`, 1b1094443b
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::WarpCharFromCarToCoord` in `Script4.cpp`, 5ad5eefb90
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::DisplayText` in `Script4.cpp`, 5e6175110f
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::RemoveCharElegantly` in `Script4.cpp`, 8436cf9888
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::IsAreaOccupied` in `Script4.cpp`, 8a9e4fcd22
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SlideObject` in `Script4.cpp`, c0f781e967
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::ExplodeCharHead` in `Script4.cpp`, d0786eee26
- risk 23: `CRunningScript::ProcessCommands800To899`, `CRunningScript::IsSniperBulletInArea` in `Script4.cpp`, d7257529d7
- risk 22: `CRunningScript::ProcessCommands200To299`, `CreateMissionObject` in `ScriptCommands200.cpp`, a840279c6c, compared only by eye
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CharLookAtCharAlways` in `Script3.cpp`, 6a05f83973
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::PlayerLookAtCharAlways` in `Script3.cpp`, a453998e22
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::StopPlayerLooking` in `Script3.cpp`, ff55a20702
- risk 21: `CRunningScript::ProcessCommands800To899`, `CRunningScript::ExplodePlayerHead` in `Script4.cpp`, 5c7c1fdc97
- risk 21: `CRunningScript::ProcessCommands800To899`, `CRunningScript::PlaceObjectRelativeToCar` in `Script4.cpp`, 8241ac46ac
- risk 21: `CRunningScript::ProcessCommands800To899`, `CRunningScript::WarpCharIntoCar` in `Script4.cpp`, 8875d9c457
- risk 20: `CRunningScript::ProcessCommands400To499`, `ChooseKindOfServicePed` in `Script2Commands400.cpp`, 333bd6b075
- risk 20: `CRunningScript::ProcessCommands400To499`, `SeatMissionPassenger` in `Script2Commands400.cpp`, bf02351d58, compared only by eye
- risk 20: `CRunningScript::ProcessCommands700To799`, `IsRandomPedFree` in `Script3Commands700.cpp`, cfff5b5574
- risk 20: `CTheScripts::LoadAllScripts`, `FindInvisibleEntity` in `Script5.cpp`, 9bd593dd28
- risk 20: `CTheScripts::SaveAllScripts`, `SaveInvisibilitySettings` in `Script5.cpp`, f334dc6fe7
- risk 20: `CRunningScript::CollectiveInAreaCheckCommand`, `DecideByVehicle` in `Script5Collective.cpp`, c34b201a03
- risk 20: `CRunningScript::LocateCharObjectCommand`, `DecideCharObjectByVehicle` in `Script5Locate.cpp`, 9c1b30fa8c
- risk 20: `CRunningScript::SetCarCoordinates`, `JoinRoadsForMission` in `ScriptCommands100Long.cpp`, 7b26070527
- risk 20: `CRunningScript::CreateChar`, `ChooseModelOfSpecialPed` in `ScriptCommands100Long.cpp`, 7e378e3c8c
- risk 20: `CRunningScript::ProcessCommands200To299`, `SeatMissionDriver` in `ScriptCommands200.cpp`, 001228e76d, compared only by eye
- risk 20: `CRunningScript::ProcessCommands200To299`, `StoreVehiclePlayerIsIn` in `ScriptCommands200.cpp`, 0d9ca471d8
- risk 20: `CRunningScript::ProcessCommands200To299`, `ChooseKindOfServicePed` in `ScriptCommands200.cpp`, 50ffbd4c78
- risk 19: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CheckCharTouchingObjectOnFoot` in `Script3.cpp`, 2053ab94e7
- risk 19: `CRunningScript::ProcessCommands500To599`, `CRunningScript::ArmCarWithBomb` in `Script3.cpp`, 6a6000e262
- risk 19: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CheckPlayerTouchingObjectOnFoot` in `Script3.cpp`, f34d1dde90
- risk 19: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SetCarBlockCar` in `Script4.cpp`, 4178c44a5e
- risk 19: `CRunningScript::ProcessCommands800To899`, `CRunningScript::IsCharInPlayersGroup` in `Script4.cpp`, 623deb7b00
- risk 19: `CRunningScript::ProcessCommands800To899`, `CRunningScript::Set4PhoneMessages` in `Script4.cpp`, 6df621c279
- risk 19: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SetCarRamCar` in `Script4.cpp`, 8051f8f348
- risk 19: `CRunningScript::ProcessCommands800To899`, `CRunningScript::Set4RepeatedPhoneMessages` in `Script4.cpp`, bf6837fed6
- risk 19: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SetCarBigWheels` in `Script4.cpp`, c4ba27cdff
- risk 19: `CRunningScript::ProcessCommands800To899`, `CRunningScript::HasCharSpottedChar` in `Script4.cpp`, fe23fd0949
- risk 19: `StoreVehiclePlayerIsIn` in `ScriptCommands200.cpp`, 01d60b9fae
- risk 19: `CRunningScript::ProcessCommands200To299`, `CreatePedOfType` in `ScriptCommands200.cpp`, e440adff8b, compared only by eye
- risk 17: `CRunningScript::ProcessCommands400To499`, `TakeControlFromPlayer` in `Script2Commands400.cpp`, 35eaf13a19, compared only by eye
- risk 17: `CRunningScript::ProcessCommands400To499`, `CreatePedOfType` in `Script2Commands400.cpp`, 649e7bbee5, compared only by eye
- risk 17: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetTaxiLights` in `Script3.cpp`, 072307f0d9
- risk 17: `CRunningScript::ProcessCommands500To599`, `CRunningScript::GetCharHealth` in `Script3.cpp`, 0a2ad88cc4
- risk 17: `CRunningScript::ProcessCommands500To599`, `CRunningScript::DrawLight` in `Script3.cpp`, 2878faeb05
- risk 17: `CRunningScript::ProcessCommands500To599`, `CRunningScript::IsCarArmedWithBomb` in `Script3.cpp`, 46544f19ea
- risk 17: `CRunningScript::ProcessCommands500To599`, `CRunningScript::IsCarArmedWithAnyBomb` in `Script3.cpp`, 64607bc644
- risk 17: `CRunningScript::ProcessCommands500To599`, `CRunningScript::StartKillFrenzy` in `Script3.cpp`, 95055c011d
- risk 17: `CRunningScript::ProcessCommands700To799`, `CRunningScript::GetRandomCharInArea` in `Script3Commands700.cpp`, 3de561a4bb
- risk 17: `CRunningScript::ProcessCommands700To799`, `CRunningScript::GetRandomCharInZone` in `Script3Commands700.cpp`, 6bebbf54a7
- risk 17: `CRunningScript::ProcessCommands800To899`, `CRunningScript::IsIcecreamJingleOn` in `Script4.cpp`, 02a525e98a
- risk 17: `CRunningScript::ProcessCommands800To899`, `CRunningScript::Set3RepeatedPhoneMessages` in `Script4.cpp`, 40ef988cf9
- risk 17: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SetCameraZoom` in `Script4.cpp`, 63fdf00c34
- risk 17: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SetCharObjStealAnyCar` in `Script4.cpp`, 71274f95bf
- risk 17: `CRunningScript::ProcessCommands800To899`, `CRunningScript::StartCarFire` in `Script4.cpp`, a6167c8220
- risk 17: `CRunningScript::ProcessCommands800To899`, `CRunningScript::Set3PhoneMessages` in `Script4.cpp`, adcfd320e8
- risk 17: `CRunningScript::ProcessCommands800To899`, `CRunningScript::StartCharFire` in `Script4.cpp`, f8ef11d942
- risk 17: `CTheScripts::LoadAllScripts`, `LoadInvisibilitySettings` in `Script5.cpp`, fb6b748a78, compared only by eye
- risk 16: `CTheScripts::LoadAllScripts`, `FindSwappedBuilding` in `Script5.cpp`, 48d41f3e5d
- risk 15: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetPlayerHealth` in `Script3.cpp`, 8dfd11e014
- risk 15: `CRunningScript::ProcessCommands500To599`, `CRunningScript::PrintWithNumberBigQ` in `Script3.cpp`, ab3b2a15bf
- risk 15: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCarHealth` in `Script3.cpp`, d687206d0c
- risk 15: `CRunningScript::PlayerInAreaCheckCommand`, `JudgePlayerInAreaCommand` in `Script5Area.cpp`, 3e7e7411e4
- risk 15: `CRunningScript::CharInAreaCheckCommand`, `JudgeCharInAreaCommand` in `Script5Area.cpp`, 49be24b8e8
- risk 15: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CharWanderDir` in `ScriptCommands100.cpp`, 3e2eff008f
- risk 15: `CRunningScript::ProcessCommands200To299`, `CRunningScript::GiveRemoteControlledCarToPlayer` in `ScriptCommands200.cpp`, 0f7d120b62
- risk 14: `CRunningScript::ProcessCommands100To199`, `CRunningScript::SetCharCoordinates` in `ScriptCommands100.cpp`, ad9cdd1402
- risk 13: `CRunningScript::ProcessCommands900To999`, `LoadScriptTextures` in `Script4Commands900.cpp`, 5383392e82
- risk 13: `CRunningScript::ProcessCommands900To999`, `CRunningScript::RemoveTextureDictionary` in `Script4Commands900.cpp`, d70d9dacd7
- risk 13: `CTheScripts::AddToBuildingSwapArray`, `ChangeBuildingSwap` in `Script4World.cpp`, 4fe589d715
- risk 13: `CRunningScript::ProcessCommands100To199`, `CRunningScript::SetCarCruiseSpeed` in `ScriptCommands100.cpp`, 7ec68162a6
- risk 12: `CRunningScript::ProcessCommands600To699`, `CRunningScript::SwitchTaxiTimer` in `Script3Commands600.cpp`, 3a7724e707
- risk 12: `CRunningScript::ProcessCommands900To999`, `CRunningScript::SwapNearestBuildingModel` in `Script4Commands900.cpp`, 70cce63b73
- risk 12: `CRunningScript::ProcessCommands900To999`, `CRunningScript::PrintHelp` in `Script4Commands900.cpp`, 9c47eebf4a
- risk 12: `CRunningScript::ProcessCommands0To99`, `CRunningScript::IsPlayerInArea3D` in `ScriptCommands0.cpp`, d14fe0a632
- risk 12: `CRunningScript::ProcessCommands0To99`, `CRunningScript::IsPlayerInArea2D` in `ScriptCommands0.cpp`, d3e522d7ef
- risk 12: `CRunningScript::ProcessCommands100To199`, `CRunningScript::IsCarInArea2D` in `ScriptCommands100.cpp`, 4d516c3321
- risk 12: `CRunningScript::ProcessCommands100To199`, `CRunningScript::IsCharInArea3D` in `ScriptCommands100.cpp`, a6412c912e
- risk 12: `CRunningScript::ProcessCommands100To199`, `CRunningScript::IsCharInArea2D` in `ScriptCommands100.cpp`, c6e9905cb1
- risk 12: `CRunningScript::ProcessCommands100To199`, `CRunningScript::IsCarInArea3D` in `ScriptCommands100.cpp`, e9325d1fc3
- risk 11: `CRunningScript::ProcessCommands500To599`, `CRunningScript::StopCharLooking` in `Script3.cpp`, 12ef5c485f
- risk 11: `CRunningScript::ProcessCommands900To999`, `CRunningScript::SetObjectDynamic` in `Script4Commands900.cpp`, a3f97abfaa
- risk 11: `CRunningScript::PlayerInAngledAreaCheckCommand`, `JudgePlayerInAngledAreaCommand` in `Script5Area.cpp`, 7aa8d15c0f
- risk 11: `CRunningScript::LocateCharCarCommand`, `DecideCharCarByVehicle` in `Script5Locate.cpp`, 1c1fd68c76
- risk 11: `CRunningScript::LocateCharCommand`, `JudgeLocateCharCommand` in `Script5Locate.cpp`, 7143ce2bfd
- risk 11: `CRunningScript::LocateCharCharCommand`, `DecideCharCharByVehicle` in `Script5Locate.cpp`, 80653f1776
- risk 11: `CRunningScript::LocatePlayerCommand`, `JudgeLocatePlayerCommand` in `Script5Locate.cpp`, 809466cdd6
- risk 11: `CRunningScript::LocatePlayerCharCommand`, `DecidePlayerCharByVehicle` in `Script5Locate.cpp`, 9e8271b271
- risk 11: `CRunningScript::LocatePlayerCarCommand`, `DecidePlayerCarByVehicle` in `Script5Locate.cpp`, a76a2f3bf4
- risk 11: `CRunningScript::ProcessCommands200To299`, `TakePlayerOutOfVehicle` in `ScriptCommands200.cpp`, e0d4ba6653
- risk 11: `CRunningScript::ProcessCommands200To299`, `CRunningScript::StoreCarCharIsIn` in `ScriptCommands200.cpp`, f3fafda4a4
- risk 10: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCharTouchingObject` in `Script2.cpp`, 07f0d20868
- risk 10: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCharInZone` in `Script2.cpp`, 3a31278114
- risk 10: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsPlayerTouchingObject` in `Script2.cpp`, d737d18377
- risk 10: `CRunningScript::ProcessCommands400To499`, `CRunningScript::MarkObjectAsNoLongerNeeded` in `Script2Commands400.cpp`, 090713d4e9
- risk 10: `CRunningScript::ProcessCommands400To499`, `CRunningScript::GiveWeaponToChar` in `Script2Commands400.cpp`, b3e2aa2e69
- risk 10: `CRunningScript::ProcessCommands900To999`, `CRunningScript::RemoveParticleEffectsInArea` in `Script4Commands900.cpp`, 7fd7fd4c48
- risk 10: `CRunningScript::CarInAreaCheckCommand`, `JudgeCarInAreaCommand` in `Script5Area.cpp`, 98db07291b
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCharStaysInCurrentLevel` in `Script6.cpp`, 254131c03d
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCharIgnoreLevelTransitions` in `Script6.cpp`, 5a8aca6e1a
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCarCanBeDamaged` in `Script6.cpp`, 5f13e2fa34
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCarStaysInCurrentLevel` in `Script6.cpp`, 98ac148301
- risk 10: `CRunningScript::ProcessCommands0To99`, `PassArgumentToNewScript` in `ScriptCommands0.cpp`, 13597bf2da
- risk 10: `CRunningScript::ProcessCommands0To99`, `CRunningScript::SetPlayerCoordinates` in `ScriptCommands0.cpp`, 47038cdc25
- risk 10: `CRunningScript::ProcessCommands200To299`, `CRunningScript::StoreCarPlayerIsIn` in `ScriptCommands200.cpp`, 5f6f6f8327
- risk 9: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCarDeadInArea3D` in `Script2.cpp`, 66d62ca58e
- risk 9: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCarDeadInArea2D` in `Script2.cpp`, 799dc1bdd4
- risk 9: `CRunningScript::ProcessCommands400To499`, `LetPlayerStandStill` in `Script2Commands400.cpp`, 398503a73d
- risk 9: `CRunningScript::CarInAreaCheckCommand`, `RequireCarToStop` in `Script5Area.cpp`, 3bd0a92f0d
- risk 9: `CRunningScript::ProcessCommands1100To1199` in `Script6.cpp`, ae72dcd65e
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForContactPoint` in `Script2.cpp`, 1c6b496328
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::SwitchCarGenerator` in `Script2.cpp`, 27f409995b
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForObjectOld` in `Script2.cpp`, 2d91e6f052
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForCarOld` in `Script2.cpp`, 66ae64fefe
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::SetPlayerHeading` in `Script2.cpp`, 8aa8ea964f
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForObject` in `Script2.cpp`, 908b06b9b2
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::SetCharHeading` in `Script2.cpp`, bf9c0bd682
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForCharOld` in `Script2.cpp`, c95eb1b9c3
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjGuardArea` in `Script2Commands400.cpp`, 0609d4677d
- risk 8: `CRunningScript::ProcessCommands400To499` in `Script2Commands400.cpp`, 1998a4f24a
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjGuardSpot` in `Script2Commands400.cpp`, 19a01ba64a
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjGotoAreaOnFoot` in `Script2Commands400.cpp`, 1d320bd6b1
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjFleeCharOnFootTillSafe` in `Script2Commands400.cpp`, 2403d37f6c
- risk 8: `CRunningScript::ProcessCommands400To499`, `PutOnGroundIfNoHeight` in `Script2Commands400.cpp`, 33a178fdd8
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetObjectCoordinates` in `Script2Commands400.cpp`, 36d2926416
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjFleePlayerOnFootTillSafe` in `Script2Commands400.cpp`, 3b7e70770a
- risk 8: `CRunningScript::ProcessCommands400To499`, `TurnPedToCoord` in `Script2Commands400.cpp`, 5d865b45fd
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjKillPlayerOnFoot` in `Script2Commands400.cpp`, 6b34a09ed1
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjKillPlayerAnyMeans` in `Script2Commands400.cpp`, 88b9ff085b
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjKillCharAnyMeans` in `Script2Commands400.cpp`, 8f306652c7
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjFleePlayerOnFootAlways` in `Script2Commands400.cpp`, aa77088cf5
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjKillCharOnFoot` in `Script2Commands400.cpp`, b32392ba0b
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjFleeCharOnFootAlways` in `Script2Commands400.cpp`, bf10c5fea8
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjGotoCharOnFoot` in `Script2Commands400.cpp`, c89051b280
- risk 8: `CRunningScript::ProcessCommands400To499`, `FindCentreOfArea` in `Script2Commands400.cpp`, f9b2797302
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::GetCarHealth` in `Script3.cpp`, 63658bd573
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::LoadSpecialCharacter` in `Script3.cpp`, 77b47df752
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::ChangeCarColour` in `Script3.cpp`, 7f8e7fdae7
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharObjGotoCoordOnFoot` in `Script3.cpp`, 8de07ca11d
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetGarage` in `Script3.cpp`, 8df01d8f5b
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SwitchPedRoadsOff` in `Script3.cpp`, 9c8337f6be
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SwitchPedRoadsOn` in `Script3.cpp`, bb9a5ec99f
- risk 8: `CRunningScript::ProcessCommands500To599`, `CRunningScript::GetPlayerChar` in `Script3.cpp`, bc4ca37ea8
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::IsCharStopped` in `Script3Commands600.cpp`, 23070e44a7
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::SetCharObjGotoAreaAnyMeans` in `Script3Commands600.cpp`, 27e64bc42d
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::AddSpriteBlipForObject` in `Script3Commands600.cpp`, 391a15a74c
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::SetCanResprayCar` in `Script3Commands600.cpp`, 5ce028da5b
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::GetNumOfModelsKilledByPlayer` in `Script3Commands600.cpp`, 687ac619f8
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::SetCharOnlyDamagedByPlayer` in `Script3Commands600.cpp`, 80897cb82a
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::AddSpriteBlipForCar` in `Script3Commands600.cpp`, 9ae1f2fa5a
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::SetPlayerHeedThreats` in `Script3Commands600.cpp`, 9bb8a926ec
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::SetCarOnlyDamagedByPlayer` in `Script3Commands600.cpp`, ca8c1e79df
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::AddSpriteBlipForChar` in `Script3Commands600.cpp`, cb3a6c128b
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::GetNumberOfCarsCollectedByGarage` in `Script3Commands600.cpp`, d5624bb7c5
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::MessageWait` in `Script3Commands600.cpp`, fa00d3c8ae
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::BoatStop` in `Script3Commands700.cpp`, 0561c7a0b9
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::CreateMoneyPickup` in `Script3Commands700.cpp`, 131bf8a4cf
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::ActivateCrusherCrane` in `Script3Commands700.cpp`, 37a85be005
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::SetCharObjFollowCharInFormation` in `Script3Commands700.cpp`, 4a9b25a185
- risk 8: `CRunningScript::ProcessCommands700To799`, `PutPickupAboveGroundIfNoHeight` in `Script3Commands700.cpp`, 5a1a2b2fc2
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::IsCharInCharsGroup` in `Script3Commands700.cpp`, a2d7dfffa5
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::BoatGotoCoords` in `Script3Commands700.cpp`, a362eeb344
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::SetBoatCruiseSpeed` in `Script3Commands700.cpp`, c41558f1dc
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::CarGotoCoordinatesAccurate` in `Script3Commands700.cpp`, d894805935
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::IsCarInWater` in `Script3Commands700.cpp`, dbfa7e2f2e
- risk 8: `CRunningScript::SetGarageWithCarModel`, `CRunningScript::SetGarage`, `AddGarageInScriptArea` in `Script3Places.cpp`, 6f8f8a5087
- risk 8: `CRunningScript::SwitchPedRoadsOn`, `CRunningScript::SwitchPedRoadsOff`, `SwitchPedRoadsOffInScriptArea` in `Script3Places.cpp`, 75b573b26e
- risk 8: `CRunningScript::ArmCarWithBomb`, `CRunningScript::SetTaxiLights`, `GetCarOfScript` in `Script3Places.cpp`, b330057dbb
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::IsPointObscuredByAMissionEntity` in `Script4Commands900.cpp`, 2272b59aee
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set6PhoneMessages` in `Script4Commands900.cpp`, 2663a7b2b1
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set5PhoneMessages` in `Script4Commands900.cpp`, 39719015cb
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set6RepeatedPhoneMessages` in `Script4Commands900.cpp`, 902dd6b3a8
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set5RepeatedPhoneMessages` in `Script4Commands900.cpp`, e02d4418fd
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::GetAmmoInCharWeapon` in `Script6.cpp`, 14367ef4e6
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::GetAmmoInPlayerWeapon` in `Script6.cpp`, 433333cb41
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::ClearAreaOfChars` in `Script6.cpp`, 5e5ae2b4d2
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCharUsePednodeSeek` in `Script6.cpp`, 80e7efc693
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::LoadCollision` in `Script6.cpp`, 956fad7779
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetPlayerHooker` in `Script6.cpp`, c25a5c04fa
- risk 8: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CreateCar` in `ScriptCommands100.cpp`, 00cb9e38a4
- risk 8: `CRunningScript::ProcessCommands100To199` in `ScriptCommands100.cpp`, 2801244ff7
- risk 8: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CarGotoCoordinates` in `ScriptCommands100.cpp`, 7cbc2f38f6
- risk 8: `CRunningScript::ProcessCommands100To199`, `CRunningScript::IsPointOnScreen` in `ScriptCommands100.cpp`, e2789b3205
- risk 8: `CRunningScript::ProcessCommands200To299`, `CRunningScript::WarpPlayerFromCarToCoord` in `ScriptCommands200.cpp`, 50960f933e
- risk 8: `CRunningScript::ProcessCommands200To299`, `CRunningScript::SetCharObjNoObj` in `ScriptCommands200.cpp`, 8282ec771b
- risk 7: `UpdateMissionRetry`, `StartDelayBeforeRetry` in `Script.cpp`, 8b19325ce1
- risk 7: `CRunningScript::ProcessCommands400To499`, `CRunningScript::CreateCharAsPassenger` in `Script2Commands400.cpp`, d166c80fd4
- risk 7: `CRunningScript::ProcessCommands400To499`, `CRunningScript::IsCarInAirProper` in `Script2Commands400.cpp`, dd2427d5a5
- risk 7: `CRunningScript::ProcessCommands700To799` in `Script3Commands700.cpp`, 74fe809f32
- risk 7: `CRunningScript::ProcessCommands700To799`, `CheckCharDamagedByWeapon` in `Script3Commands700.cpp`, c05feee1b4
- risk 7: `CRunningScript::ProcessCommands900To999`, `MakeLowerCase` in `Script4Commands900.cpp`, 2a2745e950
- risk 7: `CRunningScript::CharInAreaCheckCommand`, `CheckIfCharInAreaIs3D` in `Script5Area.cpp`, 35cb2d9b7e
- risk 7: `CRunningScript::PlayerInAreaCheckCommand`, `CheckIfPlayerInAreaIs3D` in `Script5Area.cpp`, 3c0e1545b3
- risk 7: `CRunningScript::CarInAreaCheckCommand`, `CheckIfCarInAreaIs3D` in `Script5Area.cpp`, cdd398875a
- risk 7: `CTheScripts::AddPedsInAreaToCollective` in `Script5Collective.cpp`, 7707b01512
- risk 7: `CRunningScript::ProcessCommands100To199`, `CRunningScript::PrintBig` in `ScriptCommands100.cpp`, af65072240
- risk 7: `CRunningScript::ProcessCommands100To199`, `CRunningScript::GenerateRandomFloat` in `ScriptCommands100.cpp`, f1e2d16334
- risk 7: `CRunningScript::ProcessCommands200To299`, `CRunningScript::Andor` in `ScriptCommands200.cpp`, 457b0e3f15
- risk 7: `CRunningScript::ProcessCommands200To299`, `CRunningScript::CreateCharInsideCar` in `ScriptCommands200.cpp`, a1e965829d
- risk 6: `CRunningScript::GetCharHeading`, `CRunningScript::GetPlayerHeading`, `ReturnHeadingOfPed` in `Script2Long.cpp`, 17b6503374
- risk 6: `CRunningScript::ProcessCommands600To699` in `Script3Commands600.cpp`, 97bc5d8a4a
- risk 6: `CRunningScript::ProcessCommands600To699`, `IsTaxiModel` in `Script3Commands600.cpp`, 9cfe5bee39
- risk 6: `CRunningScript::ProcessCommands700To799`, `CheckShootingInArea` in `Script3Commands700.cpp`, 8dc4d05aaa
- risk 5: `CRunningScript::ProcessCommands300To399`, `CRunningScript::GetCharHeading` in `Script2.cpp`, af1f75dcfc
- risk 5: `CRunningScript::ProcessCommands300To399`, `CRunningScript::GetPlayerHeading` in `Script2.cpp`, ba6b923a07
- risk 5: `CRunningScript::ProcessCommands400To499`, `ActivateCraneOfScript` in `Script2Commands400.cpp`, 01f6f5d93d
- risk 5: `CRunningScript::ProcessCommands400To499`, `SelectWeaponOfPed` in `Script2Commands400.cpp`, 514fa44729
- risk 5: `CRunningScript::ProcessCommands400To499`, `SelectWeaponOfPlayer` in `Script2Commands400.cpp`, 8cede13131
- risk 5: `CRunningScript::ProcessCommands400To499`, `SwitchRoadsOnInArea` in `Script2Commands400.cpp`, d267e56286
- risk 5: `CRunningScript::ProcessCommands600To699`, `CRunningScript::CreateObjectNoOffset` in `Script3Commands600.cpp`, bb813a6be4
- risk 5: `CRunningScript::ProcessCommands700To799`, `SendCarToExactPlace` in `Script3Commands700.cpp`, 53a5898d05
- risk 5: `CRunningScript::ProcessCommands700To799`, `SendBoatTo` in `Script3Commands700.cpp`, 70848665c5
- risk 5: `IsRandomPedFree`, `IsLeaderOrFollower` in `Script3Commands700.cpp`, 87222e7086
- risk 5: `CRunningScript::ProcessCommands700To799`, `StopBoat` in `Script3Commands700.cpp`, d4cf4da846
- risk 5: `CRunningScript::ProcessCommands900To999`, `CRunningScript::GrabCatalinaHeli` in `Script4Commands900.cpp`, 189cad0424
- risk 5: `CRunningScript::ProcessCommands900To999`, `CRunningScript::StoreCarCharIsInNoSave` in `Script4Commands900.cpp`, d56ff1877a
- risk 5: `CRunningScript::ProcessCommands900To999`, `CRunningScript::StoreCarPlayerIsInNoSave` in `Script4Commands900.cpp`, ede06f0ce2
- risk 5: `CRunningScript::PlayerInAngledAreaCheckCommand`, `CheckIfPlayerInAngledAreaIs3D` in `Script5Area.cpp`, 04da25f4b6
- risk 5: `CRunningScript::PlayerInAreaCheckCommand`, `RequirePlayerToStop` in `Script5Area.cpp`, 0a6f42ce30
- risk 5: `CRunningScript::PlayerInAngledAreaCheckCommand`, `RequirePlayerInAngledAreaToStop` in `Script5Area.cpp`, a516349a65
- risk 5: `CRunningScript::CharInAreaCheckCommand`, `RequireCharToStop` in `Script5Area.cpp`, d26db811c2
- risk 5: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCarTraction` in `Script6.cpp`, c04c4e6c9a
- risk 5: `CRunningScript::ProcessCommands200To299`, `CRunningScript::MissionHasFinished` in `ScriptCommands200.cpp`, 73b196b973
- risk 5: `CRunningScript::ProcessCommands200To299`, `CRunningScript::IsCharInCar` in `ScriptCommands200.cpp`, 8f7f66f404
- risk 5: `CRunningScript::ProcessCommands200To299`, `CRunningScript::IsCharInModel` in `ScriptCommands200.cpp`, c0c8dddcbf
- risk 4: `CRunningScript::ProcessCommands0To99`, `CRunningScript::GotoIfTrue` in `ScriptCommands0.cpp`, 6075fd0056
- risk 3: `CRunningScript::SetCarRamCar`, `CRunningScript::SetCarBlockCar`, `GetVehicleOfParam` in `Script4PedsAndCars.cpp`, 48f2692cf5
- risk 3: `CRunningScript::WarpPlayerIntoCar`, `CRunningScript::WarpCharIntoCar`, `WarpIntoCarOfScript` in `Script4PedsAndCars.cpp`, c0252f5909
- risk 2: `CTheScripts::AddToBuildingSwapArray`, `FindBuildingSwap` in `Script4World.cpp`, 63803dc344
- risk 1: `CRunningScript::ProcessCommands900To999`, `IsHelpTextSkippedWithMouse` in `Script4Commands900.cpp`, 5d6a79f552
- risk 0: `FindBuildingSwap`, `ChangeBuildingSwap` in `BuildingSwap.cpp`, 8e7dc193c6
- risk 0: `FindBuildingSwap`, `ChangeBuildingSwap` in `Script4World.cpp`, 8e7dc193c6
- risk 0: `ReturnBlipOfNormalSize`, `CreateAudioScriptObject`, `TurnPedToHeading`, `CRunningScript::AddOneOffSound` in `Script2.cpp`, 685bf5e918
- risk 0: `ReturnBlipOfNormalSize`, `CreateAudioScriptObject`, `TurnPedToHeading`, `CRunningScript::AddOneOffSound` in `Script2Long.cpp`, 685bf5e918
- risk 0: `CleanUpAfterMission`, `KeepPlayerSafeForNow`, `IsPlayerKeptSafe`, `ChooseKindOfServicePed` in `Script2Commands400.cpp`, 60e512981f
- risk 0: `CleanUpAfterMission`, `KeepPlayerSafeForNow`, `IsPlayerKeptSafe`, `ChooseKindOfServicePed` in `Script2Commands400Long.cpp`, 60e512981f
- risk 0: `ReturnSpriteBlip`, `CRunningScript::CreateObjectNoOffset`, `CRunningScript::SetCharObjGotoAreaAnyMeans`, `CRunningScript::SwitchTaxiTimer` in `Script3Commands600.cpp`, e1ead55737
- risk 0: `ReturnSpriteBlip`, `CRunningScript::CreateObjectNoOffset`, `CRunningScript::SetCharObjGotoAreaAnyMeans`, `CRunningScript::SwitchTaxiTimer` in `Script3Commands600Long.cpp`, e1ead55737
- risk 0: `CheckForProjectileInArea`, `CheckCarDamagedByWeapon`, `CheckShootingInArea`, `IsEntityOnScreen` in `Script3Commands700.cpp`, f2fa989ffa
- risk 0: `CheckForProjectileInArea`, `CheckCarDamagedByWeapon`, `CheckShootingInArea`, `IsEntityOnScreen` in `Script3Commands700Helpers.cpp`, f2fa989ffa
- risk 0: `IsPedActive`, `IsPedAtOtherHeight`, `IsLeaderOrFollower`, `IsRandomPedFree` in `Script3Commands700.cpp`, 6b668ab586
- risk 0: `IsPedActive`, `IsPedAtOtherHeight`, `IsLeaderOrFollower`, `IsRandomPedFree` in `Script3Commands700Long.cpp`, 6b668ab586
- risk 0: `FindClosestEntity`, `SwapIfReversed`, `IsHelpTextSkippedWithMouse`, `CRunningScript::CreateRandomCarForCarPark` in `Script4Commands900.cpp`, 4230af39e3
- risk 0: `FindClosestEntity`, `SwapIfReversed`, `IsHelpTextSkippedWithMouse`, `CRunningScript::CreateRandomCarForCarPark` in `Script4Commands900Long.cpp`, 4230af39e3
- risk 0: `SaveVariableSpace`, `SaveSizesOfScripts`, `CountRunningScripts`, `SaveRunningScripts` in `Script5.cpp`, e720057ef8
- risk 0: `SaveVariableSpace`, `SaveSizesOfScripts`, `CountRunningScripts`, `SaveRunningScripts` in `Script5Save.cpp`, e720057ef8
- risk 0: `CheckIfPlayerInAreaIs3D`, `JudgePlayerInAreaCommand`, `RequirePlayerToStop`, `CheckIfPlayerInAngledAreaIs3D` in `Script5Area.cpp`, 567c2417ed
- risk 0: `CheckIfPlayerInAreaIs3D`, `JudgePlayerInAreaCommand`, `RequirePlayerToStop`, `CheckIfPlayerInAngledAreaIs3D` in `Script5AreaChecks.cpp`, 567c2417ed
- risk 0: `JudgeLocatePlayerCommand`, `JudgeLocateCharCommand` in `Script5Locate.cpp`, 9c7bddb0fa
- risk 0: `JudgeLocatePlayerCommand`, `JudgeLocateCharCommand` in `Script5LocateJudge.cpp`, 9c7bddb0fa
- risk 0: `CRunningScript::ClearAreaOfChars`, `CRunningScript::LoadAndLaunchMissionInternal`, `CRunningScript::SetCarTraction`, `CRunningScript::SetPlayerHooker` in `Script6.cpp`, 893ab6e98a
- risk 0: `CRunningScript::ClearAreaOfChars`, `CRunningScript::LoadAndLaunchMissionInternal`, `CRunningScript::SetCarTraction`, `CRunningScript::SetPlayerHooker` in `Script6Long.cpp`, 893ab6e98a
- risk 0: `CRunningScript::SetPlayerCoordinates`, `CRunningScript::IsPlayerInArea3D`, `CRunningScript::IsPlayerInArea2D`, `CRunningScript::GotoIfTrue` in `ScriptCommands0.cpp`, d553f1039e
- risk 0: `CRunningScript::SetPlayerCoordinates`, `CRunningScript::IsPlayerInArea3D`, `CRunningScript::IsPlayerInArea2D`, `CRunningScript::GotoIfTrue` in `ScriptCommands0Long.cpp`, d553f1039e
- risk 0: `CleanUpAfterMission`, `LeaveVehicle`, `FindVehicleOfPed`, `CRunningScript::SetCarCoordinates` in `ScriptCommands100.cpp`, df8c38869b
- risk 0: `CleanUpAfterMission`, `LeaveVehicle`, `FindVehicleOfPed`, `CRunningScript::SetCarCoordinates` in `ScriptCommands100Long.cpp`, df8c38869b
- risk 0: `CleanUpAfterMission`, `PutOnGroundIfNoHeight`, `StoreMissionVehicle`, `StoreVehicle` in `ScriptCommands200.cpp`, 1d2e89d12e
- risk 0: `CleanUpAfterMission`, `PutOnGroundIfNoHeight`, `StoreMissionVehicle`, `StoreVehicle` in `ScriptCommands200Long.cpp`, 1d2e89d12e

## 2. What the city looks like

Drive round each island by day and by night, in rain and fog. Look at lights, shadows, reflections, water, signs that move, the stadium's text, and at things that appear late or vanish.

- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `Lines.cpp`, ae74888928, compared only by eye
- risk 37: `FindLightState`, `CEntity::ProcessLightsForEntity` in `EntityLights.cpp`, 658f1292f8, compared only by eye
- risk 35: `ConnectNeighbours`, `ConnectTile` in `WaterLevel.cpp`, 7b828e09af, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `ShadowsEntity.cpp`, d16f0000dc, compared only by eye
- risk 27: `PreRenderBuilding`, `StoreLampPostShadow`, `CShadows::StoreShadowForPole` in `ShadowsEntity.cpp`, 54dab20eac, compared only by eye
- risk 27: `RenderSmallSector`, `CWaterLevel::RenderSmallSectors` in `WaterLevelRender.cpp`, 40bf86e97c, compared only by eye
- risk 26: `RenderSmallSector`, `CWaterLevel::RenderOneWavySector` in `WaterLevelRender.cpp`, 290c6dd04f, compared only by eye
- risk 26: `RenderSmallSector`, `CWaterLevel::RenderOneWavySector` in `WaterLevelWaves.cpp`, 290c6dd04f, compared only by eye
- risk 24: `CWaterLevel::RemoveIsolatedWater`, `ClearConnectedBlocks` in `WaterLevel.cpp`, 89ffd9c6d8, compared only by eye
- risk 23: `CEntity::ProcessLightsForEntity`, `FlashLight` in `Coronas.cpp`, 9fed38d7f2
- risk 20: `CWaterLevel::RemoveIsolatedWater`, `IsIsolatedWater` in `WaterLevel.cpp`, 0c64d1ad51, compared only by eye
- risk 16: `FindLightState`, `FlashLightAtNight` in `EntityLights.cpp`, cf0f02b44c
- risk 14: `CShadows::CastShadowEntity`, `PrintShadowEntity` in `ShadowsCast.cpp`, 6a631001a2
- risk 13: `CEntity::ProcessLightsForEntity`, `FlickerAtRandom` in `Coronas.cpp`, d51d3d5db7
- risk 11: `SetupMissingEntity`, `RequestModel` in `RendererVisibility.cpp`, ce76c1e02b
- risk 10: `CRenderer::SetupEntityVisibility`, `SetupMissingEntity` in `RendererVisibility.cpp`, ab63c721df
- risk 6: `CEntity::ProcessLightsForEntity`, `IsNight` in `Coronas.cpp`, 20c110535a
- risk 5: `ConnectTile`, `IsWestTileConnected` in `WaterLevel.cpp`, 76c6569509
- risk 4: `IsBuildingSwitchedOff` in `RendererEntity.cpp`, ca1602b61f
- risk 4: `CRenderer::SetupEntityVisibility`, `SetupLoadedEntity` in `RendererVisibility.cpp`, 9a010ae106
- risk 3: `IsObjectOrVehicleSwitchedOff` in `RendererEntity.cpp`, 8498849a32
- risk 2: `CRenderer::SetupEntityVisibility`, `SetupFadingEntity` in `RendererVisibility.cpp`, 623792df1e
- risk 0: `AddLightPoint`, `ShinesOnlyInFog` in `EntityLights.cpp`, 1ac2223dbb
- risk 0: `IsWaterPointInsideMap`, `LoadWaterTexture`, `IsWaterPointBlocked`, `CWaterLevel::Initialise` in `WaterLevel.cpp`, 1cd1eff887
- risk 0: `IsWaterPointInsideMap`, `LoadWaterTexture`, `IsWaterPointBlocked`, `CWaterLevel::Initialise` in `WaterLevelLoad.cpp`, 1cd1eff887

## 3. Loading, and time

Start a new game, load a saved one, start again without leaving, and drive from island to island at full speed. Let a whole day pass.

- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `Debug.cpp`, ae74888928, compared only by eye
- risk 28: `CCullZone::DoThoroughLineTest`, `IsBlockedByOther` in `ZoneCullTest.cpp`, e4104d8d81, compared only by eye
- risk 23: `ChooseGangsOfZone`, `AddGangIf` in `StreamingTraffic.cpp`, 5ad911311f
- risk 20: `CAnimViewer::Update`, `CreateTarget` in `AnimViewer.cpp`, ed44ab8a1a
- risk 20: `CGame::InitialiseWhenRestarting`, `LoadGameOrRestart` in `GameStart.cpp`, 694a338b0c
- risk 20: `SaveINISettings`, `SaveCustomFrontendOptions` in `re3.cpp`, c2fe2f489d
- risk 17: `CAnimViewer::Update`, `AnimateTargetPedCol` in `AnimViewer.cpp`, 4df0257d1d
- risk 17: `CAnimViewer::Update`, `SetUpAnimGroup` in `AnimViewer.cpp`, b31cbf96f3
- risk 17: `SaveINISettings`, `SaveScreenSettings` in `re3.cpp`, d70a8dbd0b
- risk 15: `CStreaming::LoadCdDirectory`, `AddTxdToCdChain` in `Streaming.cpp`, a7aa2f834d, compared only by eye
- risk 11: `CPlayerInfo::FindClosestCarSectorList`, `CPlayerInfo::EvaluateCarPosition` in `PlayerInfo.cpp`, dfe3b2348b
- risk 9: `CStreaming::DeleteFarAwayRwObjects`, `DeleteFarAwayRwObjectsInRow` in `StreamingDelete.cpp`, 4835e9311b
- risk 7: `CStreaming::DeleteFarAwayRwObjects`, `DeleteFarAwayRwObjectsInColumn` in `StreamingDelete.cpp`, 01dcc3dab3
- risk 5: `CAnimViewer::Update`, `ChooseLaterAnim` in `AnimViewer.cpp`, fb1ee7b247
- risk 5: `LoadINISettings`, `LoadCustomFrontendOptions` in `re3.cpp`, 1bf840e734
- risk 4: `CCullZones::DoVisibilityTestCullZone`, `AddHiddenTreadables` in `ZoneCullIndices.cpp`, c279c6bf0f
- risk 4: `LoadCustomFrontendOptions`, `LoadCustomFrontendOption` in `re3.cpp`, 832c45d5a2
- risk 2: `CStreaming::DeleteRwObjectsBehindCamera`, `DeleteRwObjectsNorthOrSouth` in `StreamingDelete.cpp`, eb121b0360
- risk 2: `CStreaming::DeleteRwObjectsBehindCamera`, `DeleteRwObjectsWestOrEast` in `StreamingDelete.cpp`, ff17199397
- risk 2: `CStreaming::ProcessLoadingChannel`, `IsVehicleTooMany` in `StreamingLoad.cpp`, 82ff95be22
- risk 1: `DeleteRwObjectsNorthOrSouth`, `DeleteNotInFrustumColumnByColumn` in `StreamingDelete.cpp`, 53545c7c31
- risk 1: `DeleteRwObjectsNorthOrSouth`, `DeleteBehindCameraColumnByColumn` in `StreamingDelete.cpp`, 7d0560e872
- risk 1: `DeleteRwObjectsWestOrEast`, `DeleteBehindCameraRowByRow` in `StreamingDelete.cpp`, 9c31d138cf
- risk 1: `DeleteRwObjectsWestOrEast`, `DeleteNotInFrustumRowByRow` in `StreamingDelete.cpp`, b4465c16c9
- risk 0: `ClearPlayers`, `InitScriptObjects`, `StartScript`, `CGame::ReInitGameObjectVariables` in `GameRestart.cpp`, 778f8ba0a5
- risk 0: `ClearPlayers`, `InitScriptObjects`, `StartScript`, `CGame::ReInitGameObjectVariables` in `GameStart.cpp`, 778f8ba0a5
- risk 0: `FinishModel`, `StartLoadOfVehicle`, `IsSmallSimpleModel`, `AddModelToLoadedList` in `StreamingConvert.cpp`, b0c1481d91
- risk 0: `FinishModel`, `StartLoadOfVehicle`, `IsSmallSimpleModel`, `AddModelToLoadedList` in `StreamingConvertObject.cpp`, b0c1481d91
- risk 0: `MustFileWait` in `StreamingRequest.cpp`, f0364cb2e2
- risk 0: `SkipToNextSurface`, `SkipField` in `SurfaceTable.cpp`, eca1dc7ec8
- risk 0: `SkipToNextSurface`, `SkipField` in `SurfaceTableRead.cpp`, eca1dc7ec8
- risk 0: `IsBlockedByOther`, `CCullZone::DoThoroughLineTest`, `CCullZone::TestEntityVisibilityFromCullZone` in `ZoneCullTest.cpp`, 265b12fe8a
- risk 0: `IsBlockedByOther`, `CCullZone::DoThoroughLineTest`, `CCullZone::TestEntityVisibilityFromCullZone` in `ZoneCullVisibility.cpp`, 265b12fe8a

## 4. Where people and cars go

Follow a car and somebody on foot for a few minutes on each island. Let a mission's car drive to its goal.

- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `PathDisplay.cpp`, ae74888928, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `PathSwitch.cpp`, 1744d3250c, compared only by eye
- risk 25: `CCarCtrl::GenerateOneEmergencyServicesCar`, `CCarCtrl::GenerateOneRandomCar`, `CPathFind::NewGenerateCarCreationCoors` in `PathNodes.cpp`, f631277fb2, compared only by eye
- risk 25: `CPathFind::GeneratePedCreationCoors`, `CPopulation::AddToPopulation` in `PathNodes.cpp`, 0be1b5d073, compared only by eye
- risk 18: `CSceneEdit::PlayBack`, `DriveMovieActorToPosition` in `SceneEditPlay.cpp`, 00393b8a49
- risk 10: `CSceneEdit::ProcessCommand`, `CancelFleeOnCircle` in `SceneEdit.cpp`, d56f7e27dd
- risk 6: `CSceneEdit::ProcessCommand`, `PlaceGotoPosition` in `SceneEdit.cpp`, e83593b0ab
- risk 4: `CSceneEdit::ProcessCommand`, `PlaceMovedVehicle` in `SceneEdit.cpp`, eea9f32141
- risk 1: `CPathFind::NewGenerateCarCreationCoors`, `GeneratesPlaceOnLink` in `PathNodes.cpp`, f91ad9850f
- risk 1: `CPedPath::AddBlockade`, `BlockNodeUnderEntity` in `PathPedRoute.cpp`, 1b9525a2f8
- risk 0: `IsCarOrBoat`, `NextValidModelId`, `ProcessGetOutCommand`, `ProcessGetInCommand` in `SceneEdit.cpp`, ce5bd7dc83
- risk 0: `IsCarOrBoat`, `NextValidModelId`, `ProcessGetOutCommand`, `ProcessGetInCommand` in `SceneEditHelpers.cpp`, ce5bd7dc83
- risk 0: `IsGoingToCoords`, `CreateMovieActor`, `CreateMovieVehicle`, `DriveMovieActorToPosition` in `SceneEditPlay.cpp`, a86e2ae7f1
- risk 0: `IsGoingToCoords`, `CreateMovieActor`, `CreateMovieVehicle`, `DriveMovieActorToPosition` in `SceneEditPlayHelpers.cpp`, a86e2ae7f1

## 5. Bumping into things, fire, explosions

Walk and drive into walls, stairs, slopes, fences and other cars, shoot at them from far and near, set people and cars on fire, and blow several cars up at once.

- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `CollisionDraw.cpp`, ae74888928, compared only by eye
- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `WorldExplosion.cpp`, c328cb3127, compared only by eye
- risk 20: `CWorld::ShutDown`, `FlushListsOfSector` in `World.cpp`, 63266937a0
- risk 10: `CCollision::ProcessVerticalLine`, `IsSurfaceIgnored` in `CollisionVertical.cpp`, 49a853dd2e
- risk 4: `CrossesSideOfBox`, `CrossesBoxYZ` in `CollisionTestLine.cpp`, fbbd234d4d
- risk 3: `CCollision::TestLineOfSight`, `TestLineAgainstParts` in `CollisionTestLine.cpp`, e236b24202

## 6. Garages

Save in all three hide-outs with cars in the garage, use Pay 'n' Spray with and without stars, all three bomb shops, and bring cars to the lists of wanted cars.

- risk 43: `CGarage::Update`, `CGarage::UpdatePaintShop` in `Garages.cpp`, f4dd21c46b, compared only by eye
- risk 41: `ExplainBomb`, `TellHowToArm` in `GaragesPlayer.cpp`, 05e2eeadf1, compared only by eye
- risk 39: `CGarage::Update`, `CGarage::UpdateGarageForOneModel` in `Garages.cpp`, 9128a8a39e, compared only by eye
- risk 35: `CGarage::Update`, `CGarage::UpdateGarageForCarList` in `Garages.cpp`, a00d3982f0, compared only by eye
- risk 29: `CGarage::UpdateGarageThatKeepsCar`, `CGarage::UpdateGarageForMissionCar`, `IsTargetBroughtBack` in `GaragesCars.cpp`, 8077786c37, compared only by eye
- risk 27: `CGarage::Update`, `CGarage::UpdateGarageThatKeepsCar` in `Garages.cpp`, a3d007e175, compared only by eye
- risk 27: `CGarage::Update`, `CGarage::UpdateCarCrusher` in `Garages.cpp`, b97f6272be, compared only by eye
- risk 26: `CloseGarageForModel`, `CGarage::UpdateGarageForCarList`, `IsPlayerFurtherAwayThan` in `GaragesCars.cpp`, 872a0363b3, compared only by eye
- risk 23: `CGarage::Update`, `CGarage::UpdateMissionGarage` in `Garages.cpp`, dfa5afa5a2, compared only by eye
- risk 23: `CGarage::UpdatePaintShop`, `SprayPaint` in `GaragesPlayer.cpp`, e9b22cd136, compared only by eye
- risk 23: `CGarage::UpdateGarageToLeave`, `CGarage::UpdateGarageOpenedByScript`, `CGarage::UpdateGarageMovedByScript`, `MoveDoorUp` in `GaragesScript.cpp`, fc56fd45f0
- risk 19: `CGarage::UpdateGarageToLeave`, `CGarage::UpdateGarageMovedByScript`, `MoveDoorDown` in `GaragesScript.cpp`, c646cfc579
- risk 8: `CGarage::RestoreCarsForThisHideout`, `RestoreStoredCars` in `GaragesSave.cpp`, d2a89fc917
- risk 0: `CheckFirstDoor`, `CheckSecondDoor`, `CGarage::RefreshDoorPointers` in `GaragesDoorPointers.cpp`, 5964b3f0ed
- risk 0: `CheckFirstDoor`, `CheckSecondDoor`, `CGarage::RefreshDoorPointers` in `GaragesDoors.cpp`, 5964b3f0ed

## 7. Menus and keys

Go through every page of the menu with keyboard, mouse and controller, change keys and every option, load, save and delete a game, look at the map and the statistics. Try a few cheats.

- risk 41: `CPad::GetCarGunFired`, `CPad::CarGunJustDown`, `IsGunButton` in `PadCar.cpp`, 923b78151b, compared only by eye
- risk 41: `CPad::GetExitVehicle`, `CPad::ExitVehicleJustDown`, `IsExitButton` in `PadCar.cpp`, fb32231e93, compared only by eye
- risk 30: `CPad::GetPedWalkLeftRight`, `CPad::GetPedWalkUpDown`, `CPad::GetAnalogueUpDown`, `WalkWith` in `PadOnFoot.cpp`, ec43b467c2
- risk 29: `CPad::GetCarGunUpDown`, `CPad::GetCarGunLeftRight`, `TurnGunWith` in `PadCar.cpp`, 69d676fdf2
- risk 27: `CPad::GetBrake`, `CPad::GetAccelerate`, `PressPedal` in `PadCar.cpp`, ebf8061ad2
- risk 24: `CPad::GetSteeringLeftRight`, `CPad::GetSteeringUpDown`, `SteerWith` in `PadCar.cpp`, d9d134c17d
- risk 20: `CControllerConfigManager::LoadSettings`, `CheckForOldSettingsFile` in `ControllerConfig.cpp`, 4d011a9b8d
- risk 12: `EditNavigationKeys`, `TakeKeyIfDown` in `PadEdit.cpp`, 34f9c07e29
- risk 11: `CControllerConfigManager::LoadSettings`, `SetDefaultVehicleFireWeapon` in `ControllerConfig.cpp`, dd4a9cd0a7
- risk 11: `EditPadOperatorKeys` in `PadEdit.cpp`, 4c34d299a5
- risk 11: `EditPadDigitKeys` in `PadEdit.cpp`, 648f15b0c2
- risk 11: `EditHighPadDigitKeys` in `PadEdit.cpp`, aa8ff4274f
- risk 10: `EditAltAndWinKeys` in `PadEdit.cpp`, 20e40b3c99
- risk 10: `EditModifierKeys` in `PadEdit.cpp`, 2df7e7b7ec
- risk 10: `EditArrowKeys` in `PadEdit.cpp`, 99023064c9
- risk 10: `EditShiftAndCtrlKeys` in `PadEdit.cpp`, ba4c357c90
- risk 5: `CControllerConfigManager::LoadSettings`, `IsSkippedAction` in `ControllerConfig.cpp`, 1d13d12461
- risk 1: `CControllerConfigManager::GetJoyButtonJustDown`, `IsJoyButtonJustDown` in `ControllerConfig.cpp`, b7f765b66e
- risk 0: `CControllerConfigManager::GetActionType` in `ControllerActionType.cpp`, 06885e6411
- risk 0: `CControllerConfigManager::GetActionType` in `ControllerConfigConflicts.cpp`, 06885e6411
- risk 0: `SetGicButton`, `SetFaceButton`, `PressPadButton`, `CControllerConfigManager::UpdateJoyInConfigMenus_ButtonDown` in `ControllerButtons.cpp`, 057c94fe23
- risk 0: `SetGicButton`, `SetFaceButton`, `PressPadButton`, `CControllerConfigManager::UpdateJoyInConfigMenus_ButtonDown` in `ControllerMenuButtons.cpp`, 057c94fe23
- risk 0: `CControllerConfigManager::SaveSettings`, `CheckForOldSettingsFile`, `SetDefaultVehicleFireWeapon`, `IsSkippedAction` in `ControllerConfig.cpp`, d443ec8538
- risk 0: `CControllerConfigManager::SaveSettings`, `CheckForOldSettingsFile`, `SetDefaultVehicleFireWeapon`, `IsSkippedAction` in `ControllerSettingsFile.cpp`, d443ec8538
- risk 0: `CControllerConfigManager::GetIsKeyboardKeyDown` in `ControllerKeyDown.cpp`, 6a491989cb
- risk 0: `CControllerConfigManager::GetIsKeyboardKeyDown` in `ControllerKeys.cpp`, 6a491989cb
- risk 0: `IsKeyACharacter`, `CControllerConfigManager::GetControllerSettingTextKeyBoard` in `ControllerText.cpp`, 57deb91c31
- risk 0: `IsKeyACharacter`, `CControllerConfigManager::GetControllerSettingTextKeyBoard` in `ControllerTextKeyboard.cpp`, 57deb91c31
- risk 0: `CMousePointerStateHelper::GetMouseSetUp`, `FindMouseDirections`, `SetMouseWheel`, `CPad::UpdateMouse` in `PadMouse.cpp`, d1a83cab8b
- risk 0: `CMousePointerStateHelper::GetMouseSetUp`, `FindMouseDirections`, `SetMouseWheel`, `CPad::UpdateMouse` in `PadRead.cpp`, d1a83cab8b

## 8. Smoke, sparks, water

Look at smoke, steam, sparks, blood, rain, skid marks and flying paper, by day and by night, and use the fire engine's water cannon.

- risk 39: `RenderParticle`, `RenderParticleSystem` in `ParticleRender.cpp`, 02a09ef99b, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `SpecialFXMarkers.cpp`, d16f0000dc, compared only by eye
- risk 29: `SplashToAllSidesOfCar`, `SplashAtSideOfCar` in `ParticleObjectSplash.cpp`, 3b16fe56c0, compared only by eye
- risk 27: `PlaceCarMarker`, `PlacePedMarker`, `PlaceObjectMarker`, `C3dMarkers::PlaceMarker` in `SpecialFXMarkers.cpp`, a80ba4e9d8, compared only by eye
- risk 23: `CMBlur::CreateImmediateModeData`, `SetVertexDepth` in `MBlur.cpp`, e1058eb56e
- risk 23: `CParticle::Update`, `FadesAway` in `ParticleUpdate.cpp`, 18d6cb8b15, compared only by eye
- risk 23: `SplashWheelWater`, `AddRainSplash` in `ParticleUpdate.cpp`, a9f583a1c7
- risk 20: `CMBlur::CreateImmediateModeData`, `SetVertices` in `MBlur.cpp`, 0b5633d5dd
- risk 18: `CParticle::AddParticle`, `FindGroundOfParticle` in `ParticleAdd.cpp`, 6968e8887d, compared only by eye
- risk 17: `SplashRaindrop` in `ParticleUpdate.cpp`, 6b12227e0c
- risk 16: `CParticle::AddParticle`, `FindGroundForBump` in `ParticleAdd.cpp`, 8789a411a9, compared only by eye
- risk 7: `CParticle::AddParticle`, `MustSkipSmokeOrDust` in `ParticleAdd.cpp`, 3a1165e882
- risk 7: `RenderParticleSystem`, `IsParticleSmallEnough` in `ParticleRender.cpp`, 40e8988bdf
- risk 2: `CWaterCannon::PushPeds`, `PushPedsInBox` in `WaterCannon.cpp`, a59b959b88

## 9. Sound

Listen to every radio station and change it, to engines, sirens, horns, steps, shots, crashes, people who speak, the police radio, rain and thunder, the sound in the menu, and a mission's speech.

- risk 38: `cSampleManager::StartStreamedFile`, `OpenAndStartFromPosition` in `sampman_oal.cpp`, d0d1c49f8d, compared only by eye
- risk 35: `cMusicManager::DisplayRadioStationName`, `FindStationName` in `RadioDisplay.cpp`, d5d53787dc, compared only by eye
- risk 34: `cAudioManager::ProcessPedOneShots`, `QueueOtherStereoSide` in `AudioLogicPed.cpp`, 558fa7ef9f, compared only by eye
- risk 29: `cAudioManager::AddPlayerCarSample`, `PlayPlayersCesna`, `cAudioManager::ProcessCesna`, `PlayFingerOffAccel` in `AudioLogicVehicleEngine.cpp`, 67f7d6fa0e, compared only by eye
- risk 28: `cAudioManager::ProcessGarages`, `cAudioManager::QueueMovingGarageSound` in `AudioLogicWorld.cpp`, d471e2892f, compared only by eye
- risk 24: `cAudioManager::ProcessMissionAudio`, `WaitForMissionAudio` in `AudioLogicMission.cpp`, 3fc341c264, compared only by eye
- risk 24: `cSampleManager::LoadPedComment`, `MayPedsTalk` in `SampleBanks.cpp`, 4ab8f6e6ee, compared only by eye
- risk 21: `cAudioManager::ProcessPlayersVehicleEngine`, `PrepareAccelChannel` in `AudioLogicVehicleEngine.cpp`, 424fca69fe, compared only by eye
- risk 21: `cAudioManager::PlaySuspectLastSeen` in `PolRadio.cpp`, 254dacb9cd, compared only by eye
- risk 21: `cAudioManager::SetupCrimeReport`, `AddPlaceInZone` in `PolRadio.cpp`, 6417f1a59b, compared only by eye
- risk 20: `cAudioManager::ProcessMissionAudio`, `UpdatePoliceMissionAudio` in `AudioLogicMission.cpp`, efb9a1d8c5
- risk 20: `cAudioManager::ProcessMissionAudio`, `StartMissionAudio` in `AudioLogicMission.cpp`, f402f495cb
- risk 19: `cMusicManager::ServiceGameMode`, `SwitchToMP3Player` in `MusicInGame.cpp`, 65ded953ee
- risk 19: `cMusicManager::DisplayRadioStationName`, `FindStationToShow` in `RadioDisplay.cpp`, 9d1dba3643, compared only by eye
- risk 18: `MustStopCruising`, `cAudioManager::ProcessPlayersVehicleEngine` in `AudioLogicVehicleEngine.cpp`, f6b52c424c
- risk 17: `CStream::Update`, `RestartTrack` in `StreamPlayback.cpp`, d3d0ecd5cd
- risk 16: `cAudioManager::ProcessActiveQueues`, `CountFramesToPlay` in `AudioActive.cpp`, 3255dd6ba8, compared only by eye
- risk 16: `CStream::Update`, `ReadBufferCounts` in `StreamPlayback.cpp`, a9c7e80475, compared only by eye
- risk 15: `cAudioManager::ProcessSawMillLoop`, `cAudioManager::ProcessShopLoop`, `cAudioManager::ProcessPlaceLoop` in `AudioLogicScriptPlaces.cpp`, b3c0a70c89
- risk 15: `CStream::Open`, `IsFileOpen` in `stream.cpp`, 48cce6a0d1, compared only by eye
- risk 14: `cAudioManager::ProcessSpecial`, `UpdatePlayersVehicleSound` in `AudioLogicVehicle.cpp`, 51c404f644
- risk 14: `cAudioManager::ProcessBridge`, `PlayBridgeSounds` in `AudioLogicWorld.cpp`, 32de2b4efc
- risk 13: `cAudioManager::ProcessJumbo`, `ProcessJumboOnApproach` in `AudioLogicAircraft.cpp`, cdfa2c989a
- risk 13: `CStream::Open`, `CopyFilename` in `stream.cpp`, 41025116c3
- risk 11: `cAudioManager::ServicePoliceRadioChannel`, `FinishMissionAudio` in `PolRadioChannel.cpp`, a3098e0010
- risk 11: `cAudioManager::SetupSuspectLastSeenReport`, `ReportCarColour` in `PolRadioSuspect.cpp`, 79cfe7d4c8
- risk 9: `cAudioManager::ProcessJumbo`, `ProcessJumboBeforeTakeOff` in `AudioLogicAircraft.cpp`, 055b9546d4
- risk 9: `cMusicManager::GetRadioInCar`, `GetStationOfPoliceCar` in `RadioStation.cpp`, 4c054b24ce
- risk 8: `cAudioManager::ProcessMissionAudio`, `UpdatePlayingMissionAudio` in `AudioLogicMission.cpp`, 5629e409ef
- risk 8: `cAudioManager::ProcessShopScriptObject`, `cAudioManager::ProcessShopTill` in `AudioLogicScriptPlaces.cpp`, 4eeda8fe28
- risk 8: `cMusicManager::ServiceGameMode`, `CountDownRetuning` in `MusicInGame.cpp`, b2df932dab
- risk 8: `_FindMP3s`, `ResolveFirstLink` in `SampleManagerStart.cpp`, 376ce111b6
- risk 7: `cAudioManager::ProcessPedOneShots`, `QueueFirstSide` in `AudioLogicPed.cpp`, e4d09ea1e3
- risk 7: `cAudioManager::ProcessPlayersVehicleEngine`, `PlaceAccelChannel` in `AudioLogicVehicleEngine.cpp`, 0d8b8f590e
- risk 7: `cMusicManager::ServiceGameMode`, `SetRadioVolume` in `MusicInGame.cpp`, b971c8fa5e
- risk 6: `cAudioManager::ReportCrime`, `ReportKnownCrimeAgain` in `PolRadio.cpp`, a0bda3a052
- risk 5: `cAudioManager::ProcessPedOneShots`, `SetSampleOfFlamethrower` in `AudioLogicPed.cpp`, fc44582215
- risk 5: `cAudioManager::SetupCrimeReport`, `AnnounceCrimeInZone` in `PolRadio.cpp`, d0ce4f32f5
- risk 5: `cSampleManager::StartStreamedFile`, `HasNoSongAtPosition` in `sampman_oal.cpp`, 4e20c1ea25
- risk 5: `cSampleManager::StartStreamedFile`, `IsMp3PlayerJustStarted` in `sampman_oal.cpp`, c4a3463a64
- risk 4: `cAudioManager::ProcessActiveQueues`, `FindPositionOfNewSample` in `AudioActive.cpp`, 2f1498d15b
- risk 4: `cAudioManager::ProcessPlayersVehicleEngine`, `StartAccelChannel` in `AudioLogicVehicleEngine.cpp`, ba9348a20c
- risk 4: `cAudioManager::ServicePoliceRadioChannel`, `PlayPoliceMessage` in `PolRadioChannel.cpp`, 28c8e102ac
- risk 3: `cMusicManager::GetRadioInCar`, `IsRadioSilent` in `RadioStation.cpp`, 81bd8b2f69
- risk 2: `cAudioManager::ProcessMissionAudio`, `StartAudioOnItsChannel` in `AudioLogicMission.cpp`, 9168ffb343
- risk 2: `cAudioManager::ProcessMissionAudio`, `UpdateMissionAudio` in `AudioLogicMission.cpp`, a2d8b92caf
- risk 2: `cAudioManager::ProcessOneShotScriptObject`, `CanHearScriptObject` in `AudioLogicScriptObject.cpp`, 6d046c53d1
- risk 1: `cAudioManager::ProcessBridgeOneShots`, `HasBridgeGoneFromTo` in `AudioLogicWorld.cpp`, 5681c66bc7
- risk 1: `cAudioManager::ServicePoliceRadioChannel`, `IsMissionAudioWaiting` in `PolRadioChannel.cpp`, 86326b9de8
- risk 0: `StartWaitIfOver`, `MustMissionSoundWait`, `MustPickupSoundWait`, `cAudioManager::ProcessFrontEnd` in `AudioLogicFrontEnd.cpp`, 4ee5aac1e6
- risk 0: `StartWaitIfOver`, `MustMissionSoundWait`, `MustPickupSoundWait`, `cAudioManager::ProcessFrontEnd` in `AudioLogicGarages.cpp`, 4ee5aac1e6
- risk 0: `StartWaitIfOver`, `MustMissionSoundWait`, `MustPickupSoundWait`, `cAudioManager::ProcessFrontEnd` in `AudioLogicWorld.cpp`, 4ee5aac1e6
- risk 0: `SwitchCommentQueue`, `KeepWaitingComments`, `ClearCommentQueue` in `AudioLogicPedComments.cpp`, 1545cc2f87
- risk 0: `SwitchCommentQueue`, `KeepWaitingComments`, `ClearCommentQueue` in `PedCommentQueue.cpp`, 1545cc2f87
- risk 0: `cAudioManager::GetPimpTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalk.cpp`, f6827c7392
- risk 0: `cAudioManager::GetBlackProjectFemaleOldTalkSfx`, `FindPhrase`, `PickSample` in `AudioLogicPedTalkDistrict.cpp`, 14d7e0cd88
- risk 0: `cAudioManager::GetBlackProjectMaleTalkSfx` in `AudioLogicPedTalkDistrict.cpp`, 1794b84031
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
- risk 0: `cAudioManager::GetHoodTalkSfx` in `AudioLogicPedTalkGang.cpp`, 86e283dd39
- risk 0: `cAudioManager::GetTriadTalkSfx` in `AudioLogicPedTalkGang.cpp`, 98f4aa9b8c
- risk 0: `cAudioManager::GetBlackCriminalTalkSfx` in `AudioLogicPedTalkGang.cpp`, a363c79628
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
- risk 0: `cAudioManager::GetBomberTalkSfx` in `AudioLogicPedTalkSpecial.cpp`, 96ad378182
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
- risk 0: `TakeReflectionRequest`, `FindInActiveQueue`, `LowerReleasingPriority`, `ChangeVolumeWithDistance` in `AudioQueue.cpp`, feddcc183c
- risk 0: `TakeReflectionRequest`, `FindInActiveQueue`, `LowerReleasingPriority`, `ChangeVolumeWithDistance` in `AudioQueueHelpers.cpp`, feddcc183c
- risk 0: `FindPanOfCameraTarget`, `SetSlowMotionVolume`, `IsSwitchingToMP3Player`, `CanUseRadio` in `MusicInGame.cpp`, 3691a7b5ec
- risk 0: `FindPanOfCameraTarget`, `SetSlowMotionVolume`, `IsSwitchingToMP3Player`, `CanUseRadio` in `MusicInGameHelpers.cpp`, 3691a7b5ec

## 10. The camera

Use every view in a car, a boat and on foot, look left, right and behind, drive into a tunnel and under a bridge, aim, and watch a cutscene and the cinematic view.

- risk 35: `FindBetaOffsetFromBehind`, `FindBetaOffsetToEnterFromFront`, `TurnIfDoorIsFar` in `CameraTransition.cpp`, e5810b9aed, compared only by eye
- risk 34: `CPad::CycleCameraModeUpJustDown`, `CPad::CycleCameraModeDownJustDown`, `IsCameraModeButton` in `PadCamera.cpp`, 6b3c1efddc, compared only by eye
- risk 29: `CPad::SniperZoomIn`, `CPad::SniperZoomOut`, `IsZoomButton` in `PadCamera.cpp`, 8f0342213d
- risk 28: `CCamera::TryToStartNewCamMode`, `IsNoChaseToWatch` in `CameraObbe.cpp`, 25ef0a6c20, compared only by eye
- risk 23: `CCamera::IsItTimeForNewcam`, `HasLostPlayer` in `CameraObbe.cpp`, 0be084c454
- risk 18: `CCamera::TryToStartNewCamMode`, `WatchPlayerPassing` in `CameraObbe.cpp`, af5680f9f5
- risk 17: `CCam::Process`, `FindSpeedOfVehicle` in `CamProcess.cpp`, fce474ef4c, compared only by eye
- risk 12: `CCamera::IsItTimeForNewcam`, `IsOutOfReach` in `CameraObbe.cpp`, b0b9598414
- risk 11: `CCamera::CamControl`, `FixCameraForSyphon` in `CameraControl.cpp`, e3c768b7a4
- risk 11: `CCamera::TryToStartNewCamMode`, `PutCamAboveGround` in `CameraObbe.cpp`, 76991a8898
- risk 10: `CCamera::CamControl`, `SmoothCarZoom` in `CameraControl.cpp`, bdbc3f56a7
- risk 9: `CCamera::CamControl`, `ToggleTopDownZoomOfPed` in `CameraControl.cpp`, 3e51b35380
- risk 9: `CCamera::CamControl`, `PlaceFixedCamOnce` in `CameraControl.cpp`, ca47b1fb3c
- risk 9: `CCamera::CamControl`, `SetTransitionBetaToFollowPed` in `CameraControl.cpp`, dc5d5d4824
- risk 9: `CCamera::TryToStartNewCamMode`, `WatchPlayerIfInSight` in `CameraObbe.cpp`, 0ba5da5206
- risk 9: `CCamera::Process`, `SetLodDistance` in `CameraProcess.cpp`, f9b9541b8d
- risk 8: `CCamera::Process`, `LookJustAtPlayer` in `CameraProcess.cpp`, c60fba11eb
- risk 8: `CCamera::Process`, `StopFinishedTransition` in `CameraProcess.cpp`, e812645a70
- risk 7: `FindBetaOffsetOfDoor`, `FindBetaOffsetToEnterDoor`, `FindBetaOffsetToEnterDoorUpsideDown`, `TurnIfDoorIsFar` in `CameraFollow.cpp`, b2ebb642bd
- risk 7: `CCamera::IsItTimeForNewcam`, `IsFixedViewBlocked` in `CameraObbe.cpp`, 559d35317c
- risk 6: `CCamera::CamControl` in `CameraControl.cpp`, 1f96404025
- risk 6: `CCamera::CamControl`, `SetFreeCamZoomValue` in `CameraControl.cpp`, 2e970dc812
- risk 6: `CCamera::CamControl`, `IsTargetNearBombShop` in `CameraControl.cpp`, 5e3bea7e05
- risk 6: `CCamera::CamControl`, `ChooseFirstPersonWeaponMode` in `CameraControl.cpp`, 95cd327ac4
- risk 6: `CCamera::IsItTimeForNewcam`, `IsWheelCamOver` in `CameraObbe.cpp`, 5a8fb87411
- risk 5: `CCamera::CamControl`, `WantsNextCarZoom` in `CameraControl.cpp`, f25ad00f0f
- risk 4: `CCam::Process_Editor`, `ChooseTargetOfEditor` in `CamDebug.cpp`, 40cf2a3cb4
- risk 4: `CCamera::CamControl`, `ProcessObbeCam` in `CameraControl.cpp`, 24414d8ad7
- risk 4: `CCamera::CamControl`, `GoIntoFirstPersonInTunnel` in `CameraControl.cpp`, 4c669baf71
- risk 4: `CCamera::CamControl`, `StartTransitionIfAllowed` in `CameraControl.cpp`, 62e4d5decf
- risk 4: `CCamera::CamControl`, `CheckDisabledGarageCam` in `CameraControl.cpp`, d65eaabb9a
- risk 4: `WatchChaseBehindPoliceCar`, `WatchChaseFromPoliceWheel`, `IsFollowingPlayerClosely` in `CameraObbe.cpp`, 21ad4ab75e
- risk 4: `CCamera::TryToStartNewCamMode`, `WatchChaseFromPoliceWheel` in `CameraObbe.cpp`, 5b6e891904
- risk 2: `CCamera::CamControl`, `TurnOnObbeCam` in `CameraControl.cpp`, 06baef96fe
- risk 2: `CCamera::CamControl`, `CheckJumpCutInBombShop` in `CameraControl.cpp`, 149daeaace
- risk 2: `CCamera::CamControl`, `KeepPedZoomInRange` in `CameraControl.cpp`, 2343e9041a
- risk 2: `CCamera::CamControl`, `CheckFightCam` in `CameraControl.cpp`, 2b6e763847
- risk 2: `CCamera::CamControl`, `ChooseModeOfPlayer` in `CameraControl.cpp`, 4c935db5ee
- risk 2: `CCamera::CamControl`, `WaitIfPlayerIsTooFar` in `CameraControl.cpp`, 6d0dfe2f86
- risk 2: `CCamera::CamControl`, `ChangeCarZoom` in `CameraControl.cpp`, 6f98b60aef
- risk 2: `CCamera::CamControl`, `CheckJumpCutToMode` in `CameraControl.cpp`, 7d94140f90
- risk 2: `CCamera::CamControl`, `KeepCarZoomInRange` in `CameraControl.cpp`, 82237a1aa0
- risk 2: `CCamera::CamControl`, `ChooseModeByCarZoom` in `CameraControl.cpp`, 896bee6265
- risk 2: `CCamera::CamControl`, `NeedsJumpCutForIceCreamVan` in `CameraControl.cpp`, 98992b823a
- risk 2: `CCamera::CamControl`, `CheckJumpCutToTarget` in `CameraControl.cpp`, ba4525027a
- risk 2: `CCamera::CamControl`, `IsBigVehicleInTunnel` in `CameraControl.cpp`, d7f37a8963
- risk 2: `UpdateFirstPersonMode`, `IsFirstPersonAllowed` in `CameraControl.cpp`, e16d13c0d6
- risk 2: `WatchChaseFromPoliceWheel`, `WatchFromWheelOfPoliceCar` in `CameraObbe.cpp`, 9b5ebf2260
- risk 2: `CCamera::TryToStartNewCamMode`, `WatchChaseBehindPoliceCar` in `CameraObbe.cpp`, d2a9a2a6f2
- risk 1: `CCamera::CamControl`, `ChooseCarZoomValue` in `CameraControl.cpp`, 22edba1f14
- risk 1: `CCamera::CamControl`, `IsTargetInFrontOfPlayer` in `CameraControl.cpp`, 2d8bacd644
- risk 1: `StartTransitionOfScript`, `IsScriptInterruptingTransition` in `CameraControl.cpp`, 9e90083279
- risk 1: `CCamera::CamControl`, `IsAimingInFirstPerson` in `CameraControl.cpp`, ad6fc489f4
- risk 1: `CCamera::CamControl`, `MayFixCameraOnDeadTarget` in `CameraControl.cpp`, bb2a6b7564
- risk 0: `ChooseTargetOfEditor` in `CamDebug.cpp`, bbff370d6d
- risk 0: `ChooseTargetOfEditor` in `CamDebugHelpers.cpp`, bbff370d6d
- risk 0: `IsRunaboutOrHelicannonMode`, `IsSpecialMomentMode`, `IsWeaponAimingMode`, `IsObbeCamForbidden` in `CameraControl.cpp`, 9e5718a100
- risk 0: `IsRunaboutOrHelicannonMode`, `IsSpecialMomentMode`, `IsWeaponAimingMode`, `IsObbeCamForbidden` in `CameraControlHelpers.cpp`, 9e5718a100
- risk 0: `SmoothCarZoom`, `SetFreeCamZoomValue`, `GoIntoFirstPersonInTunnel`, `CheckJumpCutToMode` in `CameraControl.cpp`, ed1fced95c
- risk 0: `SmoothCarZoom`, `SetFreeCamZoomValue`, `GoIntoFirstPersonInTunnel`, `CheckJumpCutToMode` in `CameraControlModes.cpp`, ed1fced95c
- risk 0: `ClearTrainCamNodes`, `CCamera::LoadTrainCamNodes` in `CameraTrain.cpp`, 3200313e46
- risk 0: `ClearTrainCamNodes`, `CCamera::LoadTrainCamNodes` in `CameraTrainNodes.cpp`, 3200313e46

## 11. The player on foot

Walk, run until out of breath, jump, aim, shoot, change weapons, look around in first person, use the sniper rifle, the rocket launcher and the flamethrower, and target people with lock-on.

- risk 31: `CPlayerPed::EvaluateNeighbouringTarget`, `CPlayerPed::FindNextWeaponLockOnTarget` in `PlayerTarget.cpp`, 75479b96ec, compared only by eye
- risk 27: `CPlayerPed::EvaluateTarget`, `CPlayerPed::FindWeaponLockOnTarget` in `PlayerTarget.cpp`, d59318b5e1, compared only by eye
- risk 25: `CPlayerPed::ProcessPlayerWeapon`, `TurnOrPointWithCamera` in `PlayerWeapon.cpp`, ec4af1a80b, compared only by eye

## 12. The radar

Drive with a goal on the radar at its edge and above and below you, set a marker, turn on the spot, and look at the map in the menu.

- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `RadarMarkers.cpp`, d16f0000dc, compared only by eye
- risk 27: `PlaceCarMarker`, `PlacePedMarker`, `PlaceObjectMarker`, `C3dMarkers::PlaceMarker` in `RadarMarkers.cpp`, a80ba4e9d8, compared only by eye

## 13. Cranes

Bring a car to the crane in Portland harbour (emergency vehicles) and to the military crane, and watch the junk yard's crane crush a car.

- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneMove.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneUpdate.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `Cranes.cpp`, 56aaa938c9, compared only by eye
- risk 20: `CCrane::DoesCranePickUpThisCarType`, `IsCarForCrusher` in `CranePickUp.cpp`, 26d2e0a158
- risk 20: `CCrane::Update`, `ProcessState` in `CraneUpdate.cpp`, 470346717d
- risk 20: `CCrane::Update`, `LookForCarToPickUp` in `CraneUpdate.cpp`, cc7d64e57a
- risk 17: `CCrane::Update`, `ReachForCarOrGiveUp` in `CraneUpdate.cpp`, 0dcc842ce4
- risk 16: `CCrane::DoesCranePickUpThisCarType`, `IsWantedByMilitaryCrane` in `CranePickUp.cpp`, 02495ab6e4
- risk 13: `CCrane::Update`, `LiftCarStraightUp` in `CraneUpdate.cpp`, d7fb2665c2
- risk 11: `CCrane::Update`, `LiftCar` in `CraneUpdate.cpp`, cc8b66d41f
- risk 7: `CCrane::Update`, `DropCar` in `CraneUpdate.cpp`, 688ae1eda8
- risk 7: `CCrane::Update`, `LookForCarWhenReady` in `CraneUpdate.cpp`, d777e254fc

## 14. Helicopters

Get three to six stars, let the police helicopter find you with its light and shoot it down. Do the missions with a helicopter (the Catalina ones at the end).

- risk 29: `FindTargetOfCatalina`, `FlyToNextPathPoint` in `Heli.cpp`, f6ed6adb28
- risk 27: `UpdateHeliOfMission`, `CHeli::UpdateHelis` in `HeliUpdate.cpp`, c7f0ca8cf7, compared only by eye
- risk 20: `CHeli::ProcessControl`, `FindTarget` in `Heli.cpp`, 38e11f87e9
- risk 16: `CHeli::ProcessControl`, `ChangeTargetOffset` in `Heli.cpp`, dac96be77f
- risk 1: `CHeli::UpdateHelis`, `IsTimeToBurst` in `HeliUpdate.cpp`, 55facf0e9d

## 15. The window and the pictures

Start the game, change the resolution, window and full screen, and leave it with Alt+Tab and come back.

- risk 28: `CreateTxdImageForVideoCard`, `WriteTxdDirectory` in `TexRead.cpp`, 03d682cb9b, compared only by eye
- risk 11: `CreateTxdImageForVideoCard`, `ReportMissingTxdImage` in `TexRead.cpp`, a34a5b1312
- risk 5: `CreateTxdImageForVideoCard`, `IsWindowsNT` in `TexRead.cpp`, 82d47667d6

## 16. How people move

Look at people who walk, run, fight, fall, sit in cars and get up, and at a cutscene.

- risk 28: `FrameUpdateCallBackWithVelocityExtractionSkinned`, `AddCurrentTranslations` in `FrameUpdate.cpp`, fba6650ab1, compared only by eye
- risk 15: `FrameUpdateCallBackWithVelocityExtractionNonSkinned`, `AddCurrentTranslation2d` in `FrameUpdate.cpp`, fdf8f46a52, compared only by eye

## 17. Weapons

Shoot every weapon at people, cars, walls, water and glass, from near and far, from a car, and with the sniper rifle. Throw grenades and Molotov cocktails, fire a rocket, and burn things with the flamethrower.

- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `ExplosionAdd.cpp`, c328cb3127, compared only by eye
- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `ExplosionUpdate.cpp`, c328cb3127, compared only by eye
- risk 16: `CBulletInfo::Update`, `PlaySoundOfBulletHit` in `BulletInfo.cpp`, 879a3a1aa9
- risk 14: `CWeapon::FireInstantHitFromCar`, `PlaySoundOfHit` in `WeaponCar.cpp`, d59f220ec7
- risk 13: `CWeapon::FireMelee`, `KnockDownVictim` in `WeaponMelee.cpp`, e0f1729c38
- risk 2: `CExplosion::TestForExplosionInArea`, `IsOutsideOfMapArea` in `Explosion.cpp`, a1972fec67
- risk 2: `CExplosion::TestForExplosionInArea`, `CExplosion::IsOverOrOfOtherType` in `Explosion.cpp`, ce3b344055
- risk 2: `CWeapon::DoBulletImpact`, `HitVictim` in `WeaponImpact.cpp`, a54924375f

## 18. The replay

Press F1 and F3 in a car, in a boat, on foot and while something explodes, and watch it to its end.

- risk 27: `CReplay::PlayBackThisFrameInterpolation`, `CReplay::CreateRecordedVehicle` in `Replay.cpp`, cc809d7246, compared only by eye
- risk 23: `CReplay::ProcessCarParts`, `RemoveMissingDoor` in `Replay.cpp`, d92b291b68
- risk 20: `CReplay::TriggerPlayback`, `CReplay::SaveReplayToHD`, `CReplay::FindOldestBuffer` in `Replay.cpp`, 8b4b0b524d, compared only by eye
- risk 16: `CReplay::RetrieveDetailedPedAnimation`, `RetrievePartialAnimations` in `Replay.cpp`, 2e3549e3da
- risk 1: `CReplay::FindFirstFocusCoordinate`, `CReplay::FindFocusInBuffer` in `ReplayStart.cpp`, 0f67115724
- risk 0: `CReplay::FindOldestBuffer`, `CReplay::HasReplayData` in `ReplayStart.cpp`, 6778ff2c7b

## 19. Things that fall and break

Knock over lamp posts, bins, boxes, hydrants and fences, push cars, throw grenades against walls, and stand on something that moves.

- risk 27: `PreRenderBuilding`, `StoreLampPostShadow`, `CShadows::StoreShadowForPole` in `Entity.cpp`, 54dab20eac, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionBetweenObjects` in `PhysicalForces.cpp`, 436a4cd8bd, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionOfPedOnObject` in `PhysicalForces.cpp`, 8751b8d429, compared only by eye
- risk 13: `CPhysical::ProcessShiftSectorList`, `ShiftApart` in `PhysicalShift.cpp`, 83fd48a0da
- risk 9: `CPhysical::ProcessCollisionSectorList_SimpleCar`, `CollideAndRub` in `PhysicalSimpleCar.cpp`, d9bbe9eca6

## 20. Traffic and police cars

Watch traffic at lights and on bridges, block a street, drive against the traffic. Get two to six stars in a car, with road blocks, the FBI and tanks. Wait at the lift bridge to Shoreside Vale.

- risk 25: `CCarCtrl::GenerateOneEmergencyServicesCar`, `CCarCtrl::GenerateOneRandomCar`, `CPathFind::NewGenerateCarCreationCoors` in `CarCtrlEmergency.cpp`, f631277fb2, compared only by eye
- risk 25: `CCarCtrl::GenerateOneEmergencyServicesCar`, `CCarCtrl::GenerateOneRandomCar`, `CPathFind::NewGenerateCarCreationCoors` in `CarCtrlSpawn.cpp`, f631277fb2, compared only by eye

## 21. People appear and disappear

Drive fast through all three islands by day and by night, turn round often, and go into gang territory.

- risk 25: `CPathFind::GeneratePedCreationCoors`, `CPopulation::AddToPopulation` in `PopulationAdd.cpp`, 0be1b5d073, compared only by eye

## 22. Driving and damage

Drive a small car, a truck and a sports car: brake, handbrake, jump, roll over, drive into water, over people and into walls until doors, bonnet and bumpers fall off, until it burns and explodes. Lose a wheel, use horn and siren.

- risk 23: `CAutomobile::ProcessControl`, `CAutomobile::JumpWhenHornSounds` in `CarUpdate.cpp`, db23a7025f
- risk 15: `CAutomobile::PreRender`, `SmokeFromMiddleWheel` in `CarPreRender.cpp`, 3d1620de19
- risk 7: `CAutomobile::PreRender`, `ShowLights` in `CarPreRender.cpp`, 12f2bf1e0d
- risk 3: `ShowBrakeAndReversingLights`, `ShowLights`, `FindBothLights` in `CarLights.cpp`, ff9c6f19b6
- risk 0: `PlaceBoat`, `StopCountingIfUsedUp`, `PlaceOnGroundIfFound`, `FindGround` in `CarGenProcess.cpp`, cb047c0b44
- risk 0: `IsAttackingWantedPlayer`, `IsFlyingDodo`, `IsRemoteControlledAircraft`, `IsControlledAsHelicopter` in `CarUpdate.cpp`, 1e9b578b90
- risk 0: `IsAttackingWantedPlayer`, `IsFlyingDodo`, `IsRemoteControlledAircraft`, `IsControlledAsHelicopter` in `CarUpdateHelpers.cpp`, 1e9b578b90

## 23. Text and signs on the screen

Look at money, stars, weapon, clock, zone and car names, help texts, long mission texts, the pager and the timers, in two languages. Watch the credits.

- risk 22: `CText::GetUpperCase`, `FindUpperCase` in `Text.cpp`, d3792988f3
- risk 11: `UnicodeToAsciiForMemoryCard` in `Text.cpp`, 652ff122f5
- risk 8: `CText::GetUpperCase`, `IsLowerCase` in `Text.cpp`, 99f5b27d7e
- risk 2: `UnicodeToAsciiForSaveLoad`, `CopyAsOneByteText` in `Text.cpp`, d604fd057b
- risk 1: `IsStringToken`, `IsJapaneseStringToken` in `MessageInsert.cpp`, 389a882d42
- risk 1: `IsKeyToken`, `IsJapaneseKeyToken` in `MessageInsert.cpp`, a45ad7675e
- risk 0: `PrintCreditSpaceInItalian`, `PrintRockstarProducers`, `PrintProductionTeam`, `PrintMarketingAndCoordination` in `Credits.cpp`, d31c546735
- risk 0: `PrintCreditSpaceInItalian`, `PrintRockstarProducers`, `PrintProductionTeam`, `PrintMarketingAndCoordination` in `CreditsRockstar.cpp`, d31c546735

## 24. Aeroplanes

Watch planes start and land at the airport, shoot one down with a rocket, fly the Dodo, and do the mission with the Cessna.

- risk 20: `ExplodeCesna`, `ThrowCesnaDebris` in `Plane.cpp`, eedc999082

## 25. People in the street

Walk through a crowd in each part of the city, push people, shoot in the air, drive on the pavement, look at people who chat, phone and look at a fire. Take a follower or an escort along in a mission.

- risk 19: `CPed::CollideWithPed`, `BumpWhileWalking` in `PedCollide.cpp`, c69e86ee4e, compared only by eye
- risk 17: `CPed::SetObjective`, `GoesThereAlready` in `PedSetObjective.cpp`, f54e871cec, compared only by eye
- risk 15: `CPed::CollideWithPed`, `GiveWayOrGoAround` in `PedCollide.cpp`, c0814d79ee, compared only by eye
- risk 15: `CPed::InflictDamage`, `RegisterDeath` in `PedInjury.cpp`, cae5f65224
- risk 2: `TakesCoverFromTarget`, `HidesFromGunOfTarget` in `PedKillTactics.cpp`, 47df9e4434
- risk 1: `CPed::GetNextPointOnRoute`, `IsRouteComplete` in `PedRoute.cpp`, b82f573fca

## 26. Saving

Save in each of the eight places, load each, load a broken file, and delete one. After loading, look at time, weapons, cars in the garage and missions.

- risk 17: `GenericSave`, `WritePadding` in `GenericGameStorage.cpp`, 8683b64ee8, compared only by eye
- risk 16: `GenericSave`, `SaveRestOfGame` in `GenericGameStorage.cpp`, 17b034f9e1, compared only by eye
- risk 16: `WritePadding` in `GenericGameStorage.cpp`, af2994aeae, compared only by eye
- risk 10: `GenericSave`, `MakeSaveName` in `GenericGameStorage.cpp`, 43e9957534
- risk 6: `CheckDataNotCorrupt`, `CompareCheckSumAndCloseFile` in `GenericGameStorage.cpp`, 41275b3bd2
- risk 0: `FindGaragesBlockSize`, `FixGarages`, `FixCranes`, `FixPickups` in `GenericGameStorage.cpp`, 54408d4617
- risk 0: `FindGaragesBlockSize`, `FixGarages`, `FixCranes`, `FixPickups` in `GenericGameStorageHelpers.cpp`, 54408d4617

## 27. Getting in and out of cars

Get in on both sides, steal cars with a driver and with passengers, get out while it rolls, on its roof, beside a wall and in water. Take a taxi, a bus, a van with sliding doors and a boat. Let somebody pull you out.

- risk 17: `CPed::PedAnimAlignCB`, `StartOpeningDoor` in `PedAlignToCar.cpp`, e9971085be, compared only by eye
- risk 5: `CPed::PedAnimDoorCloseCB`, `SitDownOrMoveOver` in `PedCloseCarDoor.cpp`, 14a9973a2e

## 28. Fighting on foot

Hit, kick and shoot people with every weapon, also when they lie on the ground, crouch or run away. Let gangs fight each other. Shoot off a head and an arm, run people over.

- risk 16: `CPed::InflictDamage`, `FindAnimOfHitOnFloor` in `PedDamage.cpp`, 3578f6b445
- risk 15: `CPed::InflictDamage`, `RegisterDeath` in `PedDamage.cpp`, cae5f65224

## 29. Pickups, rampages, dying

Collect weapons, health, armour, bribes and hidden packages. Start a rampage and finish one. Die and get arrested, also in a mission. Answer phones that ring. Use the toy car missions.

- risk 15: `CPhoneInfo::Update` in `PhoneCalls.cpp`, 2589affb9b, compared only by eye
- risk 8: `CRestart::FindClosestPoliceRestartPoint`, `FindClosestPoliceStation` in `Restart.cpp`, cde6c3d1bc

## 30. People who attack, guard and rob

Start a fight in gang territory, let a mugger rob somebody and you, do a mission with a guard or an escort, and hide behind a car while you are shot at.

- risk 10: `DucksOnTheSpot`, `DucksOrStaysDucked` in `PedKillObjective.cpp`, ea1183f97c
- risk 1: `CPed::KillOnFoot`, `TakesCoverFromTarget` in `PedKillObjective.cpp`, d54ebf7312

## 31. Special cars

Use a Yardie Lobo's hydraulics, a toy car with a bomb, a bus, the Rhino's gun and the fire engine's water cannon. Shoot tyres. Look for cars that always stand at the same place.

- risk 0: `PlaceBoat`, `StopCountingIfUsedUp`, `PlaceOnGroundIfFound`, `FindGround` in `CarGen.cpp`, cb047c0b44

## Not reachable by playing

These steps change lines that the played build leaves out by an `#if`. Nothing you do in the game gets there, so there is nothing to try.
Those that are also named above change played lines, too. `left-out-waits.csv` says how the older ones were compared.

- `AudioLogicMission.cpp`, 3cdf5438e9: the same words in every #if branch, the same logic with the #if the other way
- `AudioLogicMission.cpp`, 3fc341c264: the same logic with the #if the other way
- `AudioLogicMission.cpp`, 5629e409ef: the same words in every #if branch, the same logic with the #if the other way
- `AudioLogicMission.cpp`, efb9a1d8c5: the same words in every #if branch, the same logic with the #if the other way
- `AudioLogicMission.cpp`, f402f495cb: the same words in every #if branch, the same logic with the #if the other way
- `AudioLogicVehicle.cpp`, 51c404f644: the same words in every #if branch, the same logic with the #if the other way
- `AudioLogicVehicleEngine.cpp`, 0d8b8f590e: the same words in every #if branch, the same logic with the #if the other way
- `AudioLogicVehicleEngine.cpp`, 424fca69fe: the same logic with the #if the other way
- `AudioLogicVehicleEngine.cpp`, 67f7d6fa0e: the same logic with the #if the other way, every argument in its place in every branch (argmap.py)
- `AudioLogicVehicleEngine.cpp`, ba9348a20c: the same words in every #if branch, the same logic with the #if the other way
- `CollisionDraw.cpp`, `PathDisplay.cpp`, `Script5Debug.cpp`, `Debug.cpp`, `Lines.cpp`, ae74888928: every argument in its place in every branch (argmap.py)
- `Garages.cpp`, a00d3982f0: the same words in every #if branch, the same logic with the #if the other way
- `Garages.cpp`, f4dd21c46b: the same words in every #if branch, the same logic with the #if the other way
- `GaragesPlayer.cpp`, e9b22cd136: the same words in every #if branch, the same logic with the #if the other way
- `GenericGameStorage.cpp`, 3e63e4400c: the same words in every #if branch, the same logic with the #if the other way
- `GenericGameStorage.cpp`, 43e9957534: the same words in every #if branch, the same logic with the #if the other way
- `MBlur.cpp`, e1058eb56e: the same words in every #if branch, the same logic with the #if the other way
- `PedCollide.cpp`, c69e86ee4e: the same logic with the #if the other way
- `PhysicalForces.cpp`, 93e8cad118: the same logic with the #if the other way
- `Renderer.cpp`, cb400bf0b3: the same words in every #if branch
- `Script2.cpp`, `Script3Commands700.cpp`, `Script5Area.cpp`, `Script5Collective.cpp`, `Script5Locate.cpp`, `ScriptCommands0.cpp`, `ScriptCommands100.cpp`, aadbea54e3: every argument in its place in every branch (argmap.py); the same code only with the struct unpacked again, and not in LocateCarCommand and ProcessCommands0To99
- `Script4.cpp`, 162ff4bba2: the same words in every #if branch, the same logic with the #if the other way
- `Script4.cpp`, c0f781e967: the same words in every #if branch, the same logic with the #if the other way
- `ScriptCommands100.cpp`, 3e2eff008f: the same words in every #if branch, the same logic with the #if the other way
- `ScriptCommands100.cpp`, 7ec68162a6: the same words in every #if branch, the same logic with the #if the other way
- `ScriptCommands200.cpp`, a1e965829d: the same words in every #if branch, the same logic with the #if the other way
- `stream.cpp`, 41025116c3: the same words in every #if branch
- `AudioActive.cpp`, 2f1498d15b: the same code with the #if the other way
- `AudioLogicWorld.cpp`, d471e2892f: the same code with the #if the other way and the new function put back
- `CameraControl.cpp`, dc5d5d4824: the same code with the #if the other way and the new function put back
- `CameraProcess.cpp`, e812645a70: the same code with the #if the other way and the new function put back
- `CameraProcess.cpp`, f9b9541b8d: the same code with the #if the other way
- `MusicInGame.cpp`, b2df932dab: the same code with the #if the other way
- `ParticleUpdate.cpp`, 18d6cb8b15: the same code with the #if the other way
- `PolRadioChannel.cpp`, 28c8e102ac: the same code with the #if the other way
- `Replay.cpp`, 2e3549e3da: the same code with the #if the other way and the new function put back
- `Script5Collective.cpp`, 867d3e5832: the same code with the #if the other way and the new function put back (GTA_SCRIPT_COLLECTIVE)
- `Script6.cpp`, fe633c2573: the same code with the #if the other way and the new function put back
- `ScriptCommands100.cpp`, f1e2d16334: the same code with the #if the other way and the new function put back
- `World.cpp`, 63266937a0: the same code with the #if the other way and the new function put back
