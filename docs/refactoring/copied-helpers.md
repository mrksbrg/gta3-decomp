# Static helpers with copies

Listed by `python tools/refactoring/copied.py` on 2026-12-24: helpers that have the same name and the same parameter
types in more than one file of a split family. Each lane is shown on its newest branch then.

**A step may not change one copy of a true copy**, unless it changes all of them the same way, brings a copy back to
the text of another, or shares them (PLAYBOOK.md, Recipe H). `step.py` warns about it.

## No longer the same

| lane | helper | files, copies with the same text together | verdict |
|---|---|---|---|
| lap1 | `StopPlayingTrack` | MusicTracks / RadioStation | Only a name: the one in RadioStation.cpp also sets the volume to 0. Do not make them the same. |
| lap1 | `IsOffRoadSurface` | CamCar / CamHeight | Only a name: the lists of surfaces differ, in the game's own code already. Do not make them the same. |
| lap1 | `FindSection` | FileLoaderObjects / FileLoaderScene | Only a name: they know different sections of a file. Do not make them the same. |
| lap2 | `IsBetween` | PathNodes / PathSwitch | Only a name: two helpers made in separate steps. They compute the same, only the parameters are called differently, so they may be brought to one text and shared. |
| lap2 | `IsAtRightDoor` | PedLineUp, PedStartExitCar / PedOpenCarDoor | Only a name for PedOpenCarDoor.cpp: it asks for neither left door, the others for one of the right doors. They differ for any other value of `m_vehDoor`. Do not make them the same. PedLineUp.cpp and PedStartExitCar.cpp have true copies, which are still the same. |
| lap2 | `CheckForPedsOnGroundToAttack` | PedAttack, PedFight / PedStartAttack / PedStartFight | **True copies.** The splits copied it; later steps changed the copies differently (`IsInReachOfKick` in PedAttack and PedFight, `IsInFront` in PedStartAttack and PedStartFight, `LiesInReach` and `RememberFirst` not in PedStartFight). Bring all four to one text, then share it in one step with `GetAngleFromAttackerTo`, `LiesInReach`, `RememberFirst` and the helper for the kick: a call from one copied helper to another then counts as executed if any of the copies ran it. **Tried on 2026-12-24 on lap2-12:** the text and the compiled code are fine, but no run executes 12 of the lines: `return NO_PED` without `nastyGame`, and everything for a ped that lies on the ground, dead or alive. So `step.py` refuses the sharing for now; bringing the copies to one text is possible. |
| lap2 | `FadeOutAnim` | PedInvestigate / PedStartAttack | Only a name: the speeds are -8 and -1000. Do not make them the same. A better name for one of them would help. |
| lap2 | `CanJumpNow` | PlayerControl / PlayerFirstPerson | **True copies.** PlayerControl.cpp has the weapon check in a helper of its own, `HasHeavyWeapon`; PlayerFirstPerson.cpp still has it written out. |

## Still the same

These may be shared with Recipe H if replays run every line and every call, or stay as they are.

| lane | helper | lines | files |
|---|---|---|---|
| lap1 | `IsPlayerTakingCar` | 6 | Camera, CameraObbe |
| lap1 | `FindPathType` | 8 | FileLoaderObjects, FileLoaderReload |
| lap1 | `IsLineSkipped` | 5 | FileLoader, FileLoaderObjects, FileLoaderReload, FileLoaderScene |
| lap1 | `MatchModelName` | 15 | FileLoaderModels, FileLoaderObjects |
| lap1 | `SetupBigBuildings` | 11 | FileLoader, FileLoaderObjects |
| lap1 | `RestoreTextScale` | 8 | FrontEndControls, FrontEndControlsChoice, FrontEndControlsTwoLines |
| lap1 | `SetTextScale` | 6 | FrontEndControls, FrontEndControlsChoice, FrontEndControlsOnOff, FrontEndControlsTwoLines |
| lap1 | `IsJustDown` | 5 | PadCamera, PadCar, PadOnFoot |
| lap1 | `AddFoundEntity` | 6 | WorldFind, WorldFindInCube |
| lap1 | `LimitMinSector` | 9 | WorldFind, WorldTestSphere |
| lap1 | `Initialise3D` | 14 | main, mainPS2 |
| lap1 | `IsSmokeOrDustParticle` | 12 | ParticleAdd, ParticleRender |
| lap1 | `WrapParticleRotation` | 8 | ParticleAdd, ParticleUpdate |
| lap2 | `IsPlayer` | 6 | PhysicalCollision, PhysicalSectorList |
| lap2 | `HideAndFreeze` | 8 | Object, ObjectDamage |
| lap2 | `HasMovementInput` | 11 | PedPullPedOut, PedStepOutCar |
| lap2 | `IsAtLeftDoor` | 5 | PedCarJack, PedLineUp, PedStartExitCar |
| lap2 | `StopAnim` | 6 | PedAlignToCar, PedCloseCarDoor, PedEnterCar, PedExitCar, PedGetInCar, PedOpenCarDoor, PedPullPedOut, PedStepOutCar |
| lap2 | `GetAngleFromAttackerTo` | 17 | PedAttack, PedFight, PedStartAttack, PedStartFight |
| lap2 | `IsInFront` | 8 | PedStartAttack, PedStartFight |
| lap2 | `IsInReachOfKick` | 8 | PedAttack, PedFight |
| lap2 | `LiesInReach` | 5 | PedAttack, PedFight, PedStartAttack |
| lap2 | `RememberFirst` | 7 | PedAttack, PedFight, PedStartAttack |
| lap2 | `CreateCraneAudio` | 9 | CraneSave, Cranes |
| lap2 | `KeepHookAnglePositive` | 6 | CraneMove, CraneUpdate |
| lap2 | `TurnHookForwards` | 7 | CraneMove, CraneUpdate |
| lap2 | `CannotFire` | 5 | WeaponCar, WeaponFire |
| lap2 | `Find3rdPersonCamTargetVectorFromCachedVectors` | 20 | WeaponInstantHit, WeaponProjectile, WeaponSpread |
| lap2 | `IsAimedWithMouse` | 5 | WeaponInstantHit, WeaponSpread |
| mac | `IsOutsideArea` | 6 | CarCtrlPeds, CarCtrlTraffic, CarCtrlWeave |
| mac | `CleanUpAfterMission` | 6 | ScriptCommands100, ScriptCommands200 |
| mac | `DontCleanUpAfterMission` | 6 | ScriptCommands100, ScriptCommands200 |
| mac | `PutOnGroundIfNoHeight` | 6 | ScriptCommands100, ScriptCommands200 |
| mac | `PutOnGroundIfNoHeight` | 6 | Script3Commands600, Script3Commands700 |
| mac | `SwapBoundsIfReversed` | 8 | Script3, Script3Commands600 |
| mac | `PutOnGroundIfNoHeight` | 6 | Script4, Script4Commands900 |
| mac | `CountRenderedEntity` | 24 | Renderer, RendererSectorLists |
