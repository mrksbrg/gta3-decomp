# Mutation results (Mull profile: cxx_default + cxx_remove_void_call)

| File | Killed | Survived | No coverage | Compile errors | Score | Covered score |
| --- | --- | --- | --- | --- | --- | --- |
| src/core/Cam.cpp | 9 | 12 | 0 | 0 | 42.9% | 42.9% |
| **all** | 9 | 12 | 0 | 0 | **42.9%** | **42.9%** |

## Functions (covered score; ImageMagick gate: ready >= 90%, careful 75-90%, not ready < 75%)

| File | Function | Killed | Survived | No coverage | Covered score | Verdict |
| --- | --- | --- | --- | --- | --- | --- |
| Cam.cpp | CCam::Process_FollowCar_SA | 0 | 4 | 0 | 0% | too few |
| Cam.cpp | CCam::Process_BehindBoat | 1 | 2 | 0 | 33% | too few |
| Cam.cpp | CCam::ProcessSpecialHeightRoutines | 1 | 2 | 0 | 33% | too few |
| Cam.cpp | CCam::Process_FollowPed_Rotation | 3 | 0 | 0 | 100% | too few |
| Cam.cpp | CCam::LookRight | 2 | 0 | 0 | 100% | too few |
| Cam.cpp | CCam::Process_M16_1stPerson | 1 | 1 | 0 | 50% | too few |
| Cam.cpp | CCam::Process_Sniper | 0 | 1 | 0 | 0% | too few |
| Cam.cpp | CCam::Process_TopDownPed | 0 | 1 | 0 | 0% | too few |
| Cam.cpp | CCam::Cam_On_A_String_Unobscured | 0 | 1 | 0 | 0% | too few |
| Cam.cpp | CCam::Process | 1 | 0 | 0 | 100% | too few |

## Operators

| Operator | Killed | Survived | No coverage | Covered score |
| --- | --- | --- | --- | --- |
| cxx_eq_to_ne | 3 | 1 | 0 | 75% |
| cxx_add_to_sub | 2 | 1 | 0 | 67% |
| cxx_lt_to_ge | 1 | 2 | 0 | 33% |
| cxx_remove_void_call | 3 | 0 | 0 | 100% |
| cxx_mul_to_div | 0 | 3 | 0 | 0% |
| cxx_lt_to_le | 0 | 2 | 0 | 0% |
| cxx_minus_to_noop | 0 | 1 | 0 | 0% |
| cxx_le_to_lt | 0 | 1 | 0 | 0% |
| cxx_sub_to_add | 0 | 1 | 0 | 0% |

## Survivors (first 60)

- src/core/Cam.cpp:3007 CCam::Process_Sniper `-` -> ` ` (cxx_minus_to_noop)
- src/core/Cam.cpp:5012 CCam::Process_FollowCar_SA `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:594 CCam::ProcessSpecialHeightRoutines `==` -> `!=` (cxx_eq_to_ne)
- src/core/Cam.cpp:2384 CCam::Process_TopDownPed `<=` -> `<` (cxx_le_to_lt)
- src/core/Cam.cpp:4974 CCam::Process_FollowCar_SA `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:5357 CCam::Process_FollowCar_SA `<` -> `>=` (cxx_lt_to_ge)
- src/core/Cam.cpp:2181 CCam::Cam_On_A_String_Unobscured `<` -> `<=` (cxx_lt_to_le)
- src/core/Cam.cpp:5025 CCam::Process_FollowCar_SA `<` -> `>=` (cxx_lt_to_ge)
- src/core/Cam.cpp:2651 CCam::Process_M16_1stPerson `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:3346 CCam::Process_BehindBoat `*` -> `/` (cxx_mul_to_div)
- src/core/Cam.cpp:3348 CCam::Process_BehindBoat `+` -> `-` (cxx_add_to_sub)
- src/core/Cam.cpp:556 CCam::ProcessSpecialHeightRoutines `-` -> `+` (cxx_sub_to_add)
