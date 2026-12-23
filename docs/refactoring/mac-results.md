# Results of the Windows checks of lane mac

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
