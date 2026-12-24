# Planted faults per file

Written by `tools/refactoring/ready.py` from `function-scores.csv`. Tested: faults on lines that a run
executes. Noticed: the replay differed. The replays here did not compare pictures, so faults that only
change a drawing count as not noticed.

78 files, 12486 faults tested, 7700 noticed (61%), 26 files under 50%.

| File | Tested | Noticed | Share |
| --- | ---: | ---: | ---: |
| src/control/Bridge.cpp | 24 | 0 | 0% |
| src/renderer/SpecialFX.cpp | 19 | 0 | 0% |
| src/rw/VisibilityPlugins.cpp | 50 | 3 | 6% |
| src/renderer/Shadows.cpp | 75 | 6 | 8% |
| src/renderer/Skidmarks.cpp | 131 | 15 | 11% |
| src/extras/custompipes.cpp | 111 | 13 | 11% |
| src/rw/Lights.cpp | 42 | 6 | 14% |
| src/core/Timer.cpp | 16 | 3 | 18% |
| src/objects/CutsceneHead.cpp | 10 | 2 | 20% |
| src/rw/RwHelper.cpp | 33 | 8 | 24% |
| src/renderer/WaterCannon.cpp | 115 | 28 | 24% |
| src/renderer/WaterLevel.cpp | 75 | 21 | 28% |
| src/modelinfo/ModelInfo.cpp | 96 | 27 | 28% |
| src/core/Accident.cpp | 10 | 3 | 30% |
| src/extras/screendroplets.cpp | 150 | 52 | 34% |
| src/renderer/Weather.cpp | 67 | 24 | 35% |
| src/core/Streaming.cpp | 150 | 55 | 36% |
| src/core/References.cpp | 19 | 7 | 36% |
| src/fakerw/fake.cpp | 62 | 23 | 37% |
| src/rw/NodeName.cpp | 5 | 2 | 40% |
| src/modelinfo/SimpleModelInfo.cpp | 31 | 13 | 41% |
| src/modelinfo/ClumpModelInfo.cpp | 18 | 8 | 44% |
| src/vehicles/Floater.cpp | 56 | 25 | 44% |
| src/core/User.cpp | 17 | 8 | 47% |
| src/core/Camera.cpp | 150 | 71 | 47% |
| src/core/Frontend.cpp | 330 | 158 | 47% |
| src/modelinfo/PedModelInfo.cpp | 20 | 10 | 50% |
| src/modelinfo/TimeModelInfo.cpp | 4 | 2 | 50% |
| src/math/Matrix.cpp | 150 | 77 | 51% |
| src/animation/CutsceneMgr.cpp | 77 | 40 | 51% |
| src/core/Zones.cpp | 75 | 39 | 52% |
| src/modelinfo/VehicleModelInfo.cpp | 75 | 39 | 52% |
| src/core/EventList.cpp | 32 | 17 | 53% |
| src/collision/ColTriangle.cpp | 13 | 7 | 53% |
| src/renderer/Renderer.cpp | 37 | 20 | 54% |
| src/peds/PedFight.cpp | 150 | 82 | 54% |
| src/audio/DMAudio.cpp | 30 | 17 | 56% |
| src/control/TrafficLights.cpp | 171 | 97 | 56% |
| src/rw/TxdStore.cpp | 14 | 8 | 57% |
| src/control/GameLogic.cpp | 108 | 62 | 57% |
| src/core/CdStream_win.cpp | 22 | 13 | 59% |
| src/peds/PedIK.cpp | 25 | 15 | 60% |
| src/control/PathFind.cpp | 150 | 91 | 60% |
| src/peds/PlayerPed.cpp | 150 | 92 | 61% |
| src/core/World.cpp | 150 | 93 | 62% |
| src/vehicles/Automobile.cpp | 1398 | 881 | 63% |
| src/peds/PedType.cpp | 128 | 81 | 63% |
| src/peds/PedAI.cpp | 726 | 464 | 63% |
| src/peds/Ped.cpp | 1788 | 1145 | 64% |
| src/animation/RpAnimBlend.cpp | 37 | 24 | 64% |
| src/core/Cam.cpp | 1166 | 766 | 65% |
| src/renderer/Coronas.cpp | 297 | 202 | 68% |
| src/renderer/Particle.cpp | 38 | 26 | 68% |
| src/control/CarCtrl.cpp | 1066 | 734 | 68% |
| src/vehicles/DamageManager.cpp | 49 | 34 | 69% |
| src/entities/Physical.cpp | 150 | 107 | 71% |
| src/skel/skeleton.cpp | 7 | 5 | 71% |
| src/audio/AudioLogic.cpp | 967 | 710 | 73% |
| src/renderer/Timecycle.cpp | 49 | 36 | 73% |
| src/weapons/WeaponInfo.cpp | 34 | 25 | 73% |
| src/animation/AnimManager.cpp | 87 | 64 | 73% |
| src/vehicles/Transmission.cpp | 63 | 47 | 74% |
| src/collision/TempColModels.cpp | 16 | 12 | 75% |
| src/rw/ClumpRead.cpp | 20 | 15 | 75% |
| src/animation/AnimBlendAssociation.cpp | 50 | 38 | 76% |
| src/animation/AnimBlendNode.cpp | 44 | 34 | 77% |
| src/renderer/ParticleMgr.cpp | 16 | 13 | 81% |
| src/vehicles/HandlingMgr.cpp | 48 | 39 | 81% |
| src/renderer/Sprite2d.cpp | 75 | 62 | 82% |
| src/animation/AnimBlendAssocGroup.cpp | 24 | 20 | 83% |
| src/objects/ObjectData.cpp | 25 | 21 | 84% |
| src/renderer/Sprite.cpp | 589 | 497 | 84% |
| src/core/FileMgr.cpp | 14 | 12 | 85% |
| src/renderer/Draw.cpp | 7 | 6 | 85% |
| src/peds/PedChat.cpp | 35 | 31 | 88% |
| src/audio/AudioCollision.cpp | 93 | 83 | 89% |
| src/control/Curves.cpp | 47 | 46 | 97% |
| src/core/SurfaceTable.cpp | 18 | 18 | 100% |
