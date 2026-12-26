# Mutation results (Mull profile: cxx_default + cxx_remove_void_call)

| File | Killed | Survived | No coverage | Compile errors | Score | Covered score |
| --- | --- | --- | --- | --- | --- | --- |
| src/audio/AudioLogic.cpp | 77 | 1 | 0 | 0 | 98.7% | 98.7% |
| src/control/CarCtrl.cpp | 16 | 2 | 0 | 0 | 88.9% | 88.9% |
| src/control/TrafficLights.cpp | 0 | 1 | 0 | 0 | 0.0% | 0.0% |
| src/core/Cam.cpp | 4 | 1 | 0 | 0 | 80.0% | 80.0% |
| src/core/Frontend.cpp | 6 | 0 | 0 | 0 | 100.0% | 100.0% |
| src/peds/Ped.cpp | 23 | 7 | 0 | 0 | 76.7% | 76.7% |
| src/peds/PedAI.cpp | 6 | 2 | 0 | 0 | 75.0% | 75.0% |
| src/renderer/Coronas.cpp | 1 | 0 | 0 | 0 | 100.0% | 100.0% |
| src/renderer/Sprite.cpp | 4 | 1 | 0 | 0 | 80.0% | 80.0% |
| src/vehicles/Automobile.cpp | 21 | 2 | 0 | 0 | 91.3% | 91.3% |
| **all** | 158 | 17 | 0 | 0 | **90.3%** | **90.3%** |

## Functions (covered score; ImageMagick gate: ready >= 90%, careful 75-90%, not ready < 75%)

| File | Function | Killed | Survived | No coverage | Covered score | Verdict |
| --- | --- | --- | --- | --- | --- | --- |
| AudioLogic.cpp | cAudioManager::ProcessPedOneShots | 10 | 0 | 0 | 100% | ready |
| AudioLogic.cpp | cAudioManager::ProcessVehicleOneShots | 7 | 0 | 0 | 100% | ready |
| AudioLogic.cpp | cAudioManager::GetBlackFatFemaleTalkSfx | 4 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetBlackProjectMaleTalkSfx | 4 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetAsianTaxiDriverTalkSfx | 4 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetCasualMaleOldTalkSfx | 4 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetBlackFatMaleTalkSfx | 4 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetWhiteCasualFemaleTalkSfx | 4 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::ProcessPlayersVehicleEngine | 3 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetFemaleNo3TalkSfx | 3 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetGenericMaleTalkSfx | 3 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetCopTalkSfx | 3 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetGenericFemaleTalkSfx | 3 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::ProcessOneShotScriptObject | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::ProcessVehicleEngine | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetPlayerTalkSfx | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cPedComments::Add | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetBlackCasualFemaleTalkSfx | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::ProcessVehicleDoors | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cPedComments::Process | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::ResetAudioLogicTimers | 2 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::SetupPedComments | 1 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::ProcessGarages | 1 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetWhiteFatMaleTalkSfx | 1 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::GetPhrase | 1 | 0 | 0 | 100% | too few |
| AudioLogic.cpp | cAudioManager::PostInitialiseGameSpecificSetup | 0 | 1 | 0 | 0% | too few |
| AudioLogic.cpp | cAudioManager::ProcessHelicopter | 1 | 0 | 0 | 100% | too few |
| CarCtrl.cpp | CCarCtrl::ChooseModel | 6 | 0 | 0 | 100% | ready |
| CarCtrl.cpp | CCarCtrl::Init | 3 | 0 | 0 | 100% | too few |
| CarCtrl.cpp | CCarCtrl::FindAngleToWeaveThroughTraffic | 2 | 0 | 0 | 100% | too few |
| CarCtrl.cpp | CCarCtrl::GenerateRandomCars | 1 | 0 | 0 | 100% | too few |
| CarCtrl.cpp | CCarCtrl::PickNextNodeToFollowPath | 0 | 1 | 0 | 0% | too few |
| CarCtrl.cpp | CCarCtrl::GenerateOneRandomCar | 1 | 0 | 0 | 100% | too few |
| CarCtrl.cpp | CCarCtrl::TestCollisionBetween2MovingRects | 1 | 0 | 0 | 100% | too few |
| CarCtrl.cpp | CCarCtrl::AddToCarArray | 1 | 0 | 0 | 100% | too few |
| CarCtrl.cpp | CCarCtrl::IsThisVehicleInteresting | 0 | 1 | 0 | 0% | too few |
| CarCtrl.cpp | CCarCtrl::ClearInterestingVehicleList | 1 | 0 | 0 | 100% | too few |
| TrafficLights.cpp | CTrafficLights::ShouldCarStopForLight | 0 | 1 | 0 | 0% | too few |
| Cam.cpp | CCam::Process_FollowCar_SA | 1 | 1 | 0 | 50% | too few |
| Cam.cpp | CCam::ProcessArrestCamTwo | 1 | 0 | 0 | 100% | too few |
| Cam.cpp | CCam::GetPedBetaAngleForClearView | 1 | 0 | 0 | 100% | too few |
| Cam.cpp | CCam::Process_FollowPedWithMouse | 1 | 0 | 0 | 100% | too few |
| Frontend.cpp | CMenuManager::LoadController | 2 | 0 | 0 | 100% | too few |
| Frontend.cpp | CMenuManager::LoadAllTextures | 2 | 0 | 0 | 100% | too few |
| Frontend.cpp | CMenuManager::LoadSettings | 1 | 0 | 0 | 100% | too few |
| Frontend.cpp | CMenuManager::Draw | 1 | 0 | 0 | 100% | too few |
| Ped.cpp | CPed::SortPeds | 7 | 0 | 0 | 100% | ready |
| Ped.cpp | CPed::~CPed | 6 | 0 | 0 | 100% | ready |
| Ped.cpp | CPed::ProcessControl | 2 | 1 | 0 | 67% | too few |
| Ped.cpp | CPed::LookForSexyCars | 0 | 2 | 0 | 0% | too few |
| Ped.cpp | CPed::BuildPedLists | 2 | 0 | 0 | 100% | too few |
| Ped.cpp | CPed::Flee | 0 | 1 | 0 | 0% | too few |
| Ped.cpp | CPed::PlayFootSteps | 0 | 1 | 0 | 0% | too few |
| Ped.cpp | CPed::WanderPath | 0 | 1 | 0 | 0% | too few |
| Ped.cpp | CPed::Seek | 0 | 1 | 0 | 0% | too few |
| Ped.cpp | CPed::FinishLaunchCB | 1 | 0 | 0 | 100% | too few |
| Ped.cpp | CPed::ClearWeapons | 1 | 0 | 0 | 100% | too few |
| Ped.cpp | CPed::CPed | 1 | 0 | 0 | 100% | too few |
| Ped.cpp | CPed::SetSeek | 1 | 0 | 0 | 100% | too few |
| Ped.cpp | CPed::GetLocalDirection | 1 | 0 | 0 | 100% | too few |
| Ped.cpp | CPed::SetLookFlag | 1 | 0 | 0 | 100% | too few |
| PedAI.cpp | CPed::RegisterThreatWithGangPeds | 3 | 0 | 0 | 100% | too few |
| PedAI.cpp | CPed::SetExitCar | 2 | 0 | 0 | 100% | too few |
| PedAI.cpp | CPed::ProcessObjective | 0 | 1 | 0 | 0% | too few |
| PedAI.cpp | CPed::LineUpPedWithCar | 1 | 0 | 0 | 100% | too few |
| PedAI.cpp | CPed::SetObjective | 0 | 1 | 0 | 0% | too few |
| Coronas.cpp | CCoronas::Render | 1 | 0 | 0 | 100% | too few |
| Sprite.cpp | CSprite::RenderOneXLUSprite | 2 | 0 | 0 | 100% | too few |
| Sprite.cpp | CSprite::RenderOneXLUSprite_Rotate_Aspect | 1 | 0 | 0 | 100% | too few |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite | 1 | 0 | 0 | 100% | too few |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours | 0 | 1 | 0 | 0% | too few |
| Automobile.cpp | CAutomobile::ProcessControl | 10 | 2 | 0 | 83% | careful |
| Automobile.cpp | CAutomobile::PreRender | 3 | 0 | 0 | 100% | too few |
| Automobile.cpp | CAutomobile::CAutomobile | 3 | 0 | 0 | 100% | too few |
| Automobile.cpp | CAutomobile::Render | 2 | 0 | 0 | 100% | too few |
| Automobile.cpp | CAutomobile::ProcessSwingingDoor | 1 | 0 | 0 | 100% | too few |
| Automobile.cpp | CAutomobile::ResetSuspension | 1 | 0 | 0 | 100% | too few |
| Automobile.cpp | CAutomobile::SetupSuspensionLines | 1 | 0 | 0 | 100% | too few |

## Operators

| Operator | Killed | Survived | No coverage | Covered score |
| --- | --- | --- | --- | --- |
| cxx_remove_void_call | 46 | 1 | 0 | 98% |
| cxx_post_inc_to_post_dec | 28 | 0 | 0 | 100% |
| cxx_add_to_sub | 22 | 0 | 0 | 100% |
| cxx_lt_to_ge | 15 | 2 | 0 | 88% |
| cxx_lt_to_le | 12 | 2 | 0 | 86% |
| cxx_rem_to_div | 11 | 0 | 0 | 100% |
| cxx_eq_to_ne | 8 | 1 | 0 | 89% |
| cxx_ne_to_eq | 5 | 4 | 0 | 56% |
| cxx_le_to_gt | 3 | 1 | 0 | 75% |
| cxx_mul_to_div | 1 | 2 | 0 | 33% |
| cxx_gt_to_ge | 0 | 2 | 0 | 0% |
| cxx_sub_to_add | 2 | 0 | 0 | 100% |
| cxx_ge_to_lt | 1 | 1 | 0 | 50% |
| cxx_ge_to_gt | 0 | 1 | 0 | 0% |
| cxx_gt_to_le | 1 | 0 | 0 | 100% |
| cxx_le_to_lt | 1 | 0 | 0 | 100% |
| cxx_div_to_mul | 1 | 0 | 0 | 100% |
| cxx_pre_inc_to_pre_dec | 1 | 0 | 0 | 100% |

## Survivors (first 60)

- src/control/CarCtrl.cpp:1914 CCarCtrl::PickNextNodeToFollowPath `*` -> `/` (cxx_mul_to_div)
- src/control/TrafficLights.cpp:254 CTrafficLights::ShouldCarStopForLight `!=` -> `==` (cxx_ne_to_eq)
- src/peds/Ped.cpp:5705 CPed::Flee `<` -> `>=` (cxx_lt_to_ge)
- src/peds/Ped.cpp:3422 CPed::PlayFootSteps `>=` -> `>` (cxx_ge_to_gt)
- src/peds/Ped.cpp:7091 CPed::LookForSexyCars `<` -> `<=` (cxx_lt_to_le)
- src/peds/Ped.cpp:5949 CPed::WanderPath `<` -> `<=` (cxx_lt_to_le)
- src/peds/Ped.cpp:5453 CPed::Seek `!=` -> `==` (cxx_ne_to_eq)
- src/peds/PedAI.cpp:986 CPed::ProcessObjective `>` -> `>=` (cxx_gt_to_ge)
- src/peds/Ped.cpp:7096 CPed::LookForSexyCars `>` -> `>=` (cxx_gt_to_ge)
- src/audio/AudioLogic.cpp:318 cAudioManager::PostInitialiseGameSpecificSetup `>=` -> `<` (cxx_ge_to_lt)
- src/control/CarCtrl.cpp:2547 CCarCtrl::IsThisVehicleInteresting `<` -> `>=` (cxx_lt_to_ge)
- src/core/Cam.cpp:5357 CCam::Process_FollowCar_SA `==` -> `!=` (cxx_eq_to_ne)
- src/peds/Ped.cpp:1870 CPed::ProcessControl `<=` -> `>` (cxx_le_to_gt)
- src/peds/PedAI.cpp:234 CPed::SetObjective `!=` -> `==` (cxx_ne_to_eq)
- src/renderer/Sprite.cpp:411 CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours `*` -> `/` (cxx_mul_to_div)
- src/vehicles/Automobile.cpp:1160 CAutomobile::ProcessControl `CPad::GetPad(0)->StartShake(20000.0f*CTimer::GetTimeStep()/f` -> `((void)0)` (cxx_remove_void_call)
- src/vehicles/Automobile.cpp:290 CAutomobile::ProcessControl `!=` -> `==` (cxx_ne_to_eq)
