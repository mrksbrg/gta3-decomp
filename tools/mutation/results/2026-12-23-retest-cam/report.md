# Mutation results (Mull profile: cxx_default + cxx_remove_void_call)

| File | Killed | Survived | No coverage | Compile errors | Score | Covered score |
| --- | --- | --- | --- | --- | --- | --- |
| src/core/Cam.cpp | 176 | 346 | 0 | 0 | 33.7% | 33.7% |
| **all** | 176 | 346 | 0 | 0 | **33.7%** | **33.7%** |

## Functions (covered score; ImageMagick gate: ready >= 90%, careful 75-90%, not ready < 75%)

| File | Function | Killed | Survived | No coverage | Covered score | Verdict |
| --- | --- | --- | --- | --- | --- | --- |
| Cam.cpp | CCam::Process_FollowCar_SA | 31 | 84 | 0 | 27% | not ready |
| Cam.cpp | CCam::ProcessSpecialHeightRoutines | 17 | 41 | 0 | 29% | not ready |
| Cam.cpp | CCam::Process_FollowPed_Rotation | 35 | 20 | 0 | 64% | not ready |
| Cam.cpp | CCam::Process_FollowPed | 21 | 31 | 0 | 40% | not ready |
| Cam.cpp | CCam::Process_Sniper | 9 | 26 | 0 | 26% | not ready |
| Cam.cpp | CCam::Process | 15 | 15 | 0 | 50% | not ready |
| Cam.cpp | CCam::Process_M16_1stPerson | 12 | 16 | 0 | 43% | not ready |
| Cam.cpp | CCam::Process_BehindBoat | 10 | 17 | 0 | 37% | not ready |
| Cam.cpp | CCam::Process_FollowPedWithMouse | 1 | 25 | 0 | 4% | not ready |
| Cam.cpp | CCam::WorkOutCamHeight | 0 | 18 | 0 | 0% | not ready |
| Cam.cpp | CCam::LookRight | 14 | 1 | 0 | 93% | ready |
| Cam.cpp | CCam::Process_TopDownPed | 0 | 11 | 0 | 0% | not ready |
| Cam.cpp | CCam::ProcessPedsDeadBaby | 0 | 9 | 0 | 0% | not ready |
| Cam.cpp | CCam::LookLeft | 5 | 1 | 0 | 83% | careful |
| Cam.cpp | CCam::Process_Fight_Cam | 0 | 5 | 0 | 0% | not ready |
| Cam.cpp | CCam::GetPedBetaAngleForClearView | 3 | 1 | 0 | 75% | too few |
| Cam.cpp | CCam::LookBehind | 2 | 2 | 0 | 50% | too few |
| Cam.cpp | CCam::KeepTrackOfTheSpeed | 0 | 4 | 0 | 0% | too few |
| Cam.cpp | CCam::ClipIfPedInFrontOfPlayer | 0 | 4 | 0 | 0% | too few |
| Cam.cpp | WellBufferMe | 0 | 3 | 0 | 0% | too few |
| Cam.cpp | CCam::Cam_On_A_String_Unobscured | 0 | 3 | 0 | 0% | too few |
| Cam.cpp | CCam::AvoidWallsTopDownPed | 0 | 2 | 0 | 0% | too few |
| Cam.cpp | CCam::RotCamIfInFrontCar | 0 | 2 | 0 | 0% | too few |
| Cam.cpp | CCam::Process_Fixed | 0 | 2 | 0 | 0% | too few |
| Cam.cpp | CCam::DoAverageOnVector | 0 | 1 | 0 | 0% | too few |
| Cam.cpp | CCam::FixCamIfObscured | 0 | 1 | 0 | 0% | too few |
| Cam.cpp | CCam::PrintMode | 0 | 1 | 0 | 0% | too few |
| Cam.cpp | CCam::ProcessArrestCamTwo | 1 | 0 | 0 | 100% | too few |

## Operators

| Operator | Killed | Survived | No coverage | Covered score |
| --- | --- | --- | --- | --- |
| cxx_mul_to_div | 22 | 69 | 0 | 24% |
| cxx_eq_to_ne | 39 | 34 | 0 | 53% |
| cxx_gt_to_ge | 2 | 56 | 0 | 3% |
| cxx_lt_to_le | 0 | 55 | 0 | 0% |
| cxx_add_to_sub | 23 | 26 | 0 | 47% |
| cxx_remove_void_call | 24 | 12 | 0 | 67% |
| cxx_minus_to_noop | 15 | 16 | 0 | 48% |
| cxx_sub_to_add | 12 | 15 | 0 | 44% |
| cxx_ne_to_eq | 9 | 16 | 0 | 36% |
| cxx_gt_to_le | 12 | 10 | 0 | 55% |
| cxx_lt_to_ge | 9 | 10 | 0 | 47% |
| cxx_le_to_lt | 0 | 14 | 0 | 0% |
| cxx_div_to_mul | 4 | 9 | 0 | 31% |
| cxx_ge_to_gt | 1 | 2 | 0 | 33% |
| cxx_le_to_gt | 2 | 1 | 0 | 67% |
| cxx_ge_to_lt | 1 | 1 | 0 | 50% |
| cxx_post_inc_to_post_dec | 1 | 0 | 0 | 100% |

## Survivors (first 60)

- src/core/Cam.cpp:3007 CCam::Process_Sniper `-` -> ` ` (cxx_minus_to_noop)
- src/core/Cam.cpp:5012 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:1266 CCam::Process_FollowPed `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:5247 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:971 CCam::DoAverageOnVector `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:4703 CCam::Process_FollowPed_Rotation `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:105 CCam::Process `==` -> `!=` (cxx_eq_to_ne)
- src/core/Cam.cpp:5218 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:537 CCam::ProcessSpecialHeightRoutines `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:2308 CCam::AvoidWallsTopDownPed `/` -> `*` (cxx_div_to_mul)
- src/core/Cam.cpp:5171 CCam::Process_FollowCar_SA `-` -> ` ` (cxx_minus_to_noop)
- src/core/Cam.cpp:356 WellBufferMe `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:1532 CCam::Process_FollowPedWithMouse `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:1123 CCam::Process_FollowPed `==` -> `!=` (cxx_eq_to_ne)
- src/core/Cam.cpp:5090 CCam::Process_FollowCar_SA `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:4704 CCam::Process_FollowPed_Rotation `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:3000 CCam::Process_Sniper `!=` -> `==` (cxx_ne_to_eq)
- src/core/Cam.cpp:5371 CCam::Process_FollowCar_SA `+` -> `-` (cxx_add_to_sub)
- src/core/Cam.cpp:1456 CCam::Process_FollowPed `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:1864 CCam::WorkOutCamHeight `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:1133 CCam::Process_FollowPed `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:590 CCam::ProcessSpecialHeightRoutines `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:1165 CCam::Process_FollowPed `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:3305 CCam::Process_BehindBoat `+` -> `-` (cxx_add_to_sub)
- src/core/Cam.cpp:2441 CCam::Process_TopDownPed `==` -> `!=` (cxx_eq_to_ne)
- src/core/Cam.cpp:5170 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:589 CCam::ProcessSpecialHeightRoutines `!=` -> `==` (cxx_ne_to_eq)
- src/core/Cam.cpp:5361 CCam::Process_FollowCar_SA `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:5440 CCam::Process_FollowCar_SA `<=` -> `<` (cxx_le_to_lt)
- src/core/Cam.cpp:1220 CCam::Process_FollowPed `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:3302 CCam::Process_BehindBoat `-` -> ` ` (cxx_minus_to_noop)
- src/core/Cam.cpp:1196 CCam::Process_FollowPed `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:115 CCam::Process `!=` -> `==` (cxx_ne_to_eq)
- src/core/Cam.cpp:4679 CCam::Process_FollowPed_Rotation `/` -> `*` (cxx_div_to_mul)
- src/core/Cam.cpp:2599 CCam::Process_M16_1stPerson `!=` -> `==` (cxx_ne_to_eq)
- src/core/Cam.cpp:3316 CCam::Process_BehindBoat `-` -> `+` (cxx_sub_to_add)
- src/core/Cam.cpp:4701 CCam::Process_FollowPed_Rotation `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:2617 CCam::Process_M16_1stPerson `<` -> `>=` (cxx_lt_to_ge)
- src/core/Cam.cpp:1666 CCam::Process_FollowPedWithMouse `<=` -> `<` (cxx_le_to_lt)
- src/core/Cam.cpp:435 CCam::ProcessSpecialHeightRoutines `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:1291 CCam::Process_FollowPed `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:5371 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:1533 CCam::Process_FollowPedWithMouse `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:1418 CCam::Process_FollowPed `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:5199 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:3017 CCam::Process_Sniper `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:5334 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:402 CCam::ProcessSpecialHeightRoutines `==` -> `!=` (cxx_eq_to_ne)
- src/core/Cam.cpp:1563 CCam::Process_FollowPedWithMouse `>` -> `<=` (cxx_gt_to_le)
- src/core/Cam.cpp:555 CCam::ProcessSpecialHeightRoutines `-` -> `+` (cxx_sub_to_add)
- src/core/Cam.cpp:393 CCam::ProcessSpecialHeightRoutines `>` -> `<=` (cxx_gt_to_le)
- src/core/Cam.cpp:2414 CCam::Process_TopDownPed `+` -> `-` (cxx_add_to_sub)
- src/core/Cam.cpp:1942 CCam::WorkOutCamHeight `+` -> `-` (cxx_add_to_sub)
- src/core/Cam.cpp:2651 CCam::Process_M16_1stPerson `+` -> `-` (cxx_add_to_sub)
- src/core/Cam.cpp:3085 CCam::Process_Sniper `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:4641 CCam::Process_FollowPed_Rotation `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:3345 CCam::Process_BehindBoat `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:1440 CCam::Process_FollowPed `>` -> `>=` (cxx_gt_to_ge)
- src/core/Cam.cpp:3420 CCam::Process_Fight_Cam `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:2386 CCam::Process_TopDownPed `>` -> `>=` (cxx_gt_to_ge)
