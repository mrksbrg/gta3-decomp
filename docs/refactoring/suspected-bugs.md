# Suspected bugs, recorded and not fixed

Code that looks wrong but is part of the behaviour the campaign preserves. Every refactoring
keeps it exactly as it is. Line numbers are those of the commit in `BASE`.

| Function | Where | What looks wrong |
| --- | --- | --- |
| `CAutomobile::SpawnFlyingComponent` | `src/vehicles/Automobile.cpp:4514`, `:4528` | `component`, a car node (`CAR_*`), is compared with `COMPGROUP_BONNET` and `COMPGROUP_BOOT`, which are values of the other parameter, `type`. |
| `CCarCtrl::UpdateCarOnRails` | `src/control/CarCtrl.cpp:811` | The current time is compared with `m_nTempAction` (the action) instead of `m_nTimeTempAction` (when it ends), so a waiting car stops waiting almost at once. |
| `CWeapon::FireInstantHit` | `src/weapons/Weapon.cpp:539`, `:614`, `:696`, `:876` | When the player fires with the third-person mouse camera (`Using3rdPersonMouseCam()`, no locked target), the aim point is computed in the local `trgt`, but `target`, never set on this path, goes to `MakePedsJumpAtShot` and `DoBulletImpact`. Pedestrians' reaction and the bullet trace of a miss then depend on what was on the stack. Replays of this path differ from start to start (scenario 20, seeds 2 and 3, left out). |
| `CCranes::UpdateCranes` | `src/vehicles/Cranes.cpp:203`, `:204` | The camera's y plus 300 has to be both above and below the crane's y, so the distance test is never true and only cranes with `m_bIsTop` or `m_bIsCrusher` are updated. The second line was probably meant to subtract the radius, as the one for x does. |
| `cAudioManager::ReportCrime` | `src/audio/PolRadio.cpp:708` | `type > CRIME_NONE \|\| type < NUM_CRIME_TYPES` is always true, so the type is not checked before it is used as an index. It was probably meant to be `&&`. |
| `CPhysical::ProcessCollisionSectorList` | `src/entities/Physical.cpp:1484`, `:1503` | When a touched object is under or behind a vehicle, the collision is skipped. If the object is the first of the two, it also remembers the vehicle in `m_pCollidingEntity`; in the mirrored branch, where the vehicle is the first, it does not. The two were probably meant to do the same. |
| `CHeli::UpdateHelis` | `src/vehicles/Heli.cpp:934` | The static counter `nFrameGen` rises by 40 for every helicopter that explodes and is never reset, but it is used as an index into `colors`, an array of 8. From the eighth piece of debris on, the colour is read past the end of the array. The index was probably meant to be masked, as `nFrameGen & 3` is for the frame just above. |
| `CTheScripts::SwitchToMission` | `src/control/ScriptDebug.cpp:1400` | Used only by the debug menu. It sends the running mission to its clean-up and loads the next mission over it at once. If the clean-up waits, as that of the first story mission does, both missions then run in the same memory, and the game hangs. |
