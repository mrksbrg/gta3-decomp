# Suspected bugs, recorded and not fixed

Code that looks wrong but is part of the behaviour the campaign preserves. Every refactoring
keeps it exactly as it is. Line numbers are those of the commit in `BASE`.

| Function | Where | What looks wrong |
| --- | --- | --- |
| `CAutomobile::SpawnFlyingComponent` | `src/vehicles/Automobile.cpp:4514`, `:4528` | `component`, a car node (`CAR_*`), is compared with `COMPGROUP_BONNET` and `COMPGROUP_BOOT`, which are values of the other parameter, `type`. |
| `CCarCtrl::UpdateCarOnRails` | `src/control/CarCtrl.cpp:811` | The current time is compared with `m_nTempAction` (the action) instead of `m_nTimeTempAction` (when it ends), so a waiting car stops waiting almost at once. |
