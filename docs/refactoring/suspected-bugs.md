# Suspected bugs, recorded and not fixed

Code that looks wrong but is part of the behaviour the campaign preserves. Every refactoring
keeps it exactly as it is. Line numbers are those of the commit in `BASE`.

| Function | Where | What looks wrong |
| --- | --- | --- |
| `CAutomobile::SpawnFlyingComponent` | `src/vehicles/Automobile.cpp:4514`, `:4528` | `component`, a car node (`CAR_*`), is compared with `COMPGROUP_BONNET` and `COMPGROUP_BOOT`, which are values of the other parameter, `type`. |
| `CCarCtrl::UpdateCarOnRails` | `src/control/CarCtrl.cpp:811` | The current time is compared with `m_nTempAction` (the action) instead of `m_nTimeTempAction` (when it ends), so a waiting car stops waiting almost at once. |
| `CWeapon::FireInstantHit` | `src/weapons/Weapon.cpp:539`, `:614`, `:696`, `:876` | When the player fires with the third-person mouse camera (`Using3rdPersonMouseCam()`, no locked target), the aim point is computed in the local `trgt`, but `target`, never set on this path, goes to `MakePedsJumpAtShot` and `DoBulletImpact`. Pedestrians' reaction and the bullet trace of a miss then depend on what was on the stack. Replays of this path differ from start to start (scenario 20, seeds 2 and 3, left out). |
| `CRunningScript::ProcessCommands1000To1099` | `src/control/Script6.cpp:709` | `COMMAND_SET_CHAR_SUFFERS_CRITICAL_HITS` sets `bNoCriticalHits` from `ScriptParams[0]`, the number of the character. `ScriptParams[1]`, the on/off value that the command also reads, is probably meant. |
