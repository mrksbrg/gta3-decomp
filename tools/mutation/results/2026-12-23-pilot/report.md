# Mutation results (Mull profile: cxx_default + cxx_remove_void_call)

| File | Killed | Survived | No coverage | Compile errors | Score | Covered score |
| --- | --- | --- | --- | --- | --- | --- |
| src/control/TrafficLights.cpp | 97 | 74 | 0 | 0 | 56.7% | 56.7% |
| src/renderer/Coronas.cpp | 202 | 95 | 31 | 0 | 61.6% | 68.0% |
| src/renderer/Sprite.cpp | 497 | 92 | 2 | 0 | 84.1% | 84.4% |
| **all** | 796 | 261 | 33 | 0 | **73.0%** | **75.3%** |

## Functions (covered score; ImageMagick gate: ready >= 90%, careful 75-90%, not ready < 75%)

| File | Function | Killed | Survived | No coverage | Covered score | Verdict |
| --- | --- | --- | --- | --- | --- | --- |
| TrafficLights.cpp | CTrafficLights::DisplayActualLight | 23 | 30 | 0 | 43% | not ready |
| TrafficLights.cpp | CTrafficLights::ScanForLightsOnMap | 22 | 25 | 0 | 47% | not ready |
| TrafficLights.cpp | CTrafficLights::ShouldCarStopForLight | 33 | 13 | 0 | 72% | not ready |
| TrafficLights.cpp | CTrafficLights::FindTrafficLightType | 4 | 4 | 0 | 50% | not ready |
| TrafficLights.cpp | CTrafficLights::LightForCars2 | 6 | 1 | 0 | 86% | careful |
| TrafficLights.cpp | CTrafficLights::LightForCars1 | 5 | 0 | 0 | 100% | ready |
| TrafficLights.cpp | CTrafficLights::LightForPeds | 4 | 1 | 0 | 80% | careful |
| Coronas.cpp | CCoronas::Render | 113 | 24 | 0 | 82% | careful |
| Coronas.cpp | CEntity::ProcessLightsForEntity | 14 | 40 | 31 | 26% | not ready |
| Coronas.cpp | CCoronas::RenderReflections | 38 | 9 | 0 | 81% | careful |
| Coronas.cpp | CCoronas::RegisterCorona | 12 | 3 | 0 | 80% | careful |
| Coronas.cpp | CCoronas::DoSunAndMoon | 6 | 4 | 0 | 60% | not ready |
| Coronas.cpp | CCoronas::Init | 4 | 5 | 0 | 44% | not ready |
| Coronas.cpp | CCoronas::UpdateCoronaCoors | 6 | 2 | 0 | 75% | careful |
| Coronas.cpp | CCoronas::Update | 6 | 1 | 0 | 86% | careful |
| Coronas.cpp | CRegisteredCorona::Update | 3 | 4 | 0 | 43% | not ready |
| Coronas.cpp | CCoronas::Shutdown | 0 | 3 | 0 | 0% | too few |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours | 88 | 21 | 1 | 81% | careful |
| Sprite.cpp | CSprite::Set6Vertices2D | 84 | 12 | 0 | 88% | careful |
| Sprite.cpp | CSprite::RenderOneXLUSprite_Rotate_Aspect | 64 | 13 | 0 | 83% | careful |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension | 61 | 12 | 0 | 84% | careful |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect | 49 | 19 | 1 | 72% | not ready |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite | 46 | 6 | 0 | 88% | careful |
| Sprite.cpp | CSprite::RenderOneXLUSprite | 44 | 5 | 0 | 90% | careful |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension | 39 | 0 | 0 | 100% | ready |
| Sprite.cpp | CSprite::RenderBufferedOneXLUSprite2D | 11 | 0 | 0 | 100% | ready |
| Sprite.cpp | CSprite::CalcScreenCoors | 7 | 2 | 0 | 78% | careful |
| Sprite.cpp | CSprite::FlushSpriteBuffer | 4 | 0 | 0 | 100% | too few |
| Sprite.cpp | CSprite::InitSpriteBuffer2D | 0 | 2 | 0 | 0% | too few |

## Operators

| Operator | Killed | Survived | No coverage | Covered score |
| --- | --- | --- | --- | --- |
| cxx_mul_to_div | 176 | 33 | 4 | 84% |
| cxx_remove_void_call | 152 | 31 | 3 | 83% |
| cxx_add_to_sub | 101 | 14 | 6 | 88% |
| cxx_lt_to_le | 15 | 88 | 4 | 15% |
| cxx_lt_to_ge | 90 | 13 | 4 | 87% |
| cxx_sub_to_add | 83 | 13 | 0 | 86% |
| cxx_div_to_mul | 41 | 22 | 3 | 65% |
| cxx_eq_to_ne | 36 | 10 | 0 | 78% |
| cxx_post_inc_to_post_dec | 35 | 1 | 0 | 97% |
| cxx_gt_to_ge | 3 | 25 | 4 | 11% |
| cxx_gt_to_le | 25 | 3 | 4 | 89% |
| cxx_minus_to_noop | 18 | 3 | 1 | 86% |
| cxx_ne_to_eq | 15 | 2 | 0 | 88% |
| cxx_rem_to_div | 3 | 0 | 0 | 100% |
| cxx_le_to_gt | 2 | 0 | 0 | 100% |
| cxx_le_to_lt | 0 | 2 | 0 | 0% |
| cxx_ge_to_gt | 0 | 1 | 0 | 0% |
| cxx_ge_to_lt | 1 | 0 | 0 | 100% |

## Survivors (first 60)

- src/renderer/Coronas.cpp:271 CCoronas::Render `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Coronas.cpp:766 CEntity::ProcessLightsForEntity `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:765 CEntity::ProcessLightsForEntity `/` -> `*` (cxx_div_to_mul)
- src/renderer/Coronas.cpp:737 CEntity::ProcessLightsForEntity `!=` -> `==` (cxx_ne_to_eq)
- src/renderer/Sprite.cpp:347 CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect `<` -> `<=` (cxx_lt_to_le)
- src/control/TrafficLights.cpp:220 CTrafficLights::ShouldCarStopForLight `>` -> `>=` (cxx_gt_to_ge)
- src/renderer/Sprite.cpp:363 CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect `RwIm2DVertexSetCameraZ(&vert[i], z)` -> `((void)0)` (cxx_remove_void_call)
- src/control/TrafficLights.cpp:81 CTrafficLights::DisplayActualLight `CShadows::StoreStaticShadow((uintptr)ent,
		SHADOWTYPE_ADDI` -> `((void)0)` (cxx_remove_void_call)
- src/control/TrafficLights.cpp:261 CTrafficLights::ShouldCarStopForLight `<` -> `<=` (cxx_lt_to_le)
- src/control/TrafficLights.cpp:79 CTrafficLights::DisplayActualLight `/` -> `*` (cxx_div_to_mul)
- src/control/TrafficLights.cpp:85 CTrafficLights::DisplayActualLight `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:738 CEntity::ProcessLightsForEntity `==` -> `!=` (cxx_eq_to_ne)
- src/renderer/Sprite.cpp:129 CSprite::RenderOneXLUSprite `*` -> `/` (cxx_mul_to_div)
- src/control/TrafficLights.cpp:240 CTrafficLights::ShouldCarStopForLight `>` -> `>=` (cxx_gt_to_ge)
- src/control/TrafficLights.cpp:193 CTrafficLights::ScanForLightsOnMap `-` -> `+` (cxx_sub_to_add)
- src/control/TrafficLights.cpp:183 CTrafficLights::ScanForLightsOnMap `<` -> `<=` (cxx_lt_to_le)
- src/control/TrafficLights.cpp:194 CTrafficLights::ScanForLightsOnMap `<` -> `>=` (cxx_lt_to_ge)
- src/renderer/Sprite.cpp:407 CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours `-` -> ` ` (cxx_minus_to_noop)
- src/control/TrafficLights.cpp:188 CTrafficLights::ScanForLightsOnMap `<` -> `<=` (cxx_lt_to_le)
- src/control/TrafficLights.cpp:157 CTrafficLights::ScanForLightsOnMap `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Coronas.cpp:91 CCoronas::Init `CTxdStore::PopCurrentTxd()` -> `((void)0)` (cxx_remove_void_call)
- src/renderer/Coronas.cpp:481 CCoronas::RenderReflections `<` -> `<=` (cxx_lt_to_le)
- src/control/TrafficLights.cpp:76 CTrafficLights::DisplayActualLight `<` -> `>=` (cxx_lt_to_ge)
- src/renderer/Coronas.cpp:572 CRegisteredCorona::Update `>` -> `>=` (cxx_gt_to_ge)
- src/control/TrafficLights.cpp:261 CTrafficLights::ShouldCarStopForLight `<` -> `>=` (cxx_lt_to_ge)
- src/renderer/Coronas.cpp:687 CEntity::ProcessLightsForEntity `>` -> `>=` (cxx_gt_to_ge)
- src/renderer/Coronas.cpp:541 CCoronas::DoSunAndMoon `*` -> `/` (cxx_mul_to_div)
- src/renderer/Sprite.cpp:258 CSprite::RenderBufferedOneXLUSprite `RwIm2DVertexSetCameraZ(&vert[i], z)` -> `((void)0)` (cxx_remove_void_call)
- src/renderer/Coronas.cpp:409 CCoronas::Render `RwIm2DVertexSetCameraZ(&vertexbufferX[0], RwCameraGetNearCli` -> `((void)0)` (cxx_remove_void_call)
- src/control/TrafficLights.cpp:102 CTrafficLights::DisplayActualLight `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:121 CCoronas::Update `==` -> `!=` (cxx_eq_to_ne)
- src/control/TrafficLights.cpp:285 CTrafficLights::FindTrafficLightType `>` -> `>=` (cxx_gt_to_ge)
- src/renderer/Coronas.cpp:272 CCoronas::Render `>` -> `>=` (cxx_gt_to_ge)
- src/control/TrafficLights.cpp:109 CTrafficLights::DisplayActualLight `+` -> `-` (cxx_add_to_sub)
- src/control/TrafficLights.cpp:86 CTrafficLights::DisplayActualLight `/` -> `*` (cxx_div_to_mul)
- src/renderer/Coronas.cpp:101 CCoronas::Shutdown `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Sprite.cpp:462 CSprite::Set6Vertices2D `RwIm2DVertexSetCameraZ(&verts[1], z)` -> `((void)0)` (cxx_remove_void_call)
- src/control/TrafficLights.cpp:157 CTrafficLights::ScanForLightsOnMap `>` -> `>=` (cxx_gt_to_ge)
- src/control/TrafficLights.cpp:102 CTrafficLights::DisplayActualLight `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:735 CEntity::ProcessLightsForEntity `/` -> `*` (cxx_div_to_mul)
- src/renderer/Sprite.cpp:545 CSprite::Set6Vertices2D `RwIm2DVertexSetCameraZ(&verts[3], z)` -> `((void)0)` (cxx_remove_void_call)
- src/control/TrafficLights.cpp:261 CTrafficLights::ShouldCarStopForLight `>` -> `>=` (cxx_gt_to_ge)
- src/renderer/Coronas.cpp:765 CEntity::ProcessLightsForEntity `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:638 CEntity::ProcessLightsForEntity `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Coronas.cpp:687 CEntity::ProcessLightsForEntity `>` -> `<=` (cxx_gt_to_le)
- src/renderer/Coronas.cpp:760 CEntity::ProcessLightsForEntity `CShadows::StoreStaticShadow((uintptr)this + i, SHADOWTYPE_AD` -> `((void)0)` (cxx_remove_void_call)
- src/renderer/Coronas.cpp:331 CCoronas::Render `/` -> `*` (cxx_div_to_mul)
- src/renderer/Coronas.cpp:101 CCoronas::Shutdown `<` -> `>=` (cxx_lt_to_ge)
- src/renderer/Coronas.cpp:765 CEntity::ProcessLightsForEntity `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:767 CEntity::ProcessLightsForEntity `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:330 CCoronas::Render `*` -> `/` (cxx_mul_to_div)
- src/renderer/Coronas.cpp:758 CEntity::ProcessLightsForEntity `!=` -> `==` (cxx_ne_to_eq)
- src/renderer/Coronas.cpp:626 CEntity::ProcessLightsForEntity `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Coronas.cpp:305 CCoronas::Render `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Coronas.cpp:760 CEntity::ProcessLightsForEntity `+` -> `-` (cxx_add_to_sub)
- src/renderer/Coronas.cpp:577 CRegisteredCorona::Update `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Coronas.cpp:563 CRegisteredCorona::Update `==` -> `!=` (cxx_eq_to_ne)
- src/renderer/Coronas.cpp:411 CCoronas::Render `RwIm2DVertexSetScreenZ(&vertexbufferX[1], RwIm2DGetNearScree` -> `((void)0)` (cxx_remove_void_call)
- src/renderer/Coronas.cpp:302 CCoronas::Render `<` -> `<=` (cxx_lt_to_le)
- src/renderer/Coronas.cpp:749 CEntity::ProcessLightsForEntity `*` -> `/` (cxx_mul_to_div)
