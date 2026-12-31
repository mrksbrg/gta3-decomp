# What to play by hand

Written by `tools/refactoring/unproven.py` from `not-proven.csv`: 1324 steps that neither a test nor the compiler shows to be right.
The riskiest come first. If the game crashes or does something odd, `python tools/refactoring/unproven.py --in FUNCTION` names the
steps in that function or file, and `git revert COMMIT` takes one back.

## 1. Loading, and time

Start a new game, load a saved one, start again without leaving, and drive from island to island at full speed. Let a whole day pass.

- risk 91: `CPickup::Update`, `CPlayerInfo::AwardMoneyForExplosion`, `CMoneyMessages::RegisterOne` in `PlayerInfo.cpp`, 0774607f5c, compared only by eye
- risk 65: `CStreaming::LoadCdDirectory`, `AddTxdToCdChain` in `Streaming.cpp`, a7aa2f834d, compared only by eye
- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `Debug.cpp`, ae74888928, compared only by eye
- risk 39: `ObrInt6` in `obrstr.cpp`, 1d6a2c850e, compared only by eye
- risk 33: `ObrInt5` in `obrstr.cpp`, a3bcab9a67, compared only by eye
- risk 31: `CRunningScript::IsCarDeadInArea3D`, `RemoveParticleObjectsInArea`, `CRunningScript::IsCharInArea3D`, `CRunningScript::IsCarInArea3D` in `Placeable.cpp`, c61c18aa5c, compared only by eye
- risk 30: `CStreaming::AddModelsToRequestList`, `CStreaming::ProcessEntitiesInSectorList` in `StreamingSectors.cpp`, a936417540, compared only by eye
- risk 29: `CPathFind::StoreNodeInfoCar`, `CFileLoader::LoadCarPathNode` in `FileLoaderObjects.cpp`, 2290aea944, compared only by eye
- risk 28: `CCullZone::DoThoroughLineTest`, `IsBlockedByOther` in `ZoneCullTest.cpp`, e4104d8d81, compared only by eye
- risk 25: `CFileLoader::LoadCullZone`, `CCullZones::AddCullZone` in `FileLoaderScene.cpp`, 80fa93ebd6, compared only by eye
- risk 25: `CFileLoader::LoadCullZone`, `CCullZones::AddCullZone` in `ZoneCullAdd.cpp`, 80fa93ebd6, compared only by eye
- risk 23: `ChooseGangsOfZone`, `AddGangIf` in `StreamingTraffic.cpp`, 5ad911311f
- risk 22: `CCullZone::DoThoroughLineTest`, `FindSidesOfLine` in `ZoneCullVisibility.cpp`, 56b92f92db, compared only by eye
- risk 20: `CAnimViewer::Update`, `CreateTarget` in `AnimViewer.cpp`, ed44ab8a1a
- risk 20: `CdStreamThread`, `RaiseThreadPriority` in `CdStream_posix.cpp`, b514fd2eaa
- risk 20: `CGame::InitialiseWhenRestarting`, `ShowLoadFailed` in `GameRestart.cpp`, 7b92f22025
- risk 20: `CGame::ProcessTidyUpMemory`, `FindNextTxd` in `GameTidy.cpp`, 452b18669e
- risk 20: `DisplayGameDebugText`, `DisplayPosition` in `main.cpp`, bcb9a7784a
- risk 20: `PrintMemoryUsage`, `PrintUsageOfPools` in `mainMemory.cpp`, 3f0d088855
- risk 20: `SaveINISettings`, `SaveCustomFrontendOptions` in `re3.cpp`, c2fe2f489d
- risk 18: `CStreaming::LoadCdDirectory` in `StreamingInit.cpp`, 752ebadf9d, compared only by eye
- risk 17: `CStreaming::RequestModelStream`, `GatherAdjacentFiles` in `StreamingRequest.cpp`, 68983eac7c, compared only by eye
- risk 17: `SaveINISettings`, `SaveScreenSettings` in `re3.cpp`, d70a8dbd0b
- risk 16: `CGame::Initialise`, `InitWorldAndParticles` in `GameStart.cpp`, 570c5ce0c5
- risk 15: `Idle`, `FrontendIdle`, `ClearScreen` in `main.cpp`, b2ddee5d8f
- risk 12: `CGame::Initialise`, `InitPickupsCloudsAndEffects` in `GameStart.cpp`, 092fc3f786
- risk 12: `DisplayGameDebugText`, `PrintVersionText` in `main.cpp`, 4ca11deebf
- risk 11: `CPlayerInfo::FindClosestCarSectorList`, `CPlayerInfo::EvaluateCarPosition` in `PlayerInfo.cpp`, dfe3b2348b
- risk 10: `ReadIniIfExists`, `ReadUnsignedIfExists` in `re3.cpp`, e0b94dd74d
- risk 9: `CStreaming::DeleteFarAwayRwObjects`, `DeleteFarAwayRwObjectsInRow` in `StreamingDelete.cpp`, 4835e9311b
- risk 8: `CGame::Initialise`, `InitClockAndCarGenerators` in `GameStart.cpp`, 3eabe96c01
- risk 7: `CStreaming::DeleteFarAwayRwObjects`, `DeleteFarAwayRwObjectsInColumn` in `StreamingDelete.cpp`, 01dcc3dab3
- risk 6: `CGame::Initialise`, `InitPlayerEffectsAndSceneEdit` in `GameStart.cpp`, dd92d20072
- risk 6: `DisplayGameDebugText`, `CountFramesPerSecond` in `main.cpp`, 7353696848
- risk 6: `Idle`, `RenderMenusOverGame` in `mainEvents.cpp`, 61d6611e41
- risk 5: `Idle`, `PrepareFrame` in `main.cpp`, f31aa44899
- risk 5: `LoadINISettings`, `LoadCustomFrontendOptions` in `re3.cpp`, 1bf840e734
- risk 5: `DebugMenuPopulate`, `AddDebugMenu` in `re3DebugMenu.cpp`, 378df66248
- risk 4: `CGame::Initialise`, `InitWaterAndView` in `GameStart.cpp`, 9f82e80904
- risk 4: `CGame::Initialise`, `PositionObjectsAndResolveVisibilities` in `GameStart.cpp`, d9c1b7b5b6
- risk 4: `CGame::Initialise`, `StartScripts` in `GameStart.cpp`, e47dd4712b
- risk 4: `CCullZones::DoVisibilityTestCullZone`, `AddHiddenTreadables` in `ZoneCullIndices.cpp`, c279c6bf0f
- risk 3: `SkipField`, `IsAtSeparator` in `SurfaceTableRead.cpp`, c00bce6b35
- risk 2: `CdStreamRead`, `StartOverlappedRead` in `CdStream_win.cpp`, d8b43736c6
- risk 2: `CStreaming::DeleteRwObjectsBehindCamera`, `DeleteRwObjectsNorthOrSouth` in `StreamingDelete.cpp`, eb121b0360
- risk 2: `CStreaming::DeleteRwObjectsBehindCamera`, `DeleteRwObjectsWestOrEast` in `StreamingDelete.cpp`, ff17199397
- risk 2: `CStreaming::ProcessLoadingChannel`, `IsVehicleTooMany` in `StreamingLoad.cpp`, 82ff95be22
- risk 1: `DeleteRwObjectsNorthOrSouth`, `DeleteNotInFrustumColumnByColumn` in `StreamingDelete.cpp`, 53545c7c31
- risk 1: `DeleteRwObjectsNorthOrSouth`, `DeleteBehindCameraColumnByColumn` in `StreamingDelete.cpp`, 7d0560e872
- risk 1: `DeleteRwObjectsWestOrEast`, `DeleteBehindCameraRowByRow` in `StreamingDelete.cpp`, 9c31d138cf
- risk 1: `DeleteRwObjectsWestOrEast`, `DeleteNotInFrustumRowByRow` in `StreamingDelete.cpp`, b4465c16c9
- risk 1: `CCullZone::TestEntityVisibilityFromCullZone`, `IsBoxInsideZone` in `ZoneCullEntityVisibility.cpp`, 0ebaf55696
- risk 0: `GetCrimeForEvent` in `EventCrime.cpp`, 3776763dbd
- risk 0: `CStreaming::RequestModelStream`, `ReadChannel` in `StreamingRequest.cpp`, 5278d7a250
- risk 0: `MustFileWait` in `StreamingRequest.cpp`, f0364cb2e2
- risk 0: `CSurfaceTable::GetAdhesionGroup`, `FindValue` in `SurfaceTable.cpp`, 737db3a6a8
- risk 0: `CSurfaceTable::GetWetMultiplier` in `SurfaceTableWet.cpp`, e4d8aff6f0

## 2. Smoke, sparks, water

Look at smoke, steam, sparks, blood, rain, skid marks and flying paper, by day and by night, and use the fire engine's water cannon.

- risk 91: `CPickup::Update`, `CPlayerInfo::AwardMoneyForExplosion`, `CMoneyMessages::RegisterOne` in `SpecialFX.cpp`, 0774607f5c, compared only by eye
- risk 60: `CSpecialParticleStuff::CreateFoamAroundObject`, `TryToAddFoam` in `SpecialFX.cpp`, c9aad1866a
- risk 52: `CWaterCannon::PushPeds`, `PushPedsInBox` in `WaterCannon.cpp`, a59b959b88
- risk 39: `RenderParticle`, `RenderParticleSystem` in `ParticleRender.cpp`, 02a09ef99b, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `SpecialFXMarkers.cpp`, d16f0000dc, compared only by eye
- risk 29: `SplashToAllSidesOfCar`, `SplashAtSideOfCar` in `ParticleObjectSplash.cpp`, 3b16fe56c0, compared only by eye
- risk 27: `PlaceCarMarker`, `PlacePedMarker`, `PlaceObjectMarker`, `C3dMarkers::PlaceMarker` in `SpecialFXMarkers.cpp`, a80ba4e9d8, compared only by eye
- risk 23: `CMBlur::CreateImmediateModeData`, `SetVertexDepth` in `MBlur.cpp`, e1058eb56e
- risk 23: `CParticle::Update`, `FadesAway` in `ParticleUpdate.cpp`, 18d6cb8b15, compared only by eye
- risk 23: `SplashWheelWater`, `AddRainSplash` in `ParticleUpdate.cpp`, a9f583a1c7
- risk 18: `CParticle::AddParticle`, `FindGroundOfParticle` in `ParticleAdd.cpp`, 6968e8887d, compared only by eye
- risk 17: `SplashRaindrop` in `ParticleUpdate.cpp`, 6b12227e0c
- risk 16: `CParticle::AddParticle`, `FindGroundForBump` in `ParticleAdd.cpp`, 8789a411a9, compared only by eye
- risk 2: `FindGroundOfParticle`, `FindFirstGround` in `ParticleAdd.cpp`, 2e70a2f2be
- risk 0: `SetEffectOfType`, `SetEffectOfSmoke` in `ParticleObjectAdd.cpp`, 99b022b661
- risk 0: `EmitParticles`, `EmitFlash`, `EmitSplash` in `ParticleObjectUpdate.cpp`, dd6a69d9b6
- risk 0: `ChooseRaster` in `ParticleInitialise.cpp`, af6870b850

## 3. Pickups, rampages, dying

Collect weapons, health, armour, bribes and hidden packages. Start a rampage and finish one. Die and get arrested, also in a mission. Answer phones that ring. Use the toy car missions.

- risk 91: `CPickup::Update`, `CPlayerInfo::AwardMoneyForExplosion`, `CMoneyMessages::RegisterOne` in `Pickups.cpp`, 0774607f5c, compared only by eye
- risk 24: `CDarkel::DrawMessages`, `CDarkel::DrawStartMessage` in `Darkel.cpp`, d0bd57c3d4
- risk 20: `CPacManPickups::Render`, `DrawPickup` in `Pickups.cpp`, 4aede44185
- risk 15: `CPhoneInfo::Update` in `PhoneCalls.cpp`, 2589affb9b, compared only by eye
- risk 13: `CDarkel::ResetOnPlayerDeath`, `CDarkel::Update`, `CDarkel::ReturnInterruptedWeapon` in `Darkel.cpp`, 5377a898ea
- risk 11: `CPacManPickups::Update`, `CPacManPickups::UpdatePickupsOfFrame` in `PacManPickups.cpp`, 3a50da492c
- risk 10: `CPickups::GenerateNewOne`, `SetTimeLimit` in `Pickups.cpp`, 6236515e52
- risk 8: `CreateBullion`, `CPacManPickups::GeneratePMPickUps`, `CPacManPickups::GeneratePMPickUpsForRace`, `CreateThingToCollect` in `PacManPickups.cpp`, 23141c05be
- risk 8: `CRestart::FindClosestPoliceRestartPoint`, `FindClosestPoliceStation` in `Restart.cpp`, cde6c3d1bc
- risk 7: `IsFrenzyWeapon`, `IsOtherWayToHitWithCar` in `Darkel.cpp`, c5e0e3b9c6
- risk 0: `CPickups::ModelForWeapon` in `PickupGoods.cpp`, 0a97adf7d5
- risk 0: `CPickups::WeaponForModel` in `PickupGoods.cpp`, 23db9145c7
- risk 0: `MarkObjectForSale`, `MarkUsualPickup` in `PickupObject.cpp`, 4801069ea0
- risk 0: `MarkUsualPickup` in `PickupObject.cpp`, 6a2db4357e

## 4. Sound

Listen to every radio station and change it, to engines, sirens, horns, steps, shots, crashes, people who speak, the police radio, rain and thunder, the sound in the menu, and a mission's speech.

- risk 88: `cSampleManager::StartStreamedFile`, `OpenAndStartFromPosition` in `sampman_oal.cpp`, d0d1c49f8d, compared only by eye
- risk 65: `CStream::Open`, `IsFileOpen` in `stream.cpp`, 48cce6a0d1, compared only by eye
- risk 63: `CStream::Open`, `CopyFilename` in `stream.cpp`, 41025116c3
- risk 45: `EAX3ListenerInterpolate`, `BlendLinear` in `eax-util.cpp`, 09407b4545, compared only by eye
- risk 45: `EAX3ListenerInterpolate`, `BlendLogarithmic` in `eax-util.cpp`, 37141fb63d, compared only by eye
- risk 45: `EAX3ListenerInterpolate`, `BlendLevel` in `eax-util.cpp`, 6d81c0064b, compared only by eye
- risk 40: `cAudioManager::ProcessVehicleOneShots`, `cAudioManager::ProcessVehicleOneShot` in `AudioLogicVehicleOneShots.cpp`, 5c899251e2, compared only by eye
- risk 38: `cSampleManager::StartStreamedFile`, `OpenStreamedFile` in `sampman_milesStreams.cpp`, 978471394c, compared only by eye
- risk 37: `EAX3ListenerInterpolate`, `BlendDelay` in `eax-util.cpp`, a2b8ba88d2, compared only by eye
- risk 35: `cAudioManager::SetupPedComments`, `SetupCommentOfNobody` in `AudioLogicPedCommentSetup.cpp`, 6e8a9f1db9, compared only by eye
- risk 35: `cAudioManager::AddReleasingSounds`, `HasFadedOut` in `AudioQueueReleasing.cpp`, b138817569, compared only by eye
- risk 35: `cSampleManager::InitialiseChannel`, `FindAddressOfPedSample` in `sampman_milesChannels.cpp`, 12f18b73b0, compared only by eye
- risk 34: `cAudioManager::ProcessPedOneShots`, `QueueOtherStereoSide` in `AudioLogicPed.cpp`, 558fa7ef9f, compared only by eye
- risk 31: `IsOlderVersion`, `ALDeviceList::FilterDevicesMinVer` in `aldlist.cpp`, 1c2e22fd5f, compared only by eye
- risk 31: `IsNewerVersion`, `ALDeviceList::FilterDevicesMaxVer` in `aldlist.cpp`, 896a23354a, compared only by eye
- risk 30: `EAX3ListenerInterpolate`, `BlendPan` in `eax-util.cpp`, 955ecd786c
- risk 29: `cAudioManager::AddPlayerCarSample`, `PlayPlayersCesna`, `cAudioManager::ProcessCesna`, `PlayFingerOffAccel` in `AudioLogicVehicleEngine.cpp`, 67f7d6fa0e, compared only by eye
- risk 29: `ALDeviceList::FilterDevicesMinVer` in `aldlist.cpp`, 4c650705da, compared only by eye
- risk 29: `ALDeviceList::FilterDevicesMaxVer` in `aldlist.cpp`, fa0ec70139, compared only by eye
- risk 28: `cAudioManager::ProcessGarages`, `cAudioManager::QueueMovingGarageSound` in `AudioLogicWorld.cpp`, d471e2892f, compared only by eye
- risk 28: `cAudioManager::AddSampleToRequestedQueue`, `RequestQueueSample` in `AudioQueue.cpp`, 146eecff9a, compared only by eye
- risk 25: `cAudioManager::ProcessPlayersVehicleEngine`, `PlayCruisingEngine` in `AudioLogicVehicleEngine.cpp`, 0cf8609842, compared only by eye
- risk 24: `cAudioManager::ProcessMissionAudio`, `WaitForMissionAudio` in `AudioLogicMission.cpp`, 3fc341c264, compared only by eye
- risk 24: `cSampleManager::LoadPedComment`, `MayPedsTalk` in `SampleBanks.cpp`, 4ab8f6e6ee, compared only by eye
- risk 23: `cAudioManager::ProcessMissionAudio`, `ClearAndStopMissionAudio` in `AudioLogicMissionPlay.cpp`, 36c8e9e380
- risk 21: `cAudioManager::ProcessGarages`, `ProcessGarage` in `AudioLogicGarages.cpp`, 643f31e672, compared only by eye
- risk 21: `cAudioManager::ProcessPlayersVehicleEngine`, `PrepareAccelChannel` in `AudioLogicVehicleEngine.cpp`, 424fca69fe, compared only by eye
- risk 21: `cAudioManager::PlaySuspectLastSeen` in `PolRadio.cpp`, 254dacb9cd, compared only by eye
- risk 21: `cAudioManager::SetupCrimeReport`, `AddPlaceInZone` in `PolRadio.cpp`, 6417f1a59b, compared only by eye
- risk 20: `cAudioManager::ProcessMissionAudio`, `UpdatePoliceMissionAudio` in `AudioLogicMission.cpp`, efb9a1d8c5
- risk 20: `cAudioManager::ProcessMissionAudio`, `StartMissionAudio` in `AudioLogicMission.cpp`, f402f495cb
- risk 20: `cAudioManager::ServicePoliceRadioChannel`, `StartMissionAudio` in `PolRadioChannel.cpp`, e12f5fae09
- risk 18: `MustStopCruising`, `cAudioManager::ProcessPlayersVehicleEngine` in `AudioLogicVehicleEngine.cpp`, f6b52c424c
- risk 18: `cAudioManager::AddReleasingSounds`, `AddReleasingSound` in `AudioQueueReleasing.cpp`, 573d971251, compared only by eye
- risk 17: `CStream::Update`, `RestartTrack` in `StreamPlayback.cpp`, d3d0ecd5cd
- risk 16: `cAudioManager::ServicePoliceRadioChannel`, `CrackleUntilMissionAudioEnds` in `PolRadioChannel.cpp`, 02494fa529
- risk 16: `CStream::Update`, `ReadBufferCounts` in `StreamPlayback.cpp`, a9c7e80475, compared only by eye
- risk 15: `cAudioManager::ProcessSawMillLoop`, `cAudioManager::ProcessShopLoop`, `cAudioManager::ProcessPlaceLoop` in `AudioLogicScriptPlaces.cpp`, b3c0a70c89
- risk 14: `cAudioManager::ProcessSpecial`, `UpdatePlayersVehicleSound` in `AudioLogicVehicle.cpp`, 51c404f644
- risk 14: `cAudioManager::ProcessBridge`, `PlayBridgeSounds` in `AudioLogicWorld.cpp`, 32de2b4efc
- risk 14: `cAudioManager::ServicePoliceRadioChannel`, `NoticeStartOfMissionAudio` in `PolRadioChannel.cpp`, 0822e07232
- risk 13: `cAudioManager::ServicePoliceRadioChannel`, `PausePoliceRadio` in `PolRadioChannel.cpp`, f41b8d80c5
- risk 9: `cAudioManager::ServicePoliceRadioChannel`, `ResumePoliceRadio` in `PolRadioChannel.cpp`, ab35e2e90f
- risk 8: `cAudioManager::ProcessMissionAudio`, `UpdatePlayingMissionAudio` in `AudioLogicMission.cpp`, 5629e409ef
- risk 8: `cAudioManager::ProcessPornCinema`, `cAudioManager::QueuePornCinemaSamples` in `AudioLogicScriptPlaces.cpp`, 637fa92865
- risk 8: `cMusicManager::ServiceGameMode`, `CountDownRetuning` in `MusicInGame.cpp`, b2df932dab
- risk 7: `cPedComments::Process`, `SetReverbOfPedComment` in `AudioLogicPedCommentPlay.cpp`, 4a4e1cb5bd
- risk 7: `cAudioManager::ProcessPlayersVehicleEngine`, `PlaceAccelChannel` in `AudioLogicVehicleEngine.cpp`, 0d8b8f590e
- risk 7: `cMusicManager::ServiceGameMode`, `SetRadioVolume` in `MusicInGame.cpp`, b971c8fa5e
- risk 5: `cAudioManager::SetupCrimeReport`, `AnnounceCrimeInZone` in `PolRadio.cpp`, d0ce4f32f5
- risk 4: `cAudioManager::ProcessActiveQueues`, `FindPositionOfNewSample` in `AudioActive.cpp`, 2f1498d15b
- risk 4: `cAudioManager::ProcessPlayersVehicleEngine`, `StartAccelChannel` in `AudioLogicVehicleEngine.cpp`, ba9348a20c
- risk 4: `cAudioManager::ServicePoliceRadioChannel`, `PlayPoliceMessage` in `PolRadioChannel.cpp`, 28c8e102ac
- risk 3: `cMusicManager::GetRadioInCar`, `IsRadioSilent` in `RadioStation.cpp`, 81bd8b2f69
- risk 2: `CheckEAX3LP`, `AreOtherValuesInRange` in `eax-range.cpp`, eb58aea320
- risk 2: `CStream::Update`, `CStream::KeepBuffersPlaying` in `StreamUpdate.cpp`, d7564c5ed7
- risk 1: `cAudioManager::ProcessBridgeOneShots`, `HasBridgeGoneFromTo` in `AudioLogicWorld.cpp`, 5681c66bc7
- risk 0: `PickCollisionSampleVariant` in `AudioCollisionOneShot.cpp`, bac65456aa
- risk 0: `cAudioManager::GetCollisionOneShotRatio` in `AudioCollisionRatio.cpp`, 1b81cc87a9
- risk 0: `DestroyGameCreatedEntity`, `DestroyEntityOfPlace` in `AudioEntities.cpp`, 25979a622b
- risk 0: `cAudioManager::MissionScriptAudioUsesPoliceChannel` in `AudioLogicMission.cpp`, c568983f78
- risk 0: `SetMaxDistanceOfPedComment` in `AudioLogicPedCommentPlay.cpp`, e055dd9833
- risk 0: `cAudioManager::GetPedCommentSfx` in `AudioLogicPedCommentSfx.cpp`, 3f40e7c1c2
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
- risk 0: `cAudioManager::GetDiabloTalkSfx` in `AudioLogicPedTalkGang.cpp`, 620754acab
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
- risk 0: `FindStationName` in `RadioDisplay.cpp`, 64e20cb341
- risk 0: `HasPlayerVehicleRadio` in `RadioStation.cpp`, b233953e92

## 5. What the city looks like

Drive round each island by day and by night, in rain and fog. Look at lights, shadows, reflections, water, signs that move, the stadium's text, and at things that appear late or vanish.

- risk 81: `CWaterLevel::AddWaterLevel`, `ReadWaterLevels` in `WaterLevel.cpp`, 84d2109fdc, compared only by eye
- risk 81: `CWaterLevel::AddWaterLevel`, `ReadWaterLevels` in `WaterLevelLoad.cpp`, 84d2109fdc, compared only by eye
- risk 77: `PreRenderBuilding`, `StoreLampPostShadow`, `CShadows::StoreShadowForPole` in `ShadowsEntity.cpp`, 54dab20eac, compared only by eye
- risk 70: `CWaterLevel::RemoveIsolatedWater`, `IsIsolatedWater` in `WaterLevel.cpp`, 0c64d1ad51, compared only by eye
- risk 61: `ChooseComponentNotUsedByRules`, `CVehicleModelInfo::ChooseSecondComponent`, `ChooseUnusedComponent` in `VehicleModelInfo.cpp`, f2873deb6c
- risk 55: `ConnectTile`, `IsWestTileConnected` in `WaterLevel.cpp`, 76c6569509
- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `Lines.cpp`, ae74888928, compared only by eye
- risk 37: `FindLightState`, `CEntity::ProcessLightsForEntity` in `EntityLights.cpp`, 658f1292f8, compared only by eye
- risk 32: `RemoveTilesUnderLand`, `FindOpenWaterPoint` in `WaterLevelTiles.cpp`, 7370da59a9, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `ShadowsEntity.cpp`, d16f0000dc, compared only by eye
- risk 27: `RenderSmallSector`, `CWaterLevel::RenderSmallSectors` in `WaterLevelRender.cpp`, 40bf86e97c, compared only by eye
- risk 26: `RenderSmallSector`, `CWaterLevel::RenderOneWavySector` in `WaterLevelRender.cpp`, 290c6dd04f, compared only by eye
- risk 26: `RenderSmallSector`, `CWaterLevel::RenderOneWavySector` in `WaterLevelWaves.cpp`, 290c6dd04f, compared only by eye
- risk 23: `CEntity::ProcessLightsForEntity`, `FlashLight` in `Coronas.cpp`, 9fed38d7f2
- risk 20: `CRenderer::RenderOneNonRoad`, `IsEntityNotDrawn` in `RendererEntity.cpp`, c17f711054, compared only by eye
- risk 19: `CWaterLevel::RenderWater`, `CWaterLevel::RenderLargeSectors` in `WaterLevelRender.cpp`, 62919556bb, compared only by eye
- risk 16: `FindLightState`, `FlashLightAtNight` in `EntityLights.cpp`, cf0f02b44c
- risk 16: `IsEntityNotDrawn` in `RendererEntity.cpp`, 845a063a78, compared only by eye
- risk 13: `CEntity::ProcessLightsForEntity`, `FlickerAtRandom` in `Coronas.cpp`, d51d3d5db7
- risk 11: `SetupMissingEntity`, `RequestModel` in `RendererVisibility.cpp`, ce76c1e02b
- risk 10: `CRenderer::SetupEntityVisibility`, `SetupMissingEntity` in `RendererVisibility.cpp`, ab63c721df
- risk 6: `CEntity::ProcessLightsForEntity`, `IsNight` in `Coronas.cpp`, 20c110535a
- risk 4: `IsBuildingSwitchedOff` in `RendererEntity.cpp`, ca1602b61f
- risk 4: `CRenderer::SetupEntityVisibility`, `SetupLoadedEntity` in `RendererVisibility.cpp`, 9a010ae106
- risk 4: `CWaterLevel::RenderLargeSectors`, `CWaterLevel::RenderLargeSector` in `WaterLevelRender.cpp`, 4470f1b0c9
- risk 3: `IsObjectOrVehicleSwitchedOff` in `RendererEntity.cpp`, 8498849a32
- risk 2: `CRenderer::SetupEntityVisibility`, `SetupFadingEntity` in `RendererVisibility.cpp`, 623792df1e
- risk 0: `IsTreeModel` in `ModelIndices.h`, 672721e0b1
- risk 0: `IsPickupModel` in `ModelIndices.h`, b2d197226d
- risk 0: `AddLightPoint`, `ShinesOnlyInFog` in `EntityLights.cpp`, 1ac2223dbb
- risk 0: `FindLightState`, `FindStateOfBridgeLight`, `FindStateOfFlicker`, `FindStateOfFlash` in `EntityLights.cpp`, fc45ddbcea
- risk 0: `PickRandomUsedCarsMessage` in `FluffAdverts.cpp`, a76c15e1a7
- risk 0: `PickRandomStoreMessage` in `FluffAdverts.cpp`, eb6d971162
- risk 0: `PickRandomEntertainmentMessage` in `FluffMessages.cpp`, a1d42bda46
- risk 0: `PickRandomTrafficMessage` in `FluffMessages.cpp`, ea0304a3a4

## 6. Things that fall and break

Knock over lamp posts, bins, boxes, hydrants and fences, push cars, throw grenades against walls, and stand on something that moves.

- risk 77: `PreRenderBuilding`, `StoreLampPostShadow`, `CShadows::StoreShadowForPole` in `Entity.cpp`, 54dab20eac, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionBetweenObjects` in `PhysicalForces.cpp`, 436a4cd8bd, compared only by eye
- risk 16: `CPhysical::ApplyFriction`, `ApplyFrictionOfPedOnObject` in `PhysicalForces.cpp`, 8751b8d429, compared only by eye
- risk 13: `CPhysical::ProcessShiftSectorList`, `ShiftApart` in `PhysicalShift.cpp`, 83fd48a0da
- risk 9: `CPhysical::ProcessCollisionSectorList_SimpleCar`, `CollideAndRub` in `PhysicalSimpleCar.cpp`, d9bbe9eca6
- risk 6: `CPhysical::ApplyCollision`, `PushTwoBodies` in `PhysicalImpact.cpp`, edc0d6773b
- risk 4: `CPhysical::ProcessCollisionSectorList`, `RubAtEveryPoint` in `PhysicalSectorList.cpp`, c6c5df507b

## 7. Menus and keys

Go through every page of the menu with keyboard, mouse and controller, change keys and every option, load, save and delete a game, look at the map and the statistics. Try a few cheats.

- risk 70: `CMenuManager::Draw`, `CMenuManager::PrintVersionOfMenu` in `Frontend.cpp`, d8e881021d
- risk 67: `CMenuManager::Draw`, `DropUnconfirmedSettings` in `Frontend.cpp`, a71c215d58
- risk 62: `CMenuManager::Draw`, `FindTextOfSelectOption` in `Frontend.cpp`, 39ae1c7da6
- risk 58: `CMenuManager::Draw`, `CMenuManager::DrawBarOfOption` in `Frontend.cpp`, 42da1286c7
- risk 57: `CMenuManager::Draw`, `CMenuManager::IsMouseOnRow` in `Frontend.cpp`, 2314a123c7
- risk 57: `CMenuManager::Draw`, `ShowHelperTextOf` in `Frontend.cpp`, 77fbe32a8c
- risk 56: `CMenuManager::Draw`, `HideHelperTextOf` in `Frontend.cpp`, 67813e1c5b
- risk 56: `CMenuManager::Draw`, `CMenuManager::PrintLabel` in `Frontend.cpp`, ed8dec703c
- risk 55: `CMenuManager::Draw`, `DisplayHelperTextOfPage` in `Frontend.cpp`, 51af8b0617
- risk 54: `CMenuManager::Draw`, `CMenuManager::DrawScrollbar` in `Frontend.cpp`, 0615b7b8b4
- risk 54: `CMenuManager::Draw`, `SetCentreSizeOfMenu` in `Frontend.cpp`, 18576b6ab9
- risk 52: `CMenuManager::Draw`, `IsChosenOption` in `Frontend.cpp`, eed273238c
- risk 41: `CPad::GetCarGunFired`, `CPad::CarGunJustDown`, `IsGunButton` in `PadCar.cpp`, 923b78151b, compared only by eye
- risk 41: `CPad::GetExitVehicle`, `CPad::ExitVehicleJustDown`, `IsExitButton` in `PadCar.cpp`, fb32231e93, compared only by eye
- risk 35: `CMenuManager::ProcessButtonPresses`, `CMenuManager::DoActionOfOption` in `FrontendButtons.cpp`, 5019694b7b, compared only by eye
- risk 35: `CMenuManager::DrawFrontEndNormal`, `DrawIconBackdrop` in `Frontend_PS2.cpp`, 199c908143, compared only by eye
- risk 35: `CMenuManager::DrawMemoryCardStartUpMenus`, `ReadWarningInput` in `Frontend_PS2.cpp`, 86d3a5e36c, compared only by eye
- risk 35: `CMenuManager::InitialiseMenusOnce`, `SetUpDisplay` in `Frontend_PS2.cpp`, 95be3fc6d9, compared only by eye
- risk 30: `CPlaceableShText::Draw`, `CPlaceableShTextTwoLines::Draw`, `PrintInColor` in `FrontEndControls.cpp`, 88d353be59
- risk 30: `CMenuSlider::DrawNormal`, `CMenuSlider::DrawHighlighted` in `FrontEndControlsSlider.cpp`, f0cd24fadf, compared only by eye
- risk 30: `CMenuManager::DrawMemoryCardStartUpMenus`, `DrawSplashForAWhile` in `Frontend_PS2.cpp`, 232381bd44, compared only by eye
- risk 30: `CPad::GetAnaloguePadUp`, `CPad::GetAnaloguePadLeft`, `IsJustPushedNegative` in `PadMenu.cpp`, aff428f79d
- risk 30: `CPad::GetAnaloguePadDown`, `CPad::GetAnaloguePadRight`, `IsJustPushedPositive` in `PadMenu.cpp`, f65d090880
- risk 30: `CPad::GetPedWalkLeftRight`, `CPad::GetPedWalkUpDown`, `CPad::GetAnalogueUpDown`, `WalkWith` in `PadOnFoot.cpp`, ec43b467c2
- risk 29: `CPad::GetCarGunUpDown`, `CPad::GetCarGunLeftRight`, `TurnGunWith` in `PadCar.cpp`, 69d676fdf2
- risk 27: `CMenuManager::PrintControlsOfAction`, `CMenuManager::DrawControllerScreenExtraText` in `FrontendControllerSetup.cpp`, 8d71004f5b, compared only by eye
- risk 27: `CPad::GetBrake`, `CPad::GetAccelerate`, `PressPedal` in `PadCar.cpp`, ebf8061ad2
- risk 25: `ReadUpAndDownPressed`, `IsDownPressed` in `FrontendPs2Input.cpp`, 14600d2953, compared only by eye
- risk 25: `ReadLeftAndRightHeld`, `IsRightHeld` in `FrontendPs2Input.cpp`, 1f6ce1493a, compared only by eye
- risk 25: `ReadLeftAndRightPressed`, `IsLeftPressed` in `FrontendPs2Input.cpp`, 27a8a0abd0, compared only by eye
- risk 25: `ReadUpAndDownHeld`, `IsUpHeld` in `FrontendPs2Input.cpp`, 306b7bf2ca, compared only by eye
- risk 25: `ReadCross`, `IsCrossPressed` in `FrontendPs2Input.cpp`, 915cf91a9d, compared only by eye
- risk 25: `ReadLeftAndRightHeld`, `IsLeftHeld` in `FrontendPs2Input.cpp`, c994eff649, compared only by eye
- risk 25: `CMenuManager::ProcessControllerInput`, `IsTrianglePressed` in `FrontendPs2Input.cpp`, d72820194f, compared only by eye
- risk 25: `ReadUpAndDownHeld`, `IsDownHeld` in `FrontendPs2Input.cpp`, d843fef802, compared only by eye
- risk 25: `ReadUpAndDownPressed`, `IsUpPressed` in `FrontendPs2Input.cpp`, ef8c0267d1, compared only by eye
- risk 25: `ReadLeftAndRightPressed`, `IsRightPressed` in `FrontendPs2Input.cpp`, f9b452afc0, compared only by eye
- risk 24: `CMenuManager::DrawControllerBound`, `FindActionInVehicle` in `FrontendControllerBound.cpp`, ae38621c37, compared only by eye
- risk 24: `CPad::GetSteeringLeftRight`, `CPad::GetSteeringUpDown`, `SteerWith` in `PadCar.cpp`, d9d134c17d
- risk 23: `CPlaceableShText::Draw`, `CPlaceableShTextTwoLines::Draw`, `ResetTextStyle` in `FrontEndControls.cpp`, e58ea22d73
- risk 23: `CMenuOnOff::Draw`, `CMenuOnOff::DrawNormal`, `CMenuOnOff::DrawHighlighted`, `SetOptionTexts` in `FrontEndControlsOnOff.cpp`, e194b2622e
- risk 23: `CMenuPageAnyMove::GoUpMenuOnPage`, `CMenuPageAnyMove::GoDownMenuOnPage`, `CMenuPageAnyMove::GoLeftMenuOnPage`, `CMenuPageAnyMove::GoRightMenuOnPage` in `FrontEndControlsPage.cpp`, 48c11207f0
- risk 23: `CMenuSlider::DrawNormal`, `CMenuSlider::DrawHighlighted` in `FrontEndControlsSlider.cpp`, e3d0990324
- risk 23: `IsJustPushedBelow`, `IsJustPushedAbove`, `IsJustPushedNegative`, `IsJustPushedPositive` in `PadMenu.cpp`, f454ab2065
- risk 20: `CControllerConfigManager::UpdateJoyInConfigMenus_ButtonUp`, `ReleaseButton` in `ControllerMenuButtons.cpp`, 7c08a0c8af
- risk 20: `CControllerConfigManager::GetWideStringOfCommandKeys`, `FindButtonTexts` in `ControllerTextCommandKeys.cpp`, b6e3b5ca0c
- risk 20: `CControllerConfigManager::GetControllerSettingTextKeyBoard`, `GetTextOfSpecialKey` in `ControllerTextKeyboard.cpp`, 795b472c04
- risk 20: `CMenuManager::DrawFrontEndNormal`, `CMenuManager::DrawBottomBar` in `FrontendBackground.cpp`, 1c6ae46855
- risk 20: `CMenuManager::DrawFrontEndNormal`, `SetRenderStatesOfPanel` in `FrontendBackground.cpp`, 318a4e93a3
- risk 20: `CMenuManager::DrawFrontEndNormal`, `GetIconOfPage` in `FrontendBackground.cpp`, 37ac1af786
- risk 20: `CMenuManager::DrawFrontEndNormal`, `AdvanceMenuFade` in `FrontendBackground.cpp`, 4cad25c02c
- risk 20: `CMenuManager::DrawFrontEndNormal`, `DrawPageOfScreen` in `FrontendBackground.cpp`, 51c1fba568
- risk 20: `CMenuManager::DrawFrontEndNormal`, `AdvanceFade` in `FrontendBackground.cpp`, 9ad23c7dca
- risk 20: `CMenuManager::DrawFrontEndNormal`, `CMenuManager::DrawHelpForButtons` in `FrontendBackground.cpp`, a518fdf541
- risk 20: `CMenuManager::DrawFrontEndNormal`, `SetColourOfTab` in `FrontendBackground.cpp`, aef73bb67e
- risk 20: `CMenuManager::DrawFrontEndNormal`, `IsOnOptionInUse` in `FrontendBackground.cpp`, e2f61ee601
- risk 20: `CMenuManager::ProcessButtonPresses`, `RestoreDisplaySettings` in `FrontendButtons.cpp`, 064e9ac0c6
- risk 20: `CMenuManager::ProcessButtonPresses`, `RestoreControls` in `FrontendButtons.cpp`, b74c41d853
- risk 20: `CMenuManager::ProcessButtonPresses`, `DragSlider` in `FrontendButtons.cpp`, bf6d1c8c24
- risk 20: `CMenuManager::HoverColumn`, `IsMouseBetween` in `FrontendControllerSetup.cpp`, 929d3232b8, compared only by eye
- risk 20: `CMenuManager::DrawPlayerSetupScreen`, `CMenuManager::DrawScrollUpButton` in `FrontendPlayerSetup.cpp`, 40a1beb022
- risk 20: `CMenuManager::SwitchMenuOnAndOff`, `OpenSaveMenu` in `FrontendProcess.cpp`, 6b9d69657b
- risk 20: `CMenuManager::ProcessControllerInput`, `ReadUpAndDownPressed` in `Frontend_PS2.cpp`, 3863d74cf7
- risk 20: `CMenuManager::InitialiseMenuContents`, `ShowSettings` in `Frontend_PS2.cpp`, 9a4f8652e4
- risk 20: `CMenuManager::ProcessControllerInput`, `ReadUpAndDownHeld` in `Frontend_PS2.cpp`, b817a42205
- risk 20: `CMenuManager::ProcessControllerInput`, `ReadLeftAndRightPressed` in `Frontend_PS2.cpp`, e6c5734493
- risk 20: `CPad::Update`, `ReadDualShock` in `PadRead.cpp`, ba3522b0fa
- risk 19: `CMenuMultiChoice::Draw`, `CMenuMultiChoice::DrawNormal`, `CMenuMultiChoice::DrawHighlighted`, `DrawPlainOptions` in `FrontEndControlsChoice.cpp`, ef97ca091f
- risk 19: `CMenuManager::DrawControllerBound`, `FindActionOnFoot` in `FrontendControllerBound.cpp`, 28f809f7b6, compared only by eye
- risk 17: `CMenuManager::ProcessButtonPresses`, `SelectSkin` in `FrontendButtons.cpp`, 05766a7c7a
- risk 17: `CMenuManager::DrawControllerBound`, `FindActionOfRow` in `FrontendControllerBound.cpp`, 51d0a609b7, compared only by eye
- risk 16: `CPad::DoCheats`, `AddToCheatIfPressed` in `PadCheats.cpp`, c162397266
- risk 13: `CMenuManager::GoToFirstRowByKey`, `CMenuManager::GoToLastRowByKey`, `CMenuManager::ShowRowsOfListFrom` in `FrontendList.cpp`, a550235e79
- risk 12: `CMenuManager::ProcessControllerInput`, `ReadCross` in `Frontend_PS2.cpp`, a608d12998
- risk 12: `EditNavigationKeys`, `TakeKeyIfDown` in `PadEdit.cpp`, 34f9c07e29
- risk 11: `CMenuSlider::Draw`, `IsSelectedTextColor` in `FrontEndControlsSlider.cpp`, 775abe28db
- risk 11: `PageUpByKey`, `PageDownByKey`, `IsNewPressOnList` in `FrontendList.cpp`, cfe79a74cc
- risk 11: `DrawTopOfMap`, `DrawMiddleOfMap`, `DrawBottomOfMap`, `IsTileOnScreen` in `FrontendMap.cpp`, c1f4e98273
- risk 11: `EditPadOperatorKeys` in `PadEdit.cpp`, 4c34d299a5
- risk 11: `EditPadDigitKeys` in `PadEdit.cpp`, 648f15b0c2
- risk 11: `EditHighPadDigitKeys` in `PadEdit.cpp`, aa8ff4274f
- risk 10: `CMenuManager::ProcessButtonPresses`, `ChangeValueOfOption` in `FrontendButtons.cpp`, ca36a6a57f
- risk 10: `CMenuManager::DrawControllerBound`, `CMenuManager::HighlightInVehicle` in `FrontendControllerBound.cpp`, 230eebf523
- risk 10: `CMenuManager::ProcessList`, `CMenuManager::GoToLastRowByKey` in `FrontendList.cpp`, 59f25a21eb
- risk 10: `CMenuManager::ProcessList`, `CMenuManager::GoToFirstRowByKey` in `FrontendList.cpp`, 9ce42b1a1c
- risk 10: `MoveSliderWithKeys`, `MoveSliderInTime` in `FrontendOptionValues.cpp`, 5ea9e4d55e
- risk 10: `CMenuManager::WorkOutMenuState`, `IsStartPressed` in `Frontend_PS2.cpp`, 387fee7803
- risk 10: `EditAltAndWinKeys` in `PadEdit.cpp`, 20e40b3c99
- risk 10: `EditModifierKeys` in `PadEdit.cpp`, 2df7e7b7ec
- risk 10: `EditArrowKeys` in `PadEdit.cpp`, 99023064c9
- risk 10: `EditShiftAndCtrlKeys` in `PadEdit.cpp`, ba4c357c90
- risk 9: `CMenuManager::DoActionOfOption`, `HasUsableSlot` in `FrontendOptionActions.cpp`, b3480fa317
- risk 8: `CMenuManager::ThingsToDoBeforeGoingBack`, `RestoreUnsavedSettings` in `FrontendButtons.cpp`, ce84c47b49
- risk 5: `CControllerConfigManager::LoadSettings`, `IsSkippedAction` in `ControllerConfig.cpp`, 1d13d12461
- risk 5: `CMenuManager::SwitchMenuOnAndOff`, `CloseMenu` in `FrontendProcess.cpp`, 86d22218ec
- risk 4: `FindHoveredPart`, `IsMouseOnControlsBackButton` in `FrontendControllerSetup.cpp`, a835dfca76
- risk 3: `CMenuManager::ProcessList`, `HasClickedScrollButton` in `FrontendList.cpp`, e01ade34b8
- risk 2: `CControllerConfigManager::GetIsKeyboardKeyJustDown`, `IsSpecialKeyJustDown` in `ControllerKeyJustDown.cpp`, 632be86fc4
- risk 2: `CMenuManager::ProcessButtonPresses`, `ClickOption` in `FrontendButtons.cpp`, 2ef79ba28e
- risk 2: `CMenuManager::ProcessButtonPresses`, `PlaySoundOfSlider` in `FrontendButtons.cpp`, f5ce74283d
- risk 2: `CMenuManager::DrawPlayerSetupScreen`, `TidyUpSkinName` in `FrontendPlayerSetup.cpp`, 15419ae672
- risk 0: `IsSpecialKeyDown` in `ControllerKeyDown.cpp`, 64db0e81aa
- risk 0: `IsSpecialKeyJustDown` in `ControllerKeyJustDown.cpp`, fe522a47d6
- risk 0: `CControllerConfigManager::GetIsMouseButtonUp`, `IsWheelOrSideButtonUp` in `ControllerKeys.cpp`, 1e36837eb1
- risk 0: `CControllerConfigManager::GetIsMouseButtonDown`, `IsWheelOrSideButtonDown` in `ControllerKeys.cpp`, 203dd371f3
- risk 0: `PressPadButton`, `PressStickOrShoulder` in `ControllerMenuButtons.cpp`, 67f4636083
- risk 0: `ReleaseButton`, `ReleaseStickOrShoulder` in `ControllerReleaseButton.cpp`, fd432bafb6
- risk 0: `FindTextOfMouseButton` in `ControllerText.cpp`, b64f9d4c99
- risk 0: `GetTextOfNamedKey` in `ControllerTextKeyboard.cpp`, 3db07c851f
- risk 0: `GetTextOfSpecialKey` in `ControllerTextKeyboard.cpp`, d4e313d7be
- risk 0: `GetTextOfSpecialKey`, `GetTextOfNamedKey` in `ControllerTextKeyboard.cpp`, ef6fd59d98
- risk 0: `FindSpriteOfPageBefore` in `FrontendBackground.cpp`, 371449de50
- risk 0: `FindSpriteOfThisPage` in `FrontendBackground.cpp`, 6e30642f76
- risk 0: `HasPlainOptionSound`, `IsOneOf` in `FrontendButtons.cpp`, 6e55b76343
- risk 0: `DragSlider`, `DragSliderDown` in `FrontendButtons.cpp`, 6fa198471c
- risk 0: `FindActionOnFoot`, `FindFixedActionOnFoot` in `FrontendControllerBound.cpp`, 98ec62ba2e
- risk 0: `FindFixedActionOnFoot` in `FrontendControllerBound.cpp`, a7ee65a447
- risk 0: `CMenuManager::DoActionOfOption` in `FrontendOptionActions.cpp`, 18bc4e8adc
- risk 0: `CMenuManager::DoActionOfOption`, `ChangeSettings`, `StartOrStopGame`, `ReloadOrShowPlaces` in `FrontendOptionActions.cpp`, 5ad88d0f72
- risk 0: `FindNameOfMap` in `FrontendOptionTexts.cpp`, 7ca9de1db3
- risk 0: `FindNameOfGameType` in `FrontendOptionTexts.cpp`, baa1496d18
- risk 0: `ChangeValueOfOption`, `ChangeValueOfControls`, `ChangeValueOfSound` in `FrontendOptionValues.cpp`, 82e0c58167
- risk 0: `CMenuManager::SaveLoadFileError_SetUpErrorScreen` in `FrontendProcess.cpp`, 7a66066ec6

## 8. The window and the pictures

Start the game, change the resolution, window and full screen, and leave it with Alt+Tab and come back.

`glfw.cpp` is not part of the Windows build. It compiles and links on macOS (full build of 4e47a6ee2, Release, macosx-arm64-librw_gl3_glfw-oal), but nobody has played with it: play these on a Mac.

- risk 52: `CPostFX::Render`, `EnsureBuffersAreOpen` in `postfx.cpp`, fa92639b97
- risk 50: `RwRenderStateSet` in `fake.cpp`, 9025c21757
- risk 50: `RwRenderStateGet` in `fake.cpp`, d0f5cd4c54
- risk 35: `CVisibilityPlugins::RenderVehicleHiDetailCB`, `CVisibilityPlugins::RenderTrainHiDetailCB`, `RenderUnlessFacingAway` in `VisibilityVehicles.cpp`, 689e3cb8e9, compared only by eye
- risk 35: `WinMain`, `InitialiseGameOnce` in `glfw.cpp`, 1b8087f4c3, compared only by eye
- risk 35: `WinMain`, `StartPlayingGame` in `glfw.cpp`, 81371fc787, compared only by eye
- risk 35: `WinMain`, `ProcessGameState` in `glfw.cpp`, 905209fdbc, compared only by eye
- risk 35: `WinMain`, `LoadSettingsFiles` in `glfw.cpp`, 9f115486df, compared only by eye
- risk 35: `WinMain`, `ProcessFrontend` in `glfw.cpp`, b8b09c4faf, compared only by eye
- risk 30: `HandleKeyDown`, `HandleKeyUp`, `SetNamedKey` in `events.cpp`, 551da37203
- risk 28: `CreateTxdImageForVideoCard`, `WriteTxdDirectory` in `TexRead.cpp`, 03d682cb9b, compared only by eye
- risk 28: `WinMain`, `StartModelViewer` in `glfw.cpp`, acddc19943, compared only by eye
- risk 20: `psInitialize`, `FindOperatingSystem` in `glfw.cpp`, 53daffcc7a
- risk 20: `psSelectDevice`, `SetScreenSize` in `glfw.cpp`, 7a184ed188
- risk 20: `psInitialize`, `FindAvailableMemory` in `glfw.cpp`, d5516e522f
- risk 20: `initkeymap`, `MapCharacterKeys` in `glfw.cpp`, e914cecf69
- risk 20: `WinMain`, `InitPlayingGame` in `win.cpp`, 36b7309f85
- risk 20: `WinMain`, `StartGameEngine` in `win.cpp`, b5608540c0
- risk 18: `WinMain`, `ShowMemoryCardMenus` in `win.cpp`, eb9632b6b4
- risk 15: `WinMain`, `StartIntroMovie` in `win.cpp`, 49024daf1f
- risk 11: `CreateTxdImageForVideoCard`, `ReportMissingTxdImage` in `TexRead.cpp`, a34a5b1312
- risk 11: `WinMain`, `OpenModelViewer` in `win.cpp`, e4a593d662
- risk 10: `psInitialize`, `FindMemorySizes` in `win.cpp`, 2cc87a3538
- risk 6: `AtomicFirstPass`, `IsMeshToBlend` in `custompipes_d3d9.cpp`, bf4bc8555a
- risk 5: `CreateTxdImageForVideoCard`, `IsWindowsNT` in `TexRead.cpp`, 82d47667d6
- risk 2: `WinMain`, `ReadSettingsFiles` in `win.cpp`, 4377f48db9
- risk 0: `SetNamedKey` in `events.cpp`, 65b071bf1b
- risk 0: `HandleEventByDefault`, `HandleStartOrStop` in `skeleton.cpp`, ef32942095
- risk 0: `TranslatePlainKey` in `winInput.cpp`, 3b73f64b1a
- risk 0: `TranslateKey`, `TranslateKeyOfTwo` in `winInput.cpp`, 7d6ca8b80a
- risk 0: `TranslateKey`, `TranslatePlainKey` in `winInput.cpp`, 82bd347da6
- risk 0: `TranslateKeyOfTwo` in `winInput.cpp`, c1f9dae0e4
- risk 0: `MainWndProc`, `HandleMouseButtonMessage` in `winMessages.cpp`, fe7d2be284

## 9. Missions

Play a few missions on each island from start to end, fail one, and start taxi, vigilante, ambulance and fire engine missions. Look at the texts and the timers.

- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script2.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script3Commands700.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script5Area.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script5Collective.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `Script5Locate.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `ScriptCommands0.cpp`, aadbea54e3, compared only by eye
- risk 50: `CRunningScript::ProcessCommands300To399`, `CheckShootingInArea`, `CRunningScript::PlayerInAreaCheckCommand`, `CRunningScript::CharInAreaCheckCommand` in `ScriptCommands100.cpp`, aadbea54e3, compared only by eye
- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `Script5Debug.cpp`, ae74888928, compared only by eye
- risk 45: `CRunningScript::IsSniperBulletInArea`, `CRunningScript::LocateSniperBulletCommand`, `CBulletInfo::TestForSniperBullet` in `Script4AreaChecks.cpp`, cf010394c5, compared only by eye
- risk 45: `CRunningScript::IsSniperBulletInArea`, `CRunningScript::LocateSniperBulletCommand`, `CBulletInfo::TestForSniperBullet` in `Script5LocateCar.cpp`, cf010394c5, compared only by eye
- risk 45: `CTheScripts::ScriptDebugLine3D`, `CTheScripts::DrawDebugSquare`, `CTheScripts::DrawDebugAngledSquare`, `CTheScripts::DrawDebugCube` in `Script5Debug.cpp`, 711ba4e04f, compared only by eye
- risk 45: `CTheScripts::ScriptDebugLine3D`, `CTheScripts::DrawDebugSquare`, `CTheScripts::DrawDebugAngledSquare`, `CTheScripts::DrawDebugCube` in `Script5DebugDraw.cpp`, 711ba4e04f, compared only by eye
- risk 38: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddOneOffSound` in `Script2.cpp`, 6717922c92, compared only by eye
- risk 38: `CRunningScript::ProcessCommands500To599`, `CRunningScript::RestartCriticalMission` in `Script3.cpp`, 3f2f896ec9, compared only by eye
- risk 38: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharObjRunToCoord` in `Script3.cpp`, afe023f996, compared only by eye
- risk 38: `CRunningScript::ProcessCommands800To899`, `CRunningScript::GetRandomCarOfTypeInZone` in `Script4.cpp`, 5717c925e0, compared only by eye
- risk 36: `StoreVehiclePlayerIsIn`, `CRunningScript::ProcessCommands200To299`, `StoreVehicle` in `ScriptCommands200.cpp`, 18b403d098, compared only by eye
- risk 35: `CTheScripts::Process`, `UpdateMissionRetry` in `Script.cpp`, 16e332f9d2, compared only by eye
- risk 35: `CRunningScript::SwapNearestBuildingModel`, `CRunningScript::SetVisibilityOfClosestObjectOfType`, `CWorld::FindObjectsOfTypeInRange`, `CWorld::FindObjectsOfTypeInRangeSectorList` in `Script4Commands900Long.cpp`, feb260751e
- risk 35: `CRunningScript::SwapNearestBuildingModel`, `CRunningScript::SetVisibilityOfClosestObjectOfType`, `CWorld::FindObjectsOfTypeInRange`, `CWorld::FindObjectsOfTypeInRangeSectorList` in `Script4Objects.cpp`, feb260751e
- risk 35: `CRunningScript::ProcessCommands1100To1199`, `FindClosestEntity` in `Script6.cpp`, d26655137e, compared only by eye
- risk 34: `CRunningScript::ProcessCommands500To599`, `CRunningScript::DrawCorona` in `Script3.cpp`, 7d02b99f6b, compared only by eye
- risk 31: `CRunningScript::IsCarDeadInArea3D`, `RemoveParticleObjectsInArea`, `CRunningScript::IsCharInArea3D`, `CRunningScript::IsCarInArea3D` in `Script2CarDeadInArea.cpp`, c61c18aa5c, compared only by eye
- risk 31: `CRunningScript::IsCarDeadInArea3D`, `RemoveParticleObjectsInArea`, `CRunningScript::IsCharInArea3D`, `CRunningScript::IsCarInArea3D` in `Script4ParticleEffects.cpp`, c61c18aa5c, compared only by eye
- risk 31: `CRunningScript::IsCarDeadInArea3D`, `RemoveParticleObjectsInArea`, `CRunningScript::IsCharInArea3D`, `CRunningScript::IsCarInArea3D` in `ScriptInArea.cpp`, c61c18aa5c, compared only by eye
- risk 31: `CRunningScript::IsCarDeadInArea3D`, `RemoveParticleObjectsInArea`, `CRunningScript::IsCharInArea3D`, `CRunningScript::IsCarInArea3D` in `ScriptPlayerInArea3D.cpp`, c61c18aa5c, compared only by eye
- risk 31: `CRunningScript::ProcessCommands800To899`, `CRunningScript::SetVisibilityOfClosestObjectOfType` in `Script4.cpp`, beb3034a9f, compared only by eye
- risk 31: `CRunningScript::PlayerInAngledAreaCheckCommand`, `CTheScripts::HighlightImportantAngledArea` in `Script5Area.cpp`, 9a02a2b020, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400.cpp`, 1744d3250c, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `Script2Commands400Cases.cpp`, 1744d3250c, compared only by eye
- risk 30: `CRunningScript::ProcessCommands400To499`, `CRunningScript::ProcessCommands700To799`, `CMessages::AddMessageWithNumber` in `Script2Commands400.cpp`, b1ba54cb3c, compared only by eye
- risk 30: `CRunningScript::ProcessCommands400To499`, `CRunningScript::ProcessCommands700To799`, `CMessages::AddMessageWithNumber` in `Script3Commands700.cpp`, b1ba54cb3c, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `Script4Commands900.cpp`, d16f0000dc, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `Script4World.cpp`, d16f0000dc, compared only by eye
- risk 30: `ClearAreaOfCars`, `CWorld::ClearCarsFromArea` in `Script4Commands900.cpp`, 82aa39409e, compared only by eye
- risk 30: `CRunningScript::ClearAreaOfChars`, `CWorld::ClearPedsFromArea` in `Script6Long.cpp`, c76caab76f, compared only by eye
- risk 29: `CRunningScript::ProcessCommands700To799`, `CMessages::AddMessageSoonWithNumber` in `Script3Commands700.cpp`, 80a3c13017, compared only by eye
- risk 29: `IsWithinDistance2D`, `CRunningScript::LocateCarCommand` in `Script5LocateCarOnly.cpp`, 51f2bd0d1c, compared only by eye
- risk 28: `CRunningScript::ProcessCommands900To999`, `CRunningScript::CreateRandomCarForCarPark` in `Script4Commands900.cpp`, 94950eaf2d
- risk 28: `CRunningScript::ProcessCommands100To199`, `CRunningScript::SetCarCoordinates` in `ScriptCommands100.cpp`, 490820cdb4
- risk 28: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CreateChar` in `ScriptCommands100.cpp`, acfb126be3
- risk 27: `CRunningScript::SlideObject`, `SlideTowards` in `Script4Objects.cpp`, 3d5ab5f450, compared only by eye
- risk 27: `ChooseKindOfServicePed`, `SetKindOfPedType` in `ScriptCommands200Long.cpp`, a52173539c
- risk 26: `ChooseKindOfServicePed`, `SetKindOfPedType` in `Script2CharAsPassenger.cpp`, f2fbda1e67
- risk 26: `CRunningScript::ProcessCommands800To899`, `CRunningScript::CreateRandomChar` in `Script4.cpp`, aee1dcca38, compared only by eye
- risk 26: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::LoadAndLaunchMissionInternal` in `Script6.cpp`, fe633c2573, compared only by eye
- risk 25: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CreatePickup` in `Script3.cpp`, 95fe3f6d74, compared only by eye
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetGarageWithCarModel` in `Script3.cpp`, 0d9311fe4c
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnCharToFaceChar` in `Script3.cpp`, 12fe2e70e0
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCharHealth` in `Script3.cpp`, ad734fc1fa
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnPlayerToFaceChar` in `Script3.cpp`, c3d1e034a5
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetTargetCarForMissionGarage` in `Script3.cpp`, cd96e1e894
- risk 23: `CRunningScript::ProcessCommands500To599`, `CRunningScript::TurnCharToFacePlayer` in `Script3.cpp`, e61c76e532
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
- risk 23: `ChooseModelOfSpecialPed`, `SetKindOfPedType` in `ScriptCreateChar.cpp`, 6d25299caf
- risk 22: `CRunningScript::LocatePlayerCharCommand`, `DrawDebugArea` in `Script5LocatePlayerNearChar.cpp`, 5cbe4950e0, compared only by eye
- risk 22: `CRunningScript::ProcessCommands200To299`, `CreateMissionObject` in `ScriptCommands200.cpp`, a840279c6c, compared only by eye
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::CharLookAtCharAlways` in `Script3.cpp`, 6a05f83973
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::PlayerLookAtCharAlways` in `Script3.cpp`, a453998e22
- risk 21: `CRunningScript::ProcessCommands500To599`, `CRunningScript::StopPlayerLooking` in `Script3.cpp`, ff55a20702
- risk 21: `CRunningScript::ProcessCommands800To899`, `CRunningScript::ExplodePlayerHead` in `Script4.cpp`, 5c7c1fdc97
- risk 21: `CRunningScript::ProcessCommands800To899`, `CRunningScript::PlaceObjectRelativeToCar` in `Script4.cpp`, 8241ac46ac
- risk 21: `CRunningScript::ProcessCommands800To899`, `CRunningScript::WarpCharIntoCar` in `Script4.cpp`, 8875d9c457
- risk 20: `CRunningScript::ProcessCommands700To799`, `IsRandomPedFree` in `Script3Commands700.cpp`, cfff5b5574
- risk 20: `CTheScripts::LoadAllScripts`, `FindInvisibleEntity` in `Script5.cpp`, 9bd593dd28
- risk 20: `CTheScripts::SaveAllScripts`, `SaveInvisibilitySettings` in `Script5.cpp`, f334dc6fe7
- risk 20: `CRunningScript::ProcessCommands200To299`, `SeatMissionDriver` in `ScriptCommands200.cpp`, 001228e76d, compared only by eye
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
- risk 18: `GetRandomCopInArea`, `TakeCopIfFreeInArea` in `Script6Peds.cpp`, 4701d86917
- risk 18: `GetRandomCopInArea`, `GetRandomCopInZone`, `IsRandomCopFree` in `Script6Peds.cpp`, 685ead1122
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
- risk 16: `CTheScripts::LoadAllScripts`, `FindSwappedBuilding` in `Script5.cpp`, 48d41f3e5d
- risk 16: `CRunningScript::LocateCharCharCommand`, `IsWithinRectangle` in `Script5LocateCharNearChar.cpp`, 10436f403d, compared only by eye
- risk 16: `CRunningScript::LocatePlayerCharCommand`, `IsWithinRectangle` in `Script5LocatePlayerNearChar.cpp`, 4703c343ca, compared only by eye
- risk 15: `CRunningScript::SetCharObjGuardArea`, `CRunningScript::SetCharObjGotoAreaOnFoot`, `SetObjectiveForArea` in `Script2CharObjectives.cpp`, efbc28b28b
- risk 15: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetPlayerHealth` in `Script3.cpp`, 8dfd11e014
- risk 15: `CRunningScript::ProcessCommands500To599`, `CRunningScript::PrintWithNumberBigQ` in `Script3.cpp`, ab3b2a15bf
- risk 15: `CRunningScript::ProcessCommands500To599`, `CRunningScript::SetCarHealth` in `Script3.cpp`, d687206d0c
- risk 15: `CRunningScript::GetRandomCharInArea`, `TakePedIfFreeInArea` in `Script3RandomChar.cpp`, 334a115724
- risk 15: `SetUpsidedownCarNotDamaged`, `GetCarColours`, `SwitchVehicleWeapons`, `IsCarDoorClosed` in `Script6Cars.cpp`, 8bd52548e3
- risk 15: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CharWanderDir` in `ScriptCommands100.cpp`, 3e2eff008f
- risk 14: `CRunningScript::ProcessCommands100To199`, `CRunningScript::SetCharCoordinates` in `ScriptCommands100.cpp`, ad9cdd1402
- risk 13: `CTheScripts::AddToBuildingSwapArray`, `ChangeBuildingSwap` in `Script4World.cpp`, 4fe589d715
- risk 13: `CRunningScript::CarInAreaCheckCommand`, `SwapIfReversed` in `Script5Area.cpp`, 20500de3be
- risk 13: `CRunningScript::CharInAreaCheckCommand`, `SwapIfReversed` in `Script5AreaChar.cpp`, 4ab03e8ab0
- risk 13: `CRunningScript::PlayerInAreaCheckCommand`, `SwapIfReversed` in `Script5AreaPlayer.cpp`, b579777f93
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
- risk 11: `CRunningScript::ProcessCommands200To299`, `TakePlayerOutOfVehicle` in `ScriptCommands200.cpp`, e0d4ba6653
- risk 11: `CRunningScript::ProcessCommands200To299`, `CRunningScript::StoreCarCharIsIn` in `ScriptCommands200.cpp`, f3fafda4a4
- risk 10: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCharTouchingObject` in `Script2.cpp`, 07f0d20868
- risk 10: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCharInZone` in `Script2.cpp`, 3a31278114
- risk 10: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsPlayerTouchingObject` in `Script2.cpp`, d737d18377
- risk 10: `CRunningScript::ProcessCommands400To499`, `CRunningScript::GiveWeaponToChar` in `Script2Commands400.cpp`, b3e2aa2e69
- risk 10: `SetCharObjCatchTrain`, `SetCharObjHailTaxi`, `GiveCharObjective` in `Script4.cpp`, b7818ba8e1
- risk 10: `CRunningScript::RemoveParticleEffectsInArea`, `RemoveParticleObjectsInArea` in `Script4ParticleEffects.cpp`, 5e5c607995
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCharStaysInCurrentLevel` in `Script6.cpp`, 254131c03d
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCharIgnoreLevelTransitions` in `Script6.cpp`, 5a8aca6e1a
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCarCanBeDamaged` in `Script6.cpp`, 5f13e2fa34
- risk 10: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCarStaysInCurrentLevel` in `Script6.cpp`, 98ac148301
- risk 10: `CRunningScript::ProcessCommands0To99`, `CRunningScript::SetPlayerCoordinates` in `ScriptCommands0.cpp`, 47038cdc25
- risk 10: `CRunningScript::ProcessCommands200To299`, `CRunningScript::StoreCarPlayerIsIn` in `ScriptCommands200.cpp`, 5f6f6f8327
- risk 9: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCarDeadInArea3D` in `Script2.cpp`, 66d62ca58e
- risk 9: `CRunningScript::ProcessCommands300To399`, `CRunningScript::IsCarDeadInArea2D` in `Script2.cpp`, 799dc1bdd4
- risk 9: `CRunningScript::ProcessCommands1100To1199` in `Script6.cpp`, ae72dcd65e
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForObjectOld` in `Script2.cpp`, 2d91e6f052
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForCarOld` in `Script2.cpp`, 66ae64fefe
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::SetPlayerHeading` in `Script2.cpp`, 8aa8ea964f
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForObject` in `Script2.cpp`, 908b06b9b2
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::SetCharHeading` in `Script2.cpp`, bf9c0bd682
- risk 8: `CRunningScript::ProcessCommands300To399`, `CRunningScript::AddBlipForCharOld` in `Script2.cpp`, c95eb1b9c3
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjGuardArea` in `Script2Commands400.cpp`, 0609d4677d
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjGuardSpot` in `Script2Commands400.cpp`, 19a01ba64a
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjGotoAreaOnFoot` in `Script2Commands400.cpp`, 1d320bd6b1
- risk 8: `CRunningScript::ProcessCommands400To499`, `CRunningScript::SetCharObjFleeCharOnFootTillSafe` in `Script2Commands400.cpp`, 2403d37f6c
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
- risk 8: `SetCharHeedThreats`, `SetCharProofs`, `CollectPed` in `Script3Commands600.cpp`, bcdef307c6
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::SetCarOnlyDamagedByPlayer` in `Script3Commands600.cpp`, ca8c1e79df
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::AddSpriteBlipForChar` in `Script3Commands600.cpp`, cb3a6c128b
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::GetNumberOfCarsCollectedByGarage` in `Script3Commands600.cpp`, d5624bb7c5
- risk 8: `CRunningScript::ProcessCommands600To699`, `CRunningScript::MessageWait` in `Script3Commands600.cpp`, fa00d3c8ae
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::BoatStop` in `Script3Commands700.cpp`, 0561c7a0b9
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::SetCharObjFollowCharInFormation` in `Script3Commands700.cpp`, 4a9b25a185
- risk 8: `CRunningScript::ProcessCommands700To799`, `PutPickupAboveGroundIfNoHeight` in `Script3Commands700.cpp`, 5a1a2b2fc2
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::IsCharInCharsGroup` in `Script3Commands700.cpp`, a2d7dfffa5
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::BoatGotoCoords` in `Script3Commands700.cpp`, a362eeb344
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::SetBoatCruiseSpeed` in `Script3Commands700.cpp`, c41558f1dc
- risk 8: `CRunningScript::ProcessCommands700To799`, `CRunningScript::CarGotoCoordinatesAccurate` in `Script3Commands700.cpp`, d894805935
- risk 8: `CRunningScript::SetGarageWithCarModel`, `CRunningScript::SetGarage`, `AddGarageInScriptArea` in `Script3Places.cpp`, 6f8f8a5087
- risk 8: `CRunningScript::SwitchPedRoadsOn`, `CRunningScript::SwitchPedRoadsOff`, `SwitchPedRoadsOffInScriptArea` in `Script3Places.cpp`, 75b573b26e
- risk 8: `CRunningScript::ArmCarWithBomb`, `CRunningScript::SetTaxiLights`, `GetCarOfScript` in `Script3Places.cpp`, b330057dbb
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set6PhoneMessages` in `Script4Commands900.cpp`, 2663a7b2b1
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set5PhoneMessages` in `Script4Commands900.cpp`, 39719015cb
- risk 8: `AddBlipForPickup`, `AddSpriteBlipForPickup`, `AddDefaultBlipForPickup` in `Script4Commands900.cpp`, 5ef4f22a35
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set6RepeatedPhoneMessages` in `Script4Commands900.cpp`, 902dd6b3a8
- risk 8: `CRunningScript::ProcessCommands900To999`, `CRunningScript::Set5RepeatedPhoneMessages` in `Script4Commands900.cpp`, e02d4418fd
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::GetAmmoInCharWeapon` in `Script6.cpp`, 14367ef4e6
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::GetAmmoInPlayerWeapon` in `Script6.cpp`, 433333cb41
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::ClearAreaOfChars` in `Script6.cpp`, 5e5ae2b4d2
- risk 8: `DisplayTextWithNumber`, `DisplayTextWith2Numbers`, `PlaceTextOnScreen` in `Script6.cpp`, 708243874f
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCharUsePednodeSeek` in `Script6.cpp`, 80e7efc693
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::LoadCollision` in `Script6.cpp`, 956fad7779
- risk 8: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetPlayerHooker` in `Script6.cpp`, c25a5c04fa
- risk 8: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CreateCar` in `ScriptCommands100.cpp`, 00cb9e38a4
- risk 8: `CRunningScript::ProcessCommands100To199`, `CRunningScript::CarGotoCoordinates` in `ScriptCommands100.cpp`, 7cbc2f38f6
- risk 8: `CRunningScript::ProcessCommands100To199`, `CRunningScript::IsPointOnScreen` in `ScriptCommands100.cpp`, e2789b3205
- risk 8: `CRunningScript::ProcessCommands200To299`, `CRunningScript::WarpPlayerFromCarToCoord` in `ScriptCommands200.cpp`, 50960f933e
- risk 8: `CRunningScript::ProcessCommands200To299`, `CRunningScript::SetCharObjNoObj` in `ScriptCommands200.cpp`, 8282ec771b
- risk 7: `CRunningScript::ProcessCommands400To499`, `CRunningScript::CreateCharAsPassenger` in `Script2Commands400.cpp`, d166c80fd4
- risk 7: `CRunningScript::ProcessCommands400To499`, `CRunningScript::IsCarInAirProper` in `Script2Commands400.cpp`, dd2427d5a5
- risk 7: `CRunningScript::ProcessCommands900To999`, `MakeLowerCase` in `Script4Commands900.cpp`, 2a2745e950
- risk 7: `CRunningScript::CharInAreaCheckCommand`, `DrawDebugArea` in `Script5AreaChar.cpp`, 27edf8aef1
- risk 7: `CRunningScript::PlayerInAreaCheckCommand`, `DrawDebugArea` in `Script5AreaPlayer.cpp`, 3c8952b023
- risk 7: `CRunningScript::ProcessCommands100To199`, `CRunningScript::PrintBig` in `ScriptCommands100.cpp`, af65072240
- risk 7: `CRunningScript::ProcessCommands100To199`, `CRunningScript::GenerateRandomFloat` in `ScriptCommands100.cpp`, f1e2d16334
- risk 7: `CRunningScript::ProcessCommands200To299`, `CRunningScript::Andor` in `ScriptCommands200.cpp`, 457b0e3f15
- risk 7: `CRunningScript::ProcessCommands200To299`, `CRunningScript::CreateCharInsideCar` in `ScriptCommands200.cpp`, a1e965829d
- risk 6: `CRunningScript::ProcessOneCommand`, `ProcessCommandsFrom600` in `Script.cpp`, 360e892191
- risk 6: `CRunningScript::GetCharHeading`, `CRunningScript::GetPlayerHeading`, `ReturnHeadingOfPed` in `Script2Long.cpp`, 17b6503374
- risk 6: `CRunningScript::ProcessCommands700To799`, `CheckShootingInArea` in `Script3Commands700.cpp`, 8dc4d05aaa
- risk 6: `CRunningScript::LocateCarCommand`, `DrawDebugArea` in `Script5LocateCarOnly.cpp`, 9e61c990bb
- risk 6: `CRunningScript::LocateCharCommand`, `DrawDebugArea` in `Script5LocateChar.cpp`, b4d213de64
- risk 6: `CRunningScript::LocateCharCharCommand`, `GetHeightToHighlight` in `Script5LocateCharNearChar.cpp`, e5dabba14e
- risk 5: `CRunningScript::ProcessCommands300To399`, `CRunningScript::GetCharHeading` in `Script2.cpp`, af1f75dcfc
- risk 5: `CRunningScript::ProcessCommands300To399`, `CRunningScript::GetPlayerHeading` in `Script2.cpp`, ba6b923a07
- risk 5: `CRunningScript::ProcessCommands600To699`, `CRunningScript::CreateObjectNoOffset` in `Script3Commands600.cpp`, bb813a6be4
- risk 5: `CRunningScript::ProcessCommands900To999`, `CRunningScript::StoreCarCharIsInNoSave` in `Script4Commands900.cpp`, d56ff1877a
- risk 5: `CRunningScript::ProcessCommands900To999`, `CRunningScript::StoreCarPlayerIsInNoSave` in `Script4Commands900.cpp`, ede06f0ce2
- risk 5: `CRunningScript::LocateCharCharCommand`, `ReadHeightAndDebug` in `Script5LocateCharNearChar.cpp`, ca7748cca2
- risk 5: `CRunningScript::ProcessCommands1000To1099`, `CRunningScript::SetCarTraction` in `Script6.cpp`, c04c4e6c9a
- risk 4: `CRunningScript::IsPlayerOnFoot`, `CRunningScript::IsCharOnFoot`, `IsOnFoot` in `Script6Long.cpp`, 9c2a0667a8
- risk 4: `CRunningScript::ProcessCommands0To99`, `CRunningScript::GotoIfTrue` in `ScriptCommands0.cpp`, 6075fd0056
- risk 3: `CRunningScript::SetCarRamCar`, `CRunningScript::SetCarBlockCar`, `GetVehicleOfParam` in `Script4PedsAndCars.cpp`, 48f2692cf5
- risk 3: `CRunningScript::WarpPlayerIntoCar`, `CRunningScript::WarpCharIntoCar`, `WarpIntoCarOfScript` in `Script4PedsAndCars.cpp`, c0252f5909
- risk 1: `CRunningScript::ProcessCommands900To999`, `IsHelpTextSkippedWithMouse` in `Script4Commands900.cpp`, 5d6a79f552
- risk 1: `CRunningScript::LocatePlayerCommand`, `IsWithinRectangle` in `Script5Locate.cpp`, f9b9717f22
- risk 1: `CRunningScript::LocateCharCommand`, `IsWithinRectangle` in `Script5LocateChar.cpp`, 5cef137e32
- risk 1: `CRunningScript::LocateCharCarCommand`, `GetHeightToHighlight` in `Script5LocateCharNearCar.cpp`, d42c4d26a9
- risk 1: `CRunningScript::LocateCharObjectCommand`, `GetHeightToHighlight` in `Script5LocateCharNearObject.cpp`, 50a14fc2e8
- risk 1: `CRunningScript::LocatePlayerCarCommand`, `GetHeightToHighlight` in `Script5LocatePlayerNearCar.cpp`, 1474667631
- risk 1: `CRunningScript::LocatePlayerCarCommand`, `IsWithinRectangle` in `Script5LocatePlayerNearCar.cpp`, fd0d9b799a
- risk 0: `CRunningScript::ProcessCommands300To399`, `HasPlayerBeenArrested`, `ChangeCarLock`, `ShakeCamWithPoint` in `Script2.cpp`, 7fdc244645
- risk 0: `CRunningScript::ProcessCommands400To499`, `AddUpsidedownCarCheck`, `RemoveUpsidedownCarCheck`, `SetCharObjWaitOnFoot` in `Script2Commands400.cpp`, b392d8c76b
- risk 0: `PlayScriptSound` in `Script2Sound.cpp`, 192a3fc441
- risk 0: `CRunningScript::ProcessCommands700To799`, `SetSwatRequired`, `SetFbiRequired`, `SetArmyRequired` in `Script3Commands700.cpp`, a905b5e760
- risk 0: `FindCarForCarPark` in `Script4CarPark.cpp`, c7ba56113f
- risk 0: `CRunningScript::ProcessCommands900To999`, `PrintStringInStringNow`, `Set5RepeatedPhoneMessages`, `Set5PhoneMessages` in `Script4Commands900.cpp`, 6941bd6a58
- risk 0: `JudgePlayerInAngledAreaCommand`, `JudgePlayerInCarCommand`, `JudgePlayerOnFootCommand` in `Script5AngledAreaChecks.cpp`, 590d30e5f8
- risk 0: `JudgeCharInAreaCommand`, `JudgeCharInCarCommand`, `JudgeCharOnFootCommand` in `Script5AreaCharChecks.cpp`, 7aa8203dce
- risk 0: `JudgePlayerInAreaCommand`, `JudgePlayerInCarCommand` in `Script5AreaChecks.cpp`, d2206a10c5
- risk 0: `Is3DLocatePlayerCommand` in `Script5Locate.cpp`, 92309fb310
- risk 0: `Is3DLocateCharCommand` in `Script5LocateChar.cpp`, 98e3af4122
- risk 0: `JudgeLocatePlayerCommand`, `JudgePlayerInCarCommand`, `JudgePlayerOnFootCommand` in `Script5LocateJudge.cpp`, e1e7777194
- risk 0: `JudgeLocateCharCommand`, `JudgeCharInCarCommand`, `JudgeCharOnFootCommand` in `Script5LocateJudgeChar.cpp`, e99fa21688
- risk 0: `Is3DLocatePlayerCharCommand` in `Script5LocatePlayerNearChar.cpp`, a8caadf113
- risk 0: `CRunningScript::GetPadState`, `GetButtonState`, `GetDPadState`, `GetShoulderState` in `Script5PadState.cpp`, bdee358ffb
- risk 0: `CRunningScript::ProcessCommands200To299`, `Andor`, `LaunchMission`, `MissionHasFinished` in `ScriptCommands200.cpp`, 90fdc4621e
- risk 0: `JoinRoadsForMission`, `JoinRoadsToCoords` in `ScriptCoordinates.cpp`, 30e5f701e5

## 10. Traffic and police cars

Watch traffic at lights and on bridges, block a street, drive against the traffic. Get two to six stars in a car, with road blocks, the FBI and tanks. Wait at the lift bridge to Shoreside Vale.

- risk 45: `CRecordDataForChase::GiveUsACar`, `CRecordDataForChase::SetUpCarsForChaseScene` in `RecordChase.cpp`, 22027cb188, compared only by eye
- risk 34: `CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop`, `CCarCtrl::SteerAICarWithPhysics_OnlyMission` in `CarCtrlSteer.cpp`, ff46413c1c, compared only by eye
- risk 34: `CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop`, `CCarCtrl::SteerAICarWithPhysics_OnlyMission` in `CarCtrlSteerMission.cpp`, ff46413c1c, compared only by eye
- risk 31: `StopIfTargetStopped`, `CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop` in `CarCtrlSteer.cpp`, cecad75bb5, compared only by eye
- risk 31: `HasPoliceCarStoppedTarget`, `StopIfTargetStopped` in `CarCtrlSteer.cpp`, d54611dcce, compared only by eye
- risk 29: `CCarCtrl::SteerAIBoatWithPhysics`, `CCarCtrl::SteerAIBoatWithPhysicsHeadingForTarget` in `CarCtrlSteer.cpp`, f115d884d6, compared only by eye
- risk 29: `CWanted::RegisterCrime`, `CWanted::RegisterCrime_Immediately`, `CWanted::AddCrimeToQ` in `WantedCrimes.cpp`, eb8ffe3a52, compared only by eye
- risk 27: `MakePedEvadeCar`, `MakePedReactToCar` in `CarCtrlPeds.cpp`, 3e25c640ae, compared only by eye
- risk 27: `CCarCtrl::SlowCarDownForPedsSectorList`, `CCarCtrl::FindMaximumSpeedForThisCarInTraffic`, `CCarCtrl::ScanForPedDanger` in `CarCtrlPeds.cpp`, bcf207651b, compared only by eye
- risk 27: `CCarCtrl::SlowCarDownForPedsSectorList`, `CCarCtrl::FindMaximumSpeedForThisCarInTraffic`, `CCarCtrl::ScanForPedDanger` in `CarCtrlTraffic.cpp`, bcf207651b, compared only by eye
- risk 27: `CCarCtrl::SteerAICarWithPhysics_OnlyMission`, `CCarCtrl::SteerAICarWithPhysics` in `CarCtrlSteerMission.cpp`, 424986c816, compared only by eye
- risk 27: `CCarCtrl::SteerAICarWithPhysics_OnlyMission`, `CCarCtrl::SteerAICarWithPhysics` in `CarCtrlSteerPhysics.cpp`, 424986c816, compared only by eye
- risk 27: `ApplyPedalsAndHandbrake`, `CCarCtrl::SteerAICarWithPhysics` in `CarCtrlSteerPedals.cpp`, d0d6b1b21d, compared only by eye
- risk 27: `ApplyPedalsAndHandbrake`, `CCarCtrl::SteerAICarWithPhysics` in `CarCtrlSteerPhysics.cpp`, d0d6b1b21d, compared only by eye
- risk 26: `CCarCtrl::WeaveThroughObjectsSectorList`, `CCarCtrl::WeaveForObject` in `CarCtrlWeave.cpp`, 1ee591fe6b, compared only by eye
- risk 26: `CCarCtrl::WeaveThroughObjectsSectorList`, `CCarCtrl::WeaveForObject` in `CarCtrlWeaveAngle.cpp`, 1ee591fe6b, compared only by eye
- risk 26: `CCarCtrl::WeaveThroughCarsSectorList`, `CCarCtrl::WeaveForOtherCar` in `CarCtrlWeave.cpp`, 257458f83f, compared only by eye
- risk 26: `CCarCtrl::WeaveThroughCarsSectorList`, `CCarCtrl::WeaveForOtherCar` in `CarCtrlWeaveAngle.cpp`, 257458f83f, compared only by eye
- risk 26: `CCarCtrl::WeaveThroughPedsSectorList`, `CCarCtrl::WeaveForPed` in `CarCtrlWeave.cpp`, df4efd4217, compared only by eye
- risk 26: `CCarCtrl::WeaveThroughPedsSectorList`, `CCarCtrl::WeaveForPed` in `CarCtrlWeaveAngle.cpp`, df4efd4217, compared only by eye
- risk 26: `WidenWeaveAngles`, `CCarCtrl::WeaveForOtherCar`, `CCarCtrl::WeaveForPed`, `CCarCtrl::WeaveForObject` in `CarCtrlWeaveAngle.cpp`, b3cfb1e784, compared only by eye
- risk 25: `CCarCtrl::GenerateOneEmergencyServicesCar`, `CCarCtrl::GenerateOneRandomCar`, `CPathFind::NewGenerateCarCreationCoors` in `CarCtrlEmergency.cpp`, f631277fb2, compared only by eye
- risk 25: `CCarCtrl::GenerateOneEmergencyServicesCar`, `CCarCtrl::GenerateOneRandomCar`, `CPathFind::NewGenerateCarCreationCoors` in `CarCtrlSpawn.cpp`, f631277fb2, compared only by eye
- risk 25: `CCarCtrl::UpdateCarOnRails`, `FindPlaceOnCurve`, `CCurves::CalcCurvePoint` in `CarCtrlRails.cpp`, 9f9c292fed, compared only by eye
- risk 25: `CCarCtrl::UpdateCarOnRails`, `FindPlaceOnCurve`, `CCurves::CalcCurvePoint` in `CarCtrlSpawnCurve.cpp`, 9f9c292fed, compared only by eye
- risk 25: `CCarCtrl::UpdateCarOnRails`, `FindPlaceOnCurve`, `CCurves::CalcCurvePoint` in `Curves.cpp`, 9f9c292fed, compared only by eye
- risk 25: `CCarCtrl::SlowCarDownForOtherCar`, `CCarCtrl::TestCollisionBetween2MovingRects` in `CarCtrlTraffic.cpp`, afe46175ae, compared only by eye
- risk 23: `DriveStraightToPlace`, `DriveStraightToExactPlace`, `TakeRoads` in `CarAI.cpp`, d8d69f54ca
- risk 20: `CCarCtrl::GenerateOneRandomCar`, `FindPlaceOnCurve` in `CarCtrlSpawn.cpp`, 737b60b0e2
- risk 16: `CRoadBlocks::GenerateRoadBlocks`, `PlaceRoadblockCar` in `RoadBlocks.cpp`, 8f7dee5b36, compared only by eye
- risk 15: `SetSpeedForOneStar`, `SetSpeedForTwoStars`, `CCarAI::MellowOutChaseSpeed`, `SetSpeedForStars` in `CarAIWanted.cpp`, cb3bf42028
- risk 11: `SetSpeedForOneStar`, `SetSpeedForTwoStars`, `SetSpeedForPlayerOnFoot` in `CarAIWanted.cpp`, ece5cfe359
- risk 7: `CCarAI::UpdateCarAI`, `IsChaseOver` in `CarAI.cpp`, a7d756a551
- risk 5: `CCarCtrl::SlowCarDownForPedsSectorList`, `SlowCarDownForPed` in `CarCtrlPeds.cpp`, 4e5bea045f
- risk 0: `CarryOutMission`, `CarryOutChase` in `CarAIMission.cpp`, 1d961a4c9c
- risk 0: `CarryOutChase` in `CarAIMission.cpp`, 720e1187e8
- risk 0: `FindMissionForWantedLevel`, `FindMissionForHighWantedLevel` in `CarAIWanted.cpp`, b5d954065d
- risk 0: `FindSpeedForWantedLevel`, `FindSpeedForHighWantedLevel` in `CarAIWantedSpeed.cpp`, fa36e4fb11
- risk 0: `SetStatusOfNewCar`, `SetStatusOfPlainCar` in `CarCtrlSpawn.cpp`, 5ba0a60dbb
- risk 0: `SetStatusOfPlainCar` in `CarCtrlSpawn.cpp`, c6b73e0cd2
- risk 0: `SetUpCarOfClass` in `CarCtrlSpawnClasses.cpp`, 1fb4f06308
- risk 0: `CCarCtrl::SteerAICarWithPhysics_OnlyMission` in `CarCtrlSteerMission.cpp`, 5554fcee0a
- risk 0: `CCarCtrl::SteerAICarWithPhysics_OnlyMission`, `SteerToPlayerOrPoint` in `CarCtrlSteerMission.cpp`, d8e8d1cddd
- risk 0: `CCarCtrl::SteerAICarWithPhysics_OnlyMission`, `SteerToOtherCar` in `CarCtrlSteerMission.cpp`, fd631f7384
- risk 0: `CCarCtrl::SteerAICarWithPhysics` in `CarCtrlSteerPhysics.cpp`, f069875dc4
- risk 0: `SetChaosForLevel` in `Wanted.cpp`, b03db05350
- risk 0: `AddChaosOfCrime` in `WantedReport.cpp`, 48f00280d0
- risk 0: `CWanted::ReportCrimeNow`, `AddChaosOfCrime` in `WantedReport.cpp`, 51aa905bdc

## 11. Bumping into things, fire, explosions

Walk and drive into walls, stairs, slopes, fences and other cars, shoot at them from far and near, set people and cars on fire, and blow several cars up at once.

- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `CollisionDraw.cpp`, ae74888928, compared only by eye
- risk 35: `CRunningScript::SwapNearestBuildingModel`, `CRunningScript::SetVisibilityOfClosestObjectOfType`, `CWorld::FindObjectsOfTypeInRange`, `CWorld::FindObjectsOfTypeInRangeSectorList` in `WorldFind.cpp`, feb260751e
- risk 35: `CRunningScript::SwapNearestBuildingModel`, `CRunningScript::SetVisibilityOfClosestObjectOfType`, `CWorld::FindObjectsOfTypeInRange`, `CWorld::FindObjectsOfTypeInRangeSectorList` in `WorldFindInRangeSectors.cpp`, feb260751e
- risk 33: `CallOffChaseOfVehicle`, `CWorld::CallOffChaseForAreaSectorListVehicles` in `WorldCallOffChase.cpp`, 12ccb36e8f, compared only by eye
- risk 33: `StopVehicleAtArea`, `CallOffChaseOfVehicle` in `WorldCallOffChase.cpp`, a6c238a3c3, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `WorldTestSphere.cpp`, a0999a0953, compared only by eye
- risk 30: `CCollision::DrawColModel` in `CollisionDraw.cpp`, 6e4da2c3fd
- risk 30: `DrawLeftSideOfBox`, `DrawEdge` in `CollisionDraw.cpp`, 84840d9b35
- risk 30: `DrawOtherEdgesOfBox` in `CollisionDraw.cpp`, aeff0cae3e
- risk 30: `DrawEdgesBetweenSides` in `CollisionDraw.cpp`, b9d2f0bbea
- risk 30: `ClearAreaOfCars`, `CWorld::ClearCarsFromArea` in `WorldArea.cpp`, 82aa39409e, compared only by eye
- risk 30: `CRunningScript::ClearAreaOfChars`, `CWorld::ClearPedsFromArea` in `WorldArea.cpp`, c76caab76f, compared only by eye
- risk 30: `CWorld::FindObjectsInRange`, `CWorld::FindObjectsInRangeSectorList` in `WorldFind.cpp`, b4d80fe0ce
- risk 30: `CWorld::FindObjectsInRange`, `CWorld::FindObjectsInRangeSectorList` in `WorldFindInRangeSectors.cpp`, b4d80fe0ce
- risk 27: `IsInBox`, `CWorld::ClearCarsFromArea`, `CWorld::ClearPedsFromArea` in `WorldArea.cpp`, c8091010fe, compared only by eye
- risk 27: `CWorld::CallOffChaseForArea`, `CWorld::CallOffChaseForAreaSectorListVehicles` in `WorldCallOffChase.cpp`, fc02f73db0, compared only by eye
- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `WorldExplosion.cpp`, c328cb3127, compared only by eye
- risk 24: `CWorld::TestSphereAgainstWorld`, `CWorld::TestSphereAgainstSectorList` in `WorldTestSphere.cpp`, f721f45e96
- risk 20: `CCollision::IsStoredPolyStillValidVerticalLine` in `CollisionVerticalTriangle.cpp`, 032d89fc5f, compared only by eye
- risk 20: `CWorld::ShutDown`, `FlushListsOfSector` in `World.cpp`, 63266937a0
- risk 19: `CCollision::ProcessLineTriangle`, `IsPointOutsideOfTriangle` in `CollisionLine.cpp`, a495fe2ef1, compared only by eye
- risk 19: `CCollision::ProcessVerticalLineTriangle`, `IsProjectedOutside` in `CollisionVerticalTriangle.cpp`, a1afd636ae, compared only by eye
- risk 16: `CCollision::ProcessLineTriangle`, `IsOutsideFlatTriangle` in `CollisionLine.cpp`, deba9d809c, compared only by eye
- risk 16: `CCollision::ProcessVerticalLineTriangle`, `IsOutsideEdges` in `CollisionVerticalTriangle.cpp`, 11c02d062a, compared only by eye
- risk 15: `CCollision::DrawColModel_Coloured`, `StoreBox` in `CollisionDrawColoured.cpp`, 1b25c45104, compared only by eye
- risk 10: `CCollision::ProcessVerticalLine`, `IsSurfaceIgnored` in `CollisionVertical.cpp`, 49a853dd2e
- risk 4: `CrossesSideOfBox`, `CrossesBoxYZ` in `CollisionTestLine.cpp`, fbbd234d4d
- risk 4: `BurnEntity`, `BurnVehicle` in `Fire.cpp`, ef332243e0
- risk 3: `CCollision::LoadCollisionWhenINeedIt`, `MustWaitToLoad` in `CollisionLoad.cpp`, 0414fd99f2

## 12. Weapons

Shoot every weapon at people, cars, walls, water and glass, from near and far, from a car, and with the sniper rifle. Throw grenades and Molotov cocktails, fire a rocket, and burn things with the flamethrower.

- risk 45: `CRunningScript::IsSniperBulletInArea`, `CRunningScript::LocateSniperBulletCommand`, `CBulletInfo::TestForSniperBullet` in `BulletSniper.cpp`, cf010394c5, compared only by eye
- risk 45: `Find3rdPersonCamTargetVectorFromCachedVectors`, `CWeapon::FireAreaEffect` in `WeaponProjectile.cpp`, 8e0ece9ee1, compared only by eye
- risk 45: `Find3rdPersonCamTargetVectorFromCachedVectors`, `CWeapon::FireShotgun` in `WeaponSpread.cpp`, 27837b26ec, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `WeaponProjectile.cpp`, a0999a0953, compared only by eye
- risk 31: `InflictMeleeDamage`, `HurtVictim` in `WeaponMelee.cpp`, d5bb605814, compared only by eye
- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `ExplosionAdd.cpp`, c328cb3127, compared only by eye
- risk 27: `CWorld::TriggerExplosion`, `CExplosion::AddExplosion`, `CExplosion::HurtSurroundings` in `ExplosionUpdate.cpp`, c328cb3127, compared only by eye
- risk 25: `CExplosion::AddExplosion`, `CExplosion::SetStrength` in `ExplosionAdd.cpp`, 7a55b88341, compared only by eye
- risk 16: `CBulletInfo::Update`, `PlaySoundOfBulletHit` in `BulletInfo.cpp`, 879a3a1aa9
- risk 14: `CWeapon::FireInstantHitFromCar`, `PlaySoundOfHit` in `WeaponCar.cpp`, d59f220ec7
- risk 13: `CWeapon::FireMelee`, `KnockDownVictim` in `WeaponMelee.cpp`, e0f1729c38
- risk 11: `CBulletInfo::TestForSniperBullet`, `NarrowRange` in `BulletSniper.cpp`, 867d61c8ef
- risk 2: `CExplosion::TestForExplosionInArea`, `IsOutsideOfMapArea` in `Explosion.cpp`, a1972fec67
- risk 2: `CExplosion::TestForExplosionInArea`, `CExplosion::IsOverOrOfOtherType` in `Explosion.cpp`, ce3b344055
- risk 2: `CExplosion::AddExplosion`, `MayBreakIntoPieces` in `ExplosionAdd.cpp`, 8ef35f04ce
- risk 2: `CWeapon::DoBulletImpact`, `HitVictim` in `WeaponImpact.cpp`, a54924375f

## 13. Where people and cars go

Follow a car and somebody on foot for a few minutes on each island. Let a mission's car drive to its goal.

- risk 45: `DrawTriangles`, `DrawLeftSideOfBox`, `DrawOtherEdgesOfBox`, `DrawLine` in `PathDisplay.cpp`, ae74888928, compared only by eye
- risk 33: `CPathFind::FindNextNodeWandering`, `FleeAlongOtherPath`, `FindFleeNode`, `CPed::SetWanderPath` in `PathWander.cpp`, ee3c4d8a5b, compared only by eye
- risk 30: `CPathFind::SwitchRoadsOffInArea`, `CRunningScript::ProcessCommands400To499`, `CRunningScript::SwitchRoadsOff` in `PathSwitch.cpp`, 1744d3250c, compared only by eye
- risk 29: `CPathFind::StoreNodeInfoCar`, `CFileLoader::LoadCarPathNode` in `PathPrepare.cpp`, 2290aea944, compared only by eye
- risk 26: `IsAtPosition`, `ConnectInternalCarNodes` in `PathLinks.cpp`, c6580379f2, compared only by eye
- risk 25: `CCarCtrl::GenerateOneEmergencyServicesCar`, `CCarCtrl::GenerateOneRandomCar`, `CPathFind::NewGenerateCarCreationCoors` in `PathNodes.cpp`, f631277fb2, compared only by eye
- risk 25: `CPathFind::GeneratePedCreationCoors`, `CPopulation::AddToPopulation` in `PathNodes.cpp`, 0be1b5d073, compared only by eye
- risk 23: `CSceneEdit::PlayBack`, `PlayNewActor` in `SceneEditPlay.cpp`, e11d1bf2e4, compared only by eye
- risk 17: `CSceneEdit::ProcessCommand`, `AddActorToMovie` in `SceneEditCommand.cpp`, bac186f361, compared only by eye
- risk 12: `FindCloserLinkOfRoad`, `CPathFind::FindRoadObjectClosestToCoors` in `PathWander.cpp`, 31ae4f8103
- risk 11: `FindCloserLink`, `FindCloserLinkOfRoad` in `PathWander.cpp`, aba6e01136
- risk 5: `CPathFind::DoPathSearch`, `AreGroupsApart` in `PathSearch.cpp`, 58d6a73154
- risk 2: `CPathFind::NewGenerateCarCreationCoors`, `GeneratesPlaceNearNode` in `PathCarCreation.cpp`, eb83cd4afd
- risk 1: `CPathFind::NewGenerateCarCreationCoors`, `GeneratesPlaceOnLink` in `PathNodes.cpp`, f91ad9850f
- risk 1: `CPedPath::AddBlockade`, `BlockNodeUnderEntity` in `PathPedRoute.cpp`, 1b9525a2f8

## 14. The radar

Drive with a goal on the radar at its edge and above and below you, set a marker, turn on the spot, and look at the map in the menu.

- risk 45: `CTheScripts::ScriptDebugLine3D`, `CTheScripts::DrawDebugSquare`, `CTheScripts::DrawDebugAngledSquare`, `CTheScripts::DrawDebugCube` in `RadarSprites.cpp`, 711ba4e04f, compared only by eye
- risk 33: `ShowBlipTrace`, `CRadar::ShowRadarTrace` in `RadarDrawBlips.cpp`, a2838f513e, compared only by eye
- risk 33: `ShowBlipTrace`, `CRadar::ShowRadarTrace` in `RadarSprites.cpp`, a2838f513e, compared only by eye
- risk 30: `CRunningScript::ProcessCommands900To999`, `CTheScripts::DrawScriptSpheres`, `PlaceContactPointMarker`, `CShadows::RenderIndicatorShadow` in `RadarMarkers.cpp`, d16f0000dc, compared only by eye
- risk 27: `PlaceCarMarker`, `PlacePedMarker`, `PlaceObjectMarker`, `C3dMarkers::PlaceMarker` in `RadarMarkers.cpp`, a80ba4e9d8, compared only by eye
- risk 0: `CRadar::GetRadarTraceColour` in `RadarSprites.cpp`, e00d5d270d

## 15. Garages

Save in all three hide-outs with cars in the garage, use Pay 'n' Spray with and without stars, all three bomb shops, and bring cars to the lists of wanted cars.

- risk 43: `CGarage::Update`, `CGarage::UpdatePaintShop` in `Garages.cpp`, f4dd21c46b, compared only by eye
- risk 41: `ExplainBomb`, `TellHowToArm` in `GaragesPlayer.cpp`, 05e2eeadf1, compared only by eye
- risk 39: `CGarage::Update`, `CGarage::UpdateGarageForOneModel` in `Garages.cpp`, 9128a8a39e, compared only by eye
- risk 38: `CheckFirstDoor`, `CheckSecondDoor`, `CheckObjectDoor` in `GaragesDoorPointers.cpp`, 7244feeafe, compared only by eye
- risk 38: `CheckFirstDoor`, `CheckSecondDoor`, `CheckDummyDoor` in `GaragesDoorPointers.cpp`, 9b1093c004, compared only by eye
- risk 35: `CGarage::Update`, `CGarage::UpdateGarageForCarList` in `Garages.cpp`, a00d3982f0, compared only by eye
- risk 29: `CGarage::UpdateGarageThatKeepsCar`, `CGarage::UpdateGarageForMissionCar`, `IsTargetBroughtBack` in `GaragesCars.cpp`, 8077786c37, compared only by eye
- risk 27: `CGarage::Update`, `CGarage::UpdateGarageThatKeepsCar` in `Garages.cpp`, a3d007e175, compared only by eye
- risk 27: `CGarage::Update`, `CGarage::UpdateCarCrusher` in `Garages.cpp`, b97f6272be, compared only by eye
- risk 26: `CloseGarageForModel`, `CGarage::UpdateGarageForCarList`, `IsPlayerFurtherAwayThan` in `GaragesCars.cpp`, 872a0363b3, compared only by eye
- risk 23: `CGarage::Update`, `CGarage::UpdateMissionGarage` in `Garages.cpp`, dfa5afa5a2, compared only by eye
- risk 23: `CGarage::UpdatePaintShop`, `SprayPaint` in `GaragesPlayer.cpp`, e9b22cd136, compared only by eye
- risk 23: `CGarage::UpdateGarageToLeave`, `CGarage::UpdateGarageOpenedByScript`, `CGarage::UpdateGarageMovedByScript`, `MoveDoorUp` in `GaragesScript.cpp`, fc56fd45f0
- risk 19: `CGarage::UpdateGarageToLeave`, `CGarage::UpdateGarageMovedByScript`, `MoveDoorDown` in `GaragesScript.cpp`, c646cfc579
- risk 4: `CGarages::AddOne`, `SetFirstState` in `GaragesSetup.cpp`, 7887eb8bdb
- risk 0: `CGarage::Update` in `Garages.cpp`, caa92eae39
- risk 0: `CGarages::IsCarSprayable` in `Garages.cpp`, d23bb02ced
- risk 0: `CloseDoorOfUsualGarage` in `GaragesControl.cpp`, 924082fb3e
- risk 0: `CGarage::PlayerArrestedOrDied`, `CloseDoorOfUsualGarage` in `GaragesControl.cpp`, 9a9832789f
- risk 0: `CGarages::IsModelIndexADoor` in `GaragesDoorModels.cpp`, ae34e900f0
- risk 0: `CGarages::CloseHideOutGaragesBeforeSave` in `GaragesHideOut.cpp`, 4da89c4bb9
- risk 0: `SetFirstState`, `SetFirstStateOfUsualGarage` in `GaragesSetup.cpp`, 9a230c3b45
- risk 0: `SetFirstStateOfUsualGarage` in `GaragesSetup.cpp`, f39ccbd196

## 16. Not on the list of places

Look at the file's name, and add it to play-places.csv.

- risk 38: `TriggerSaveZone_FormatCard`, `TriggerSaveZone_FormatCardSelect`, `ShowCardError` in `FrontendTriggers.h`, 09d86c8804, compared only by eye
- risk 38: `TriggerSaveZone_DeleteSaveGame`, `TriggerSaveZone_SaveGame`, `ShowSaved` in `FrontendTriggers.h`, 0a6466a108, compared only by eye
- risk 38: `TriggerSaveZone_FormatCard`, `TriggerSaveZone_FormatCardSelect`, `ShowAlreadyFormatted` in `FrontendTriggers.h`, 2f242995bd, compared only by eye
- risk 38: `InitialiseTextsInMenuControllerOnFoot`, `AddTextsOnFootOfRightSide` in `FrontendTriggers.h`, 3d64123779, compared only by eye
- risk 38: `TriggerSaveZone_DeleteSaveGame`, `TriggerSaveZone_SaveGame`, `ShowSaveError` in `FrontendTriggers.h`, 3fbfcb83af, compared only by eye
- risk 38: `TriggerSaveZone_FormatCard`, `TriggerSaveZone_DeleteSaveGame`, `ShowError` in `FrontendTriggers.h`, 9bedbf1547, compared only by eye
- risk 37: `ShowAlreadyFormatted`, `ShowCardError`, `ShowError`, `ShowSaved` in `FrontendTriggers.h`, d5d7d5ccbf, compared only by eye
- risk 35: `InitialiseTextsInMenuControllerInCar`, `AddTextsInCar1` in `FrontendTriggers.h`, 0477537dd8, compared only by eye
- risk 35: `InitialiseTextsInMenuControllerInCar`, `AddTextsInCar3` in `FrontendTriggers.h`, 26f6e9c9f0, compared only by eye
- risk 35: `InitialiseTextsInMenuControllerInCar`, `AddTextsInCar4` in `FrontendTriggers.h`, 570856643d, compared only by eye
- risk 35: `TriggerSave_LoadGameLoadGame`, `LoadGameNow` in `FrontendTriggers.h`, 874cb30684, compared only by eye
- risk 35: `InitialiseTextsInMenuControllerInCar`, `AddTextsInCar2` in `FrontendTriggers.h`, b46c3a7f3c, compared only by eye
- risk 34: `ShowAlreadyFormatted`, `ShowCardError`, `ShowError`, `ShowSaveError` in `FrontendTriggers.h`, 243e413489, compared only by eye
- risk 31: `ShowAlreadyFormatted`, `ShowCardError`, `ShowError`, `AddOkToMessage` in `FrontendTriggers.h`, 80f3d5f61a, compared only by eye
- risk 31: `TriggerSaveZone_DeleteSaveGame`, `TriggerSave_DeleteGameDeleteGame`, `TriggerSave_LoadGameLoadGame`, `LeaveSpecialZone` in `FrontendTriggers.h`, 89be0ec39c, compared only by eye
- risk 23: `TriggerControls_ContrDisplay`, `TriggerControls_DrawHNContrConfig`, `TriggerControls_DrawContrConfig`, `TriggerControls_ContrConfig` in `FrontendTriggers.h`, 3493accde8
- risk 22: `TriggerSave_DeleteGameSelect`, `TriggerSave_LoadGameSelect`, `OpenPageOfSaves` in `FrontendTriggers.h`, a6db74238e
- risk 20: `SetRandomActiveTextlineColor`, `ReadStateOfPage` in `FrontendTriggers.h`, 20f8fc88d9
- risk 20: `TriggerControls_DrawHNContrConfig`, `TriggerControls_DrawContrConfig`, `TriggerControls_ContrConfig`, `ShowControllerConfig` in `FrontendTriggers.h`, 4947ac81b8
- risk 20: `TriggerSaveZone_FormatCard`, `FormatCardNow` in `FrontendTriggers.h`, 67f5c440f1
- risk 20: `TriggerSaveZone_FormatCard`, `ShowFormatCardError` in `FrontendTriggers.h`, b862711853
- risk 19: `TriggerSaveZone_DeleteSaveGame`, `TriggerSaveZone_SaveGame`, `SaveToSlot` in `FrontendTriggers.h`, 4fc7c93a71
- risk 19: `SetRandomActiveTextlineColor`, `FlashSelected` in `FrontendTriggers.h`, 753409a237
- risk 19: `SetRandomActiveTextlineColor`, `FlashHighlighted` in `FrontendTriggers.h`, b4b54e5f9e
- risk 11: `TriggerSaveZone_DeleteSaveGame`, `ShowDeleteError` in `FrontendTriggers.h`, 6d94c5ed59
- risk 11: `TriggerSaveZone_FormatCard`, `ShowFormatError` in `FrontendTriggers.h`, a4bea427b2
- risk 9: `ShowControllerPicture`, `ShowPictureInCar` in `FrontendTriggers.h`, 165ae68201
- risk 9: `ShowControllerPicture`, `ShowPictureOnFoot` in `FrontendTriggers.h`, 6abe505c32
- risk 5: `TriggerAudio_SfxVolumeAlways`, `IsSfxVolumeLeftAtDefault` in `FrontendTriggers.h`, 012ea4de04

## 17. People in the street

Walk through a crowd in each part of the city, push people, shoot in the air, drive on the pavement, look at people who chat, phone and look at a fire. Take a follower or an escort along in a mission.

- risk 38: `CPed::ProcessControl`, `CPed::CollideWithObject` in `PedProcess.cpp`, cecc6f07e6, compared only by eye
- risk 35: `CPed::ProcessControl`, `ProcessInTheAir` in `PedProcess.cpp`, f641bae087, compared only by eye
- risk 33: `CPathFind::FindNextNodeWandering`, `FleeAlongOtherPath`, `FindFleeNode`, `CPed::SetWanderPath` in `PedCollisions.cpp`, ee3c4d8a5b, compared only by eye
- risk 33: `CPathFind::FindNextNodeWandering`, `FleeAlongOtherPath`, `FindFleeNode`, `CPed::SetWanderPath` in `PedFlee.cpp`, ee3c4d8a5b, compared only by eye
- risk 33: `CPathFind::FindNextNodeWandering`, `FleeAlongOtherPath`, `FindFleeNode`, `CPed::SetWanderPath` in `PedWander.cpp`, ee3c4d8a5b, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedCollide.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedFormation.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedJump.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedPlacement.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedProcess.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedSeek.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedWalkAround.cpp`, a0999a0953, compared only by eye
- risk 32: `TurnUpperLegs`, `CPed::CalculateNewVelocity`, `FoldAngle` in `PedMove.cpp`, 89102e830e, compared only by eye
- risk 26: `CPed::SetWaitState`, `StandStillWithAnim` in `PedWaitState.cpp`, 597ec0412d, compared only by eye
- risk 23: `ProcessInTheAir`, `TurnToPad` in `PedProcess.cpp`, c3f08b304e
- risk 20: `CPed::ProcessBuoyancy`, `SplashIntoWater` in `PedPhysics.cpp`, 630879dd2d
- risk 20: `ProcessInTheAir`, `BounceOffBuilding` in `PedProcess.cpp`, 7c7801e5ba
- risk 20: `CPed::WanderPath`, `TryDirection` in `PedWander.cpp`, 5e75b7008c
- risk 19: `CPed::CollideWithPed`, `BumpWhileWalking` in `PedCollide.cpp`, c69e86ee4e, compared only by eye
- risk 19: `CPed::FinishLaunchCB`, `LeaveBloodyFootprints` in `PedJump.cpp`, 45b9ff1ddf, compared only by eye
- risk 17: `CPed::UpdatePosition`, `MoveWithBoat` in `PedMove.cpp`, 4d961887d1
- risk 17: `CPed::SetObjective`, `GoesThereAlready` in `PedSetObjective.cpp`, f54e871cec, compared only by eye
- risk 15: `CPed::CollideWithPed`, `GiveWayOrGoAround` in `PedCollide.cpp`, c0814d79ee, compared only by eye
- risk 15: `CPed::InflictDamage`, `RegisterDeath` in `PedInjury.cpp`, cae5f65224
- risk 15: `FleeAlongNodes`, `FindFleeNode` in `PedFlee.cpp`, e5574d5368, compared only by eye
- risk 15: `CPed::BuildPedLists`, `CheckIfPedIsFar` in `PedNearby.cpp`, 9b1a512544, compared only by eye
- risk 14: `CPed::SetWaitState`, `CPed::Wait`, `TakeAnimIfNone` in `PedWaitState.cpp`, 21d334c813
- risk 11: `CPed::SetDirectionToWalkAroundObject`, `IsBlockedAt` in `PedWalkAround.cpp`, c97d4b1354
- risk 10: `ReactToLookTarget`, `FleeFromLookTarget` in `PedWaitState.cpp`, f344097fe2
- risk 8: `CPed::ProcessBuoyancy`, `MakeWaterCircles` in `PedPhysics.cpp`, 404ed8e9c9
- risk 8: `CPed::ProcessBuoyancy`, `StepOntoDryLand` in `PedPhysics.cpp`, cc34db0eb5
- risk 7: `CPed::SetDirectionToWalkAroundObject`, `GetObstacleKind` in `PedWalkAround.cpp`, 4bf344c3e6
- risk 6: `CPed::PreRender`, `SprayBlood` in `PedRender.cpp`, 44d3aa55ad
- risk 4: `ArriveAtSeekPosition`, `IsGoingToArea` in `CivilianPed.cpp`, 11b9f13444
- risk 4: `CPed::SetMoveAnim`, `BlendToIdle` in `PedWait.cpp`, 7dcb3b982d
- risk 3: `ChatWithNearPed` in `PedInterests.cpp`, d843d1b1d4
- risk 3: `ChooseWayFromLeft`, `ChooseWayFromFront`, `ChooseWayFromBack`, `IsGoingToLeftDoor` in `PedWayAround.cpp`, aa883531b8
- risk 2: `TakesCoverFromTarget`, `HidesFromGunOfTarget` in `PedKillTactics.cpp`, 47df9e4434
- risk 2: `HeadPastFront`, `IsRightDoorReachable` in `PedWayAround.cpp`, ba65f02013
- risk 1: `KeepsSilent` in `PedChat.cpp`, 86c2cddebe
- risk 1: `CPed::ScanForInterestingStuff`, `IsWorthStealing` in `PedInterests.cpp`, ea07e9f47c
- risk 1: `CPed::UpdatePosition`, `IsOnSteepCliff` in `PedMove.cpp`, 05d10ba300
- risk 1: `CPed::GetNextPointOnRoute`, `IsRouteComplete` in `PedRoute.cpp`, b82f573fca
- risk 1: `CPed::SetMoveAnim`, `KeepsFightAnim` in `PedWait.cpp`, dcbb434c92
- risk 1: `CPed::SetDirectionToWalkAroundObject`, `ChooseWayAround` in `PedWalkAround.cpp`, 1178a3c98f
- risk 1: `CPed::SetDirectionToWalkAroundObject`, `IsBackDoor` in `PedWalkAround.cpp`, c9903c7549
- risk 1: `CPed::SetDirectionToWalkAroundObject`, `HeadPastFront` in `PedWalkAround.cpp`, cc808ad1fa
- risk 0: `ActByPedState`, `UsePhone`, `MeetOtherPeds` in `CivilianPed.cpp`, 005fc6f52b
- risk 0: `ActByPedState`, `SeekOrMeetOthers` in `CivilianPed.cpp`, f159cbd586
- risk 0: `CEmergencyPed::MedicAI`, `TreatPatient` in `EmergencyPedMedic.cpp`, a9eb102d16
- risk 0: `ChoosePlayerSound`, `ChooseSoundOfHitPlayer` in `PedChat.cpp`, aee92c0faa
- risk 0: `ShakeFistIfUnarmed` in `PedCollisions.cpp`, 1a05ff3cac
- risk 0: `GoOnAfterCollision` in `PedCollisions.cpp`, 1b5b9ea108
- risk 0: `HitPlayerWithCar`, `GetSpeedTowardsPed` in `PedCollisions.cpp`, 707228b9d1
- risk 0: `CPed::ForceStoredObjective` in `PedForceStoredObjective.cpp`, f0f6967593
- risk 0: `CheckFormation` in `PedFormation.cpp`, 9ff00d29ab
- risk 0: `ChooseFormationOffset` in `PedFormation.cpp`, dae61594ef
- risk 0: `WatchEvent`, `WatchStall` in `PedInvestigateEvent.cpp`, b6dadb2adc
- risk 0: `FollowObjectiveOfLeader`, `CopyObjectiveOfLeader`, `FollowLeaderToTarget` in `PedLeader.cpp`, 8948eeab8d
- risk 0: `PursueObjective` in `PedObjective.cpp`, 697489c88b
- risk 0: `ActInState`, `SufferHarm`, `TravelInVehicle`, `GetAwayOrFight` in `PedProcess.cpp`, 38c2735961
- risk 0: `FindValue`, `CPed::GetPedRadioCategory` in `PedRadioCategory.cpp`, 18d963c71e
- risk 0: `CPed::SetStoredObjective` in `PedRestoreObjective.cpp`, a5d232e07c
- risk 0: `IsObjectiveRepeated`, `IsCarObjectiveRepeated` in `PedSetEntityObjective.cpp`, 9378287547
- risk 0: `CPedType::FindPedType` in `PedType.cpp`, 2d0a3bd85e
- risk 0: `CPedType::FindPedFlag` in `PedTypeFlags.cpp`, 7136ec48fc
- risk 0: `StartWaiting`, `StartWaitingWithAnim`, `StartWaitingStill`, `StartWaitingInPlace` in `PedWaitState.cpp`, 84a37986da

## 18. The camera

Use every view in a car, a boat and on foot, look left, right and behind, drive into a tunnel and under a bridge, aim, and watch a cutscene and the cinematic view.

- risk 35: `FindBetaOffsetFromBehind`, `FindBetaOffsetToEnterFromFront`, `TurnIfDoorIsFar` in `CameraTransition.cpp`, e5810b9aed, compared only by eye
- risk 34: `FindCamsAtPlayer`, `IsCamAtPlayer` in `CameraPs2Transition.cpp`, 5fd1fe0d68, compared only by eye
- risk 34: `CPad::CycleCameraModeUpJustDown`, `CPad::CycleCameraModeDownJustDown`, `IsCameraModeButton` in `PadCamera.cpp`, 6b3c1efddc, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `CamFreeHelpers.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `CamPed.cpp`, a0999a0953, compared only by eye
- risk 31: `CRunningScript::IsCarDeadInArea3D`, `RemoveParticleObjectsInArea`, `CRunningScript::IsCharInArea3D`, `CRunningScript::IsCarInArea3D` in `CameraTrain.cpp`, c61c18aa5c, compared only by eye
- risk 29: `CircleAroundPlayer`, `CCamera::Process` in `CameraProcess.cpp`, 5056048f01, compared only by eye
- risk 29: `CPad::SniperZoomIn`, `CPad::SniperZoomOut`, `IsZoomButton` in `PadCamera.cpp`, 8f0342213d
- risk 28: `CCamera::TryToStartNewCamMode`, `IsNoChaseToWatch` in `CameraObbe.cpp`, 25ef0a6c20, compared only by eye
- risk 27: `FindRotationSpeed`, `CCam::Process_FollowPed` in `CamPed.cpp`, ee551fe5de, compared only by eye
- risk 25: `CCam::Process_FollowCar_SA`, `ShouldLowerCarCam` in `CamFree.cpp`, 2d63238659, compared only by eye
- risk 25: `CCam::Process_FollowCar_SA`, `ShouldLowerCarCam` in `CamFreeHelpers.cpp`, 2d63238659, compared only by eye
- risk 23: `CCamera::IsItTimeForNewcam`, `HasLostPlayer` in `CameraObbe.cpp`, 0be084c454
- risk 20: `CCam::Process_Debug`, `UpdatePanSpeedY` in `CamDebugView.cpp`, 02465b044d
- risk 20: `CCam::Process_Debug`, `UpdatePanSpeedX` in `CamDebugView.cpp`, c060bf73e6
- risk 20: `CCamera::CamControl`, `FixCameraInGarageInCar` in `CameraControl.cpp`, 27f211520f
- risk 20: `CCamera::CamControl`, `FixCameraInGarageOnFoot` in `CameraControl.cpp`, 51f50ec6b7
- risk 18: `CCamera::TryToStartNewCamMode`, `WatchPlayerPassing` in `CameraObbe.cpp`, af5680f9f5
- risk 17: `CCam::Process`, `FindSpeedOfVehicle` in `CamProcess.cpp`, fce474ef4c, compared only by eye
- risk 16: `CCam::Process_FollowCar_SA`, `KeepCarCamInFrontOfWalls` in `CamFree.cpp`, 5985a0b9fd
- risk 15: `CCam::ProcessSpecialHeightRoutines`, `RaiseCamForVehicles` in `CamHeight.cpp`, 6baf527e37, compared only by eye
- risk 12: `CCam::Process_FollowCar_SA`, `FindAlphaOffsetOfZoom` in `CamFree.cpp`, faf9ee86ce
- risk 12: `CCamera::IsItTimeForNewcam`, `IsOutOfReach` in `CameraObbe.cpp`, b0b9598414
- risk 11: `CCam::ProcessArrestCamOne`, `HasNoGroundOrRoof` in `CamScene.cpp`, 62ee5247b5
- risk 11: `CCamera::TryToStartNewCamMode`, `PutCamAboveGround` in `CameraObbe.cpp`, 76991a8898
- risk 10: `CCamera::CamControl`, `SmoothCarZoom` in `CameraControl.cpp`, bdbc3f56a7
- risk 9: `CCamera::CamControl`, `SetTransitionBetaToFollowPed` in `CameraControl.cpp`, dc5d5d4824
- risk 9: `CCamera::TryToStartNewCamMode`, `WatchPlayerIfInSight` in `CameraObbe.cpp`, 0ba5da5206
- risk 9: `CCamera::Process`, `SetLodDistance` in `CameraProcess.cpp`, f9b9541b8d
- risk 8: `CCamera::Process`, `LookJustAtPlayer` in `CameraProcess.cpp`, c60fba11eb
- risk 8: `CCamera::Process`, `StopFinishedTransition` in `CameraProcess.cpp`, e812645a70
- risk 8: `CCamera::Process_Train_Camera_Control`, `ReturnCamToPlayer` in `CameraTrain.cpp`, 69d7a935d4
- risk 7: `CCamera::CamControl`, `ChooseModeWhenAimingAtTarget` in `CameraControl.cpp`, e2cd519cc2
- risk 7: `FindBetaOffsetOfDoor`, `FindBetaOffsetToEnterDoor`, `FindBetaOffsetToEnterDoorUpsideDown`, `TurnIfDoorIsFar` in `CameraFollow.cpp`, b2ebb642bd
- risk 7: `CCamera::IsItTimeForNewcam`, `IsFixedViewBlocked` in `CameraObbe.cpp`, 559d35317c
- risk 6: `CCamera::CamControl` in `CameraControl.cpp`, 1f96404025
- risk 6: `CCamera::CamControl`, `IsTargetNearBombShop` in `CameraControl.cpp`, 5e3bea7e05
- risk 6: `CCamera::IsItTimeForNewcam`, `IsWheelCamOver` in `CameraObbe.cpp`, 5a8fb87411
- risk 5: `CCamera::CamControl`, `WantsNextCarZoom` in `CameraControl.cpp`, f25ad00f0f
- risk 4: `CCamera::CamControl`, `StartTransitionIfAllowed` in `CameraControl.cpp`, 62e4d5decf
- risk 4: `WatchChaseBehindPoliceCar`, `WatchChaseFromPoliceWheel`, `IsFollowingPlayerClosely` in `CameraObbe.cpp`, 21ad4ab75e
- risk 4: `CCamera::TryToStartNewCamMode`, `WatchChaseFromPoliceWheel` in `CameraObbe.cpp`, 5b6e891904
- risk 2: `CCamera::CamControl`, `CheckJumpCutInBombShop` in `CameraControl.cpp`, 149daeaace
- risk 2: `CCamera::CamControl`, `CheckJumpCuts` in `CameraControl.cpp`, 6bec696a2a
- risk 2: `CCamera::CamControl`, `WaitIfPlayerIsTooFar` in `CameraControl.cpp`, 6d0dfe2f86
- risk 2: `CCamera::CamControl`, `CheckJumpCutToMode` in `CameraControl.cpp`, 7d94140f90
- risk 2: `CCamera::CamControl`, `NeedsJumpCutForIceCreamVan` in `CameraControl.cpp`, 98992b823a
- risk 2: `CCamera::CamControl`, `CheckJumpCutToTarget` in `CameraControl.cpp`, ba4525027a
- risk 2: `WatchChaseFromPoliceWheel`, `WatchFromWheelOfPoliceCar` in `CameraObbe.cpp`, 9b5ebf2260
- risk 2: `CCamera::TryToStartNewCamMode`, `WatchChaseBehindPoliceCar` in `CameraObbe.cpp`, d2a9a2a6f2
- risk 1: `CCamera::CamControl`, `IsTargetInFrontOfPlayer` in `CameraControl.cpp`, 2d8bacd644
- risk 1: `CCamera::CamControl`, `IsAimingInFirstPerson` in `CameraControl.cpp`, ad6fc489f4
- risk 1: `CCamera::CamControl`, `MayFixCameraOnDeadTarget` in `CameraControl.cpp`, bb2a6b7564
- risk 1: `TurnIfDoorIsFar`, `IsDoorFar` in `CameraFollow.cpp`, f14f28d8aa
- risk 0: `ProcessCurrentMode` in `CamProcess.cpp`, cb886d2d18
- risk 0: `CCamera::TryToStartNewCamMode`, `TryModeAheadOfPlayer` in `CameraObbe.cpp`, 398215cd89
- risk 0: `CCamera::TryToStartNewCamMode`, `TryModeForChase` in `CameraObbe.cpp`, f09ac3925a
- risk 0: `CCamera::IsItTimeForNewcam`, `IsTimeToLeaveDriver` in `CameraObbeTime.cpp`, ada73503aa
- risk 0: `CCamera::IsItTimeForNewcam`, `IsTimeToLeaveWalker` in `CameraObbeTime.cpp`, eaffe25305
- risk 0: `CCamera::IsItTimeForNewcam`, `IsTimeToLeaveChase` in `CameraObbeTime.cpp`, ffbb6d669f
- risk 0: `StoreTrainCamValue`, `StoreTrainCamRange` in `CameraTrainNodes.cpp`, 5a6fec10e6
- risk 0: `StoreTrainCamRange`, `StoreMaxPointInRange` in `CameraTrainNodes.cpp`, ca7ce1d922
- risk 0: `PrepareCamForPlayerOnFoot` in `CameraTransition.cpp`, b0cd729933
- risk 0: `PrepareCamForMode`, `PrepareCamForPlayerOnFoot` in `CameraTransition.cpp`, fd9469bfce

## 19. Text and signs on the screen

Look at money, stars, weapon, clock, zone and car names, help texts, long mission texts, the pager and the timers, in two languages. Watch the credits.

- risk 33: `RememberFirstMessage`, `CMessages::AddMessageJumpQWithNumber`, `CMessages::AddMessageSoonWithNumber`, `CMessages::AddMessageJumpQWithString` in `MessageNumbers.cpp`, 4aa99b1919, compared only by eye
- risk 33: `RememberFirstMessage`, `CMessages::AddMessageJumpQWithNumber`, `CMessages::AddMessageSoonWithNumber`, `CMessages::AddMessageJumpQWithString` in `MessageText.cpp`, 4aa99b1919, compared only by eye
- risk 33: `RememberFirstMessage`, `CMessages::AddMessageJumpQWithNumber`, `CMessages::AddMessageSoonWithNumber`, `CMessages::AddMessageJumpQWithString` in `Messages.cpp`, 4aa99b1919, compared only by eye
- risk 33: `RememberFirstMessage`, `CMessages::AddMessageJumpQWithNumber`, `CMessages::AddMessageSoonWithNumber`, `CMessages::AddMessageJumpQWithString` in `MessagesClear.cpp`, 4aa99b1919, compared only by eye
- risk 33: `RememberFirstMessage`, `CMessages::AddMessageJumpQWithNumber`, `CMessages::AddMessageSoonWithNumber`, `CMessages::AddMessageJumpQWithString` in `Pager.cpp`, 4aa99b1919, compared only by eye
- risk 30: `CRunningScript::ProcessCommands400To499`, `CRunningScript::ProcessCommands700To799`, `CMessages::AddMessageWithNumber` in `MessageNumbers.cpp`, b1ba54cb3c, compared only by eye
- risk 29: `CRunningScript::ProcessCommands700To799`, `CMessages::AddMessageSoonWithNumber` in `MessageNumbers.cpp`, 80a3c13017, compared only by eye
- risk 29: `PrintNextNumber`, `CMessages::InsertNumberInString` in `MessageInsertNumber.cpp`, ae8bbdbdad, compared only by eye
- risk 22: `CText::GetUpperCase`, `FindUpperCase` in `Text.cpp`, d3792988f3
- risk 15: `CMessages::AddMessageJumpQWithNumber`, `CMessages::AddMessageSoonWithNumber`, `CMessages::AddBigMessageWithNumber`, `CMessages::AddBigMessageWithNumberQ` in `MessageNumbers.cpp`, 86a6afa8dc
- risk 11: `UnicodeToAsciiForMemoryCard` in `Text.cpp`, 652ff122f5
- risk 8: `CText::GetUpperCase`, `IsLowerCase` in `Text.cpp`, 99f5b27d7e
- risk 4: `DrawVehicleName`, `ShowVehicleName` in `HudNames.cpp`, ac8f75f4b4
- risk 2: `UnicodeToAsciiForSaveLoad`, `CopyAsOneByteText` in `Text.cpp`, d604fd057b
- risk 1: `IsKeyToken`, `IsJapaneseKeyToken` in `MessageInsert.cpp`, a45ad7675e

## 20. Driving and damage

Drive a small car, a truck and a sports car: brake, handbrake, jump, roll over, drive into water, over people and into walls until doors, bonnet and bumpers fall off, until it burns and explodes. Lose a wheel, use horn and siren.

- risk 33: `CAutomobile::ProcessBuoyancy`, `SplashIntoWater` in `CarBuoyancy.cpp`, ad1bc3c2ac, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `CarDoors.cpp`, a0999a0953, compared only by eye
- risk 30: `SetBodyField`, `SetSuspensionField`, `SetTransmissionField`, `SetTractionField` in `HandlingMgr.cpp`, 219b04363d
- risk 26: `PlayCreak`, `CreakWhenMoved` in `CarSuspension.cpp`, 9a44895225, compared only by eye
- risk 24: `CAutomobile::ProcessBuoyancy`, `DrownPed` in `CarBuoyancy.cpp`, 85e325199d, compared only by eye
- risk 23: `CAutomobile::ProcessControl`, `CAutomobile::JumpWhenHornSounds` in `CarUpdate.cpp`, db23a7025f
- risk 23: `CVehicle::FlyingControl`, `CVehicle::FlyPlane` in `VehicleFlying.cpp`, 2f301b3061
- risk 15: `CAutomobile::PreRender`, `SmokeFromMiddleWheel` in `CarPreRender.cpp`, 3d1620de19
- risk 12: `MoveCarByPhysics`, `RollFrontWheelsOnGround` in `CarUpdatePhysics.cpp`, efa0978b51
- risk 11: `ShakeBySurface`, `ShakeAtLeast` in `CarUpdateWheels.cpp`, e141a0d28f
- risk 11: `CVehicle::FlyingControl`, `CVehicle::FlyDodoPlane` in `VehicleFlying.cpp`, 5f7d0f2136
- risk 8: `MoveCarByPhysics`, `ControlFlying` in `CarUpdatePhysics.cpp`, ad8224ebb0
- risk 8: `CVehicle::FlyPlane`, `FindRollOfPlane` in `VehicleFlying.cpp`, 1a1eb87978
- risk 8: `CVehicle::FlyPlane`, `LimitLift` in `VehicleFlying.cpp`, c0aacb5b38
- risk 7: `CAutomobile::PreRender`, `ShowLights` in `CarPreRender.cpp`, 12f2bf1e0d
- risk 4: `CAutomobile::ProcessBuoyancy`, `DrownOccupants` in `CarBuoyancy.cpp`, 2504da616a
- risk 4: `CAutomobile::JumpWhenHornSounds`, `ShouldJumpWithHorn` in `CarUpdateCheat.cpp`, c57f9b61ad
- risk 4: `SpinRearWheelsInAir`, `SpinRearWheelInAir` in `CarUpdatePhysics.cpp`, 351bdc4a54
- risk 4: `SpinFrontWheelsInAir`, `SpinFrontWheelInAir` in `CarUpdatePhysics.cpp`, d9dbff8b25
- risk 4: `IsProofAgainst` in `VehicleInflictDamage.cpp`, 8ba4340315
- risk 4: `CVehicle::RemovePassenger`, `RemovePassengerFromSeats` in `VehicleOccupants.cpp`, c27f15ca97
- risk 3: `ShowBrakeAndReversingLights`, `ShowLights`, `FindBothLights` in `CarLights.cpp`, ff9c6f19b6
- risk 2: `CAutomobile::TankControl`, `KeepAngleInFullTurn` in `CarTankControl.cpp`, 297907945e
- risk 2: `CVehicle::FlyPlane`, `FindYawOfPlane` in `VehicleFlying.cpp`, 1497cc087c
- risk 2: `CVehicle::FlyPlane`, `FindLiftOfPlane` in `VehicleFlying.cpp`, acbb7943b5
- risk 1: `FindPedalOfPlane`, `IsFastEnoughToFly` in `VehicleFlying.cpp`, 7207124297
- risk 0: `CAutomobile::ProcessOpenDoor` in `CarDoorAnim.cpp`, a83e089a4d
- risk 0: `IsOneOf`, `ShakeBySurface` in `CarUpdateWheels.cpp`, 17eb76af32
- risk 0: `SetHandlingField`, `SetBodyField`, `SetSuspensionField`, `SetTransmissionField` in `HandlingMgr.cpp`, 69480c9faa
- risk 0: `SetWheelField`, `SetTractionField` in `HandlingMgr.cpp`, b9b80d703a
- risk 0: `CVehicle::UsesSiren` in `Vehicle.cpp`, 19911dea89
- risk 0: `CVehicle::IsVehicleNormal` in `VehicleAccess.cpp`, 1660e6c3f8
- risk 0: `IsProofAgainstBullets` in `VehicleInflictDamage.cpp`, 25cbb14821
- risk 0: `IsProofAgainst`, `IsProofAgainstBlast`, `IsProofAgainstBullets` in `VehicleInflictDamage.cpp`, b98dfc219e

## 21. Fighting on foot

Hit, kick and shoot people with every weapon, also when they lie on the ground, crouch or run away. Let gangs fight each other. Shoot off a head and an arm, run people over.

- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedCover.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedFall.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedStartAttack.cpp`, a0999a0953, compared only by eye
- risk 25: `CPed::InflictDamage`, `InjureByMelee` in `PedDamage.cpp`, eaa5409577
- risk 20: `CPed::ScanForThreats`, `FindClosestThreat` in `PedThreats.cpp`, e2adc9a954
- risk 16: `CPed::InflictDamage`, `FindAnimOfHitOnFloor` in `PedDamage.cpp`, 3578f6b445
- risk 16: `CPed::InflictDamage`, `InjureUnlessProof` in `PedDamage.cpp`, a6ba49c018
- risk 15: `CPed::InflictDamage`, `RegisterDeath` in `PedDamage.cpp`, cae5f65224
- risk 0: `InjureUnlessProof`, `InjureByAccident`, `InjureByGun`, `InjureByExplosion` in `PedDamage.cpp`, 6377a2bc05
- risk 0: `InjureBodyPart` in `PedDamage.cpp`, e3ff3f318a
- risk 0: `FindTouchingNode` in `PedFightMoves.cpp`, 38118b96a2

## 22. The player on foot

Walk, run until out of breath, jump, aim, shoot, change weapons, look around in first person, use the sniper rifle, the rocket launcher and the flamethrower, and target people with lock-on.

- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PlayerMove.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PlayerProcess.cpp`, a0999a0953, compared only by eye
- risk 31: `CPlayerPed::EvaluateNeighbouringTarget`, `CPlayerPed::FindNextWeaponLockOnTarget` in `PlayerTarget.cpp`, 75479b96ec, compared only by eye
- risk 27: `CPlayerPed::EvaluateTarget`, `CPlayerPed::FindWeaponLockOnTarget` in `PlayerTarget.cpp`, d59318b5e1, compared only by eye
- risk 25: `CPlayerPed::ProcessPlayerWeapon`, `TurnOrPointWithCamera` in `PlayerWeapon.cpp`, ec4af1a80b, compared only by eye
- risk 21: `CPlayerPed::FindWeaponLockOnTarget`, `EvaluatePeds` in `PlayerTarget.cpp`, 9f71eda97b, compared only by eye
- risk 18: `CPlayerPed::FindNextWeaponLockOnTarget`, `EvaluateNeighbouringObjects` in `PlayerNextTarget.cpp`, 2518996f9f, compared only by eye
- risk 0: `ActByState`, `ActOnTheWay`, `ActInFight` in `PlayerProcessStates.cpp`, 347dff29a9

## 23. Getting in and out of cars

Get in on both sides, steal cars with a driver and with passengers, get out while it rolls, on its roof, beside a wall and in water. Take a taxi, a bus, a van with sliding doors and a boat. Let somebody pull you out.

- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedAfterExit.cpp`, a0999a0953, compared only by eye
- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `PedCar.cpp`, a0999a0953, compared only by eye
- risk 20: `CPed::PossiblyFindBetterPosToSeekCar`, `ChooseCorner` in `PedCar.cpp`, 0734c2f51e
- risk 17: `CPed::PedAnimAlignCB`, `StartOpeningDoor` in `PedAlignToCar.cpp`, e9971085be, compared only by eye
- risk 16: `MovesToOtherDoor`, `FindSeatBeside` in `PedExitCarRoom.cpp`, b93f1c6466
- risk 12: `ChooseCornerForRightRearDoor`, `HeadToFirstFreeCorner` in `PedCar.cpp`, c56643a9c5
- risk 10: `ChooseCornerForLeftRearDoor` in `PedCar.cpp`, 2da92d0256
- risk 5: `CPed::PedAnimDoorCloseCB`, `SitDownOrMoveOver` in `PedCloseCarDoor.cpp`, 14a9973a2e
- risk 4: `ChooseCornerForLeftFrontDoor` in `PedCar.cpp`, 4d8ba59d77
- risk 2: `SeekDoorAsPassenger` in `PedCar.cpp`, f64504b2e5
- risk 0: `KeepsItsObjective` in `PedInCar.cpp`, e0f37e7b7b

## 24. Helicopters

Get three to six stars, let the police helicopter find you with its light and shoot it down. Do the missions with a helicopter (the Catalina ones at the end).

- risk 32: `MovePedCamOutOfWalls`, `MoveCamOutOfWalls`, `MoveCamOffWalls`, `CWorld::TestSphereAgainstWorld` in `Heli.cpp`, a0999a0953, compared only by eye
- risk 29: `FindTargetOfCatalina`, `FlyToNextPathPoint` in `Heli.cpp`, f6ed6adb28
- risk 27: `UpdateHeliOfMission`, `CHeli::UpdateHelis` in `HeliUpdate.cpp`, c7f0ca8cf7, compared only by eye
- risk 20: `CHeli::ProcessControl`, `FindTarget` in `Heli.cpp`, 38e11f87e9
- risk 16: `CHeli::ProcessControl`, `ChangeTargetOffset` in `Heli.cpp`, dac96be77f
- risk 12: `FlyToNextDamPoint`, `FlyToNextPathPoint`, `FindTargetOnFlightAway` in `HeliCatalina.cpp`, a8c9cfdc34
- risk 1: `CHeli::UpdateHelis`, `IsTimeToBurst` in `HeliUpdate.cpp`, 55facf0e9d
- risk 0: `FindTargetOfCatalina`, `FindTargetOnFlightAway`, `LandOrTakeOff` in `HeliCatalina.cpp`, fb402b6ede

## 25. The replay

Press F1 and F3 in a car, in a boat, on foot and while something explodes, and watch it to its end.

- risk 31: `CReplay::UseKeysWhileRecording`, `CReplay::TriggerPlaybackLastCoupleOfSeconds` in `Replay.cpp`, bfa2dee786, compared only by eye
- risk 31: `CReplay::UseKeysWhileRecording`, `CReplay::TriggerPlaybackLastCoupleOfSeconds` in `ReplayStart.cpp`, bfa2dee786, compared only by eye
- risk 28: `CReplay::Update`, `CReplay::TriggerPlaybackLastCoupleOfSeconds`, `CReplay::TriggerPlayback`, `CReplay::PlayReplayFromHD` in `Replay.cpp`, 92824362fe, compared only by eye
- risk 28: `CReplay::Update`, `CReplay::TriggerPlaybackLastCoupleOfSeconds`, `CReplay::TriggerPlayback`, `CReplay::PlayReplayFromHD` in `ReplayStart.cpp`, 92824362fe, compared only by eye
- risk 27: `CReplay::PlayBackThisFrameInterpolation`, `CReplay::CreateRecordedVehicle` in `Replay.cpp`, cc809d7246, compared only by eye
- risk 23: `CReplay::ProcessCarParts`, `RemoveMissingDoor` in `Replay.cpp`, d92b291b68
- risk 20: `CReplay::TriggerPlayback`, `CReplay::SaveReplayToHD`, `CReplay::FindOldestBuffer` in `Replay.cpp`, 8b4b0b524d, compared only by eye
- risk 16: `CReplay::RetrieveDetailedPedAnimation`, `RetrievePartialAnimations` in `Replay.cpp`, 2e3549e3da
- risk 1: `CReplay::FindFirstFocusCoordinate`, `CReplay::FindFocusInBuffer` in `ReplayStart.cpp`, 0f67115724
- risk 0: `CReplay::FindSizeOfPacket` in `ReplayStart.cpp`, 4d36116a88
- risk 0: `CReplay::FindOldestBuffer`, `CReplay::HasReplayData` in `ReplayStart.cpp`, 6778ff2c7b

## 26. How people move

Look at people who walk, run, fight, fall, sit in cars and get up, and at a cutscene.

- risk 31: `CAnimBlendNode::Update`, `CQuaternion::Slerp` in `AnimBlendNode.cpp`, 4a68a0a2fb, compared only by eye
- risk 28: `FrameUpdateCallBackWithVelocityExtractionSkinned`, `AddCurrentTranslations` in `FrameUpdate.cpp`, fba6650ab1, compared only by eye
- risk 23: `FrameUpdateCallBackWith3dVelocityExtractionSkinned` in `FrameUpdate.cpp`, 3c27f2f253
- risk 19: `strcmpIgnoringDigits`, `AreBothDigits` in `AnimNameCompare.cpp`, 80b6e8cf87, compared only by eye
- risk 15: `FrameUpdateCallBackWithVelocityExtractionNonSkinned`, `AddCurrentTranslation2d` in `FrameUpdate.cpp`, fdf8f46a52, compared only by eye
- risk 4: `FrameUpdateCallBackWith3dVelocityExtractionNonSkinned`, `AddNodeMotion3d` in `FrameUpdate.cpp`, 072b567277
- risk 0: `ConvertBoneTag2BoneName` in `Bones.cpp`, 1086f6e6da
- risk 0: `ConvertPedNode2BoneTag` in `Bones.cpp`, bb4edc94a5

## 27. How everything moves

Drive, fly and roll over, and look at the camera: a mistake here shows everywhere.

- risk 31: `CAnimBlendNode::Update`, `CQuaternion::Slerp` in `Quaternion.cpp`, 4a68a0a2fb, compared only by eye

## 28. Cranes

Bring a car to the crane in Portland harbour (emergency vehicles) and to the military crane, and watch the junk yard's crane crush a car.

- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneMove.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `CraneUpdate.cpp`, 56aaa938c9, compared only by eye
- risk 29: `CCrane::FindParametersForTarget`, `ReachForVehicle`, `CCranes::ActivateCrane` in `Cranes.cpp`, 56aaa938c9, compared only by eye
- risk 27: `MoveHookOffset`, `CCrane::GoTowardsTarget` in `CraneMove.cpp`, 8b6160d3b9, compared only by eye
- risk 25: `CCrane::GoTowardsTarget`, `ReachForVehicle`, `BringCarToDropoff`, `IsReadyToLookForCar` in `CraneMove.cpp`, befe1507b3, compared only by eye
- risk 25: `CCrane::GoTowardsTarget`, `ReachForVehicle`, `BringCarToDropoff`, `IsReadyToLookForCar` in `CraneUpdate.cpp`, befe1507b3, compared only by eye
- risk 20: `CCrane::Update`, `LookForCarToPickUp` in `CraneUpdate.cpp`, cc7d64e57a
- risk 0: `CCranes::RegisterCarForMilitaryCrane` in `CraneMilitary.cpp`, 4f9de65bfe
- risk 0: `CCranes::DoesMilitaryCraneHaveThisOneAlready` in `CraneMilitaryCars.cpp`, 0c20f98c03

## 29. Glass

Shoot at, walk and drive through shop windows, from both sides, and look at the pieces.

- risk 29: `CGlass::WindowRespondsToCollision`, `CGlass::GeneratePanesForWindow` in `Glass.cpp`, fb8082d708, compared only by eye
- risk 29: `CGlass::WindowRespondsToCollision`, `CGlass::GeneratePanesForWindow` in `GlassWindow.cpp`, fb8082d708, compared only by eye
- risk 19: `CGlass::GeneratePanesForWindow`, `GeneratePanesAt` in `GlassWindow.cpp`, 7dc54fa2de, compared only by eye

## 30. People appear and disappear

Drive fast through all three islands by day and by night, turn round often, and go into gang territory.

- risk 25: `CPathFind::GeneratePedCreationCoors`, `CPopulation::AddToPopulation` in `PopulationAdd.cpp`, 0be1b5d073, compared only by eye
- risk 15: `IsPoliceModelMissing` in `PopulationAdd.cpp`, 6473f37d6b
- risk 4: `CPopulation::ManagePopulation`, `IsPedFarAway` in `PopulationManage.cpp`, f1eaa9c140
- risk 1: `CPopulation::AddToPopulation`, `ChoosePed` in `PopulationAdd.cpp`, 840c58539a
- risk 0: `CPopulation::AddPed`, `AddPedWithJob`, `AddGangPed` in `PopulationAddPed.cpp`, 4d01a245ca
- risk 0: `AddGangPed` in `PopulationAddPed.cpp`, 7dd4edb539
- risk 0: `DecreasePedCount` in `PopulationPedCount.cpp`, 0a90a54960
- risk 0: `IncreasePedCount` in `PopulationPedCount.cpp`, 4b9db1db69

## 31. Saving

Save in each of the eight places, load each, load a broken file, and delete one. After loading, look at time, weapons, cars in the garage and missions.

- risk 20: `CMemoryCard::LoadSavedGame`, `LoadSettingsAndDate` in `MemoryCardLoad.cpp`, 348ed92639
- risk 20: `CMemoryCard::LoadSavedGame`, `LoadScriptsAndPools` in `MemoryCardLoad.cpp`, a175dcf26f
- risk 20: `CMemoryCard::SaveGame`, `SaveScriptsAndPools` in `MemoryCardSave.cpp`, 19b19b705b
- risk 20: `CMemoryCard::SaveGame`, `SaveSettingsAndDate` in `MemoryCardSave.cpp`, 47d7eabbad
- risk 20: `CMemoryCard::PopulateSlotInfo`, `ShowSaveInSlot` in `MemoryCardSlots.cpp`, 8a09117d1d
- risk 20: `CMemoryCard::PopulateSlotInfo`, `ShowBrokenSaveInSlot` in `MemoryCardSlots.cpp`, d24655291a
- risk 17: `GenericSave`, `WritePadding` in `GenericGameStorage.cpp`, 8683b64ee8, compared only by eye
- risk 16: `GenericSave`, `SaveRestOfGame` in `GenericGameStorage.cpp`, 17b034f9e1, compared only by eye
- risk 14: `CMemoryCard::PopulateSlotInfo`, `FillSlots` in `MemoryCardSlots.cpp`, 3ba14aaf5d
- risk 10: `GenericSave`, `MakeSaveName` in `GenericGameStorage.cpp`, 43e9957534
- risk 6: `CheckDataNotCorrupt`, `CompareCheckSumAndCloseFile` in `GenericGameStorage.cpp`, 41275b3bd2

## 32. Aeroplanes

Watch planes start and land at the airport, shoot one down with a rocket, fly the Dodo, and do the mission with the Cessna.

- risk 20: `ExplodeCesna`, `ThrowCesnaDebris` in `Plane.cpp`, eedc999082

## 33. People who attack, guard and rob

Start a fight in gang territory, let a mugger rob somebody and you, do a mission with a guard or an escort, and hide behind a car while you are shot at.

- risk 10: `DucksOnTheSpot`, `DucksOrStaysDucked` in `PedKillObjective.cpp`, ea1183f97c
- risk 1: `CPed::KillOnFoot`, `TakesCoverFromTarget` in `PedKillObjective.cpp`, d54ebf7312

## 34. Police on foot

Get one to six stars on foot. Let the police chase, shoot and arrest you, lose them, and drive past a road block.

- risk 7: `ChaseNearCriminal`, `IsFleeingFromCop` in `CopPed.cpp`, 3fe180793a
- risk 7: `ChaseNearCriminal`, `IsCriminalInControl` in `CopPed.cpp`, 52abd0a387
- risk 1: `CCopPed::CopAI`, `IsNearStoppedPlayer` in `CopPed.cpp`, 870ca987f2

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
- `src/control/Pickups.cpp`, `src/core/PlayerInfo.cpp`, `src/renderer/SpecialFX.cpp`, 0774607f5c: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/rw/VisibilityPlugins.cpp`, 653669669b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend.cpp`, d8e881021d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend.cpp`, a71c215d58: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend.cpp`, 42da1286c7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend.cpp`, 2314a123c7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend.cpp`, ed8dec703c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend.cpp`, 18576b6ab9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script4AreaChecks.cpp`, `src/control/Script5LocateCar.cpp`, `src/weapons/BulletSniper.cpp`, cf010394c5: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/control/Script5Collective.cpp`, d74f0f1de0: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/audio/AudioLogicVehicleOneShots.cpp`, 5c899251e2: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/control/Script5CollectiveLocateCar.cpp`, 4c59a453a4: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/control/Script5CollectiveLocateChar.cpp`, 146b71864c: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/control/Script5CollectiveLocatePlayer.cpp`, eed6a86f7d: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/audio/sampman_milesStreams.cpp`, 978471394c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 744da6c001: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCard.cpp`, 7b2c6d9f3b: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCardSlots.cpp`, 64cd36b54b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/AudioLogicPedCommentSetup.cpp`, 6e8a9f1db9: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/audio/AudioQueueReleasing.cpp`, b138817569: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/audio/sampman_miles.cpp`, 0775ed8349: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/sampman_miles.cpp`, b6c151dc7b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/sampman_milesChannels.cpp`, 12f18b73b0: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/Frontend_PS2.cpp`, 133e0883ad: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 199c908143: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 22f5d20b57: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 269d1e8f86: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/Frontend_PS2.cpp`, 2d4118bdf6: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 3b0aeea5a0: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 455f8c8c91: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 48515093ea: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 61909bb551: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 6ab219fb7b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 6eb1ac48ba: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 7435e31729: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 7d8c64ad92: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 86d3a5e36c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 95be3fc6d9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, a637dd0fa0: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, a724794fa6: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, b9a27dbece: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/Frontend_PS2.cpp`, c1df67b464: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, d5cc39d562: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/Frontend_PS2.cpp`, daec4094d1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, dde85da0f0: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, dee271b08e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, e81f824c2f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, eb59f7d022: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, ee8b06ba50: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, f46e4cf89f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedProcess.cpp`, f641bae087: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardFolders.cpp`, 9a4665cb25: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCardSave.cpp`, 0ed64eb103: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/skel/glfw/glfw.cpp`, 1b8087f4c3: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 81371fc787: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 905209fdbc: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 9f115486df: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, b8b09c4faf: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, c5d7e6ae88: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, cd0cded834: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CameraPs2Transition.cpp`, 5fd1fe0d68: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CdStream_posix.cpp`, b3a1aefbd0: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 5807395845: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 489da739f5: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 4dfc226df6: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 9e5e5ebd79: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/RadarDrawBlips.cpp`, `src/core/RadarSprites.cpp`, a2838f513e: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/vehicles/CarBuoyancy.cpp`, ad1bc3c2ac: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/audio/sampman_miles.cpp`, 8aa6ccdf5a: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/CamFreeHelpers.cpp`, `src/core/CamPed.cpp`, `src/core/WorldTestSphere.cpp`, `src/peds/PedAfterExit.cpp`, `src/peds/PedCar.cpp`, `src/peds/PedCollide.cpp`, `src/peds/PedCover.cpp`, `src/peds/PedFall.cpp`, `src/peds/PedFormation.cpp`, `src/peds/PedJump.cpp`, `src/peds/PedPlacement.cpp`, `src/peds/PedProcess.cpp`, `src/peds/PedSeek.cpp`, `src/peds/PedStartAttack.cpp`, `src/peds/PedWalkAround.cpp`, `src/peds/PlayerMove.cpp`, `src/peds/PlayerProcess.cpp`, `src/vehicles/CarDoors.cpp`, `src/vehicles/Heli.cpp`, `src/weapons/WeaponProjectile.cpp`, a0999a0953: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/control/Replay.cpp`, `src/control/ReplayStart.cpp`, bfa2dee786: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/audio/sampman_miles.cpp`, 3d389eb517: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/PhonesSave.cpp`, 2ce92520ae: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/Frontend_PS2.cpp`, 232381bd44: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, ba6b3b0bd8: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, f8b4bf1353: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadMenu.cpp`, aff428f79d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadMenu.cpp`, f65d090880: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 057c647dcf: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/AutoPilot.cpp`, `src/control/CarCtrlPath.cpp`, `src/control/CarCtrlSpawnCurve.cpp`, `src/control/Curves.cpp`, d3228f72bf: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/core/WantedCrimes.cpp`, eb8ffe3a52: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/renderer/Glass.cpp`, `src/renderer/GlassWindow.cpp`, fb8082d708: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/audio/AudioQueue.cpp`, 146eecff9a: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCardCheck.cpp`, d84cac5c7f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, acddc19943: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/renderer/Credits.cpp`, `src/renderer/CreditsCast.cpp`, `src/renderer/CreditsPedestrians.cpp`, `src/renderer/CreditsRockstar.cpp`, 92ef043385: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/renderer/GlassWindow.cpp`, 8402781ad0: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/save/MemoryCard.cpp`, 3077111a4e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebug.cpp`, c56f5f8e96: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 290cde978b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 96a69fc631: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, d5b917bb42: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, 14600d2953: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, 1f6ce1493a: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, 27a8a0abd0: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, 306b7bf2ca: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, 915cf91a9d: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, c994eff649: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, d72820194f: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, d843fef802: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, ef8c0267d1: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendPs2Input.cpp`, f9b452afc0: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/peds/PedDamage.cpp`, eaa5409577: a struct for the results of a block: every field followed as a variable of its own, through every call and every #if branch
- `src/control/Darkel.cpp`, d0bd57c3d4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendControllerBound.cpp`, ae38621c37: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/Frontend_PS2.cpp`, b93d097569: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/WorldTestSphere.cpp`, f721f45e96: the same in every #if branch, also in those that the played build leaves out (argmap.py)
- `src/audio/AudioLogicMissionPlay.cpp`, 36c8e9e380: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/sampman_milesStreams.cpp`, 1612d5e83c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/sampman_milesStreams.cpp`, 3311e9d602: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script3Commands600.cpp`, 4ea4abc46d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 207c7aebb1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 644ef50479: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 898c187e11: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, c33975c51d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, d881c6abd9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, f960f4fe32: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadMenu.cpp`, f454ab2065: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedProcess.cpp`, c309761600: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 065ed8af5c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 52b40de8ac: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 65c0494e98: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, b422d0eacf: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, b86015e13f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, f0c280ade0: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5Collective.cpp`, 4ad6da364f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 52b6844271: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/ZoneCullVisibility.cpp`, 56b92f92db: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/skel/crossplatform.cpp`, afea0fe537: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/animation/AnimBlendSequence.cpp`, c4457bbfcd: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/audio/PolRadioChannel.cpp`, e12f5fae09: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/CarCtrlSpawn.cpp`, 737b60b0e2: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5Collective.cpp`, 0bdbba4ea1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5Collective.cpp`, 7327509a94: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5Collective.cpp`, e8396f0b2d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebug.cpp`, 62835c417a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebug.cpp`, 91d82d116a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebug.cpp`, ac0369dbac: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CameraControl.cpp`, 27f211520f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CameraControl.cpp`, 51f50ec6b7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CdStream_posix.cpp`, b514fd2eaa: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/ControllerTextCommandKeys.cpp`, b6e3b5ca0c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, 1c6ae46855: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, 318a4e93a3: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, 37ac1af786: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendBackground.cpp`, 4cad25c02c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, 51c1fba568: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, 9ad23c7dca: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, a518fdf541: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, aef73bb67e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendBackground.cpp`, e2f61ee601: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendButtons.cpp`, 064e9ac0c6: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendButtons.cpp`, b74c41d853: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendControllerSetup.cpp`, 929d3232b8: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPlayerSetup.cpp`, 40a1beb022: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendProcess.cpp`, 6b9d69657b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Buttons.cpp`, 13488e0158: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, 347dd3d825: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, 82206f566c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, 967b2fb266: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, d926de0c9d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, e4ee02a9f7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 02601f7533: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 0cea6c9fed: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 0f4bc136be: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 1520b56c89: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 2a2a7aa3c2: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 2c3eb2204b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 3353c92de9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 3863d74cf7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 557147f360: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 5b45d6491c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 64d3e8594b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 849582767e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 84f3f6e4c4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 8f3939bf59: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 9a4f8652e4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, a41f5c714e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, afcf7ef0be: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, b817a42205: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, c2497aa478: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, d5b017e5a3: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, dbe2140b63: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, dd89dd1eb3: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, e6c5734493: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, eb02afee4f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, ef46e276ee: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, f650ee6841: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, f6620b4f2d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameRestart.cpp`, 7b92f22025: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameRestart.cpp`, d7b0aaa4da: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 452b18669e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, ff73b92496: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/PadRead.cpp`, a9fb709441: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, ba3522b0fa: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, c7b7a03375: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, ea3f2aec2e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/main.cpp`, bcb9a7784a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/mainMemory.cpp`, 3f0d088855: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedJump.cpp`, 8d92dba707: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/peds/PedPhysics.cpp`, 630879dd2d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedProcess.cpp`, 7c7801e5ba: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedThreats.cpp`, 00d67021c5: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedThreats.cpp`, 17f61b4bac: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/peds/PedThreats.cpp`, e2adc9a954: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 34dc599c88: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 3add8d553b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 4feb7443f4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 9c3cd7b107: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardLoad.cpp`, 348ed92639: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardLoad.cpp`, a175dcf26f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardLoad.cpp`, ba60f6ee5a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, 19b19b705b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, 358a9fb14c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, 47d7eabbad: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, 895e0a11aa: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSlots.cpp`, 8a09117d1d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSlots.cpp`, d24655291a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 4a68bcc875: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 53daffcc7a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 68cc3c6a19: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 6e52737704: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 7a184ed188: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, c23232fddb: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, c3e7bc27c8: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, ce5d33126e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, d5516e522f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, e914cecf69: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/win/win.cpp`, 36b7309f85: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/win/win.cpp`, b5608540c0: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/animation/AnimNameCompare.cpp`, 80b6e8cf87: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/collision/CollisionTestLineTriangle.cpp`, 58fe815018: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebug.cpp`, 019c4feb8a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Draw.cpp`, 1c34b9ded8: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 17b4b1d775: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 1f399f1c46: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 24492afdbd: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 82e9c0dc9f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 838d4fa40a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, cf89b646ce: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, d13e9f485f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, e9db81c859: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 0a04ec3814: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, a294e083eb: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, 446b1aae89: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedThreats.cpp`, c38d3a8d18: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/renderer/GlassWindow.cpp`, 7dc54fa2de: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, b2e568a402: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, dd4fb9e79f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/win/win.cpp`, eb9632b6b4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 618a9cb108: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, c6c19fa4e1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/CivilianPed.cpp`, 159057ef49: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 6656e27759: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCardSave.cpp`, 2dba6bce6d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSlots.cpp`, e14cd1dfc4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/PolRadioChannel.cpp`, 02494fa529: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/sampman_milesDisc.cpp`, a12804d2f8: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5CollectiveLocate.cpp`, 5262f92c4e: a struct for values that go together: every field followed as a variable of its own, through every call and every #if branch
- `src/core/Frontend_PS2.cpp`, 0788263464: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameStart.cpp`, 570c5ce0c5: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 0651f95892: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 2a40d1ed5b: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCardSave.cpp`, 17b8729db8: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, 5185ce7c00: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 100f452d30: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 7a71c9ec9f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, d0c676e5e4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, f8e505ef11: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/main.cpp`, b2ddee5d8f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 1d71de5674: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, a57fc42c0a: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCard.cpp`, d4152d11f2: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardLoad.cpp`, 370ce9ce85: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, 5212adb630: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/win/win.cpp`, 49024daf1f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/PolRadioChannel.cpp`, 0822e07232: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 62602bf3b1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSlots.cpp`, 3ba14aaf5d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/AudioLogicVehicle.cpp`, 54ba4a1e09: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/PolRadioChannel.cpp`, f41b8d80c5: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CdStream_posix.cpp`, dbfcf5a6ee: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendButtons.cpp`, 0a6888b72c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, cb42b05dac: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 2accef634e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, a7c35a55da: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, d5082049a1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/CivilianAI.cpp`, 0f487d6174: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedInAir.cpp`, e8714c04f1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 94b94a20c7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/casepath.cpp`, 835144998c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 36f395b31d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, a608d12998: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameStart.cpp`, 092fc3f786: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 7fd873d967: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/main.cpp`, 4ca11deebf: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/mainMemory.cpp`, 2c19526db2: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/mainMemory.cpp`, 6a379426da: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/mainMemory.cpp`, 993a3f6ae7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/mainMemory.cpp`, cdc0053fba: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/CivilianAI.cpp`, ea1cb6baa1: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/AudioQueue.cpp`, 2c2c3cfe3b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/AudioQueue.cpp`, 5d7ab70942: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionTestLine.cpp`, 954ca1868e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5CollectiveLocate.cpp`, 2789514ff2: a struct for values that go together: every field followed as a variable of its own, through every call and every #if branch
- `src/core/CdStream_posix.cpp`, ea993ed1be: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Buttons.cpp`, aa817b99a4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, b06e35a297: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 7ecc5de713: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 98262f63da: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, ab155f1abd: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 1596141e9e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 27d0643d95: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 323cfb2f7d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 519d622119: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, e2b047e171: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardLoad.cpp`, 9eec009a03: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardSave.cpp`, 2eb2840925: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/casepath.cpp`, ca14fd4b8a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/weapons/BulletSniper.cpp`, 867d61c8ef: a struct for values that go together: every field followed as a variable of its own, through every call and every #if branch
- `src/core/FrontendControllerBound.cpp`, 230eebf523: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 387fee7803: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, e3c24c8116: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/win/win.cpp`, 2cc87a3538: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/PolRadioChannel.cpp`, ab35e2e90f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/sampman_milesLoudness.cpp`, aa0198575c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5Collective.cpp`, d77b6e9e41: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CdStream_posix.cpp`, 6fa6624979: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2Input.cpp`, 56f0f4132e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 01af3f5c05: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 03672b1078: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, 5f264f8519: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 0a78c67e22: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidy.cpp`, 53eba9b2c9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, 1d449ab9cd: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, e2c7492833: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, 0de216a10b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCard.cpp`, e5352593e7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardLoad.cpp`, 70f13601dc: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, 08258b1e48: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/glfw/glfw.cpp`, e42d24e9f9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionLineModel.cpp`, 991c6736db: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionVertical.cpp`, 80dddeb1f0: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebug.cpp`, 19a4db64f8: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/control/ScriptDebug.cpp`, c7dd87a87d: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/FrontendButtons.cpp`, ce84c47b49: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameStart.cpp`, 3eabe96c01: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedPhysics.cpp`, 404ed8e9c9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedPhysics.cpp`, cc34db0eb5: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedWalkAround.cpp`, cbcb3b3fe2: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionLineModel.cpp`, 0e7013dfae: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionLineModel.cpp`, dde2d53cc9: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionVertical.cpp`, 9df4de3715: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionVertical.cpp`, e22ed3e74d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendButtons.cpp`, 80b8d0b370: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameRestart.cpp`, 5c136946ae: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/PadRead.cpp`, 7761813dba: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/extras/custompipes_gl.cpp`, 998eb6cef6: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/CopPed.cpp`, 3fe180793a: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/CopPed.cpp`, 52abd0a387: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedInCar.cpp`, 2f386bb5ec: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardCheck.cpp`, 17f69f6741: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardLoad.cpp`, f4d8e83836: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/skel/casepath.cpp`, 27133e5b91: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script.cpp`, 360e892191: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5LocateCharNearChar.cpp`, e5dabba14e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameStart.cpp`, dd92d20072: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/main.cpp`, 7353696848: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/main.cpp`, 9218a9ee49: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/mainEvents.cpp`, 61d6611e41: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/entities/PhysicalImpact.cpp`, edc0d6773b: a struct for values that go together: every field followed as a variable of its own, through every call and every #if branch
- `src/audio/AudioLogicMissionUpdate.cpp`, fdeddaf850: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/collision/CollisionModels.cpp`, 7b01534365: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5CollectiveLocate.cpp`, 12cb694049: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5CollectiveLocateCar.cpp`, ebfb82ee83: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebugCommands.cpp`, b010e5cab8: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/ScriptDebugCommands.cpp`, e2b336f390: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/CdStream_posix.cpp`, f0a54e2a4e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendButtons.cpp`, 7ebed80f9e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendProcess.cpp`, 86d22218ec: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2State.cpp`, 3da59ef81b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FrontendPs2State.cpp`, 669b3ea6ef: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/Frontend_PS2.cpp`, fa42d1818d: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/re3DebugMenu.cpp`, 378df66248: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/extras/custompipes_gl.cpp`, 3c3933e14e: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedInAir.cpp`, f205c0454c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedInCar.cpp`, bf47eeed22: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedPhone.cpp`, ee4a3a0a95: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedProcess.cpp`, 002d0e13e5: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedThreats.cpp`, 1a71e8ddcc: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PedThreats.cpp`, 6424f31ef4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameStart.cpp`, 9f82e80904: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameStart.cpp`, d9c1b7b5b6: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameStart.cpp`, e47dd4712b: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/peds/PopulationManage.cpp`, f1eaa9c140: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/renderer/HudNames.cpp`, ac8f75f4b4: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FileLoaderModels.cpp`, 7f5b1b4fc7: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/FileLoaderObjectModels.cpp`, 3999e2655c: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/core/GameTidyModels.cpp`, 2f79de645f: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/GameTidyModels.cpp`, 9971fd7086: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/PadMenu.cpp`, 404cd54153: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/core/PadMenu.cpp`, f253cf9e9b: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/peds/CopPatrol.cpp`, 20c28ece65: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/save/MemoryCard.cpp`, 5efbf7d34c: the same in every #if branch, also in those that the played build leaves out (logic.py)
- `src/skel/casepath.cpp`, 8685cd0764: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/control/Script5LocatePlayerNearChar.cpp`, f6101df4f3: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/save/MemoryCardStartUp.cpp`, 51da15953f: the same in every #if branch, also in those that the played build leaves out (samewords.py)
- `src/audio/AudioLogicExplosions.cpp`, ab36e5a857: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/audio/AudioLogicPedCommentSetup.cpp`, 7fce7e1821: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/control/Script3.cpp`, 762e38b898: the same in every #if branch, also in those that the played build leaves out (commandtable.py)
- `src/control/Script3Commands600.cpp`, 1a7a17fd28: the same in every #if branch, also in those that the played build leaves out (commandtable.py)
- `src/control/Script4.cpp`, 44527cee8a: the same in every #if branch, also in those that the played build leaves out (commandtable.py)
- `src/control/Script5CollectiveLocate.cpp`, c14f41393d: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/control/Script6.cpp`, 079624abb8: the same in every #if branch, also in those that the played build leaves out (commandtable.py)
- `src/control/ScriptCommands0.cpp`, b611f92bf4: the same in every #if branch, also in those that the played build leaves out (commandtable.py)
- `src/control/ScriptCommands100.cpp`, f4803eceec: the same in every #if branch, also in those that the played build leaves out (commandtable.py)
- `src/core/CameraObbe.cpp`, 49e576d348: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/core/CameraTransition.cpp`, 06254ace8d: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/core/ControllerActionType.cpp`, 7c3221a549: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/core/ControllerJoyButtons.cpp`, 1f317f6b5d: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/core/FrontendBackground.cpp`, 3b40f276ec: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/core/FrontendControllerBound.cpp`, 0a7a074822: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/core/FrontendInput.cpp`, 406015d398: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/core/WantedCrimes.cpp`, c4085d50c3: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/core/mainEvents.cpp`, e1aac2fa56: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/objects/ParticleObjectAdd.cpp`, eb213c068b: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/peds/CivilianAI.cpp`, e789f766f3: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/peds/PedChat.cpp`, 480e7de9c1: the same in every #if branch, also in those that the played build leaves out (constants.py)
- `src/peds/PedChat.cpp`, b2cd9d3b4d: the same in every #if branch, also in those that the played build leaves out (oneof.py)
- `src/peds/PedObjective.cpp`, 0005923351: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/peds/PedObjectiveTarget.cpp`, 6edd0e6d4d: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/peds/PedWaitState.cpp`, 5b35eebf22: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/save/MemoryCard.cpp`, 82370e5dcb: the same in every #if branch, also in those that the played build leaves out (rowtable.py)
- `src/skel/win/winMessages.cpp`, 4990be79aa: the same in every #if branch, also in those that the played build leaves out (splitswitch.py)
- `src/text/Text.cpp`, 43607603a8: the same in every #if branch, also in those that the played build leaves out (rowtable.py)
