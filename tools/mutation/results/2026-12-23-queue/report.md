# Mutation results (Mull profile: cxx_default + cxx_remove_void_call)

| File | Killed | Survived | No coverage | Compile errors | Score | Covered score |
| --- | --- | --- | --- | --- | --- | --- |
| src/animation/AnimBlendAssocGroup.cpp | 20 | 4 | 2 | 0 | 76.9% | 83.3% |
| src/animation/AnimBlendAssociation.cpp | 38 | 12 | 0 | 1 | 76.0% | 76.0% |
| src/animation/AnimBlendNode.cpp | 34 | 10 | 0 | 0 | 77.3% | 77.3% |
| src/animation/AnimManager.cpp | 64 | 23 | 0 | 0 | 73.6% | 73.6% |
| src/animation/CutsceneMgr.cpp | 40 | 37 | 1 | 0 | 51.3% | 51.9% |
| src/animation/RpAnimBlend.cpp | 24 | 13 | 11 | 0 | 50.0% | 64.9% |
| src/audio/AudioCollision.cpp | 83 | 10 | 11 | 0 | 79.8% | 89.2% |
| src/audio/AudioManager.cpp | 248 | 163 | 18 | 1 | 57.8% | 60.3% |
| src/audio/DMAudio.cpp | 17 | 13 | 9 | 0 | 43.6% | 56.7% |
| src/audio/MusicManager.cpp | 64 | 118 | 86 | 0 | 23.9% | 35.2% |
| src/audio/oal/stream.cpp | 56 | 145 | 77 | 0 | 20.1% | 27.9% |
| src/audio/sampman_oal.cpp | 71 | 159 | 97 | 0 | 21.7% | 30.9% |
| src/collision/ColTriangle.cpp | 7 | 6 | 0 | 0 | 53.8% | 53.8% |
| src/collision/Collision.cpp | 437 | 268 | 236 | 0 | 46.4% | 62.0% |
| src/collision/TempColModels.cpp | 12 | 4 | 0 | 0 | 75.0% | 75.0% |
| src/control/Bridge.cpp | 0 | 24 | 21 | 0 | 0.0% | 0.0% |
| src/control/Curves.cpp | 46 | 1 | 0 | 0 | 97.9% | 97.9% |
| src/control/GameLogic.cpp | 62 | 46 | 34 | 0 | 43.7% | 57.4% |
| src/control/PathFind.cpp | 448 | 294 | 325 | 0 | 42.0% | 60.4% |
| src/core/Accident.cpp | 4 | 16 | 20 | 0 | 10.0% | 20.0% |
| src/core/Camera.cpp | 317 | 347 | 375 | 0 | 30.5% | 47.7% |
| src/core/CdStream_win.cpp | 24 | 22 | 0 | 0 | 52.2% | 52.2% |
| src/core/EventList.cpp | 36 | 29 | 5 | 0 | 51.4% | 55.4% |
| src/core/FileLoader.cpp | 209 | 69 | 64 | 2 | 61.1% | 75.2% |
| src/core/FileMgr.cpp | 23 | 6 | 6 | 0 | 65.7% | 79.3% |
| src/core/Game.cpp | 108 | 164 | 124 | 0 | 27.3% | 39.7% |
| src/core/PlayerInfo.cpp | 67 | 47 | 46 | 0 | 41.9% | 58.8% |
| src/core/Radar.cpp | 222 | 144 | 118 | 0 | 45.9% | 60.7% |
| src/core/References.cpp | 7 | 12 | 1 | 0 | 35.0% | 36.8% |
| src/core/Streaming.cpp | 239 | 425 | 297 | 3 | 24.9% | 36.0% |
| src/core/SurfaceTable.cpp | 33 | 2 | 0 | 0 | 94.3% | 94.3% |
| src/core/Timer.cpp | 8 | 23 | 6 | 0 | 21.6% | 25.8% |
| src/core/User.cpp | 8 | 9 | 0 | 0 | 47.1% | 47.1% |
| src/core/Wanted.cpp | 52 | 50 | 13 | 0 | 45.2% | 51.0% |
| src/core/World.cpp | 290 | 222 | 322 | 0 | 34.8% | 56.6% |
| src/core/Zones.cpp | 123 | 114 | 55 | 0 | 42.1% | 51.9% |
| src/entities/Entity.cpp | 56 | 84 | 11 | 0 | 37.1% | 40.0% |
| src/entities/Physical.cpp | 502 | 188 | 57 | 0 | 67.2% | 72.8% |
| src/extras/custompipes.cpp | 13 | 98 | 20 | 0 | 9.9% | 11.7% |
| src/extras/postfx.cpp | 31 | 86 | 30 | 0 | 21.1% | 26.5% |
| src/extras/screendroplets.cpp | 71 | 127 | 16 | 0 | 33.2% | 35.9% |
| src/fakerw/fake.cpp | 43 | 80 | 26 | 0 | 28.9% | 35.0% |
| src/math/Matrix.cpp | 124 | 121 | 31 | 0 | 44.9% | 50.6% |
| src/modelinfo/ClumpModelInfo.cpp | 8 | 10 | 0 | 0 | 44.4% | 44.4% |
| src/modelinfo/ModelInfo.cpp | 27 | 69 | 9 | 0 | 25.7% | 28.1% |
| src/modelinfo/PedModelInfo.cpp | 10 | 10 | 6 | 0 | 38.5% | 50.0% |
| src/modelinfo/SimpleModelInfo.cpp | 13 | 18 | 1 | 0 | 40.6% | 41.9% |
| src/modelinfo/TimeModelInfo.cpp | 2 | 2 | 0 | 0 | 50.0% | 50.0% |
| src/modelinfo/VehicleModelInfo.cpp | 102 | 102 | 8 | 0 | 48.1% | 50.0% |
| src/objects/CutsceneHead.cpp | 2 | 8 | 12 | 0 | 9.1% | 20.0% |
| src/objects/ObjectData.cpp | 21 | 4 | 0 | 0 | 84.0% | 84.0% |
| src/peds/PedChat.cpp | 31 | 4 | 0 | 0 | 88.6% | 88.6% |
| src/peds/PedFight.cpp | 384 | 308 | 219 | 0 | 42.2% | 55.5% |
| src/peds/PedIK.cpp | 70 | 33 | 27 | 0 | 53.8% | 68.0% |
| src/peds/PedType.cpp | 81 | 47 | 8 | 0 | 59.6% | 63.3% |
| src/peds/PlayerPed.cpp | 200 | 128 | 179 | 0 | 39.4% | 61.0% |
| src/renderer/Clouds.cpp | 221 | 18 | 17 | 0 | 86.3% | 92.5% |
| src/renderer/Draw.cpp | 6 | 1 | 0 | 0 | 85.7% | 85.7% |
| src/renderer/Particle.cpp | 195 | 58 | 42 | 0 | 66.1% | 77.1% |
| src/renderer/ParticleMgr.cpp | 13 | 3 | 0 | 1 | 81.2% | 81.2% |
| src/renderer/PointLights.cpp | 77 | 63 | 0 | 0 | 55.0% | 55.0% |
| src/renderer/Renderer.cpp | 169 | 144 | 166 | 0 | 35.3% | 54.0% |
| src/renderer/Rubbish.cpp | 93 | 142 | 0 | 0 | 39.6% | 39.6% |
| src/renderer/Shadows.cpp | 50 | 660 | 20 | 0 | 6.8% | 7.0% |
| src/renderer/Skidmarks.cpp | 15 | 116 | 7 | 0 | 10.9% | 11.5% |
| src/renderer/SpecialFX.cpp | 44 | 355 | 139 | 0 | 8.2% | 11.0% |
| src/renderer/Sprite2d.cpp | 172 | 59 | 3 | 0 | 73.5% | 74.5% |
| src/renderer/Timecycle.cpp | 36 | 13 | 0 | 0 | 73.5% | 73.5% |
| src/renderer/WaterCannon.cpp | 28 | 87 | 17 | 0 | 21.2% | 24.3% |
| src/renderer/WaterLevel.cpp | 190 | 522 | 106 | 0 | 23.2% | 26.7% |
| src/renderer/Weather.cpp | 101 | 158 | 14 | 0 | 37.0% | 39.0% |
| src/rw/ClumpRead.cpp | 22 | 6 | 5 | 0 | 66.7% | 78.6% |
| src/rw/Lights.cpp | 6 | 36 | 26 | 0 | 8.8% | 14.3% |
| src/rw/NodeName.cpp | 2 | 3 | 0 | 0 | 40.0% | 40.0% |
| src/rw/RwHelper.cpp | 8 | 25 | 16 | 0 | 16.3% | 24.2% |
| src/rw/TxdStore.cpp | 8 | 6 | 0 | 0 | 57.1% | 57.1% |
| src/rw/VisibilityPlugins.cpp | 11 | 89 | 59 | 0 | 6.9% | 11.0% |
| src/skel/skeleton.cpp | 5 | 2 | 3 | 0 | 50.0% | 71.4% |
| src/vehicles/Boat.cpp | 132 | 118 | 74 | 0 | 40.7% | 52.8% |
| src/vehicles/DamageManager.cpp | 34 | 15 | 6 | 0 | 61.8% | 69.4% |
| src/vehicles/Floater.cpp | 25 | 31 | 0 | 0 | 44.6% | 44.6% |
| src/vehicles/HandlingMgr.cpp | 39 | 9 | 0 | 1 | 81.2% | 81.2% |
| src/vehicles/Plane.cpp | 175 | 105 | 122 | 0 | 43.5% | 62.5% |
| src/vehicles/Train.cpp | 167 | 126 | 24 | 0 | 52.7% | 57.0% |
| src/vehicles/Transmission.cpp | 47 | 16 | 0 | 0 | 74.6% | 74.6% |
| src/weapons/WeaponInfo.cpp | 25 | 9 | 0 | 0 | 73.5% | 73.5% |
| **all** | 7448 | 7573 | 3906 | 9 | **39.4%** | **49.6%** |

## Functions (covered score; ImageMagick gate: ready >= 90%, careful 75-90%, not ready < 75%)

| File | Function | Killed | Survived | No coverage | Covered score | Verdict |
| --- | --- | --- | --- | --- | --- | --- |
| AnimBlendAssocGroup.cpp | CAnimBlendAssocGroup::CreateAssociations | 10 | 0 | 2 | 100% | ready |
| AnimBlendAssocGroup.cpp | strcmpIgnoringDigits | 5 | 0 | 0 | 100% | ready |
| AnimBlendAssocGroup.cpp | CAnimBlendAssocGroup::GetAnimation | 2 | 1 | 0 | 67% | too few |
| AnimBlendAssocGroup.cpp | GetModelFromName | 2 | 1 | 0 | 67% | too few |
| AnimBlendAssocGroup.cpp | CAnimBlendAssocGroup::CopyAnimation | 1 | 1 | 0 | 50% | too few |
| AnimBlendAssocGroup.cpp | CAnimBlendAssocGroup::~CAnimBlendAssocGroup | 0 | 1 | 0 | 0% | too few |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::Init | 11 | 2 | 0 | 85% | careful |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::UpdateBlend | 7 | 3 | 0 | 70% | not ready |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::SetCurrentTime | 4 | 2 | 0 | 67% | not ready |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::UpdateTime | 5 | 1 | 0 | 83% | careful |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::AllocateAnimBlendNodeArray | 5 | 0 | 0 | 100% | ready |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::CAnimBlendAssociation | 1 | 2 | 0 | 33% | too few |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::SyncAnimation | 3 | 0 | 0 | 100% | too few |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::~CAnimBlendAssociation | 1 | 1 | 0 | 50% | too few |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::Start | 1 | 0 | 0 | 100% | too few |
| AnimBlendAssociation.cpp | CAnimBlendAssociation::FreeAnimBlendNodeArray | 0 | 1 | 0 | 0% | too few |
| AnimBlendNode.cpp | CAnimBlendNode::FindKeyFrame | 9 | 3 | 0 | 75% | careful |
| AnimBlendNode.cpp | CAnimBlendNode::NextKeyFrame | 9 | 2 | 0 | 82% | careful |
| AnimBlendNode.cpp | CAnimBlendNode::Update | 7 | 2 | 0 | 78% | careful |
| AnimBlendNode.cpp | CAnimBlendNode::CalcDeltas | 4 | 1 | 0 | 80% | careful |
| AnimBlendNode.cpp | CAnimBlendNode::GetCurrentTranslation | 3 | 1 | 0 | 75% | too few |
| AnimBlendNode.cpp | CAnimBlendNode::GetEndTranslation | 2 | 1 | 0 | 67% | too few |
| AnimManager.cpp | CAnimManager::LoadAnimFile | 30 | 4 | 0 | 88% | careful |
| AnimManager.cpp | CAnimManager::BlendAnimation | 9 | 4 | 0 | 69% | not ready |
| AnimManager.cpp | CAnimManager::LoadAnimFiles | 9 | 0 | 0 | 100% | ready |
| AnimManager.cpp | CAnimManager::RemoveLastAnimFile | 1 | 4 | 0 | 20% | not ready |
| AnimManager.cpp | CAnimManager::Shutdown | 0 | 5 | 0 | 0% | not ready |
| AnimManager.cpp | CAnimManager::UncompressAnimation | 2 | 3 | 0 | 40% | not ready |
| AnimManager.cpp | CAnimManager::GetAnimation | 2 | 2 | 0 | 50% | too few |
| AnimManager.cpp | CAnimManager::GetAnimationBlock | 3 | 1 | 0 | 75% | too few |
| AnimManager.cpp | CAnimManager::AddAnimation | 4 | 0 | 0 | 100% | too few |
| AnimManager.cpp | CAnimManager::AddAnimationAndSync | 3 | 0 | 0 | 100% | too few |
| AnimManager.cpp | CAnimManager::Initialise | 1 | 0 | 0 | 100% | too few |
| CutsceneMgr.cpp | CCutsceneMgr::LoadCutsceneData | 5 | 12 | 0 | 29% | not ready |
| CutsceneMgr.cpp | CCutsceneMgr::DeleteCutsceneData | 7 | 7 | 1 | 50% | not ready |
| CutsceneMgr.cpp | CCutsceneMgr::SetupCutsceneToStart | 11 | 1 | 0 | 92% | ready |
| CutsceneMgr.cpp | CCutsceneMgr::CreateCutsceneObject | 4 | 7 | 0 | 36% | not ready |
| CutsceneMgr.cpp | CCutsceneMgr::Update | 5 | 2 | 0 | 71% | not ready |
| CutsceneMgr.cpp | CalculateBoundingSphereRadiusCB | 0 | 3 | 0 | 0% | too few |
| CutsceneMgr.cpp | CCutsceneMgr::SetCutsceneAnim | 2 | 1 | 0 | 67% | too few |
| CutsceneMgr.cpp | CCutsceneMgr::FinishCutscene | 1 | 2 | 0 | 33% | too few |
| CutsceneMgr.cpp | CCutsceneMgr::AddCutsceneHead | 3 | 0 | 0 | 100% | too few |
| CutsceneMgr.cpp | CCutsceneMgr::HasCutsceneFinished | 1 | 0 | 0 | 100% | too few |
| CutsceneMgr.cpp | CCutsceneMgr::SetHeadAnim | 0 | 1 | 0 | 0% | too few |
| CutsceneMgr.cpp | FindCutsceneAudioTrackId | 1 | 0 | 0 | 100% | too few |
| CutsceneMgr.cpp | CCutsceneMgr::Initialise | 0 | 1 | 0 | 0% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpUpdateAnimations | 6 | 1 | 1 | 86% | careful |
| RpAnimBlend.cpp | RpAnimBlendClumpInitSkinned | 3 | 4 | 0 | 43% | not ready |
| RpAnimBlend.cpp | RpAnimBlendClumpGetMainAssociation | 0 | 4 | 0 | 0% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpFillFrameArraySkin | 0 | 0 | 3 | 0% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpInitNotSkinned | 3 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpInit | 2 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | RpAnimBlendPluginAttach | 1 | 1 | 0 | 50% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpGetMainPartialAssociation | 0 | 2 | 0 | 0% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpGetMainAssociation_N | 0 | 0 | 2 | 0% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpFillFrameArray | 1 | 0 | 1 | 100% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpFindFrame | 1 | 0 | 1 | 100% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpGetMainPartialAssociation_N | 0 | 0 | 2 | 0% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpRemoveAssociations | 1 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpGetAssociation | 1 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpIsInitialized | 1 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | AnimBlendClumpDestroy | 0 | 1 | 0 | 0% | too few |
| RpAnimBlend.cpp | FrameFindByNameCBskin | 0 | 0 | 1 | 0% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpRemoveAllAssociations | 1 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | FrameForAllChildrenFillFrameArrayCallBack | 1 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | RpAnimBlendClumpSetBlendDeltas | 1 | 0 | 0 | 100% | too few |
| RpAnimBlend.cpp | FrameForAllChildrenCountCallBack | 1 | 0 | 0 | 100% | too few |
| AudioCollision.cpp | cAudioManager::SetLoopingCollisionRequestedSfxFreqAndGetVol | 22 | 2 | 6 | 92% | ready |
| AudioCollision.cpp | cAudioManager::SetUpOneShotCollisionSound | 22 | 1 | 5 | 96% | ready |
| AudioCollision.cpp | cAudioManager::ServiceCollisions | 18 | 1 | 0 | 95% | ready |
| AudioCollision.cpp | cAudioCollisionManager::AddCollisionToRequestedQueue | 9 | 0 | 0 | 100% | ready |
| AudioCollision.cpp | cAudioManager::ReportCollision | 4 | 3 | 0 | 57% | not ready |
| AudioCollision.cpp | cAudioManager::GetCollisionRatio | 4 | 2 | 0 | 67% | not ready |
| AudioCollision.cpp | cAudioManager::SetUpLoopingCollisionSound | 4 | 1 | 0 | 80% | careful |
| AudioManager.cpp | cAudioManager::ProcessActiveQueues | 36 | 45 | 0 | 44% | not ready |
| AudioManager.cpp | cAudioManager::AddReleasingSounds | 45 | 10 | 1 | 82% | careful |
| AudioManager.cpp | cAudioManager::PlayOneShot | 17 | 13 | 0 | 57% | not ready |
| AudioManager.cpp | cAudioManager::ServiceSoundEffects | 20 | 9 | 0 | 69% | not ready |
| AudioManager.cpp | cAudioManager::CreateEntity | 16 | 7 | 0 | 70% | not ready |
| AudioManager.cpp | cAudioManager::AddReflectionsToRequestedQueue | 17 | 4 | 0 | 81% | careful |
| AudioManager.cpp | cAudioManager::AddSampleToRequestedQueue | 12 | 2 | 0 | 86% | careful |
| AudioManager.cpp | cAudioManager::DestroyEntity | 8 | 7 | 0 | 53% | not ready |
| AudioManager.cpp | cAudioManager::UpdateReflections | 14 | 1 | 0 | 93% | ready |
| AudioManager.cpp | cAudioManager::SetCurrent3DProvider | 0 | 11 | 2 | 0% | not ready |
| AudioManager.cpp | cAudioManager::AddDetailsToRequestedOrderList | 11 | 0 | 0 | 100% | ready |
| AudioManager.cpp | cAudioManager::Terminate | 0 | 11 | 0 | 0% | not ready |
| AudioManager.cpp | cAudioManager::ComputeVolume | 9 | 2 | 0 | 82% | careful |
| AudioManager.cpp | cAudioManager::ResetTimers | 0 | 9 | 1 | 0% | not ready |
| AudioManager.cpp | cAudioManager::ComputeDopplerEffectedFrequency | 9 | 1 | 0 | 90% | ready |
| AudioManager.cpp | cAudioManager::ComputeEmittingVolume | 7 | 1 | 0 | 88% | careful |
| AudioManager.cpp | cAudioManager::Initialise | 4 | 2 | 1 | 67% | not ready |
| AudioManager.cpp | cAudioManager::cAudioManager | 0 | 7 | 0 | 0% | not ready |
| AudioManager.cpp | cAudioManager::Service | 4 | 2 | 0 | 67% | not ready |
| AudioManager.cpp | cAudioManager::RandomDisplacement | 6 | 0 | 0 | 100% | ready |
| AudioManager.cpp | cAudioManager::DestroyAllGameCreatedEntities | 0 | 5 | 0 | 0% | not ready |
| AudioManager.cpp | cAudioManager::SetEntityStatus | 2 | 2 | 0 | 50% | too few |
| AudioManager.cpp | cAudioManager::GetEntityPointer | 2 | 2 | 0 | 50% | too few |
| AudioManager.cpp | cAudioManager::GetEntityStatus | 0 | 0 | 4 | 0% | too few |
| AudioManager.cpp | cAudioManager::ComputePan | 0 | 0 | 4 | 0% | too few |
| AudioManager.cpp | cAudioManager::InterrogateAudioEntities | 3 | 1 | 0 | 75% | too few |
| AudioManager.cpp | cAudioManager::AdjustSamplesVolume | 3 | 0 | 0 | 100% | too few |
| AudioManager.cpp | cAudioManager::ClearActiveSamples | 1 | 2 | 0 | 33% | too few |
| AudioManager.cpp | cAudioManager::ClearRequestedQueue | 1 | 2 | 0 | 33% | too few |
| AudioManager.cpp | cAudioManager::ReacquireDigitalHandle | 0 | 0 | 1 | 0% | too few |
| AudioManager.cpp | cAudioManager::SetSpeakerConfig | 0 | 1 | 0 | 0% | too few |
| AudioManager.cpp | cAudioManager::SetMonoMode | 0 | 0 | 1 | 0% | too few |
| AudioManager.cpp | cAudioManager::FL | 0 | 0 | 1 | 0% | too few |
| AudioManager.cpp | cAudioManager::~cAudioManager | 0 | 0 | 1 | 0% | too few |
| AudioManager.cpp | cAudioManager::SetMusicFadeVol | 0 | 1 | 0 | 0% | too few |
| AudioManager.cpp | cAudioManager::SetEffectsMasterVolume | 0 | 1 | 0 | 0% | too few |
| AudioManager.cpp | cAudioManager::SetEffectsFadeVol | 0 | 1 | 0 | 0% | too few |
| AudioManager.cpp | cAudioManager::SetMusicMasterVolume | 0 | 1 | 0 | 0% | too few |
| AudioManager.cpp | cAudioManager::ReleaseDigitalHandle | 0 | 0 | 1 | 0% | too few |
| AudioManager.cpp | cAudioManager::GenerateIntegerRandomNumberTable | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::CreateOneShotScriptObject | 2 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::PlayLoadedMissionAudio | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::SetEntityStatus | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::ReportCollision | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::DestroyAllGameCreatedEntities | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::SetRadioInCar | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::SetDynamicAcousticModelingStatus | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::PlayFrontEndTrack | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::PlaySuspectLastSeen | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::StopFrontEndTrack | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::ReportCrime | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::DestroyLoopingScriptObject | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::ResetTimers | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::PreloadCutSceneMusic | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::SetRadioChannel | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::Terminate | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::StopCutSceneMusic | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::SetMissionAudioLocation | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::Initialise | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::ClearMissionAudio | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::SetEffectsFadeVol | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::SetEffectsMasterVolume | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::PlayPreloadedCutSceneMusic | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::PlayFrontEndSound | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::ChangeMusicMode | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::ResetPoliceRadio | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::PreloadMissionAudio | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::DestroyEntity | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::CreateLoopingScriptObject | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::SetSpeakerConfig | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::Service | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::PlayOneShot | 1 | 0 | 0 | 100% | too few |
| DMAudio.cpp | cDMAudio::SetMusicFadeVol | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::SetMusicMasterVolume | 0 | 1 | 0 | 0% | too few |
| DMAudio.cpp | cDMAudio::SetMonoMode | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::ReleaseDigitalHandle | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::ReacquireDigitalHandle | 0 | 0 | 1 | 0% | too few |
| DMAudio.cpp | cDMAudio::PlayRadioAnnouncement | 0 | 0 | 1 | 0% | too few |
| MusicManager.cpp | cMusicManager::ServiceGameMode | 18 | 15 | 29 | 55% | not ready |
| MusicManager.cpp | cMusicManager::DisplayRadioStationName | 20 | 8 | 14 | 71% | not ready |
| MusicManager.cpp | cMusicManager::Initialise | 3 | 23 | 0 | 12% | not ready |
| MusicManager.cpp | cMusicManager::GetNextCarTuning | 9 | 1 | 13 | 90% | ready |
| MusicManager.cpp | cMusicManager::ServiceAmbience | 1 | 15 | 0 | 6% | not ready |
| MusicManager.cpp | cMusicManager::ComputeAmbienceVol | 0 | 14 | 0 | 0% | not ready |
| MusicManager.cpp | cMusicManager::ServiceFrontEndMode | 0 | 5 | 7 | 0% | not ready |
| MusicManager.cpp | cMusicManager::PlayFrontEndTrack | 0 | 0 | 10 | 0% | too few |
| MusicManager.cpp | cMusicManager::ChangeMusicMode | 1 | 8 | 0 | 11% | not ready |
| MusicManager.cpp | cMusicManager::Service | 3 | 5 | 1 | 38% | not ready |
| MusicManager.cpp | cMusicManager::ServiceAnnouncement | 0 | 0 | 8 | 0% | too few |
| MusicManager.cpp | cMusicManager::PreloadCutSceneMusic | 0 | 6 | 1 | 0% | not ready |
| MusicManager.cpp | cMusicManager::ChangeRadioChannel | 2 | 4 | 0 | 33% | not ready |
| MusicManager.cpp | cMusicManager::PlayerInCar | 4 | 0 | 0 | 100% | too few |
| MusicManager.cpp | cMusicManager::GetTrackStartPos | 0 | 4 | 0 | 0% | too few |
| MusicManager.cpp | cMusicManager::SetRadioChannelByScript | 1 | 3 | 0 | 25% | too few |
| MusicManager.cpp | cMusicManager::StopFrontEndTrack | 0 | 2 | 1 | 0% | too few |
| MusicManager.cpp | cMusicManager::PlayPreloadedCutSceneMusic | 0 | 2 | 0 | 0% | too few |
| MusicManager.cpp | cMusicManager::GetCarTuning | 1 | 0 | 1 | 100% | too few |
| MusicManager.cpp | cMusicManager::StopCutSceneMusic | 0 | 2 | 0 | 0% | too few |
| MusicManager.cpp | cMusicManager::GetRadioInCar | 1 | 0 | 1 | 100% | too few |
| MusicManager.cpp | cMusicManager::Terminate | 0 | 1 | 0 | 0% | too few |
| stream.cpp | Decode | 12 | 25 | 38 | 32% | not ready |
| stream.cpp | CStream::Update | 8 | 9 | 2 | 47% | not ready |
| stream.cpp | Seek | 1 | 2 | 9 | 33% | too few |
| stream.cpp | audioFileOpsThread | 5 | 6 | 0 | 45% | not ready |
| stream.cpp | CWavFile | 1 | 6 | 3 | 14% | not ready |
| stream.cpp | SortStereo | 3 | 6 | 0 | 33% | not ready |
| stream.cpp | CStream::BuffersShouldBeFilled | 1 | 8 | 0 | 11% | not ready |
| stream.cpp | CStream::SetPlay | 8 | 0 | 0 | 100% | ready |
| stream.cpp | CStream::GetPosMS | 0 | 8 | 0 | 0% | not ready |
| stream.cpp | CStream::FillBuffer | 2 | 5 | 0 | 29% | not ready |
| stream.cpp | CStream::Setup | 2 | 5 | 0 | 29% | not ready |
| stream.cpp | CStream::FillBuffers | 2 | 5 | 0 | 29% | not ready |
| stream.cpp | CStream::SetPan | 0 | 6 | 0 | 0% | not ready |
| stream.cpp | CStream::ProviderInit | 0 | 0 | 6 | 0% | too few |
| stream.cpp | CStream::Terminate | 2 | 3 | 0 | 40% | not ready |
| stream.cpp | GetCurrentSample | 0 | 5 | 0 | 0% | not ready |
| stream.cpp | ReadBlock | 0 | 0 | 5 | 0% | too few |
| stream.cpp | operator() | 0 | 4 | 0 | 0% | too few |
| stream.cpp | DecodeSample | 0 | 4 | 0 | 0% | too few |
| stream.cpp | CStream::Pause | 0 | 4 | 0 | 0% | too few |
| stream.cpp | CStream::ClearBuffers | 3 | 1 | 0 | 75% | too few |
| stream.cpp | CStream::Open | 2 | 2 | 0 | 50% | too few |
| stream.cpp | CVbFile | 0 | 0 | 4 | 0% | too few |
| stream.cpp | CStream::BufferShouldBeFilledAndQueued | 0 | 4 | 0 | 0% | too few |
| stream.cpp | CStream::FlagAsToBeProcessed | 2 | 2 | 0 | 50% | too few |
| stream.cpp | CStream::Close | 0 | 3 | 0 | 0% | too few |
| stream.cpp | ~CVbFile | 0 | 0 | 3 | 0% | too few |
| stream.cpp | GetBuffer | 0 | 3 | 0 | 0% | too few |
| stream.cpp | CStream::SetPosMS | 0 | 2 | 1 | 0% | too few |
| stream.cpp | CStream::SetGain | 0 | 2 | 0 | 0% | too few |
| stream.cpp | FileOpen | 0 | 2 | 0 | 0% | too few |
| stream.cpp | CStream::ProviderTerm | 0 | 0 | 2 | 0% | too few |
| stream.cpp | CStream::SetPitch | 0 | 2 | 0 | 0% | too few |
| stream.cpp | CStream::QueueBuffers | 2 | 0 | 0 | 100% | too few |
| stream.cpp | CStream::SetPause | 0 | 2 | 0 | 0% | too few |
| stream.cpp | CStream::IsPlaying | 0 | 0 | 2 | 0% | too few |
| stream.cpp | CImaADPCMDecoder | 0 | 1 | 0 | 0% | too few |
| stream.cpp | CStream::SetVolume | 0 | 1 | 0 | 0% | too few |
| stream.cpp | CStream::SetPosition | 0 | 1 | 0 | 0% | too few |
| stream.cpp | CStream::Stop | 0 | 1 | 0 | 0% | too few |
| stream.cpp | ~CSortStereoBuffer | 0 | 1 | 0 | 0% | too few |
| stream.cpp | ~CWavFile | 0 | 1 | 0 | 0% | too few |
| stream.cpp | CMP3File | 0 | 1 | 0 | 0% | too few |
| stream.cpp | ~CMP3File | 0 | 1 | 0 | 0% | too few |
| stream.cpp | CStream::Start | 0 | 1 | 0 | 0% | too few |
| stream.cpp | quantize | 0 | 0 | 1 | 0% | too few |
| stream.cpp | CVagDecoder | 0 | 0 | 1 | 0% | too few |
| sampman_oal.cpp | cSampleManager::Initialise | 21 | 29 | 26 | 42% | not ready |
| sampman_oal.cpp | cSampleManager::StartStreamedFile | 1 | 7 | 24 | 12% | not ready |
| sampman_oal.cpp | cSampleManager::Terminate | 0 | 23 | 0 | 0% | not ready |
| sampman_oal.cpp | cSampleManager::InitialiseChannel | 7 | 7 | 1 | 50% | not ready |
| sampman_oal.cpp | add_providers | 1 | 11 | 0 | 8% | not ready |
| sampman_oal.cpp | set_new_provider | 1 | 8 | 2 | 11% | not ready |
| sampman_oal.cpp | cSampleManager::InitialiseSampleBanks | 5 | 6 | 0 | 45% | not ready |
| sampman_oal.cpp | cSampleManager::UpdateReverb | 0 | 5 | 5 | 0% | not ready |
| sampman_oal.cpp | _FindMP3s | 0 | 3 | 6 | 0% | too few |
| sampman_oal.cpp | cSampleManager::SetChannelVolume | 1 | 4 | 3 | 20% | not ready |
| sampman_oal.cpp | cSampleManager::StartChannel | 4 | 3 | 0 | 57% | not ready |
| sampman_oal.cpp | cSampleManager::SetStreamedVolumeAndPan | 4 | 3 | 0 | 57% | not ready |
| sampman_oal.cpp | cSampleManager::SetChannelEmittingVolume | 2 | 5 | 0 | 29% | not ready |
| sampman_oal.cpp | cSampleManager::UpdateEffectsVolume | 3 | 4 | 0 | 43% | not ready |
| sampman_oal.cpp | cSampleManager::IsPedCommentLoaded | 4 | 2 | 0 | 67% | not ready |
| sampman_oal.cpp | cSampleManager::_GetPedCommentSlot | 0 | 0 | 6 | 0% | too few |
| sampman_oal.cpp | _GetMP3PosFromStreamPos | 0 | 0 | 6 | 0% | too few |
| sampman_oal.cpp | HarnessStartStream | 3 | 3 | 0 | 50% | not ready |
| sampman_oal.cpp | cSampleManager::Service | 1 | 4 | 0 | 20% | not ready |
| sampman_oal.cpp | _GetMP3EntryByIndex | 0 | 0 | 5 | 0% | too few |
| sampman_oal.cpp | _ResolveLink | 0 | 4 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::LoadPedComment | 3 | 0 | 1 | 100% | too few |
| sampman_oal.cpp | cSampleManager::PreloadStreamedFile | 0 | 3 | 1 | 0% | too few |
| sampman_oal.cpp | cSampleManager::GetBankContainingSound | 0 | 0 | 4 | 0% | too few |
| sampman_oal.cpp | cSampleManager::LoadSampleBank | 2 | 0 | 2 | 100% | too few |
| sampman_oal.cpp | cSampleManager::SetCurrent3DProvider | 0 | 0 | 3 | 0% | too few |
| sampman_oal.cpp | HarnessStillPlaying | 3 | 0 | 0 | 100% | too few |
| sampman_oal.cpp | cSampleManager::SetChannelLoopPoints | 0 | 3 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::SetChannelReverbFlag | 0 | 3 | 0 | 0% | too few |
| sampman_oal.cpp | EAX_SetAll | 0 | 1 | 1 | 0% | too few |
| sampman_oal.cpp | release_existing | 0 | 2 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::SetChannelPan | 0 | 2 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::StopStreamedFile | 0 | 2 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::StartPreloadedStreamedFile | 1 | 1 | 0 | 50% | too few |
| sampman_oal.cpp | cSampleManager::SetChannelFrequency | 1 | 1 | 0 | 50% | too few |
| sampman_oal.cpp | cSampleManager::SetChannel3DPosition | 0 | 2 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::SetEffectsMasterVolume | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::SetChannel3DDistances | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::SetEffectsFadeVolume | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | IsThisTrackAt16KHz | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | _DeleteMP3Entries | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::GetStreamedFilePosition | 0 | 0 | 1 | 0% | too few |
| sampman_oal.cpp | cSampleManager::PauseStream | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::StopChannel | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::SetChannelLoopCount | 0 | 1 | 0 | 0% | too few |
| sampman_oal.cpp | cSampleManager::GetSampleLength | 1 | 0 | 0 | 100% | too few |
| sampman_oal.cpp | cSampleManager::IsMP3RadioChannelAvailable | 1 | 0 | 0 | 100% | too few |
| sampman_oal.cpp | cSampleManager::GetChannelUsedFlag | 1 | 0 | 0 | 100% | too few |
| ColTriangle.cpp | CColTrianglePlane::Set | 7 | 6 | 0 | 54% | not ready |
| Collision.cpp | CCollision::TestLineBox | 77 | 79 | 0 | 49% | not ready |
| Collision.cpp | CCollision::ProcessLineBox | 76 | 70 | 0 | 52% | not ready |
| Collision.cpp | CCollision::DrawColModel_Coloured | 0 | 0 | 91 | 0% | too few |
| Collision.cpp | CCollision::DrawColModel | 0 | 0 | 75 | 0% | too few |
| Collision.cpp | CCollision::ProcessSphereBox | 30 | 34 | 0 | 47% | not ready |
| Collision.cpp | CCollision::ProcessColModels | 62 | 1 | 0 | 98% | ready |
| Collision.cpp | CCollision::ProcessVerticalLineTriangle | 25 | 18 | 0 | 58% | not ready |
| Collision.cpp | CCollision::LoadCollisionWhenINeedIt | 0 | 0 | 42 | 0% | too few |
| Collision.cpp | CCollision::ProcessSphereTriangle | 18 | 5 | 0 | 78% | careful |
| Collision.cpp | CCollision::TestLineSphere | 17 | 3 | 0 | 85% | careful |
| Collision.cpp | CCollision::Update | 1 | 6 | 13 | 14% | not ready |
| Collision.cpp | CCollision::TestVerticalLineBox | 9 | 9 | 0 | 50% | not ready |
| Collision.cpp | CCollision::TestSphereBox | 12 | 6 | 0 | 67% | not ready |
| Collision.cpp | CCollision::ProcessLineTriangle | 10 | 7 | 0 | 59% | not ready |
| Collision.cpp | CCollision::ProcessLineSphere | 12 | 4 | 0 | 75% | careful |
| Collision.cpp | CCollision::TestSphereTriangle | 9 | 5 | 0 | 64% | not ready |
| Collision.cpp | CCollision::DistToLine | 9 | 5 | 0 | 64% | not ready |
| Collision.cpp | CCollision::TestLineTriangle | 8 | 5 | 0 | 62% | not ready |
| Collision.cpp | CCollision::IsStoredPolyStillValidVerticalLine | 8 | 5 | 0 | 62% | not ready |
| Collision.cpp | CCollision::ProcessLineOfSight | 12 | 0 | 0 | 100% | ready |
| Collision.cpp | CCollision::ProcessVerticalLine | 12 | 0 | 0 | 100% | ready |
| Collision.cpp | CCollision::ProcessSphereSphere | 9 | 2 | 0 | 82% | careful |
| Collision.cpp | CCollision::TestLineOfSight | 10 | 0 | 0 | 100% | ready |
| Collision.cpp | CCollision::SortOutCollisionAfterLoad | 5 | 1 | 3 | 83% | careful |
| Collision.cpp | CCollision::CalculateTrianglePlanes | 5 | 2 | 0 | 71% | not ready |
| Collision.cpp | GetCollisionInSector | 0 | 0 | 5 | 0% | too few |
| Collision.cpp | CCollision::TestSphereSphere | 0 | 0 | 4 | 0% | too few |
| Collision.cpp | CCollision::LoadCollisionScreen | 0 | 0 | 2 | 0% | too few |
| Collision.cpp | CCollision::Init | 1 | 0 | 0 | 100% | too few |
| Collision.cpp | CCollision::Shutdown | 0 | 1 | 0 | 0% | too few |
| Collision.cpp | GetCollisionInSectorList | 0 | 0 | 1 | 0% | too few |
| TempColModels.cpp | CTempColModels::Initialise | 12 | 4 | 0 | 75% | careful |
| Bridge.cpp | CBridge::Update | 0 | 14 | 18 | 0% | not ready |
| Bridge.cpp | CBridge::FindBridgeEntities | 0 | 6 | 0 | 0% | not ready |
| Bridge.cpp | CBridge::ThisIsABridgeObjectMovingUp | 0 | 2 | 2 | 0% | too few |
| Bridge.cpp | CBridge::Init | 0 | 2 | 0 | 0% | too few |
| Bridge.cpp | CBridge::ShouldLightsBeFlashing | 0 | 0 | 1 | 0% | too few |
| Curves.cpp | CCurves::CalcCurvePoint | 33 | 0 | 0 | 100% | ready |
| Curves.cpp | CCurves::CalcSpeedScaleFactor | 13 | 1 | 0 | 93% | ready |
| GameLogic.cpp | CGameLogic::Update | 45 | 26 | 33 | 63% | not ready |
| GameLogic.cpp | CGameLogic::RestorePlayerStuffDuringResurrection | 7 | 11 | 1 | 39% | not ready |
| GameLogic.cpp | CGameLogic::PassTime | 8 | 4 | 0 | 67% | not ready |
| GameLogic.cpp | CGameLogic::SortOutStreamingAndMemory | 2 | 5 | 0 | 29% | not ready |
| PathFind.cpp | CPathFind::PreparePathDataForType | 181 | 46 | 6 | 80% | careful |
| PathFind.cpp | CPedPath::CalcPedRoute | 0 | 0 | 155 | 0% | too few |
| PathFind.cpp | CPathFind::DoPathSearch | 57 | 15 | 0 | 79% | careful |
| PathFind.cpp | CPathFind::PreparePathData | 13 | 57 | 0 | 19% | not ready |
| PathFind.cpp | CPathFind::DisplayPathData | 0 | 0 | 46 | 0% | too few |
| PathFind.cpp | CPathFind::FindNextNodeWandering | 26 | 15 | 0 | 63% | not ready |
| PathFind.cpp | CPedPath::AddBlockade | 0 | 0 | 35 | 0% | too few |
| PathFind.cpp | CPathFind::SwitchRoadsInAngledArea | 2 | 28 | 0 | 7% | not ready |
| PathFind.cpp | CPathFind::GeneratePedCreationCoors | 24 | 5 | 0 | 83% | careful |
| PathFind.cpp | CPathFind::NewGenerateCarCreationCoors | 22 | 5 | 0 | 81% | careful |
| PathFind.cpp | CPathFind::CountFloodFillGroups | 8 | 14 | 5 | 36% | not ready |
| PathFind.cpp | CPathFind::CalcRoadDensity | 14 | 9 | 2 | 61% | not ready |
| PathFind.cpp | CPathFind::FindRoadObjectClosestToCoors | 15 | 9 | 0 | 62% | not ready |
| PathFind.cpp | CPathFind::FindNodeClosestToCoorsFavourDirection | 16 | 4 | 0 | 80% | careful |
| PathFind.cpp | CPathFind::Save | 0 | 0 | 19 | 0% | too few |
| PathFind.cpp | CPathFind::SwitchPedRoadsOffInArea | 1 | 16 | 0 | 6% | not ready |
| PathFind.cpp | CPathFind::SwitchRoadsOffInArea | 10 | 7 | 0 | 59% | not ready |
| PathFind.cpp | CPathFind::MarkRoadsBetweenLevelsInArea | 1 | 15 | 0 | 6% | not ready |
| PathFind.cpp | CPathFind::PedMarkRoadsBetweenLevelsInArea | 0 | 0 | 16 | 0% | too few |
| PathFind.cpp | CPathFind::FindNodeOrientationForCarPlacementFacingDestination | 0 | 0 | 16 | 0% | too few |
| PathFind.cpp | CPathFind::FindNodeClosestToCoors | 10 | 3 | 0 | 77% | careful |
| PathFind.cpp | CPathFind::Load | 0 | 0 | 13 | 0% | too few |
| PathFind.cpp | CPathFind::SetLinksBridgeLights | 2 | 9 | 0 | 18% | not ready |
| PathFind.cpp | CPathFind::SwitchOffNodeAndNeighbours | 7 | 3 | 0 | 70% | not ready |
| PathFind.cpp | CPathFind::TestCoorsCloseness | 4 | 2 | 4 | 67% | not ready |
| PathFind.cpp | CPathFind::StoreNodeInfoPed | 4 | 5 | 0 | 44% | not ready |
| PathFind.cpp | CPathFind::StoreNodeInfoCar | 4 | 5 | 0 | 44% | not ready |
| PathFind.cpp | CPathFind::MarkRoadsBetweenLevelsNodeAndNeighbours | 1 | 8 | 0 | 11% | not ready |
| PathFind.cpp | CPathFind::RemoveBadStartNode | 5 | 3 | 0 | 62% | not ready |
| PathFind.cpp | CPathFind::AllocatePathFindInfoMem | 2 | 4 | 0 | 33% | not ready |
| PathFind.cpp | CPathFind::TestForPedTrafficLight | 5 | 1 | 0 | 83% | careful |
| PathFind.cpp | CPathFind::TestCrossesRoad | 5 | 1 | 0 | 83% | careful |
| PathFind.cpp | CPathFind::AddNodeToList | 3 | 1 | 0 | 75% | too few |
| PathFind.cpp | CPedPath::AddNodeToPathList | 0 | 0 | 4 | 0% | too few |
| PathFind.cpp | CPathFind::CalcNodeCoors | 3 | 0 | 0 | 100% | too few |
| PathFind.cpp | CPathFind::Init | 2 | 1 | 0 | 67% | too few |
| PathFind.cpp | CPedPath::AddBlockadeSectorList | 0 | 0 | 2 | 0% | too few |
| PathFind.cpp | CPathFind::RemoveNodeFromList | 0 | 2 | 0 | 0% | too few |
| PathFind.cpp | CPathFind::FindNodeOrientationForCarPlacement | 0 | 0 | 2 | 0% | too few |
| PathFind.cpp | CPathFind::LoadPathFindData | 0 | 1 | 0 | 0% | too few |
| PathFind.cpp | CPathFind::RegisterMapObject | 1 | 0 | 0 | 100% | too few |
| Accident.cpp | CAccidentManager::FindNearestAccident | 0 | 0 | 16 | 0% | too few |
| Accident.cpp | CAccidentManager::ReportAccident | 2 | 4 | 0 | 33% | not ready |
| Accident.cpp | CAccidentManager::WorkToDoForMedics | 0 | 5 | 0 | 0% | not ready |
| Accident.cpp | CAccidentManager::CountActiveAccidents | 2 | 2 | 0 | 50% | too few |
| Accident.cpp | CAccidentManager::UnattendedAccidents | 0 | 0 | 4 | 0% | too few |
| Accident.cpp | CAccidentManager::GetNextFreeAccident | 0 | 3 | 0 | 0% | too few |
| Accident.cpp | CAccidentManager::Update | 0 | 2 | 0 | 0% | too few |
| Camera.cpp | CCamera::CamControl | 96 | 103 | 125 | 48% | not ready |
| Camera.cpp | CCamera::Process | 71 | 43 | 38 | 62% | not ready |
| Camera.cpp | CCamera::TryToStartNewCamMode | 5 | 3 | 87 | 62% | not ready |
| Camera.cpp | CCamera::StartTransition | 52 | 12 | 7 | 81% | careful |
| Camera.cpp | CCamera::IsItTimeForNewcam | 2 | 4 | 56 | 33% | not ready |
| Camera.cpp | CCamera::UpdateSoundDistances | 0 | 38 | 0 | 0% | not ready |
| Camera.cpp | CCamera::ProcessMusicFade | 0 | 32 | 0 | 0% | not ready |
| Camera.cpp | CCamera::IsBoxVisible | 3 | 25 | 0 | 11% | not ready |
| Camera.cpp | CCamera::IsSphereVisible | 19 | 7 | 0 | 73% | not ready |
| Camera.cpp | CCamera::Process_Train_Camera_Control | 0 | 0 | 25 | 0% | too few |
| Camera.cpp | CCamera::IsPointVisible | 0 | 24 | 0 | 0% | not ready |
| Camera.cpp | CCamera::LoadTrainCamNodes | 0 | 0 | 18 | 0% | too few |
| Camera.cpp | CCamera::LoadPathSplines | 7 | 10 | 0 | 41% | not ready |
| Camera.cpp | CCamera::ProcessFade | 14 | 1 | 0 | 93% | ready |
| Camera.cpp | CCamera::SetPercentAlongCutScene | 1 | 2 | 9 | 33% | too few |
| Camera.cpp | CCamera::CamShake | 9 | 2 | 0 | 82% | careful |
| Camera.cpp | CCamera::ProcessObbeCinemaCameraCar | 5 | 5 | 0 | 50% | not ready |
| Camera.cpp | CCamera::CalculateDerivedValues | 9 | 0 | 0 | 100% | ready |
| Camera.cpp | CCamera::UpdateTargetEntity | 3 | 5 | 1 | 38% | not ready |
| Camera.cpp | CCamera::DrawBordersForWideScreen | 4 | 3 | 0 | 57% | not ready |
| Camera.cpp | CCamera::Init | 0 | 6 | 0 | 0% | not ready |
| Camera.cpp | CCamera::Fade | 0 | 4 | 0 | 0% | too few |
| Camera.cpp | CCamera::GetCutSceneFinishTime | 0 | 1 | 3 | 0% | too few |
| Camera.cpp | CCamera::ProcessObbeCinemaCameraPed | 0 | 0 | 4 | 0% | too few |
| Camera.cpp | CCamera::GetLookDirection | 0 | 4 | 0 | 0% | too few |
| Camera.cpp | CCamera::SetFadeColour | 3 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::TakeControl | 1 | 2 | 0 | 33% | too few |
| Camera.cpp | CamShakeNoPos | 1 | 2 | 0 | 33% | too few |
| Camera.cpp | CCamPathSplines::CCamPathSplines | 1 | 2 | 0 | 33% | too few |
| Camera.cpp | CCamera::TakeControlNoEntity | 1 | 1 | 0 | 50% | too few |
| Camera.cpp | CCamera::RenderMotionBlur | 2 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::GetLookingLRBFirstPerson | 0 | 2 | 0 | 0% | too few |
| Camera.cpp | CCamera::GetLookingForwardFirstPerson | 2 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::GetScreenFadeStatus | 2 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::SetParametersForScriptInterpolation | 0 | 0 | 2 | 0% | too few |
| Camera.cpp | CCamera::ProcessWideScreenOn | 0 | 1 | 0 | 0% | too few |
| Camera.cpp | CCamera::Find3rdPersonCamTargetVector | 0 | 1 | 0 | 0% | too few |
| Camera.cpp | CCamera::SetRwCamera | 1 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::Find3rdPersonQuickAimPitch | 1 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::GetFadingDirection | 1 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::StartTransitionWhenNotFinishedInter | 1 | 0 | 0 | 100% | too few |
| Camera.cpp | CCamera::CCamera | 0 | 1 | 0 | 0% | too few |
| Camera.cpp | CCamera::FinishCutscene | 0 | 1 | 0 | 0% | too few |
| CdStream_win.cpp | CdStreamInitThread | 4 | 7 | 0 | 36% | not ready |
| CdStream_win.cpp | CdStreamRemoveImages | 3 | 4 | 0 | 43% | not ready |
| CdStream_win.cpp | CdStreamInit | 2 | 4 | 0 | 33% | not ready |
| CdStream_win.cpp | CdStreamRead | 3 | 1 | 0 | 75% | too few |
| CdStream_win.cpp | AddToQueue | 2 | 1 | 0 | 67% | too few |
| CdStream_win.cpp | CdStreamShutdown | 0 | 3 | 0 | 0% | too few |
| CdStream_win.cpp | RemoveFirstInQueue | 3 | 0 | 0 | 100% | too few |
| CdStream_win.cpp | CdStreamSync | 2 | 0 | 0 | 100% | too few |
| CdStream_win.cpp | CdStreamGetStatus | 1 | 1 | 0 | 50% | too few |
| CdStream_win.cpp | CdStreamThread | 2 | 0 | 0 | 100% | too few |
| CdStream_win.cpp | CdStreamAddImage | 1 | 1 | 0 | 50% | too few |
| CdStream_win.cpp | GetFirstInQueue | 1 | 0 | 0 | 100% | too few |
| EventList.cpp | CEventList::RegisterEvent | 16 | 19 | 4 | 46% | not ready |
| EventList.cpp | CEventList::ReportCrimeForEvent | 8 | 0 | 1 | 100% | ready |
| EventList.cpp | CEventList::Update | 5 | 3 | 0 | 62% | not ready |
| EventList.cpp | CEventList::FindClosestEvent | 4 | 2 | 0 | 67% | not ready |
| EventList.cpp | CEventList::GetEvent | 1 | 3 | 0 | 25% | too few |
| EventList.cpp | CEventList::Initialise | 1 | 2 | 0 | 33% | too few |
| EventList.cpp | CEventList::ClearEvent | 1 | 0 | 0 | 100% | too few |
| FileLoader.cpp | CFileLoader::LoadCollisionModel | 41 | 13 | 6 | 76% | careful |
| FileLoader.cpp | CFileLoader::LoadLevel | 23 | 15 | 6 | 61% | not ready |
| FileLoader.cpp | CFileLoader::LoadVehicleObject | 34 | 4 | 0 | 89% | careful |
| FileLoader.cpp | CFileLoader::LoadObjectTypes | 23 | 0 | 1 | 100% | ready |
| FileLoader.cpp | CFileLoader::Load2dEffect | 14 | 2 | 0 | 88% | careful |
| FileLoader.cpp | CFileLoader::LoadTimeObject | 3 | 6 | 6 | 33% | not ready |
| FileLoader.cpp | CFileLoader::ReloadPaths | 0 | 0 | 13 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadObject | 7 | 6 | 0 | 54% | not ready |
| FileLoader.cpp | CFileLoader::LoadObjectInstance | 9 | 1 | 0 | 90% | ready |
| FileLoader.cpp | CFileLoader::LoadScene | 5 | 1 | 4 | 83% | careful |
| FileLoader.cpp | CFileLoader::LoadLine | 7 | 3 | 0 | 70% | not ready |
| FileLoader.cpp | CFileLoader::LoadPedObject | 7 | 2 | 0 | 78% | careful |
| FileLoader.cpp | CFileLoader::LoadClumpFile | 1 | 5 | 3 | 17% | not ready |
| FileLoader.cpp | GetNameAndLOD | 6 | 0 | 0 | 100% | ready |
| FileLoader.cpp | CFileLoader::ReloadObjectTypes | 0 | 0 | 8 | 0% | too few |
| FileLoader.cpp | CFileLoader::ReLoadScene | 0 | 0 | 7 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadCollisionFromDatFile | 6 | 0 | 0 | 100% | ready |
| FileLoader.cpp | CFileLoader::LoadCollisionFile | 5 | 0 | 0 | 100% | ready |
| FileLoader.cpp | CFileLoader::LoadMapZones | 5 | 0 | 0 | 100% | ready |
| FileLoader.cpp | CFileLoader::ReloadObject | 0 | 0 | 5 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadClumpObject | 2 | 2 | 0 | 50% | too few |
| FileLoader.cpp | CFileLoader::FindRelatedModelInfoCB | 3 | 1 | 0 | 75% | too few |
| FileLoader.cpp | CFileLoader::SetRelatedModelInfoCB | 3 | 1 | 0 | 75% | too few |
| FileLoader.cpp | CFileLoader::LoadMLOInstance | 0 | 0 | 3 | 0% | too few |
| FileLoader.cpp | CFileLoader::FinishLoadClumpFile | 1 | 1 | 0 | 50% | too few |
| FileLoader.cpp | CFileLoader::LoadZone | 2 | 0 | 0 | 100% | too few |
| FileLoader.cpp | CFileLoader::LoadMLO | 0 | 0 | 2 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadAtomicFile | 0 | 1 | 0 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadPedPathNode | 1 | 0 | 0 | 100% | too few |
| FileLoader.cpp | GetFilename | 0 | 1 | 0 | 0% | too few |
| FileLoader.cpp | LoadingScreenLoadingFile | 0 | 1 | 0 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadCullZone | 0 | 1 | 0 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadCarPathNode | 1 | 0 | 0 | 100% | too few |
| FileLoader.cpp | CFileLoader::LoadModelFile | 0 | 1 | 0 | 0% | too few |
| FileLoader.cpp | CFileLoader::LoadAtomicFile2Return | 0 | 1 | 0 | 0% | too few |
| FileMgr.cpp | myfopen | 7 | 0 | 0 | 100% | ready |
| FileMgr.cpp | myfread | 4 | 1 | 0 | 80% | careful |
| FileMgr.cpp | myfwrite | 0 | 0 | 5 | 0% | too few |
| FileMgr.cpp | CFileMgr::ChangeDir | 3 | 2 | 0 | 60% | not ready |
| FileMgr.cpp | CFileMgr::LoadFile | 3 | 0 | 0 | 100% | too few |
| FileMgr.cpp | CFileMgr::SetDir | 1 | 2 | 0 | 33% | too few |
| FileMgr.cpp | myfgets | 3 | 0 | 0 | 100% | too few |
| FileMgr.cpp | myfgetc | 2 | 0 | 0 | 100% | too few |
| FileMgr.cpp | CFileMgr::SetDirMyDocuments | 0 | 1 | 0 | 0% | too few |
| FileMgr.cpp | myfputc | 0 | 0 | 1 | 0% | too few |
| Game.cpp | CGame::Initialise | 62 | 62 | 0 | 50% | not ready |
| Game.cpp | CGame::Process | 30 | 32 | 0 | 48% | not ready |
| Game.cpp | CGame::ReInitGameObjectVariables | 0 | 0 | 52 | 0% | too few |
| Game.cpp | CGame::ShutDown | 1 | 36 | 0 | 3% | not ready |
| Game.cpp | CGame::InitialiseOnceAfterRW | 8 | 10 | 9 | 44% | not ready |
| Game.cpp | CGame::InitialiseWhenRestarting | 0 | 0 | 23 | 0% | too few |
| Game.cpp | CGame::ShutDownForRestart | 0 | 0 | 21 | 0% | too few |
| Game.cpp | CGame::ReloadIPLs | 0 | 0 | 18 | 0% | too few |
| Game.cpp | CGame::ShutdownRenderWare | 0 | 14 | 0 | 0% | not ready |
| Game.cpp | CGame::InitialiseRenderWare | 6 | 3 | 1 | 67% | not ready |
| Game.cpp | CGame::InitialiseOnceBeforeRW | 1 | 4 | 0 | 20% | not ready |
| Game.cpp | CGame::FinalShutdown | 0 | 3 | 0 | 0% | too few |
| PlayerInfo.cpp | CPlayerInfo::Process | 38 | 22 | 40 | 63% | not ready |
| PlayerInfo.cpp | CPlayerInfo::MakePlayerSafe | 3 | 12 | 0 | 20% | not ready |
| PlayerInfo.cpp | CPlayerInfo::FindClosestCarSectorList | 8 | 4 | 0 | 67% | not ready |
| PlayerInfo.cpp | CPlayerInfo::AwardMoneyForExplosion | 6 | 1 | 0 | 86% | careful |
| PlayerInfo.cpp | CPlayerInfo::EvaluateCarPosition | 4 | 1 | 0 | 80% | careful |
| PlayerInfo.cpp | CPlayerInfo::CancelPlayerEnteringCars | 2 | 1 | 2 | 67% | too few |
| PlayerInfo.cpp | CPlayerInfo::KillPlayer | 2 | 2 | 0 | 50% | too few |
| PlayerInfo.cpp | CPlayerInfo::ArrestPlayer | 2 | 2 | 0 | 50% | too few |
| PlayerInfo.cpp | CPlayerInfo::BlowUpRCBuggy | 0 | 0 | 2 | 0% | too few |
| PlayerInfo.cpp | CPlayerInfo::PlayerFailedCriticalMission | 0 | 0 | 2 | 0% | too few |
| PlayerInfo.cpp | CPlayerInfo::IsRestartingAfterArrest | 1 | 0 | 0 | 100% | too few |
| PlayerInfo.cpp | CPlayerInfo::SetPlayerSkin | 0 | 1 | 0 | 0% | too few |
| PlayerInfo.cpp | CPlayerInfo::LoadPlayerSkin | 0 | 1 | 0 | 0% | too few |
| PlayerInfo.cpp | CPlayerInfo::IsRestartingAfterDeath | 1 | 0 | 0 | 100% | too few |
| Radar.cpp | CRadar::DrawBlips | 48 | 16 | 51 | 75% | careful |
| Radar.cpp | CRadar::LoadTextures | 4 | 54 | 0 | 7% | not ready |
| Radar.cpp | ClipPolyPlane | 20 | 3 | 0 | 87% | careful |
| Radar.cpp | CRadar::DrawRadarMap | 13 | 10 | 0 | 57% | not ready |
| Radar.cpp | CRadar::Shutdown | 0 | 22 | 0 | 0% | not ready |
| Radar.cpp | CRadar::StreamRadarSections | 19 | 3 | 0 | 86% | careful |
| Radar.cpp | CRadar::Draw3dMarkers | 2 | 5 | 9 | 29% | not ready |
| Radar.cpp | CRadar::TransformRadarPointToScreenSpace | 4 | 0 | 12 | 100% | too few |
| Radar.cpp | CRadar::DrawRadarSection | 11 | 3 | 0 | 79% | careful |
| Radar.cpp | CRadar::DrawRadarMask | 14 | 0 | 0 | 100% | ready |
| Radar.cpp | CRadar::DrawRotatingRadarSprite | 12 | 1 | 0 | 92% | ready |
| Radar.cpp | CRadar::TransformRealWorldPointToRadarSpace | 12 | 0 | 0 | 100% | ready |
| Radar.cpp | CRadar::CalculateBlipAlpha | 0 | 0 | 12 | 0% | too few |
| Radar.cpp | CRadar::ShowRadarTraceWithHeight | 12 | 0 | 0 | 100% | ready |
| Radar.cpp | CRadar::TransformRadarPointToRealWorldSpace | 7 | 0 | 0 | 100% | ready |
| Radar.cpp | CRadar::RemoveRadarSections | 1 | 6 | 0 | 14% | not ready |
| Radar.cpp | CRadar::Initialise | 5 | 2 | 0 | 71% | not ready |
| Radar.cpp | CRadar::ShowRadarMarker | 0 | 0 | 6 | 0% | too few |
| Radar.cpp | CRadar::SaveAllRadarBlips | 0 | 0 | 6 | 0% | too few |
| Radar.cpp | CRadar::ClearBlipForEntity | 2 | 4 | 0 | 33% | not ready |
| Radar.cpp | CRadar::DrawYouAreHereSprite | 0 | 0 | 6 | 0% | too few |
| Radar.cpp | CRadar::ToggleTargetMarker | 0 | 0 | 6 | 0% | too few |
| Radar.cpp | RemoveMapSection | 0 | 5 | 0 | 0% | not ready |
| Radar.cpp | GetTextureCorners | 5 | 0 | 0 | 100% | ready |
| Radar.cpp | CRadar::LoadAllRadarBlips | 0 | 0 | 5 | 0% | too few |
| Radar.cpp | CRadar::CalculateCachedSinCos | 4 | 0 | 1 | 100% | too few |
| Radar.cpp | CRadar::SetEntityBlip | 3 | 1 | 0 | 75% | too few |
| Radar.cpp | CRadar::SetCoordBlip | 3 | 1 | 0 | 75% | too few |
| Radar.cpp | CRadar::DrawMap | 4 | 0 | 0 | 100% | too few |
| Radar.cpp | CRadar::ClipRadarPoly | 4 | 0 | 0 | 100% | too few |
| Radar.cpp | ClipRadarTileCoords | 2 | 2 | 0 | 50% | too few |
| Radar.cpp | CRadar::LimitRadarPoint | 2 | 1 | 0 | 67% | too few |
| Radar.cpp | CRadar::TransformRealWorldToTexCoordSpace | 3 | 0 | 0 | 100% | too few |
| Radar.cpp | CRadar::ChangeBlipBrightness | 0 | 0 | 2 | 0% | too few |
| Radar.cpp | CRadar::ClearBlip | 1 | 1 | 0 | 50% | too few |
| Radar.cpp | CRadar::GetActualBlipArrayIndex | 2 | 0 | 0 | 100% | too few |
| Radar.cpp | RequestMapSection | 1 | 1 | 0 | 50% | too few |
| Radar.cpp | CRadar::ChangeBlipColour | 0 | 0 | 1 | 0% | too few |
| Radar.cpp | CRadar::DrawRadarSprite | 0 | 1 | 0 | 0% | too few |
| Radar.cpp | CRadar::SetBlipSprite | 0 | 1 | 0 | 0% | too few |
| Radar.cpp | CRadar::ChangeBlipDisplay | 0 | 1 | 0 | 0% | too few |
| Radar.cpp | CRadar::ChangeBlipScale | 1 | 0 | 0 | 100% | too few |
| Radar.cpp | CRadar::GetNewUniqueBlipIndex | 1 | 0 | 0 | 100% | too few |
| Radar.cpp | CRadar::InitFrontEndMap | 0 | 0 | 1 | 0% | too few |
| References.cpp | CReferences::PruneAllReferencesInWorld | 0 | 9 | 0 | 0% | not ready |
| References.cpp | CReferences::Init | 4 | 1 | 0 | 80% | careful |
| References.cpp | CReferences::RemoveReferencesToPlayer | 0 | 2 | 1 | 0% | too few |
| References.cpp | CEntity::RegisterReference | 1 | 0 | 0 | 100% | too few |
| References.cpp | CEntity::ResolveReferences | 1 | 0 | 0 | 100% | too few |
| References.cpp | CEntity::PruneReferences | 1 | 0 | 0 | 100% | too few |
| Streaming.cpp | CStreaming::DeleteFarAwayRwObjects | 10 | 66 | 0 | 13% | not ready |
| Streaming.cpp | CStreaming::StreamZoneModels | 11 | 33 | 22 | 25% | not ready |
| Streaming.cpp | CStreaming::RequestModelStream | 20 | 20 | 2 | 50% | not ready |
| Streaming.cpp | CStreaming::ConvertBufferToObject | 8 | 23 | 11 | 26% | not ready |
| Streaming.cpp | CStreaming::PrintStreamingBufferState | 0 | 0 | 37 | 0% | too few |
| Streaming.cpp | CStreaming::DeleteRwObjectsBehindCamera | 0 | 0 | 36 | 0% | too few |
| Streaming.cpp | CStreaming::StreamVehiclesAndPeds | 13 | 15 | 5 | 46% | not ready |
| Streaming.cpp | CStreaming::Init2 | 11 | 20 | 0 | 35% | not ready |
| Streaming.cpp | CStreaming::AddModelsToRequestList | 21 | 9 | 0 | 70% | not ready |
| Streaming.cpp | CStreaming::RemoveBuildings | 0 | 25 | 4 | 0% | not ready |
| Streaming.cpp | CStreaming::ProcessLoadingChannel | 9 | 7 | 10 | 56% | not ready |
| Streaming.cpp | CStreaming::RequestSubway | 0 | 0 | 26 | 0% | too few |
| Streaming.cpp | CStreaming::FinishLoadingLargeFile | 5 | 12 | 8 | 29% | not ready |
| Streaming.cpp | CStreaming::AddToLoadedVehiclesList | 2 | 7 | 14 | 22% | not ready |
| Streaming.cpp | CStreaming::RemoveModel | 10 | 7 | 5 | 59% | not ready |
| Streaming.cpp | CStreaming::LoadCdDirectory | 17 | 3 | 0 | 85% | careful |
| Streaming.cpp | CStreaming::RemoveIslandsNotUsed | 0 | 15 | 5 | 0% | not ready |
| Streaming.cpp | CStreaming::RemoveCurrentZonesModels | 5 | 8 | 6 | 38% | not ready |
| Streaming.cpp | CStreaming::ProcessEntitiesInSectorList | 13 | 5 | 0 | 72% | not ready |
| Streaming.cpp | CStreaming::RequestModel | 7 | 11 | 0 | 39% | not ready |
| Streaming.cpp | CStreaming::Update | 8 | 5 | 3 | 62% | not ready |
| Streaming.cpp | CStreaming::GetNextFileOnCd | 9 | 5 | 2 | 64% | not ready |
| Streaming.cpp | CStreaming::IsTxdUsedByRequestedModels | 8 | 5 | 2 | 62% | not ready |
| Streaming.cpp | CStreaming::GetCdImageOffset | 4 | 11 | 1 | 27% | not ready |
| Streaming.cpp | CStreaming::HaveAllBigBuildingsLoaded | 0 | 15 | 0 | 0% | not ready |
| Streaming.cpp | CStreaming::RequestSpecialModel | 5 | 3 | 6 | 62% | not ready |
| Streaming.cpp | CStreaming::LoadAllRequestedModels | 10 | 4 | 0 | 71% | not ready |
| Streaming.cpp | CStreaming::DeleteRwObjectsAfterDeath | 2 | 12 | 0 | 14% | not ready |
| Streaming.cpp | CStreaming::RemoveLeastUsedModel | 0 | 0 | 12 | 0% | too few |
| Streaming.cpp | CStreaming::RequestBigBuildings | 2 | 7 | 3 | 22% | not ready |
| Streaming.cpp | CStreaming::LoadScene | 5 | 4 | 2 | 56% | not ready |
| Streaming.cpp | CStreaming::RemoveLoadedVehicle | 0 | 0 | 10 | 0% | too few |
| Streaming.cpp | CStreaming::RemoveAllUnusedModels | 0 | 0 | 9 | 0% | too few |
| Streaming.cpp | CStreaming::RemoveReferencedTxds | 0 | 0 | 9 | 0% | too few |
| Streaming.cpp | CStreaming::RetryLoadFile | 0 | 0 | 9 | 0% | too few |
| Streaming.cpp | CStreaming::DeleteRwObjectsInOverlapSectorList | 0 | 8 | 0 | 0% | not ready |
| Streaming.cpp | CStreaming::DeleteAllRwObjects | 2 | 6 | 0 | 25% | not ready |
| Streaming.cpp | CStreaming::LoadRequestedModels | 4 | 3 | 0 | 57% | not ready |
| Streaming.cpp | CStreaming::SetModelIsDeletable | 0 | 6 | 1 | 0% | not ready |
| Streaming.cpp | CStreaming::RemoveBigBuildings | 1 | 6 | 0 | 14% | not ready |
| Streaming.cpp | CStreaming::SetMissionDoesntRequireModel | 0 | 7 | 0 | 0% | not ready |
| Streaming.cpp | CStreaming::RemoveUnusedBigBuildings | 1 | 6 | 0 | 14% | not ready |
| Streaming.cpp | CStreaming::MakeSpaceFor | 1 | 3 | 3 | 25% | too few |
| Streaming.cpp | CStreaming::RequestIslands | 0 | 6 | 0 | 0% | not ready |
| Streaming.cpp | CStreaming::RemoveUnusedBuildings | 0 | 6 | 0 | 0% | not ready |
| Streaming.cpp | CStreaming::FlushChannels | 2 | 3 | 0 | 40% | not ready |
| Streaming.cpp | CStreaming::DeleteRwObjectsNotInFrustumInSectorList | 0 | 0 | 5 | 0% | too few |
| Streaming.cpp | CStreaming::MemoryCardLoad | 0 | 0 | 5 | 0% | too few |
| Streaming.cpp | CStreaming::DeleteRwObjectsBehindCameraInSectorList | 0 | 0 | 5 | 0% | too few |
| Streaming.cpp | CStreaming::FlushRequestList | 0 | 2 | 2 | 0% | too few |
| Streaming.cpp | CStreaming::MemoryCardSave | 0 | 0 | 4 | 0% | too few |
| Streaming.cpp | CStreaming::Init | 1 | 0 | 3 | 100% | too few |
| Streaming.cpp | CStreaming::UpdateForAnimViewer | 0 | 0 | 4 | 0% | too few |
| Streaming.cpp | CStreaming::GetAvailableVehicleSlot | 0 | 0 | 4 | 0% | too few |
| Streaming.cpp | CStreaming::LoadInitialPeds | 2 | 1 | 0 | 67% | too few |
| Streaming.cpp | DeleteIsland | 0 | 2 | 0 | 0% | too few |
| Streaming.cpp | CStreaming::LoadInitialVehicles | 2 | 0 | 0 | 100% | too few |
| Streaming.cpp | CStreaming::RequestSpecialChar | 2 | 0 | 0 | 100% | too few |
| Streaming.cpp | CStreaming::SetModelTxdIsDeletable | 0 | 0 | 2 | 0% | too few |
| Streaming.cpp | ModelNotLoaded | 2 | 0 | 0 | 100% | too few |
| Streaming.cpp | CStreaming::DeleteRwObjectsInSectorList | 0 | 1 | 0 | 0% | too few |
| Streaming.cpp | CStreamingInfo::GetCdPosnAndSize | 1 | 0 | 0 | 100% | too few |
| Streaming.cpp | CStreaming::SetMissionDoesntRequireSpecialChar | 1 | 0 | 0 | 100% | too few |
| Streaming.cpp | CStreaming::IHaveUsedStreamingMemory | 0 | 1 | 0 | 0% | too few |
| Streaming.cpp | CStreaming::Shutdown | 0 | 1 | 0 | 0% | too few |
| Streaming.cpp | TxdNotLoaded | 1 | 0 | 0 | 100% | too few |
| Streaming.cpp | CStreaming::HasSpecialCharLoaded | 1 | 0 | 0 | 100% | too few |
| SurfaceTable.cpp | CSurfaceTable::Initialise | 29 | 2 | 0 | 94% | ready |
| SurfaceTable.cpp | CSurfaceTable::GetWetMultiplier | 4 | 0 | 0 | 100% | too few |
| Timer.cpp | CTimer::Update | 8 | 9 | 4 | 47% | not ready |
| Timer.cpp | CTimer::Resume | 0 | 3 | 1 | 0% | too few |
| Timer.cpp | CTimer::Suspend | 0 | 4 | 0 | 0% | too few |
| Timer.cpp | CTimer::GetCurrentTimeInCycles | 0 | 2 | 1 | 0% | too few |
| Timer.cpp | CTimer::GetIsSlowMotionActive | 0 | 2 | 0 | 0% | too few |
| Timer.cpp | CTimer::Initialise | 0 | 2 | 0 | 0% | too few |
| Timer.cpp | CTimer::GetCyclesPerMillisecond | 0 | 1 | 0 | 0% | too few |
| User.cpp | CPlaceName::Process | 3 | 1 | 0 | 75% | too few |
| User.cpp | CUserDisplay::Init | 0 | 4 | 0 | 0% | too few |
| User.cpp | CUserDisplay::Process | 2 | 2 | 0 | 50% | too few |
| User.cpp | CPlaceName::CPlaceName | 0 | 1 | 0 | 0% | too few |
| User.cpp | CCurrentVehicle::CCurrentVehicle | 0 | 1 | 0 | 0% | too few |
| User.cpp | CPlaceName::Display | 1 | 0 | 0 | 100% | too few |
| User.cpp | CCurrentVehicle::Display | 1 | 0 | 0 | 100% | too few |
| User.cpp | CCurrentVehicle::Process | 1 | 0 | 0 | 100% | too few |
| Wanted.cpp | CWanted::UpdateWantedLevel | 15 | 14 | 0 | 52% | not ready |
| Wanted.cpp | CWanted::ReportCrimeNow | 2 | 8 | 11 | 20% | not ready |
| Wanted.cpp | CWanted::WorkOutPolicePresence | 4 | 9 | 0 | 31% | not ready |
| Wanted.cpp | CWanted::Update | 7 | 4 | 2 | 64% | not ready |
| Wanted.cpp | CWanted::AddCrimeToQ | 6 | 5 | 0 | 55% | not ready |
| Wanted.cpp | CWanted::UpdateCrimesQ | 7 | 2 | 0 | 78% | careful |
| Wanted.cpp | CWanted::SetWantedLevel | 2 | 2 | 0 | 50% | too few |
| Wanted.cpp | CWanted::SetWantedLevelNoDrop | 3 | 0 | 0 | 100% | too few |
| Wanted.cpp | CWanted::ClearQdCrimes | 1 | 2 | 0 | 33% | too few |
| Wanted.cpp | CWanted::Reset | 1 | 1 | 0 | 50% | too few |
| Wanted.cpp | CWanted::Initialise | 0 | 2 | 0 | 0% | too few |
| Wanted.cpp | CWanted::ResetPolicePursuit | 0 | 1 | 0 | 0% | too few |
| Wanted.cpp | CWanted::AreFbiRequired | 1 | 0 | 0 | 100% | too few |
| Wanted.cpp | CWanted::RegisterCrime_Immediately | 1 | 0 | 0 | 100% | too few |
| Wanted.cpp | CWanted::AreSwatRequired | 1 | 0 | 0 | 100% | too few |
| Wanted.cpp | CWanted::AreArmyRequired | 1 | 0 | 0 | 100% | too few |
| World.cpp | CWorld::ProcessLineOfSight | 38 | 55 | 3 | 41% | not ready |
| World.cpp | CWorld::GetIsLineOfSightClear | 42 | 48 | 0 | 47% | not ready |
| World.cpp | CWorld::Process | 34 | 20 | 5 | 63% | not ready |
| World.cpp | CWorld::TriggerExplosionSectorList | 31 | 9 | 3 | 78% | careful |
| World.cpp | CWorld::CallOffChaseForAreaSectorListVehicles | 0 | 0 | 38 | 0% | too few |
| World.cpp | CWorld::RepositionOneObject | 22 | 10 | 0 | 69% | not ready |
| World.cpp | CWorld::FindObjectsInRange | 8 | 9 | 8 | 47% | not ready |
| World.cpp | CWorld::FindMissionEntitiesIntersectingCubeSectorList | 0 | 0 | 25 | 0% | too few |
| World.cpp | CWorld::ShutDown | 0 | 16 | 7 | 0% | not ready |
| World.cpp | CWorld::ClearCarsFromArea | 0 | 0 | 22 | 0% | too few |
| World.cpp | CWorld::CallOffChaseForAreaSectorListPeds | 0 | 0 | 22 | 0% | too few |
| World.cpp | CWorld::FindObjectsIntersectingCubeSectorList | 0 | 0 | 22 | 0% | too few |
| World.cpp | CWorld::FindObjectsOfTypeInRange | 9 | 8 | 4 | 53% | not ready |
| World.cpp | CWorld::FindObjectsKindaColliding | 13 | 2 | 6 | 87% | careful |
| World.cpp | CWorld::ClearExcitingStuffFromArea | 12 | 8 | 0 | 60% | not ready |
| World.cpp | CWorld::FindObjectsIntersectingCube | 0 | 0 | 17 | 0% | too few |
| World.cpp | CWorld::FindObjectsIntersectingAngledCollisionBox | 0 | 0 | 17 | 0% | too few |
| World.cpp | CWorld::ClearPedsFromArea | 0 | 0 | 16 | 0% | too few |
| World.cpp | CWorld::TestSphereAgainstSectorList | 13 | 2 | 0 | 87% | careful |
| World.cpp | CWorld::TestSphereAgainstWorld | 8 | 7 | 0 | 53% | not ready |
| World.cpp | CWorld::CallOffChaseForArea | 0 | 0 | 15 | 0% | too few |
| World.cpp | CWorld::RemoveReferencesToDeletedObject | 0 | 0 | 14 | 0% | too few |
| World.cpp | CWorld::TriggerExplosion | 11 | 2 | 0 | 85% | careful |
| World.cpp | CWorld::SetCarsOnFire | 0 | 0 | 13 | 0% | too few |
| World.cpp | CWorld::FindMissionEntitiesIntersectingCube | 0 | 0 | 13 | 0% | too few |
| World.cpp | CWorld::SetPedsOnFire | 0 | 0 | 13 | 0% | too few |
| World.cpp | CWorld::ClearForRestart | 0 | 0 | 10 | 0% | too few |
| World.cpp | CWorld::RemoveFallenCars | 0 | 3 | 6 | 0% | too few |
| World.cpp | CWorld::FindObjectsOfTypeInRangeSectorList | 6 | 2 | 0 | 75% | careful |
| World.cpp | CWorld::RemoveStaticObjects | 0 | 0 | 8 | 0% | too few |
| World.cpp | CWorld::FindObjectsInRangeSectorList | 5 | 2 | 0 | 71% | not ready |
| World.cpp | CWorld::FindObjectsKindaCollidingSectorList | 4 | 3 | 0 | 57% | not ready |
| World.cpp | CWorld::ExtinguishAllCarFiresInArea | 5 | 1 | 0 | 83% | careful |
| World.cpp | CWorld::RemoveFallenPeds | 0 | 3 | 3 | 0% | too few |
| World.cpp | CWorld::ProcessLineOfSightSectorList | 3 | 2 | 0 | 60% | not ready |
| World.cpp | CWorld::UseDetonator | 0 | 0 | 5 | 0% | too few |
| World.cpp | CWorld::FindObjectsIntersectingAngledCollisionBoxSectorList | 0 | 0 | 4 | 0% | too few |
| World.cpp | CWorld::Remove | 2 | 1 | 1 | 67% | too few |
| World.cpp | CWorld::AddParticles | 3 | 1 | 0 | 75% | too few |
| World.cpp | CWorld::StopAllLawEnforcersInTheirTracks | 0 | 4 | 0 | 0% | too few |
| World.cpp | CWorld::RemoveEntityInsteadOfProcessingIt | 2 | 0 | 2 | 100% | too few |
| World.cpp | CWorld::RepositionCertainDynamicObjects | 2 | 1 | 0 | 67% | too few |
| World.cpp | CWorld::SetAllCarsCanBeDamaged | 1 | 2 | 0 | 33% | too few |
| World.cpp | CWorld::Add | 3 | 0 | 0 | 100% | too few |
| World.cpp | CWorld::ProcessVerticalLineSectorList | 2 | 1 | 0 | 67% | too few |
| World.cpp | CWorld::ProcessVerticalLineSector | 2 | 0 | 0 | 100% | too few |
| World.cpp | CWorld::GetIsLineOfSightSectorListClear | 2 | 0 | 0 | 100% | too few |
| World.cpp | CWorld::ClearScanCodes | 2 | 0 | 0 | 100% | too few |
| World.cpp | CWorld::ProcessLineOfSightSector | 2 | 0 | 0 | 100% | too few |
| World.cpp | CWorld::ProcessVerticalLine | 1 | 0 | 0 | 100% | too few |
| World.cpp | AddSteamsFromGround | 1 | 0 | 0 | 100% | too few |
| World.cpp | CWorld::CameraToIgnoreThisObject | 1 | 0 | 0 | 100% | too few |
| Zones.cpp | CTheZones::GetZoneInfoForTimeOfDay | 50 | 38 | 3 | 57% | not ready |
| Zones.cpp | CTheZones::SetZoneCarInfo | 19 | 30 | 15 | 39% | not ready |
| Zones.cpp | CTheZones::Init | 12 | 6 | 0 | 67% | not ready |
| Zones.cpp | CTheZones::LoadAllZones | 0 | 0 | 16 | 0% | too few |
| Zones.cpp | LoadOneZone | 0 | 0 | 14 | 0% | too few |
| Zones.cpp | CTheZones::ZoneIsEntirelyContainedWithinOtherZone | 6 | 6 | 0 | 50% | not ready |
| Zones.cpp | CTheZones::PointLiesWithinZone | 6 | 6 | 0 | 50% | not ready |
| Zones.cpp | CTheZones::SetZonePedInfo | 0 | 11 | 0 | 0% | not ready |
| Zones.cpp | CTheZones::CreateZone | 6 | 4 | 0 | 60% | not ready |
| Zones.cpp | CTheZones::CreateMapZone | 4 | 4 | 0 | 50% | not ready |
| Zones.cpp | CTheZones::AddZoneToAudioZoneArray | 5 | 1 | 0 | 83% | careful |
| Zones.cpp | CTheZones::SaveAllZones | 0 | 0 | 6 | 0% | too few |
| Zones.cpp | CTheZones::PostZoneCreation | 4 | 1 | 0 | 80% | careful |
| Zones.cpp | CTheZones::FindZoneByLabelAndReturnIndex | 3 | 1 | 0 | 75% | too few |
| Zones.cpp | CTheZones::FindAudioZone | 2 | 1 | 0 | 67% | too few |
| Zones.cpp | IsNormalZone | 1 | 2 | 0 | 33% | too few |
| Zones.cpp | CTheZones::GetLevelFromPosition | 2 | 1 | 0 | 67% | too few |
| Zones.cpp | CTheZones::FindSmallestZonePositionType | 2 | 0 | 0 | 100% | too few |
| Zones.cpp | CTheZones::InitialiseAudioZoneArray | 1 | 1 | 0 | 50% | too few |
| Zones.cpp | SaveOneZone | 0 | 0 | 1 | 0% | too few |
| Zones.cpp | CTheZones::InsertZoneIntoZoneHierRecursive | 0 | 1 | 0 | 0% | too few |
| Entity.cpp | CEntity::PreRender | 19 | 29 | 8 | 40% | not ready |
| Entity.cpp | CEntity::ModifyMatrixForTreeInWind | 0 | 24 | 0 | 0% | not ready |
| Entity.cpp | CEntity::ModifyMatrixForBannerInWind | 13 | 4 | 0 | 76% | careful |
| Entity.cpp | CEntity::Remove | 0 | 13 | 0 | 0% | not ready |
| Entity.cpp | CEntity::Add | 12 | 0 | 0 | 100% | ready |
| Entity.cpp | CEntity::SetupBigBuilding | 1 | 4 | 0 | 20% | not ready |
| Entity.cpp | CEntity::CreateRwObject | 2 | 2 | 0 | 50% | too few |
| Entity.cpp | CEntity::GetIsTouching | 3 | 1 | 0 | 75% | too few |
| Entity.cpp | CEntity::AttachToRwObject | 2 | 1 | 0 | 67% | too few |
| Entity.cpp | CEntity::LoadEntityFlags | 0 | 0 | 2 | 0% | too few |
| Entity.cpp | CEntity::~CEntity | 1 | 1 | 0 | 50% | too few |
| Entity.cpp | CEntity::GetIsOnScreenComplex | 0 | 2 | 0 | 0% | too few |
| Entity.cpp | CEntity::DetachFromRwObject | 0 | 2 | 0 | 0% | too few |
| Entity.cpp | CEntity::DeleteRwObject | 1 | 1 | 0 | 50% | too few |
| Entity.cpp | CEntity::PreRenderForGlassWindow | 0 | 0 | 1 | 0% | too few |
| Entity.cpp | CEntity::GetDistanceFromCentreOfMassToBaseOfModel | 1 | 0 | 0 | 100% | too few |
| Entity.cpp | CEntity::SetModelIndex | 1 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::ProcessCollisionSectorList | 95 | 55 | 7 | 63% | not ready |
| Physical.cpp | CPhysical::ApplyCollision | 119 | 25 | 10 | 83% | careful |
| Physical.cpp | CPhysical::ApplyFriction | 82 | 23 | 0 | 78% | careful |
| Physical.cpp | CPhysical::ProcessCollisionSectorList_SimpleCar | 18 | 14 | 21 | 56% | not ready |
| Physical.cpp | CPhysical::ProcessShiftSectorList | 35 | 15 | 3 | 70% | not ready |
| Physical.cpp | CPhysical::ProcessCollision | 36 | 15 | 0 | 71% | not ready |
| Physical.cpp | CPhysical::ApplyCollisionAlt | 19 | 7 | 0 | 73% | not ready |
| Physical.cpp | CPhysical::ApplySpringDampening | 15 | 2 | 0 | 88% | careful |
| Physical.cpp | CPhysical::AddCollisionRecord_Treadable | 0 | 16 | 0 | 0% | not ready |
| Physical.cpp | CPhysical::ProcessControl | 13 | 2 | 0 | 87% | careful |
| Physical.cpp | CPhysical::RemoveAndAdd | 15 | 0 | 0 | 100% | ready |
| Physical.cpp | CPhysical::Add | 12 | 0 | 0 | 100% | ready |
| Physical.cpp | CPhysical::AddCollisionRecord | 6 | 4 | 0 | 60% | not ready |
| Physical.cpp | CPhysical::RemoveRefsToEntity | 0 | 0 | 9 | 0% | too few |
| Physical.cpp | CPhysical::ProcessShift | 7 | 0 | 1 | 100% | ready |
| Physical.cpp | CPhysical::ApplySpringCollision | 6 | 2 | 0 | 75% | careful |
| Physical.cpp | CPhysical::PlacePhysicalRelativeToOtherPhysical | 0 | 0 | 6 | 0% | too few |
| Physical.cpp | CPhysical::ApplyAirResistance | 5 | 1 | 0 | 83% | careful |
| Physical.cpp | CPhysical::ProcessEntityCollision | 2 | 2 | 0 | 50% | too few |
| Physical.cpp | CPhysical::GetHasCollidedWith | 4 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::GetBoundRect | 4 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::CPhysical | 1 | 2 | 0 | 33% | too few |
| Physical.cpp | CPhysical::Remove | 2 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::ApplyTurnForce | 1 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::~CPhysical | 0 | 1 | 0 | 0% | too few |
| Physical.cpp | CPhysical::ApplyFrictionTurnForce | 1 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::SetDamagedPieceRecord | 0 | 1 | 0 | 0% | too few |
| Physical.cpp | CPhysical::ApplyFrictionMoveForce | 1 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::ApplyMoveForce | 1 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::CheckCollision_SimpleCar | 0 | 1 | 0 | 0% | too few |
| Physical.cpp | CPhysical::RemoveFromMovingList | 1 | 0 | 0 | 100% | too few |
| Physical.cpp | CPhysical::CheckCollision | 1 | 0 | 0 | 100% | too few |
| custompipes.cpp | EnvMapInit | 1 | 32 | 0 | 3% | not ready |
| custompipes.cpp | ReadTweakValueTable | 5 | 23 | 0 | 18% | not ready |
| custompipes.cpp | EnvMapRender | 0 | 1 | 10 | 0% | too few |
| custompipes.cpp | CreateEnvMapCam | 0 | 7 | 3 | 0% | not ready |
| custompipes.cpp | DestroyCam | 1 | 5 | 0 | 17% | not ready |
| custompipes.cpp | CustomPipeShutdown | 0 | 6 | 0 | 0% | not ready |
| custompipes.cpp | InterpolatedColor::InterpolatedColor | 3 | 3 | 0 | 50% | not ready |
| custompipes.cpp | InterpolatedFloat::InterpolatedFloat | 3 | 3 | 0 | 50% | not ready |
| custompipes.cpp | CustomPipeInit | 0 | 5 | 0 | 0% | not ready |
| custompipes.cpp | InterpolatedColor::Read | 0 | 4 | 0 | 0% | too few |
| custompipes.cpp | InterpolatedLight::Read | 0 | 4 | 0 | 0% | too few |
| custompipes.cpp | RenderEnvMapScene | 0 | 0 | 3 | 0% | too few |
| custompipes.cpp | EnvMapShutdown | 0 | 2 | 0 | 0% | too few |
| custompipes.cpp | AttachWorldPipe | 0 | 0 | 1 | 0% | too few |
| custompipes.cpp | AttachVehiclePipe | 0 | 1 | 0 | 0% | too few |
| custompipes.cpp | AttachRimPipe | 0 | 1 | 0 | 0% | too few |
| custompipes.cpp | InterpolatedFloat::Get | 0 | 0 | 1 | 0% | too few |
| custompipes.cpp | SetTxdFindCallback | 0 | 1 | 0 | 0% | too few |
| custompipes.cpp | InterpolatedColor::Get | 0 | 0 | 1 | 0% | too few |
| custompipes.cpp | AttachGlossPipe | 0 | 0 | 1 | 0% | too few |
| postfx.cpp | CPostFX::Open | 23 | 76 | 0 | 23% | not ready |
| postfx.cpp | CPostFX::RenderOverlayShader | 1 | 5 | 12 | 17% | not ready |
| postfx.cpp | CPostFX::Render | 3 | 2 | 5 | 60% | not ready |
| postfx.cpp | CPostFX::RenderMotionBlur | 0 | 0 | 5 | 0% | too few |
| postfx.cpp | CPostFX::RenderOverlaySniper | 4 | 0 | 0 | 100% | too few |
| postfx.cpp | CPostFX::RenderOverlaySimple | 0 | 0 | 4 | 0% | too few |
| postfx.cpp | CPostFX::RenderOverlayBlur | 0 | 0 | 4 | 0% | too few |
| postfx.cpp | CPostFX::Close | 0 | 2 | 0 | 0% | too few |
| postfx.cpp | CPostFX::NeedFrontBuffer | 0 | 1 | 0 | 0% | too few |
| screendroplets.cpp | ScreenDroplets::AddToRenderList | 1 | 36 | 0 | 3% | not ready |
| screendroplets.cpp | ScreenDroplets::MoveDrop | 19 | 13 | 0 | 59% | not ready |
| screendroplets.cpp | ScreenDroplets::SprayDrops | 17 | 5 | 5 | 77% | careful |
| screendroplets.cpp | CreateDropMask | 3 | 19 | 0 | 14% | not ready |
| screendroplets.cpp | RenderIndexedPrimitive_UV2 | 0 | 12 | 6 | 0% | not ready |
| screendroplets.cpp | ScreenDroplets::FillScreenMoving | 7 | 2 | 0 | 78% | careful |
| screendroplets.cpp | ScreenDroplets::Render | 1 | 8 | 0 | 11% | not ready |
| screendroplets.cpp | ScreenDroplets::NewDrop | 4 | 2 | 0 | 67% | not ready |
| screendroplets.cpp | ScreenDrop::Fade | 6 | 0 | 0 | 100% | ready |
| screendroplets.cpp | closeim2d_uv2 | 0 | 5 | 0 | 0% | not ready |
| screendroplets.cpp | ScreenDroplets::FillScreen | 0 | 0 | 5 | 0% | too few |
| screendroplets.cpp | ScreenDroplets::ProcessCameraMovement | 0 | 5 | 0 | 0% | not ready |
| screendroplets.cpp | ScreenDroplets::ProcessMoving | 3 | 1 | 0 | 75% | too few |
| screendroplets.cpp | ScreenDroplets::Fade | 2 | 2 | 0 | 50% | too few |
| screendroplets.cpp | ScreenDroplets::SetMoving | 3 | 1 | 0 | 75% | too few |
| screendroplets.cpp | ScreenDroplets::Process | 0 | 4 | 0 | 0% | too few |
| screendroplets.cpp | ScreenDroplets::Clear | 1 | 2 | 0 | 33% | too few |
| screendroplets.cpp | StartStoring | 2 | 1 | 0 | 67% | too few |
| screendroplets.cpp | ScreenDroplets::NewTrace | 1 | 1 | 0 | 50% | too few |
| screendroplets.cpp | openim2d_uv2 | 0 | 2 | 0 | 0% | too few |
| screendroplets.cpp | ScreenDroplets::RegisterSplash | 1 | 1 | 0 | 50% | too few |
| screendroplets.cpp | ScreenDroplets::Shutdown | 0 | 2 | 0 | 0% | too few |
| screendroplets.cpp | ScreenDroplets::Initialise | 0 | 1 | 0 | 0% | too few |
| screendroplets.cpp | FlushBuffer | 0 | 1 | 0 | 0% | too few |
| screendroplets.cpp | ScreenDroplets::InitDraw | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwRenderStateSet | 0 | 11 | 2 | 0% | not ready |
| fake.cpp | RpWorldPluginAttach | 1 | 4 | 0 | 20% | not ready |
| fake.cpp | RpGeometryTriangleSetMaterial | 4 | 0 | 0 | 100% | too few |
| fake.cpp | RpMatFXMaterialSetupEnvMap | 0 | 3 | 0 | 0% | too few |
| fake.cpp | RpGeometryForAllMaterials | 2 | 1 | 0 | 67% | too few |
| fake.cpp | RwIm3DVertexSetPos | 0 | 3 | 0 | 0% | too few |
| fake.cpp | RpGeometryGetVertexTexCoords | 2 | 0 | 0 | 100% | too few |
| fake.cpp | RwCalloc | 0 | 0 | 2 | 0% | too few |
| fake.cpp | RtQuatRotate | 0 | 0 | 2 | 0% | too few |
| fake.cpp | RwFrameSetIdentity | 0 | 0 | 2 | 0% | too few |
| fake.cpp | RwTextureSetAddressing | 0 | 2 | 0 | 0% | too few |
| fake.cpp | RpLightSetFrame | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpWorldAddCamera | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpGeometryLock | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpMatFXPluginAttach | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwTexDictionaryAddTexture | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwCameraSetFarClipPlane | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwMatrixDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwCameraShowRaster | 0 | 1 | 0 | 0% | too few |
| fake.cpp | AtomicDefaultRenderCallBack | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpSkinPluginAttach | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpLightSetFlags | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm2DVertexSetU | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpWorldRemoveLight | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpAtomicSetFlags | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwIm3DTransform | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm3DVertexSetV | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm3DEnd | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwV3dTransformPoints | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwIm3DRenderIndexedPrimitive | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwTexDictionaryStreamWrite | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwIm2DRenderTriangle | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwCameraSetViewOffset | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RpMatFXMaterialSetEnvMapFrame | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwTextureSetAddressingU | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RpSkinAtomicSetHAnimHierarchy | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwCameraSetNearClipPlane | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpHAnimHierarchyAddAnimTime | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwCameraSetViewWindow | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpClumpSetFrame | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpClumpRemoveAtomic | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpGeometryDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwCameraEndUpdate | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpGeometryUnlock | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwImageDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpMaterialSetTexture | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm2DVertexSetV | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwIm2DVertexSetScreenX | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwStreamSkip | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpMatFXAtomicEnableEffects | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwCameraClear | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpAtomicSetGeometry | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwRasterUnlock | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpAtomicSetFrame | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwIm2DRenderPrimitive | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm2DVertexSetIntRGBA | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwStreamClose | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwEngineStop | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwTextureSetFilterMode | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpMatFXMaterialSetEnvMapFrameBufferAlpha | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwImageFreePixels | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwTextureSetAddressingV | 0 | 0 | 1 | 0% | too few |
| fake.cpp | mallocWrap | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RpMatFXMaterialSetEffects | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpAnisotPluginAttach | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RtCharsetDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm3DVertexSetU | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwImageAllocatePixels | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpClumpRender | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpHAnimHierarchyUpdateMatrices | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwFrameRotate | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm2DVertexSetScreenY | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwIm2DVertexSetRecipCameraZ | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpAtomicRender | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpWorldRemoveCamera | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwFrameDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpAtomicSetRenderCallBack | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm2DVertexSetCameraZ | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwMatrixUpdate | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpLightSetColor | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwFree | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwCameraDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwTexDictionaryDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpHAnimAnimationDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwIm2DVertexSetScreenZ | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwIm2DRenderLine | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwEngineTerm | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwTextureDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RtCharsetPrintBuffered | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RtCharsetPrint | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwIm3DVertexSetRGBA | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwFrameScale | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpAnisotTextureSetMaxAnisotropy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwFrameTransform | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpClumpDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwCameraBeginUpdate | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpAtomicDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpClumpAddAtomic | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwCameraSetFrame | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpMaterialDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpWorldAddLight | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpLightDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwRasterDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwFrameUpdateObjects | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwIm2DRenderIndexedPrimitive | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwFrameTranslate | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RtCharsetBufferFlush | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpHAnimPluginAttach | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RwEngineClose | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwMatrixSetIdentity | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RwTexDictionarySetCurrent | 1 | 0 | 0 | 100% | too few |
| fake.cpp | RpWorldDestroy | 0 | 1 | 0 | 0% | too few |
| fake.cpp | RpGeometryAddMorphTargets | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwIm3DRenderLine | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RtPNGImageWrite | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RtBMPImageWrite | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwImageSetPath | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RwTextureAddRef | 0 | 0 | 1 | 0% | too few |
| fake.cpp | RpMatFXMaterialSetEnvMapCoefficient | 0 | 0 | 1 | 0% | too few |
| Matrix.cpp | CMatrix::Rotate | 0 | 82 | 0 | 0% | not ready |
| Matrix.cpp | operator* | 63 | 0 | 0 | 100% | ready |
| Matrix.cpp | CMatrix::RotateX | 10 | 14 | 0 | 42% | not ready |
| Matrix.cpp | CMatrix::RotateZ | 14 | 10 | 0 | 58% | not ready |
| Matrix.cpp | CMatrix::RotateY | 0 | 0 | 24 | 0% | too few |
| Matrix.cpp | CMatrix::SetRotate | 16 | 6 | 0 | 73% | not ready |
| Matrix.cpp | Invert | 12 | 0 | 0 | 100% | ready |
| Matrix.cpp | CCompressedMatrixNotAligned::DecompressIntoFullMatrix | 0 | 0 | 7 | 0% | too few |
| Matrix.cpp | CCompressedMatrixNotAligned::CompressFromFullMatrix | 0 | 6 | 0 | 0% | not ready |
| Matrix.cpp | CMatrix::Reorthogonalise | 2 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::Attach | 1 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::CMatrix | 1 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::SetRotateZ | 1 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::SetRotateX | 0 | 1 | 0 | 0% | too few |
| Matrix.cpp | CMatrix::AttachRW | 1 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::SetRotateY | 1 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::SetRotateZOnly | 1 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::SetRotateXOnly | 0 | 1 | 0 | 0% | too few |
| Matrix.cpp | CMatrix::SetRotateYOnly | 1 | 0 | 0 | 100% | too few |
| Matrix.cpp | CMatrix::operator= | 0 | 1 | 0 | 0% | too few |
| ClumpModelInfo.cpp | CClumpModelInfo::SetClump | 2 | 7 | 0 | 22% | not ready |
| ClumpModelInfo.cpp | CClumpModelInfo::SetFrameIds | 3 | 0 | 0 | 100% | too few |
| ClumpModelInfo.cpp | CClumpModelInfo::FillFrameArrayCB | 1 | 1 | 0 | 50% | too few |
| ClumpModelInfo.cpp | CClumpModelInfo::FindFrameFromIdCB | 1 | 0 | 0 | 100% | too few |
| ClumpModelInfo.cpp | CClumpModelInfo::FindFrameFromNameWithoutIdCB | 1 | 0 | 0 | 100% | too few |
| ClumpModelInfo.cpp | CClumpModelInfo::SetAtomicRendererCB | 0 | 1 | 0 | 0% | too few |
| ClumpModelInfo.cpp | CClumpModelInfo::DeleteRwObject | 0 | 1 | 0 | 0% | too few |
| ModelInfo.cpp | CModelInfo::ShutDown | 0 | 42 | 3 | 0% | not ready |
| ModelInfo.cpp | CModelInfo::Initialise | 15 | 21 | 0 | 42% | not ready |
| ModelInfo.cpp | CModelInfo::RemoveColModelsFromOtherLevels | 6 | 0 | 0 | 100% | ready |
| ModelInfo.cpp | CModelInfo::ReInit2dEffects | 0 | 0 | 5 | 0% | too few |
| ModelInfo.cpp | CModelInfo::ConstructMloClumps | 1 | 2 | 1 | 33% | too few |
| ModelInfo.cpp | CModelInfo::GetModelInfo | 3 | 0 | 0 | 100% | too few |
| ModelInfo.cpp | CModelInfo::IsBikeModel | 1 | 1 | 0 | 50% | too few |
| ModelInfo.cpp | CModelInfo::IsBoatModel | 1 | 1 | 0 | 50% | too few |
| ModelInfo.cpp | CModelInfo::AddSimpleModel | 0 | 1 | 0 | 0% | too few |
| ModelInfo.cpp | CModelInfo::AddTimeModel | 0 | 1 | 0 | 0% | too few |
| PedModelInfo.cpp | CPedModelInfo::SetClump | 2 | 4 | 0 | 33% | not ready |
| PedModelInfo.cpp | CPedModelInfo::CreateHitColModel | 2 | 1 | 0 | 67% | too few |
| PedModelInfo.cpp | CPedModelInfo::SetLowDetailClump | 2 | 1 | 0 | 67% | too few |
| PedModelInfo.cpp | CPedModelInfo::AnimatePedColModel | 3 | 0 | 0 | 100% | too few |
| PedModelInfo.cpp | CPedModelInfo::findLimbsCb | 0 | 0 | 3 | 0% | too few |
| PedModelInfo.cpp | CPedModelInfo::AnimatePedColModelSkinned | 0 | 0 | 2 | 0% | too few |
| PedModelInfo.cpp | FindPedFrameFromNameCB | 0 | 2 | 0 | 0% | too few |
| PedModelInfo.cpp | CountAtomicsCB | 0 | 1 | 0 | 0% | too few |
| PedModelInfo.cpp | GetAtomicListCB | 1 | 0 | 0 | 100% | too few |
| PedModelInfo.cpp | CPedModelInfo::CreateHitColModelSkinned | 0 | 0 | 1 | 0% | too few |
| PedModelInfo.cpp | CPedModelInfo::DeleteRwObject | 0 | 1 | 0 | 0% | too few |
| SimpleModelInfo.cpp | CSimpleModelInfo::FindRelatedModel | 2 | 5 | 0 | 29% | not ready |
| SimpleModelInfo.cpp | CSimpleModelInfo::GetAtomicFromDistance | 4 | 2 | 0 | 67% | not ready |
| SimpleModelInfo.cpp | CSimpleModelInfo::SetupBigBuilding | 0 | 5 | 0 | 0% | not ready |
| SimpleModelInfo.cpp | CSimpleModelInfo::DeleteRwObject | 1 | 3 | 0 | 25% | too few |
| SimpleModelInfo.cpp | CSimpleModelInfo::GetLargestLodDistance | 4 | 0 | 0 | 100% | too few |
| SimpleModelInfo.cpp | CSimpleModelInfo::IncreaseAlpha | 1 | 1 | 0 | 50% | too few |
| SimpleModelInfo.cpp | CSimpleModelInfo::SetAtomic | 1 | 1 | 0 | 50% | too few |
| SimpleModelInfo.cpp | CSimpleModelInfo::GetLodDistance | 0 | 0 | 1 | 0% | too few |
| SimpleModelInfo.cpp | CSimpleModelInfo::GetNearDistance | 0 | 1 | 0 | 0% | too few |
| TimeModelInfo.cpp | CTimeModelInfo::FindOtherTimeModel | 2 | 2 | 0 | 50% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::LoadVehicleColours | 38 | 11 | 0 | 78% | careful |
| VehicleModelInfo.cpp | GetListOfComponentsNotUsedByRules | 7 | 3 | 4 | 70% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::ChooseVehicleColour | 8 | 4 | 0 | 67% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::PreprocessHierarchy | 7 | 5 | 0 | 58% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::GetEditableMaterialListCB | 1 | 8 | 0 | 11% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::AvoidSameVehicleColour | 6 | 2 | 0 | 75% | careful |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetVehicleColour | 2 | 5 | 0 | 29% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetClump | 5 | 2 | 0 | 71% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetEnvironmentMap | 3 | 4 | 0 | 43% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetAtomicRendererCB | 0 | 5 | 1 | 0% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::LoadEnvironmentMaps | 3 | 3 | 0 | 50% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetAtomicRendererCB_BigVehicle | 0 | 6 | 0 | 0% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::CreateInstance | 3 | 2 | 0 | 60% | not ready |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetAtomicRendererCB_Train | 0 | 3 | 2 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetAtomicRendererCB_Boat | 0 | 4 | 1 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::ChooseComponent | 4 | 0 | 0 | 100% | too few |
| VehicleModelInfo.cpp | IsValidCompRule | 4 | 0 | 0 | 100% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::CVehicleModelInfo | 2 | 2 | 0 | 50% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::DeleteVehicleColourTextures | 0 | 4 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::DeleteRwObject | 0 | 4 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors | 1 | 3 | 0 | 25% | too few |
| VehicleModelInfo.cpp | CreateCarColourTexture | 2 | 1 | 0 | 67% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetVehicleComponentFlags | 0 | 3 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::HasSpecularMaterialCB | 0 | 3 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::ShutdownEnvironmentMaps | 0 | 3 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CountCompsInRule | 0 | 3 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::ChooseSecondComponent | 1 | 2 | 0 | 33% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::FindEditableMaterialList | 3 | 0 | 0 | 100% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetAtomicRendererCB_Heli | 0 | 2 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetEnvironmentMapCB | 0 | 2 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::HideDamagedAtomicCB | 2 | 0 | 0 | 100% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::ClearAtomicFlagCB | 0 | 1 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::SetAtomicFlagCB | 0 | 1 | 0 | 0% | too few |
| VehicleModelInfo.cpp | CVehicleModelInfo::HasAlphaMaterialCB | 0 | 1 | 0 | 0% | too few |
| CutsceneHead.cpp | CCutsceneHead::ProcessControl | 1 | 1 | 5 | 50% | too few |
| CutsceneHead.cpp | CCutsceneHead::Render | 0 | 3 | 3 | 0% | too few |
| CutsceneHead.cpp | CCutsceneHead::PlayAnimation | 0 | 3 | 3 | 0% | too few |
| CutsceneHead.cpp | CCutsceneHead::CCutsceneHead | 0 | 0 | 1 | 0% | too few |
| CutsceneHead.cpp | CCutsceneHead::DeleteRwObject | 0 | 1 | 0 | 0% | too few |
| CutsceneHead.cpp | CCutsceneHead::CreateRwObject | 1 | 0 | 0 | 100% | too few |
| ObjectData.cpp | CObjectData::Initialise | 19 | 3 | 0 | 86% | careful |
| ObjectData.cpp | CObjectData::SetObjectData | 2 | 1 | 0 | 67% | too few |
| PedChat.cpp | CPed::Say | 18 | 4 | 0 | 82% | careful |
| PedChat.cpp | CPed::ServiceTalking | 12 | 0 | 0 | 100% | ready |
| PedChat.cpp | CPed::ServiceTalkingWhenDead | 1 | 0 | 0 | 100% | too few |
| PedFight.cpp | CPed::CollideWithPed | 50 | 25 | 39 | 67% | not ready |
| PedFight.cpp | CPed::Fight | 35 | 39 | 30 | 47% | not ready |
| PedFight.cpp | CPed::Attack | 45 | 36 | 21 | 56% | not ready |
| PedFight.cpp | CPed::KillPedWithCar | 36 | 35 | 23 | 51% | not ready |
| PedFight.cpp | CPed::InflictDamage | 28 | 35 | 19 | 44% | not ready |
| PedFight.cpp | CPed::FightStrike | 24 | 29 | 10 | 45% | not ready |
| PedFight.cpp | CPed::InvestigateEvent | 23 | 14 | 23 | 62% | not ready |
| PedFight.cpp | CPed::SetAttack | 24 | 22 | 10 | 52% | not ready |
| PedFight.cpp | CPed::StartFightDefend | 18 | 14 | 16 | 56% | not ready |
| PedFight.cpp | CPed::SpawnFlyingComponent | 14 | 7 | 2 | 67% | not ready |
| PedFight.cpp | CPed::LoadFightData | 7 | 13 | 0 | 35% | not ready |
| PedFight.cpp | CheckForPedsOnGroundToAttack | 6 | 8 | 3 | 43% | not ready |
| PedFight.cpp | CPed::PlayHitSound | 10 | 4 | 2 | 71% | not ready |
| PedFight.cpp | CPed::StartFightAttack | 9 | 6 | 1 | 60% | not ready |
| PedFight.cpp | CPed::PlacePedOnDryLand | 6 | 5 | 2 | 55% | not ready |
| PedFight.cpp | CPed::SetPointGunAt | 11 | 0 | 0 | 100% | ready |
| PedFight.cpp | CPed::ApplyHeadShot | 0 | 0 | 10 | 0% | too few |
| PedFight.cpp | CPed::CheckForPointBlankPeds | 8 | 1 | 0 | 89% | careful |
| PedFight.cpp | CPed::ClearInvestigateEvent | 1 | 6 | 1 | 14% | not ready |
| PedFight.cpp | CPed::ClearAttack | 5 | 1 | 1 | 83% | careful |
| PedFight.cpp | CPed::SetInvestigateEvent | 5 | 1 | 0 | 83% | careful |
| PedFight.cpp | CPed::ClearPointGunAt | 2 | 1 | 3 | 67% | too few |
| PedFight.cpp | CPed::FinishedAttackCB | 2 | 3 | 1 | 40% | not ready |
| PedFight.cpp | CPed::RemoveBodyPart | 5 | 0 | 0 | 100% | ready |
| PedFight.cpp | CPed::PointGunAt | 5 | 0 | 0 | 100% | ready |
| PedFight.cpp | CPed::IsPedHeadAbovePos | 2 | 1 | 0 | 67% | too few |
| PedFight.cpp | CPed::ClearAttackByRemovingAnim | 0 | 1 | 2 | 0% | too few |
| PedFight.cpp | CPed::EndFight | 2 | 0 | 0 | 100% | too few |
| PedFight.cpp | CloneAtomicToFrameCB | 0 | 1 | 0 | 0% | too few |
| PedFight.cpp | CPed::FinishFightMoveCB | 1 | 0 | 0 | 100% | too few |
| PedIK.cpp | CPedIK::RotateTorso | 27 | 3 | 12 | 90% | ready |
| PedIK.cpp | CPedIK::MoveLimb | 17 | 5 | 0 | 77% | careful |
| PedIK.cpp | CPedIK::LookInDirection | 7 | 4 | 8 | 64% | not ready |
| PedIK.cpp | CPedIK::PointGunInDirection | 6 | 4 | 1 | 60% | not ready |
| PedIK.cpp | CPedIK::PointGunInDirectionUsingArm | 9 | 0 | 1 | 100% | ready |
| PedIK.cpp | CPedIK::RestoreLookAt | 0 | 7 | 3 | 0% | not ready |
| PedIK.cpp | CPedIK::ExtractYawAndPitchLocal | 0 | 6 | 0 | 0% | not ready |
| PedIK.cpp | CPedIK::ExtractYawAndPitchWorld | 4 | 2 | 0 | 67% | not ready |
| PedIK.cpp | CPedIK::RestoreGunPosn | 0 | 2 | 0 | 0% | too few |
| PedIK.cpp | CPedIK::ExtractYawAndPitchLocalSkinned | 0 | 0 | 2 | 0% | too few |
| PedType.cpp | CPedType::LoadPedData | 31 | 12 | 0 | 72% | not ready |
| PedType.cpp | CPedType::FindPedFlag | 7 | 19 | 0 | 27% | not ready |
| PedType.cpp | CPedStats::LoadPedStats | 15 | 6 | 0 | 71% | not ready |
| PedType.cpp | CPedType::FindPedType | 20 | 1 | 0 | 95% | ready |
| PedType.cpp | CPedType::Save | 0 | 0 | 4 | 0% | too few |
| PedType.cpp | CPedType::Load | 0 | 0 | 4 | 0% | too few |
| PedType.cpp | CPedType::Initialise | 3 | 1 | 0 | 75% | too few |
| PedType.cpp | CPedStats::Initialise | 3 | 1 | 0 | 75% | too few |
| PedType.cpp | CPedType::Shutdown | 0 | 3 | 0 | 0% | too few |
| PedType.cpp | CPedStats::Shutdown | 0 | 3 | 0 | 0% | too few |
| PedType.cpp | CPedStats::GetPedStatType | 2 | 1 | 0 | 67% | too few |
| PlayerPed.cpp | CPlayerPed::ProcessControl | 43 | 20 | 17 | 68% | not ready |
| PlayerPed.cpp | CPlayerPed::SetRealMoveAnim | 35 | 29 | 4 | 55% | not ready |
| PlayerPed.cpp | CPlayerPed::ProcessPlayerWeapon | 22 | 7 | 34 | 76% | careful |
| PlayerPed.cpp | CPlayerPed::PlayerControlZelda | 22 | 11 | 4 | 67% | not ready |
| PlayerPed.cpp | CPlayerPed::ProcessWeaponSwitch | 22 | 2 | 11 | 92% | ready |
| PlayerPed.cpp | CPlayerPed::KeepAreaAroundPlayerClear | 0 | 0 | 24 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::PlayerControl1stPersonRunAround | 8 | 2 | 11 | 80% | careful |
| PlayerPed.cpp | CPlayerPed::FindWeaponLockOnTarget | 1 | 4 | 8 | 20% | not ready |
| PlayerPed.cpp | CPlayerPed::ProcessAnimGroups | 10 | 1 | 0 | 91% | ready |
| PlayerPed.cpp | CPlayerPed::PlayerControlFighter | 6 | 4 | 1 | 60% | not ready |
| PlayerPed.cpp | CPlayerPed::EvaluateNeighbouringTarget | 0 | 0 | 11 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::FindNextWeaponLockOnTarget | 0 | 0 | 11 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::DoWeaponSmoothSpray | 7 | 3 | 0 | 70% | not ready |
| PlayerPed.cpp | CPlayerPed::PlayerControlSniper | 2 | 7 | 0 | 22% | not ready |
| PlayerPed.cpp | CPlayerPed::PlayerControlM16 | 0 | 0 | 9 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::RunningLand | 5 | 3 | 0 | 62% | not ready |
| PlayerPed.cpp | CPlayerPed::CPlayerPed | 4 | 4 | 0 | 50% | not ready |
| PlayerPed.cpp | CPlayerPed::SetInitialState | 3 | 4 | 1 | 43% | not ready |
| PlayerPed.cpp | CPlayerPed::EvaluateTarget | 0 | 0 | 8 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::UseSprintEnergy | 0 | 6 | 2 | 0% | not ready |
| PlayerPed.cpp | CPlayerPed::MakeChangesForNewWeapon | 2 | 2 | 3 | 50% | too few |
| PlayerPed.cpp | CPlayerPed::DoesTargetHaveToBeBroken | 0 | 0 | 7 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::AnnoyPlayerPed | 1 | 5 | 0 | 17% | not ready |
| PlayerPed.cpp | CPlayerPed::ClearWeaponTarget | 1 | 4 | 0 | 20% | not ready |
| PlayerPed.cpp | CPlayerPed::RestoreSprintEnergy | 0 | 4 | 0 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::Load | 0 | 0 | 4 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::Save | 0 | 0 | 4 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::SetupPlayerPed | 0 | 3 | 0 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::MakeObjectTargettable | 0 | 2 | 0 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::ClearAdrenaline | 0 | 1 | 1 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::IsThisPedAttackingPlayer | 0 | 0 | 2 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::DoStuffToGoOnFire | 0 | 0 | 2 | 0% | too few |
| PlayerPed.cpp | CPlayerPed::SetWantedLevel | 1 | 0 | 0 | 100% | too few |
| PlayerPed.cpp | CPlayerPed::GetPlayerInfoForThisPlayerPed | 1 | 0 | 0 | 100% | too few |
| PlayerPed.cpp | CPlayerPed::ReApplyMoveAnims | 1 | 0 | 0 | 100% | too few |
| PlayerPed.cpp | CPlayerPed::SetWantedLevelNoDrop | 1 | 0 | 0 | 100% | too few |
| PlayerPed.cpp | CPlayerPed::DeactivatePlayerPed | 1 | 0 | 0 | 100% | too few |
| PlayerPed.cpp | CPlayerPed::ReactivatePlayerPed | 1 | 0 | 0 | 100% | too few |
| Clouds.cpp | CClouds::Render | 145 | 9 | 17 | 94% | ready |
| Clouds.cpp | CClouds::RenderBackground | 63 | 4 | 0 | 94% | ready |
| Clouds.cpp | CClouds::Update | 7 | 1 | 0 | 88% | careful |
| Clouds.cpp | CClouds::RenderHorizon | 4 | 1 | 0 | 80% | careful |
| Clouds.cpp | CClouds::Init | 1 | 2 | 0 | 33% | too few |
| Clouds.cpp | UseDarkBackground | 1 | 1 | 0 | 50% | too few |
| Draw.cpp | CDraw::ConvertFOV | 6 | 0 | 0 | 100% | ready |
| Draw.cpp | CDraw::ScaleY | 0 | 1 | 0 | 0% | too few |
| Particle.cpp | CParticle::Update | 57 | 18 | 23 | 76% | careful |
| Particle.cpp | CParticle::Render | 64 | 12 | 5 | 84% | careful |
| Particle.cpp | CParticle::AddParticle | 52 | 4 | 4 | 93% | ready |
| Particle.cpp | CParticle::Initialise | 15 | 11 | 0 | 58% | not ready |
| Particle.cpp | CParticle::Shutdown | 0 | 13 | 0 | 0% | not ready |
| Particle.cpp | CParticle::AddJetExplosion | 0 | 0 | 6 | 0% | too few |
| Particle.cpp | CEntity::AddSteamsFromGround | 4 | 0 | 0 | 100% | too few |
| Particle.cpp | CParticle::ReloadConfig | 3 | 0 | 0 | 100% | too few |
| Particle.cpp | CParticle::AddYardieDoorSmoke | 0 | 0 | 3 | 0% | too few |
| Particle.cpp | CParticle::RemovePSystem | 0 | 0 | 1 | 0% | too few |
| ParticleMgr.cpp | cParticleSystemMgr::LoadParticleData | 11 | 1 | 0 | 92% | ready |
| ParticleMgr.cpp | cParticleSystemMgr::Initialise | 2 | 2 | 0 | 50% | too few |
| PointLights.cpp | CPointLights::RenderFogEffect | 74 | 28 | 0 | 73% | not ready |
| PointLights.cpp | CPointLights::GenerateLightsAffectingObject | 2 | 27 | 0 | 7% | not ready |
| PointLights.cpp | CPointLights::AddLight | 1 | 7 | 0 | 12% | not ready |
| PointLights.cpp | CPointLights::RemoveLightsAffectingObject | 0 | 1 | 0 | 0% | too few |
| Renderer.cpp | CRenderer::ScanSectorPoly | 53 | 24 | 0 | 69% | not ready |
| Renderer.cpp | CRenderer::ScanWorld | 30 | 21 | 8 | 59% | not ready |
| Renderer.cpp | CRenderer::RequestObjectsInFrustum | 0 | 0 | 42 | 0% | too few |
| Renderer.cpp | CRenderer::ScanSectorList | 17 | 16 | 1 | 52% | not ready |
| Renderer.cpp | CRenderer::ScanSectorList_Priority | 17 | 13 | 1 | 57% | not ready |
| Renderer.cpp | CRenderer::PreRender | 10 | 2 | 8 | 83% | careful |
| Renderer.cpp | CRenderer::ScanSectorList_Subway | 0 | 0 | 19 | 0% | too few |
| Renderer.cpp | CRenderer::SetupEntityVisibility | 10 | 5 | 2 | 67% | not ready |
| Renderer.cpp | CRenderer::RenderWorld | 0 | 0 | 14 | 0% | too few |
| Renderer.cpp | CRenderer::SetupBigBuildingVisibility | 4 | 8 | 1 | 33% | not ready |
| Renderer.cpp | CRenderer::RenderOneNonRoad | 3 | 9 | 1 | 25% | not ready |
| Renderer.cpp | LimitFrustumVector | 7 | 5 | 0 | 58% | not ready |
| Renderer.cpp | SetStencilState | 0 | 0 | 12 | 0% | too few |
| Renderer.cpp | CRenderer::RenderCollisionLines | 0 | 0 | 10 | 0% | too few |
| Renderer.cpp | CRenderer::RenderOneBuilding | 0 | 0 | 9 | 0% | too few |
| Renderer.cpp | CRenderer::RenderRoads | 2 | 4 | 2 | 33% | not ready |
| Renderer.cpp | CRenderer::RenderWater | 0 | 0 | 8 | 0% | too few |
| Renderer.cpp | CPed::SetupLighting | 1 | 3 | 3 | 25% | too few |
| Renderer.cpp | CRenderer::RenderEverythingBarRoads | 3 | 3 | 1 | 50% | not ready |
| Renderer.cpp | CRenderer::IsEntityCullZoneVisible | 0 | 5 | 1 | 0% | not ready |
| Renderer.cpp | CRenderer::ConstructRenderList | 2 | 4 | 0 | 33% | not ready |
| Renderer.cpp | CRenderer::ScanBigBuildingList | 0 | 6 | 0 | 0% | not ready |
| Renderer.cpp | CRenderer::ScanSectorList_RequestModels | 0 | 0 | 5 | 0% | too few |
| Renderer.cpp | CRenderer::RenderVehicles | 0 | 0 | 5 | 0% | too few |
| Renderer.cpp | CRenderer::SortBIGBuildings | 2 | 2 | 0 | 50% | too few |
| Renderer.cpp | CRenderer::RenderPeds | 0 | 0 | 4 | 0% | too few |
| Renderer.cpp | CRenderer::Init | 1 | 2 | 0 | 33% | too few |
| Renderer.cpp | CRenderer::InsertEntityIntoList | 1 | 0 | 2 | 100% | too few |
| Renderer.cpp | CRenderer::RemoveVehiclePedLights | 0 | 2 | 1 | 0% | too few |
| Renderer.cpp | CalcNewDelta | 3 | 0 | 0 | 100% | too few |
| Renderer.cpp | CRenderer::RenderFadingInEntities | 1 | 2 | 0 | 33% | too few |
| Renderer.cpp | CRenderer::RenderOneRoad | 0 | 2 | 1 | 0% | too few |
| Renderer.cpp | CRenderer::ClearForFrame | 0 | 0 | 2 | 0% | too few |
| Renderer.cpp | CEntity::SetupLighting | 0 | 2 | 0 | 0% | too few |
| Renderer.cpp | CRenderer::RenderBoats | 1 | 1 | 0 | 50% | too few |
| Renderer.cpp | CRenderer::RenderVehiclesButNotBoats | 1 | 0 | 1 | 100% | too few |
| Renderer.cpp | CRenderer::Shutdown | 0 | 2 | 0 | 0% | too few |
| Renderer.cpp | CRenderer::RenderFirstPersonVehicle | 0 | 0 | 1 | 0% | too few |
| Renderer.cpp | CPed::RemoveLighting | 0 | 1 | 0 | 0% | too few |
| Renderer.cpp | CRenderer::SortBIGBuildingsForSectorList | 0 | 0 | 1 | 0% | too few |
| Rubbish.cpp | CRubbish::Update | 50 | 36 | 0 | 58% | not ready |
| Rubbish.cpp | CRubbish::Render | 5 | 73 | 0 | 6% | not ready |
| Rubbish.cpp | CRubbish::StirUp | 29 | 20 | 0 | 59% | not ready |
| Rubbish.cpp | CRubbish::Init | 9 | 13 | 0 | 41% | not ready |
| Shadows.cpp | CShadows::CastShadowEntity | 18 | 338 | 0 | 5% | not ready |
| Shadows.cpp | CShadows::RenderExtraPlayerShadows | 4 | 63 | 11 | 6% | not ready |
| Shadows.cpp | CShadows::StoreShadowForCar | 0 | 41 | 0 | 0% | not ready |
| Shadows.cpp | CShadows::StoreStaticShadow | 3 | 33 | 3 | 8% | not ready |
| Shadows.cpp | CShadows::RenderStaticShadows | 6 | 28 | 0 | 18% | not ready |
| Shadows.cpp | CShadows::StoreShadowForPole | 0 | 30 | 0 | 0% | not ready |
| Shadows.cpp | CShadows::RenderStoredShadows | 8 | 21 | 0 | 28% | not ready |
| Shadows.cpp | CShadows::UpdatePermanentShadows | 1 | 20 | 0 | 5% | not ready |
| Shadows.cpp | CShadows::StoreCarLightShadow | 0 | 19 | 0 | 0% | not ready |
| Shadows.cpp | CShadows::CastShadowSectorList | 0 | 17 | 0 | 0% | not ready |
| Shadows.cpp | CShadows::GeneratePolysForStaticShadow | 2 | 13 | 0 | 13% | not ready |
| Shadows.cpp | CShadows::StoreShadowForPedObject | 0 | 12 | 0 | 0% | not ready |
| Shadows.cpp | CShadows::CalcPedShadowValues | 0 | 12 | 0 | 0% | not ready |
| Shadows.cpp | CShadows::StoreShadowToBeRendered | 1 | 0 | 6 | 100% | too few |
| Shadows.cpp | CShadows::Init | 4 | 3 | 0 | 57% | not ready |
| Shadows.cpp | CShadows::UpdateStaticShadows | 1 | 4 | 0 | 20% | not ready |
| Shadows.cpp | CShadows::StoreShadowForPed | 0 | 4 | 0 | 0% | too few |
| Shadows.cpp | CShadows::AddPermanentShadow | 1 | 1 | 0 | 50% | too few |
| Shadows.cpp | CShadows::RenderIndicatorShadow | 0 | 1 | 0 | 0% | too few |
| Shadows.cpp | CShadows::TidyUpShadows | 1 | 0 | 0 | 100% | too few |
| Skidmarks.cpp | CSkidmarks::Init | 3 | 41 | 0 | 7% | not ready |
| Skidmarks.cpp | CSkidmarks::Render | 6 | 34 | 2 | 15% | not ready |
| Skidmarks.cpp | CSkidmarks::RegisterOne | 5 | 29 | 2 | 15% | not ready |
| Skidmarks.cpp | CSkidmarks::Update | 1 | 12 | 0 | 8% | not ready |
| Skidmarks.cpp | CSkidmarks::Clear | 0 | 0 | 3 | 0% | too few |
| SpecialFX.cpp | C3dMarkers::PlaceMarker | 5 | 69 | 38 | 7% | not ready |
| SpecialFX.cpp | CBrightLights::Render | 13 | 52 | 24 | 20% | not ready |
| SpecialFX.cpp | CShinyTexts::Render | 2 | 49 | 2 | 4% | not ready |
| SpecialFX.cpp | CSpecialFX::Init | 0 | 32 | 0 | 0% | not ready |
| SpecialFX.cpp | CBulletTraces::Render | 1 | 30 | 0 | 3% | not ready |
| SpecialFX.cpp | CSpecialParticleStuff::CreateFoamAroundObject | 0 | 0 | 28 | 0% | too few |
| SpecialFX.cpp | CRegisteredMotionBlurStreak::Render | 1 | 25 | 0 | 4% | not ready |
| SpecialFX.cpp | CMoneyMessage::Render | 0 | 0 | 19 | 0% | too few |
| SpecialFX.cpp | CSpecialParticleStuff::UpdateBoatFoamAnimation | 0 | 0 | 17 | 0% | too few |
| SpecialFX.cpp | CShinyTexts::RegisterOne | 0 | 11 | 0 | 0% | not ready |
| SpecialFX.cpp | CBulletTrace::Update | 1 | 9 | 0 | 10% | not ready |
| SpecialFX.cpp | C3dMarkers::Render | 1 | 8 | 0 | 11% | not ready |
| SpecialFX.cpp | CMotionBlurStreaks::RegisterStreak | 2 | 6 | 0 | 25% | not ready |
| SpecialFX.cpp | C3dMarker::Render | 0 | 8 | 0 | 0% | not ready |
| SpecialFX.cpp | C3dMarkers::Shutdown | 0 | 7 | 0 | 0% | not ready |
| SpecialFX.cpp | C3dMarkers::Init | 2 | 5 | 0 | 29% | not ready |
| SpecialFX.cpp | CMoneyMessages::RegisterOne | 0 | 0 | 7 | 0% | too few |
| SpecialFX.cpp | CBulletTraces::AddTrace | 2 | 4 | 0 | 33% | not ready |
| SpecialFX.cpp | CSpecialFX::Render | 1 | 5 | 0 | 17% | not ready |
| SpecialFX.cpp | CMotionBlurStreaks::Render | 1 | 4 | 0 | 20% | not ready |
| SpecialFX.cpp | CMotionBlurStreaks::Update | 2 | 3 | 0 | 40% | not ready |
| SpecialFX.cpp | CMoneyMessages::Render | 1 | 3 | 1 | 25% | too few |
| SpecialFX.cpp | CRegisteredMotionBlurStreak::Update | 0 | 5 | 0 | 0% | not ready |
| SpecialFX.cpp | CBulletTraces::Update | 2 | 2 | 0 | 50% | too few |
| SpecialFX.cpp | CSpecialFX::Update | 0 | 3 | 1 | 0% | too few |
| SpecialFX.cpp | C3dMarker::AddMarker | 1 | 2 | 0 | 33% | too few |
| SpecialFX.cpp | CBulletTraces::Init | 1 | 2 | 0 | 33% | too few |
| SpecialFX.cpp | CMotionBlurStreaks::Init | 1 | 2 | 0 | 33% | too few |
| SpecialFX.cpp | CBrightLights::RegisterOne | 3 | 0 | 0 | 100% | too few |
| SpecialFX.cpp | CMoneyMessages::Init | 1 | 2 | 0 | 33% | too few |
| SpecialFX.cpp | LookForBatCB | 0 | 0 | 2 | 0% | too few |
| SpecialFX.cpp | CBrightLights::RenderOutGeometryBuffer | 0 | 2 | 0 | 0% | too few |
| SpecialFX.cpp | C3dMarkers::PlaceMarkerSet | 0 | 2 | 0 | 0% | too few |
| SpecialFX.cpp | CShinyTexts::RenderOutGeometryBuffer | 0 | 2 | 0 | 0% | too few |
| SpecialFX.cpp | CSpecialFX::Shutdown | 0 | 1 | 0 | 0% | too few |
| Sprite2d.cpp | CSprite2d::SetVertices | 134 | 44 | 0 | 75% | careful |
| Sprite2d.cpp | CSprite2d::SetMaskVertices | 11 | 3 | 0 | 79% | careful |
| Sprite2d.cpp | CSprite2d::Draw | 4 | 4 | 3 | 50% | not ready |
| Sprite2d.cpp | CSprite2d::AddSpriteToBank | 9 | 0 | 0 | 100% | ready |
| Sprite2d.cpp | CSprite2d::InitPerFrame | 2 | 4 | 0 | 33% | not ready |
| Sprite2d.cpp | CSprite2d::DrawRect | 2 | 1 | 0 | 67% | too few |
| Sprite2d.cpp | CSprite2d::GetBank | 3 | 0 | 0 | 100% | too few |
| Sprite2d.cpp | CSprite2d::DrawBank | 3 | 0 | 0 | 100% | too few |
| Sprite2d.cpp | CSprite2d::DrawRectXLU | 2 | 0 | 0 | 100% | too few |
| Sprite2d.cpp | CSprite2d::Draw2DPolygon | 1 | 1 | 0 | 50% | too few |
| Sprite2d.cpp | CSprite2d::SetTexture | 0 | 2 | 0 | 0% | too few |
| Sprite2d.cpp | CSprite2d::SetRecipNearClip | 1 | 0 | 0 | 100% | too few |
| Timecycle.cpp | CTimeCycle::Update | 21 | 12 | 0 | 64% | not ready |
| Timecycle.cpp | CTimeCycle::Initialise | 15 | 1 | 0 | 94% | ready |
| WaterCannon.cpp | CWaterCannon::Render | 2 | 43 | 0 | 4% | not ready |
| WaterCannon.cpp | CWaterCannon::PushPeds | 2 | 16 | 16 | 11% | not ready |
| WaterCannon.cpp | CWaterCannons::UpdateOne | 10 | 4 | 1 | 71% | not ready |
| WaterCannon.cpp | CWaterCannon::Update_OncePerFrame | 6 | 7 | 0 | 46% | not ready |
| WaterCannon.cpp | CWaterCannon::Init | 1 | 10 | 0 | 9% | not ready |
| WaterCannon.cpp | CWaterCannons::Render | 3 | 2 | 0 | 60% | not ready |
| WaterCannon.cpp | CWaterCannons::Update | 3 | 2 | 0 | 60% | not ready |
| WaterCannon.cpp | CWaterCannons::Init | 1 | 3 | 0 | 25% | too few |
| WaterLevel.cpp | CWaterLevel::RenderWater | 54 | 189 | 0 | 22% | not ready |
| WaterLevel.cpp | CWaterLevel::Initialise | 2 | 8 | 67 | 20% | not ready |
| WaterLevel.cpp | CWaterLevel::RenderOneWavySector | 24 | 48 | 0 | 33% | not ready |
| WaterLevel.cpp | CWaterLevel::CreateWavyAtomic | 50 | 16 | 0 | 76% | careful |
| WaterLevel.cpp | CWaterLevel::AllocateBoatWakeArray | 41 | 23 | 0 | 64% | not ready |
| WaterLevel.cpp | CWaterLevel::RenderOneFlatSmallWaterPoly | 3 | 54 | 0 | 5% | not ready |
| WaterLevel.cpp | CWaterLevel::RenderOneFlatHugeWaterPoly | 4 | 50 | 0 | 7% | not ready |
| WaterLevel.cpp | CWaterLevel::RenderOneFlatExtraHugeWaterPoly | 4 | 49 | 0 | 8% | not ready |
| WaterLevel.cpp | CWaterLevel::RenderOneFlatLargeWaterPoly | 3 | 48 | 0 | 6% | not ready |
| WaterLevel.cpp | CWaterLevel::RemoveIsolatedWater | 0 | 0 | 22 | 0% | too few |
| WaterLevel.cpp | CWaterLevel::WaterLevelAccordingToRectangles | 0 | 0 | 13 | 0% | too few |
| WaterLevel.cpp | CWaterLevel::GetWaterLevel | 0 | 12 | 0 | 0% | not ready |
| WaterLevel.cpp | CWaterLevel::CalcDistanceToWater | 2 | 7 | 0 | 22% | not ready |
| WaterLevel.cpp | _GetCamBounds | 0 | 8 | 0 | 0% | not ready |
| WaterLevel.cpp | _GetWaterDrawDist | 1 | 7 | 0 | 12% | not ready |
| WaterLevel.cpp | CWaterLevel::TestVisibilityForFineWaterBlocks | 0 | 0 | 3 | 0% | too few |
| WaterLevel.cpp | CWaterLevel::Shutdown | 0 | 2 | 0 | 0% | too few |
| WaterLevel.cpp | CWaterLevel::FreeBoatWakeArray | 1 | 0 | 0 | 100% | too few |
| WaterLevel.cpp | CWaterLevel::RenderAndEmptyRenderBuffer | 0 | 1 | 0 | 0% | too few |
| WaterLevel.cpp | CWaterLevel::AddWaterLevel | 0 | 0 | 1 | 0% | too few |
| WaterLevel.cpp | SectorRadius | 1 | 0 | 0 | 100% | too few |
| Weather.cpp | RenderOneRainStreak | 2 | 107 | 0 | 2% | not ready |
| Weather.cpp | CWeather::AddRain | 57 | 6 | 3 | 90% | ready |
| Weather.cpp | CWeather::Update | 33 | 22 | 11 | 60% | not ready |
| Weather.cpp | CWeather::RenderRainStreaks | 9 | 20 | 0 | 31% | not ready |
| Weather.cpp | CWeather::Init | 0 | 3 | 0 | 0% | too few |
| ClumpRead.cpp | GeometryListStreamRead1 | 10 | 2 | 0 | 83% | careful |
| ClumpRead.cpp | RpClumpGtaStreamRead2 | 3 | 1 | 3 | 75% | too few |
| ClumpRead.cpp | GeometryListDeinitialize | 3 | 2 | 0 | 60% | not ready |
| ClumpRead.cpp | RpClumpGtaStreamRead1 | 2 | 1 | 1 | 67% | too few |
| ClumpRead.cpp | GeometryListStreamRead2 | 3 | 0 | 0 | 100% | too few |
| ClumpRead.cpp | ClumpAtomicStreamRead | 1 | 0 | 0 | 100% | too few |
| ClumpRead.cpp | RpClumpGtaCancelStream | 0 | 0 | 1 | 0% | too few |
| Lights.cpp | SetLightsWithTimeOfDayColour | 0 | 12 | 10 | 0% | not ready |
| Lights.cpp | AddAnExtraDirectionalLight | 1 | 11 | 0 | 8% | not ready |
| Lights.cpp | SetBrightMarkerColours | 0 | 9 | 0 | 0% | not ready |
| Lights.cpp | SetAmbientColoursToIndicateRoadGroup | 0 | 0 | 6 | 0% | too few |
| Lights.cpp | SetAmbientAndDirectionalColours | 0 | 0 | 6 | 0% | too few |
| Lights.cpp | LightsCreate | 2 | 1 | 0 | 67% | too few |
| Lights.cpp | LightsDestroy | 0 | 3 | 0 | 0% | too few |
| Lights.cpp | RemoveExtraDirectionalLights | 3 | 0 | 0 | 100% | too few |
| Lights.cpp | SetFlashyColours | 0 | 0 | 2 | 0% | too few |
| Lights.cpp | SetFlashyColours_Mild | 0 | 0 | 2 | 0% | too few |
| NodeName.cpp | NodeNameConstructor | 0 | 2 | 0 | 0% | too few |
| NodeName.cpp | GetFrameNodeName | 1 | 1 | 0 | 50% | too few |
| NodeName.cpp | NodeNamePluginAttach | 1 | 0 | 0 | 100% | too few |
| RwHelper.cpp | CameraSize | 5 | 3 | 1 | 62% | not ready |
| RwHelper.cpp | RenderSkeleton | 0 | 0 | 6 | 0% | too few |
| RwHelper.cpp | HAnimAnimationCreateForHierarchy | 1 | 4 | 0 | 20% | not ready |
| RwHelper.cpp | ConvertPlatformAtomic | 0 | 2 | 3 | 0% | too few |
| RwHelper.cpp | SkinGetBonePositionsToTable | 2 | 3 | 0 | 40% | not ready |
| RwHelper.cpp | DefinedState | 0 | 3 | 0 | 0% | too few |
| RwHelper.cpp | SetAlphaRef | 0 | 2 | 0 | 0% | too few |
| RwHelper.cpp | RestoreAlphaTest | 0 | 2 | 0 | 0% | too few |
| RwHelper.cpp | CameraDestroy | 0 | 2 | 0 | 0% | too few |
| RwHelper.cpp | SetAlphaTest | 0 | 2 | 0 | 0% | too few |
| RwHelper.cpp | ObrsPrintfString | 0 | 0 | 2 | 0% | too few |
| RwHelper.cpp | CameraCreate | 0 | 0 | 1 | 0% | too few |
| RwHelper.cpp | GetMatFXEffectMaterialCB | 0 | 0 | 1 | 0% | too few |
| RwHelper.cpp | switchPipes | 0 | 0 | 1 | 0% | too few |
| RwHelper.cpp | CreateDebugFont | 0 | 1 | 0 | 0% | too few |
| RwHelper.cpp | DestroyDebugFont | 0 | 1 | 0 | 0% | too few |
| RwHelper.cpp | attachPipe | 0 | 0 | 1 | 0% | too few |
| TxdStore.cpp | CTxdStore::GameShutdown | 3 | 2 | 0 | 60% | not ready |
| TxdStore.cpp | CTxdStore::RemoveRef | 1 | 2 | 0 | 33% | too few |
| TxdStore.cpp | CTxdStore::FindTxdSlot | 3 | 0 | 0 | 100% | too few |
| TxdStore.cpp | CTxdStore::LoadTxd | 0 | 1 | 0 | 0% | too few |
| TxdStore.cpp | CTxdStore::RemoveTxdSlot | 0 | 1 | 0 | 0% | too few |
| TxdStore.cpp | CTxdStore::AddRef | 1 | 0 | 0 | 100% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleHiDetailAlphaCB | 0 | 13 | 0 | 0% | not ready |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderTrainHiDetailAlphaCB | 0 | 12 | 0 | 0% | not ready |
| VisibilityPlugins.cpp | CVisibilityPlugins::GetDotProductWithCameraVector | 1 | 10 | 0 | 9% | not ready |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleHiDetailCB | 0 | 11 | 0 | 0% | not ready |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderTrainHiDetailCB | 0 | 0 | 11 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleLowDetailAlphaCB_BigVehicle | 0 | 0 | 10 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleLowDetailCB_BigVehicle | 0 | 0 | 9 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_BigVehicle | 0 | 0 | 8 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleHiDetailCB_BigVehicle | 0 | 0 | 7 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderFadingAtomic | 0 | 6 | 0 | 0% | not ready |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderFadingEntities | 2 | 4 | 0 | 33% | not ready |
| VisibilityPlugins.cpp | CVisibilityPlugins::SetRenderWareCamera | 0 | 6 | 0 | 0% | not ready |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderObjNormalAtomic | 0 | 0 | 6 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::SetClumpModelInfo | 0 | 4 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::Initialise | 4 | 0 | 0 | 100% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderPedCB | 0 | 0 | 4 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::Shutdown | 0 | 3 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderPedHiDetailCB | 0 | 3 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderWheelAtomicCB | 0 | 3 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleReallyLowDetailCB | 0 | 3 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderPedLowDetailCB | 0 | 3 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::InitAlphaEntityList | 1 | 1 | 0 | 50% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::PluginAttach | 2 | 0 | 0 | 100% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::VehicleVisibilityCB | 0 | 0 | 2 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleHiDetailCB_Boat | 0 | 2 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderVehicleReallyLowDetailCB_BigVehicle | 0 | 2 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::RenderAlphaAtomics | 1 | 0 | 0 | 100% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::SetAtomicModelInfo | 0 | 0 | 1 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::SetAtomicRenderCallback | 0 | 1 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::GetDistanceSquaredFromCamera | 0 | 1 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::InitAlphaAtomicList | 0 | 1 | 0 | 0% | too few |
| VisibilityPlugins.cpp | CVisibilityPlugins::FrustumSphereCB | 0 | 0 | 1 | 0% | too few |
| skeleton.cpp | RsEventHandler | 2 | 0 | 2 | 100% | too few |
| skeleton.cpp | RsRwInitialize | 3 | 0 | 0 | 100% | too few |
| skeleton.cpp | RsMouseSetPos | 0 | 1 | 0 | 0% | too few |
| skeleton.cpp | RsTerminate | 0 | 0 | 1 | 0% | too few |
| skeleton.cpp | RsCameraShowRaster | 0 | 1 | 0 | 0% | too few |
| Boat.cpp | CBoat::ProcessControl | 99 | 46 | 36 | 68% | not ready |
| Boat.cpp | CBoat::BlowUpCar | 0 | 0 | 20 | 0% | too few |
| Boat.cpp | CBoat::ProcessControlInputs | 15 | 3 | 0 | 83% | careful |
| Boat.cpp | CBoat::IsSectorAffectedByWake | 1 | 17 | 0 | 6% | not ready |
| Boat.cpp | CBoat::RenderWaterOutPolys | 0 | 12 | 4 | 0% | not ready |
| Boat.cpp | CBoat::ApplyWaterResistance | 12 | 4 | 0 | 75% | careful |
| Boat.cpp | CBoat::FillBoatList | 0 | 6 | 4 | 0% | not ready |
| Boat.cpp | CBoat::Render | 0 | 7 | 0 | 0% | not ready |
| Boat.cpp | CBoat::IsVertexAffectedByWake | 0 | 7 | 0 | 0% | not ready |
| Boat.cpp | CBoat::AddWakePoint | 0 | 6 | 0 | 0% | not ready |
| Boat.cpp | CBoat::Teleport | 0 | 0 | 6 | 0% | too few |
| Boat.cpp | CBoat::CBoat | 4 | 2 | 0 | 67% | not ready |
| Boat.cpp | CBoat::PruneWakeTrail | 0 | 5 | 0 | 0% | not ready |
| Boat.cpp | CBoat::SetModelIndex | 1 | 1 | 0 | 50% | too few |
| Boat.cpp | CBoat::Load | 0 | 0 | 2 | 0% | too few |
| Boat.cpp | CBoat::SetupModelNodes | 0 | 2 | 0 | 0% | too few |
| Boat.cpp | CBoat::Save | 0 | 0 | 2 | 0% | too few |
| DamageManager.cpp | CDamageManager::GetComponentGroup | 8 | 4 | 3 | 67% | not ready |
| DamageManager.cpp | CDamageManager::ApplyDamage | 7 | 3 | 0 | 70% | not ready |
| DamageManager.cpp | CDamageManager::ProgressEngineDamage | 5 | 4 | 0 | 56% | not ready |
| DamageManager.cpp | CDamageManager::FuckCarCompletely | 3 | 2 | 0 | 60% | not ready |
| DamageManager.cpp | CDamageManager::ProgressDoorDamage | 3 | 0 | 0 | 100% | too few |
| DamageManager.cpp | CDamageManager::ProgressPanelDamage | 3 | 0 | 0 | 100% | too few |
| DamageManager.cpp | CDamageManager::ProgressWheelDamage | 0 | 0 | 3 | 0% | too few |
| DamageManager.cpp | CDamageManager::SetEngineStatus | 1 | 1 | 0 | 50% | too few |
| DamageManager.cpp | CDamageManager::SetPanelStatus | 1 | 0 | 0 | 100% | too few |
| DamageManager.cpp | CDamageManager::GetPanelStatus | 1 | 0 | 0 | 100% | too few |
| DamageManager.cpp | CDamageManager::SetLightStatus | 1 | 0 | 0 | 100% | too few |
| DamageManager.cpp | CDamageManager::CDamageManager | 0 | 1 | 0 | 0% | too few |
| DamageManager.cpp | CDamageManager::GetLightStatus | 1 | 0 | 0 | 100% | too few |
| Floater.cpp | cBuoyancy::SimpleSumBuoyancyData | 14 | 3 | 0 | 82% | careful |
| Floater.cpp | cBuoyancy::PreCalcSetup | 3 | 14 | 0 | 18% | not ready |
| Floater.cpp | cBuoyancy::SimpleCalcBuoyancy | 2 | 8 | 0 | 20% | not ready |
| Floater.cpp | cBuoyancy::FindWaterLevel | 3 | 4 | 0 | 43% | not ready |
| Floater.cpp | cBuoyancy::ProcessBuoyancy | 2 | 1 | 0 | 67% | too few |
| Floater.cpp | cBuoyancy::CalcBuoyancyForce | 1 | 1 | 0 | 50% | too few |
| HandlingMgr.cpp | cHandlingDataMgr::ConvertDataToGameUnits | 22 | 5 | 0 | 81% | careful |
| HandlingMgr.cpp | cHandlingDataMgr::LoadHandlingData | 10 | 2 | 0 | 83% | careful |
| HandlingMgr.cpp | cHandlingDataMgr::FindExactWord | 3 | 1 | 0 | 75% | too few |
| HandlingMgr.cpp | cHandlingDataMgr::GetHandlingId | 3 | 1 | 0 | 75% | too few |
| HandlingMgr.cpp | cHandlingDataMgr::Initialise | 1 | 0 | 0 | 100% | too few |
| Plane.cpp | CPlane::ProcessControl | 114 | 59 | 77 | 66% | not ready |
| Plane.cpp | CPlane::UpdatePlanes | 18 | 3 | 20 | 86% | careful |
| Plane.cpp | CPlane::PreRender | 0 | 23 | 10 | 0% | not ready |
| Plane.cpp | CPlane::InitPlanes | 23 | 9 | 0 | 72% | not ready |
| Plane.cpp | CPlane::LoadPath | 15 | 3 | 0 | 83% | careful |
| Plane.cpp | CPlane::TestRocketCollision | 3 | 3 | 2 | 50% | not ready |
| Plane.cpp | CPlane::CreateDropOffCesna | 0 | 0 | 5 | 0% | too few |
| Plane.cpp | CPlane::CreateIncomingCesna | 0 | 0 | 5 | 0% | too few |
| Plane.cpp | CPlane::CPlane | 1 | 1 | 0 | 50% | too few |
| Plane.cpp | CPlane::DeleteRwObject | 0 | 2 | 0 | 0% | too few |
| Plane.cpp | CPlane::~CPlane | 0 | 1 | 0 | 0% | too few |
| Plane.cpp | CPlane::HasCesnaBeenDestroyed | 0 | 0 | 1 | 0% | too few |
| Plane.cpp | CPlane::HasDropOffCesnaBeenShotDown | 0 | 0 | 1 | 0% | too few |
| Plane.cpp | CPlane::SetModelIndex | 1 | 0 | 0 | 100% | too few |
| Plane.cpp | CPlane::Render | 0 | 1 | 0 | 0% | too few |
| Plane.cpp | CPlane::HasCesnaLanded | 0 | 0 | 1 | 0% | too few |
| Train.cpp | CTrain::ProcessControl | 44 | 56 | 6 | 44% | not ready |
| Train.cpp | CTrain::UpdateTrains | 53 | 6 | 0 | 90% | careful |
| Train.cpp | CTrain::ReadAndInterpretTrackFile | 39 | 2 | 0 | 95% | ready |
| Train.cpp | CTrain::PreRender | 0 | 25 | 10 | 0% | not ready |
| Train.cpp | CTrain::InitTrains | 17 | 12 | 0 | 59% | not ready |
| Train.cpp | ProcessTrainAnnouncements | 10 | 8 | 0 | 56% | not ready |
| Train.cpp | CTrain::AddPassenger | 0 | 0 | 8 | 0% | too few |
| Train.cpp | CTrain::OpenTrainDoor | 0 | 6 | 0 | 0% | not ready |
| Train.cpp | CTrain::SetModelIndex | 3 | 2 | 0 | 60% | not ready |
| Train.cpp | CTrain::TrainHitStuff | 0 | 4 | 0 | 0% | too few |
| Train.cpp | CTrain::CTrain | 1 | 3 | 0 | 25% | too few |
| Train.cpp | PlayAnnouncement | 0 | 1 | 0 | 0% | too few |
| Train.cpp | CTrain::Render | 0 | 1 | 0 | 0% | too few |
| Transmission.cpp | cTransmission::CalculateDriveAcceleration | 30 | 11 | 0 | 73% | not ready |
| Transmission.cpp | cTransmission::InitGearRatios | 13 | 1 | 0 | 93% | ready |
| Transmission.cpp | cTransmission::CalculateGearForSimpleCar | 4 | 4 | 0 | 50% | not ready |
| WeaponInfo.cpp | CWeaponInfo::LoadWeaponData | 17 | 5 | 0 | 77% | careful |
| WeaponInfo.cpp | CWeaponInfo::FindWeaponType | 3 | 1 | 0 | 75% | too few |
| WeaponInfo.cpp | CWeaponInfo::FindWeaponFireType | 3 | 1 | 0 | 75% | too few |
| WeaponInfo.cpp | CWeaponInfo::Initialise | 2 | 2 | 0 | 50% | too few |

## Operators

| Operator | Killed | Survived | No coverage | Covered score |
| --- | --- | --- | --- | --- |
| cxx_remove_void_call | 1310 | 1854 | 1227 | 41% |
| cxx_mul_to_div | 782 | 710 | 297 | 52% |
| cxx_add_to_sub | 605 | 831 | 306 | 42% |
| cxx_eq_to_ne | 888 | 523 | 311 | 63% |
| cxx_lt_to_ge | 776 | 420 | 257 | 65% |
| cxx_lt_to_le | 276 | 919 | 257 | 23% |
| cxx_post_inc_to_post_dec | 759 | 208 | 203 | 78% |
| cxx_sub_to_add | 491 | 392 | 223 | 56% |
| cxx_ne_to_eq | 373 | 287 | 136 | 57% |
| cxx_gt_to_le | 366 | 172 | 135 | 68% |
| cxx_gt_to_ge | 67 | 470 | 135 | 12% |
| cxx_div_to_mul | 258 | 210 | 84 | 55% |
| cxx_ge_to_lt | 130 | 100 | 68 | 57% |
| cxx_ge_to_gt | 34 | 194 | 68 | 15% |
| cxx_le_to_lt | 38 | 155 | 62 | 20% |
| cxx_le_to_gt | 128 | 63 | 62 | 67% |
| cxx_minus_to_noop | 89 | 45 | 24 | 66% |
| cxx_rem_to_div | 60 | 17 | 32 | 78% |
| cxx_pre_inc_to_pre_dec | 18 | 3 | 19 | 86% |

## Survivors (first 60)

- src/peds/PedType.cpp:166 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:64 CPedType::LoadPedData `<` -> `<=` (cxx_lt_to_le)
- src/peds/PedType.cpp:74 CPedType::LoadPedData `<=` -> `<` (cxx_le_to_lt)
- src/peds/PedType.cpp:265 CPedStats::LoadPedStats `<` -> `<=` (cxx_lt_to_le)
- src/peds/PedType.cpp:182 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:263 CPedStats::LoadPedStats `<` -> `<=` (cxx_lt_to_le)
- src/peds/PedType.cpp:177 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:115 CPedType::LoadPedData `/` -> `*` (cxx_div_to_mul)
- src/peds/PedType.cpp:170 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:174 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:179 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:86 CPedType::LoadPedData `<=` -> `<` (cxx_le_to_lt)
- src/peds/PedType.cpp:173 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:171 CPedType::FindPedFlag `==` -> `!=` (cxx_eq_to_ne)
- src/peds/PedType.cpp:38 CPedType::Shutdown `<` -> `>=` (cxx_lt_to_ge)
- src/audio/AudioCollision.cpp:340 cAudioManager::SetLoopingCollisionRequestedSfxFreqAndGetVol `<` -> `<=` (cxx_lt_to_le)
- src/audio/AudioCollision.cpp:195 cAudioManager::SetUpOneShotCollisionSound `<` -> `<=` (cxx_lt_to_le)
- src/audio/AudioCollision.cpp:19 cAudioManager::ReportCollision `<` -> `<=` (cxx_lt_to_le)
- src/audio/AudioCollision.cpp:20 cAudioManager::ReportCollision `<` -> `<=` (cxx_lt_to_le)
- src/audio/AudioCollision.cpp:131 cAudioManager::ServiceCollisions `SetUpLoopingCollisionSound(m_sCollisionManager.m_asCollision` -> `((void)0)` (cxx_remove_void_call)
- src/vehicles/HandlingMgr.cpp:104 cHandlingDataMgr::LoadHandlingData `+` -> `-` (cxx_add_to_sub)
- src/collision/TempColModels.cpp:180 CTempColModels::Initialise `++` -> `--` (cxx_post_inc_to_post_dec)
- src/vehicles/Transmission.cpp:67 cTransmission::CalculateDriveAcceleration `<` -> `<=` (cxx_lt_to_le)
- src/vehicles/Transmission.cpp:50 cTransmission::CalculateGearForSimpleCar `<` -> `<=` (cxx_lt_to_le)
- src/vehicles/Transmission.cpp:51 cTransmission::CalculateGearForSimpleCar `-` -> `+` (cxx_sub_to_add)
- src/audio/DMAudio.cpp:62 cDMAudio::DestroyAllGameCreatedEntities `AudioManager.DestroyAllGameCreatedEntities()` -> `((void)0)` (cxx_remove_void_call)
- src/audio/DMAudio.cpp:160 cDMAudio::SetDynamicAcousticModelingStatus `AudioManager.SetDynamicAcousticModelingStatus(status)` -> `((void)0)` (cxx_remove_void_call)
- src/collision/ColTriangle.cpp:35 CColTrianglePlane::Set `<` -> `<=` (cxx_lt_to_le)
- src/core/World.cpp:2051 CWorld::TriggerExplosionSectorList `>` -> `>=` (cxx_gt_to_ge)
- src/core/World.cpp:815 CWorld::FindObjectsOfTypeInRange `FindObjectsOfTypeInRangeSectorList(
				    modelId, pSecto` -> `((void)0)` (cxx_remove_void_call)
- src/core/World.cpp:537 CWorld::GetIsLineOfSightClear `>=` -> `>` (cxx_ge_to_gt)
- src/core/World.cpp:214 CWorld::ProcessLineOfSight `>=` -> `>` (cxx_ge_to_gt)
- src/core/World.cpp:957 CWorld::TestSphereAgainstSectorList `>` -> `>=` (cxx_gt_to_ge)
- src/core/World.cpp:230 CWorld::ProcessLineOfSight `>=` -> `>` (cxx_ge_to_gt)
- src/core/World.cpp:691 CWorld::FindObjectsInRange `<=` -> `>` (cxx_le_to_gt)
- src/core/World.cpp:134 CWorld::ClearExcitingStuffFromArea `<` -> `>=` (cxx_lt_to_ge)
- src/core/World.cpp:236 CWorld::ProcessLineOfSight `+` -> `-` (cxx_add_to_sub)
- src/core/World.cpp:248 CWorld::ProcessLineOfSight `>=` -> `<` (cxx_ge_to_lt)
- src/core/World.cpp:1542 CWorld::RemoveFallenCars `-` -> `+` (cxx_sub_to_add)
- src/core/Streaming.cpp:1427 CStreaming::StreamVehiclesAndPeds `RequestModel(MI_ENFORCER, STREAMFLAGS_DONT_REMOVE)` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:2633 CStreaming::DeleteRwObjectsInOverlapSectorList `e->DeleteRwObject()` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:1518 CStreaming::StreamZoneModels `!=` -> `==` (cxx_ne_to_eq)
- src/core/Streaming.cpp:2125 CStreaming::FlushChannels `==` -> `!=` (cxx_eq_to_ne)
- src/core/Streaming.cpp:859 CStreaming::RequestIslands `RequestModel(islandLODcomSub, BIGBUILDINGFLAGS)` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:2429 CStreaming::DeleteAllRwObjects `DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDIN` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:988 CStreaming::RemoveUnusedBuildings `!=` -> `==` (cxx_ne_to_eq)
- src/core/Streaming.cpp:2219 CStreaming::AddModelsToRequestList `>` -> `>=` (cxx_gt_to_ge)
- src/core/Streaming.cpp:1341 CStreaming::HaveAllBigBuildingsLoaded `!=` -> `==` (cxx_ne_to_eq)
- src/core/Streaming.cpp:1577 CStreaming::RemoveCurrentZonesModels `SetModelIsDeletable(MI_GANG01 + i*2)` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:1428 CStreaming::StreamVehiclesAndPeds `RequestModel(MI_SWAT, STREAMFLAGS_DONT_REMOVE)` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:1362 CStreaming::SetModelIsDeletable `==` -> `!=` (cxx_eq_to_ne)
- src/core/Streaming.cpp:1577 CStreaming::RemoveCurrentZonesModels `*` -> `/` (cxx_mul_to_div)
- src/core/Streaming.cpp:1554 CStreaming::StreamZoneModels `RequestModel(CGangs::GetGangInfo(i)->m_nVehicleMI, STREAMFLA` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:1339 CStreaming::HaveAllBigBuildingsLoaded `==` -> `!=` (cxx_eq_to_ne)
- src/core/Streaming.cpp:444 CStreaming::LoadCdDirectory `+` -> `-` (cxx_add_to_sub)
- src/core/Streaming.cpp:2339 CStreaming::DeleteFarAwayRwObjects `DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES` -> `((void)0)` (cxx_remove_void_call)
- src/core/Streaming.cpp:2101 CStreaming::LoadAllRequestedModels `<` -> `<=` (cxx_lt_to_le)
- src/core/Streaming.cpp:1543 CStreaming::StreamZoneModels `*` -> `/` (cxx_mul_to_div)
- src/core/Streaming.cpp:1517 CStreaming::StreamZoneModels `!=` -> `==` (cxx_ne_to_eq)
- src/core/Streaming.cpp:736 CStreaming::RequestModel `++` -> `--` (cxx_post_inc_to_post_dec)
