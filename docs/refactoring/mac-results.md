# Results of the Windows checks of lane mac

**New evidence "replayed lines"** (2026-12-23): where runs execute every line a step changes or adds,
the compiled code need not stay identical. Merge `origin/campaign/win-01`; `step.py` then finds it out
by itself and commits as "Replay: pending, sensitive (replayed lines)". Push those commits soon.
`python tools/refactoring/replayed.py` lists the lines that are not executed. A file under 50% is no
longer closed by that. PLAYBOOK.md, *Replayed lines*, has the rule and its limit.
`identical.py` no longer refuses a header or file for its lambdas or file paths (`CarGen.h`, `re3.cpp`).

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
| `3cc758c0019fa8dea6ef06b1b0a7130a0c648de9..f020f35aae62689b66096db94e49ceff19337ff9` | batch | replay | failed because of the next two, already reverted |
| `34b8b380465545fd76069e1ae36c6c58c50bd20a` | (Particle): simplify CParticle::Update | replay | failed, already reverted |
| `dac5aef8fe045a8237e95e2ef5afa59b58290181` | (Weather): simplify CWeather::AddRain | replay | failed, already reverted |
| `2675dc2162fc9b66e0c6cd569372293a698472aa` | split of AudioLogic.cpp | pure move, build and replay of f020f35a..2675dc21 | passed |
| `0fba42ae0a8f455a2dc25f199a04deee59bd4404` | (CarCtrl): simplify CCarCtrl::SlowCarDownForOtherCar | identical code | passed |
| `761608b701e737bf2751380e123d587b310de7ea` | (CarCtrl): simplify CCarCtrl::ChoosePoliceCarModel | identical code | passed |
| `15caa7332dc1eb82aa39a56320a11d7c99e5f47d` | (CarCtrl): simplify CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop | identical code | passed |
| `b9a7c69323284717f8d2d799d2516688911e7eae` | (CarCtrl): simplify CCarCtrl::SlowCarDownForOtherCar | identical code | refused: the machine code of SlowCarDownForOtherCar differs |
| `d893e766a493303108ffd11689d2441f8c64e093` | (CarCtrl): simplify CCarCtrl::ChoosePoliceCarModel | identical code | passed |
| `1e03e8910bfc41b81c15332cbe90c87b89617a73` | (CarCtrl): simplify CCarCtrl::ChoosePoliceCarModel | identical code | passed |
| `ddbc1487421431cb28ea595ea5d76a5009b0c311` | (CarCtrl): simplify CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop | identical code | passed |
| `992974df16df6ecd0cb9d5e1bcf7aa32b42a065e` | (SimpleModelInfo): simplify CSimpleModelInfo::FindRelatedModel | identical code | passed |
| `ea25729ffe10a0a6cb4d8671d29ae1243317bc72` | (TimeModelInfo): simplify CTimeModelInfo::FindOtherTimeModel | identical code | passed |
| `4601ee5717e0cede7b7646d9b43360ef010a01a4` | (ModelInfo): simplify CModelInfo::RemoveColModelsFromOtherLevels | identical code | passed |
| `ea15783a0d6733a819123113bb380ac88bfbd6e9` | (ModelInfo): simplify CModelInfo::ShutDown | identical code | passed |
| `ad9809125be701856efb58504c5f8d2d4ca1c976` | (AnimBlendAssocGroup): simplify GetModelFromName | identical code | refused: the machine code of GetModelFromName differs |
| `6fd1180f5f484700a2ac6f85b0a8fd58309a79a6` | (AnimBlendAssociation): simplify CAnimBlendAssociation::UpdateTime | identical code | passed |
| `2624baf62345d59530d735398c8af7ca8939412f` | (AnimBlendAssociation): simplify CAnimBlendAssociation::SetCurrentTime | identical code | passed |
| `3e1f94c0193b8bb4f8cc681ea67b1085b8cd5a75` | (ClumpModelInfo): simplify CClumpModelInfo::SetClump | identical code | refused: it changes an `#ifdef PED_SKIN` outside a function, which the comparison cannot judge |
| `fb38369018e6380c1b49958836919655808831f9` | (RpAnimBlend): simplify RpAnimBlendClumpSetBlendDeltas | identical code | passed |
| `806f5e80a93f8532d0263ec17c73694f6959eab5` | (RpAnimBlend): simplify RpAnimBlendClumpGetMainAssociation | identical code | passed |
| `260533d6985b779a99d4dd45d3ee3752978a1a0a` | (skeleton): simplify RsEventHandler | identical code | passed |
| `9c02b5c46b31ad90a7603f862790ff40f62d399c` | (skeleton): simplify RsEventHandler | identical code | refused: HandleEventInSkeleton stays a function of its own |
| `33bed469c7b937f8779e0f3a1daabb87692f8c02` | (PedModelInfo): simplify CPedModelInfo::SetClump | identical code | passed |
| `a4e788be5147b9bb5a0c408558f1950ebb19983b` | (RpAnimBlend): simplify RpAnimBlendClumpGetMainAssociation_N | identical code | passed |
| `f200578a8eef751924876199e712bd2c8cdb1ea1` | (RpAnimBlend): simplify RpAnimBlendClumpGetMainPartialAssociation_N | identical code | passed |
| `7aefd3b6a5561814dafedda4f6e4a4cfdfd16c07` | (PedModelInfo): simplify CPedModelInfo::CreateHitColModel | identical code | passed |
| `a293f9cd951a1a8c61527f133b26bff08e6449ab` | (PedModelInfo): simplify CPedModelInfo::AnimatePedColModel | identical code | passed |
| `c349d74b4a55cf635e212d3c1ad4fe5deda4be93` | (PedModelInfo): simplify CPedModelInfo::AnimatePedColModel | identical code | passed |
| `1668071214be72a543d4bf504ea656277c3d1509` | (PedModelInfo): simplify CPedModelInfo::CreateHitColModel | identical code | passed |
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..1668071214be72a543d4bf504ea656277c3d1509` | 199 commits | all 78 runs, merged with the shared branch only | passed |
| `26941bfdc84040db71a6b0e6ff101b866d23025f..2675dc2162fc9b66e0c6cd569372293a698472aa` | 174 commits | all 78 runs, merged with the shared branch only | passed |
| `542a3705bce45c02a59e8a4ff4ca6fa3f0da77b4..97679cdaa32b01cdbc81e9bff8e377fd0fc4a5ab` | 205 commits | build and all 78 runs, merged with master at 542a3705 | passed |
| `97679cdaa32b01cdbc81e9bff8e377fd0fc4a5ab` | split of CarCtrl.cpp into eleven files | pure move | passed |
| `b9a7c69323284717f8d2d799d2516688911e7eae` | refactor(CarCtrl): simplify CCarCtrl::SlowCarDownForOtherCar | history of campaign/mac-02 | reverted there |
| `9c02b5c46b31ad90a7603f862790ff40f62d399c` | refactor(skeleton): simplify RsEventHandler | history of campaign/mac-02 | reverted there |
| `3e1f94c0193b8bb4f8cc681ea67b1085b8cd5a75` | refactor(ClumpModelInfo): simplify CClumpModelInfo::SetClump | history of campaign/mac-02 | reverted there |
| `ad9809125be701856efb58504c5f8d2d4ca1c976` | refactor(AnimBlendAssocGroup): simplify GetModelFromName | history of campaign/mac-02 | reverted there |

## How much of the changes in twelve files the replays execute

At `97679cda`, for the files without mutation results whose steps rest on a replay. Counted are
lines of the original code that were changed or removed inside functions. *All lines run*: every changed line of
the function is executed by some run. A passed replay says nothing about the other lines.

| File | Changed lines run | Changed functions run | With all lines run | New helpers |
|---|---|---|---|---|
| `src/renderer/Shadows.cpp` | 264 of 266 | 8 of 8 | 7 | 17 |
| `src/renderer/Particle.cpp` | 157 of 211 | 3 of 3 | 0 | 20 |
| `src/renderer/WaterLevel.cpp` | 98 of 98 | 2 of 2 | 2 | 6 |
| `src/renderer/Renderer.cpp` | 98 of 106 | 8 of 8 | 4 | 11 |
| `src/renderer/Rubbish.cpp` | 96 of 96 | 3 of 3 | 3 | 10 |
| `src/modelinfo/VehicleModelInfo.cpp` | 58 of 63 | 5 of 5 | 3 | 9 |
| `src/renderer/Weather.cpp` | 80 of 99 | 2 of 2 | 0 | 9 |
| `src/renderer/SpecialFX.cpp` | 71 of 90 | 3 of 3 | 1 | 6 |
| `src/renderer/Clouds.cpp` | 28 of 38 | 2 of 2 | 0 | 4 |
| `src/extras/screendroplets.cpp` | 11 of 15 | 2 of 2 | 1 | 3 |
| `src/renderer/PointLights.cpp` | 9 of 9 | 2 of 2 | 2 | 1 |
| `src/renderer/WaterCannon.cpp` | 3 of 12 | 1 of 1 | 0 | 2 |
| **total** | **973 of 1103 (88%)** | **41 of 41** | **23** | **98** |
