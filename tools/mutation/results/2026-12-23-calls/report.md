# Mutation results (Mull profile: cxx_default + cxx_remove_void_call)

| File | Killed | Survived | No coverage | Compile errors | Score | Covered score |
| --- | --- | --- | --- | --- | --- | --- |
| src/control/Script2.cpp | 4 | 6 | 0 | 0 | 40.0% | 40.0% |
| src/core/FileLoader.cpp | 4 | 0 | 0 | 0 | 100.0% | 100.0% |
| src/renderer/Clouds.cpp | 28 | 2 | 0 | 0 | 93.3% | 93.3% |
| src/renderer/Coronas.cpp | 8 | 1 | 0 | 0 | 88.9% | 88.9% |
| src/renderer/Particle.cpp | 32 | 3 | 0 | 0 | 91.4% | 91.4% |
| src/renderer/PointLights.cpp | 13 | 5 | 0 | 0 | 72.2% | 72.2% |
| src/vehicles/Automobile.cpp | 3 | 0 | 0 | 0 | 100.0% | 100.0% |
| src/vehicles/Transmission.cpp | 6 | 0 | 0 | 0 | 100.0% | 100.0% |
| **all** | 98 | 17 | 0 | 0 | **85.2%** | **85.2%** |

## Functions (covered score; ImageMagick gate: ready >= 90%, careful 75-90%, not ready < 75%)

| File | Function | Killed | Survived | No coverage | Covered score | Verdict |
| --- | --- | --- | --- | --- | --- | --- |
| Script2.cpp | CRunningScript::ProcessCommands300To399 | 4 | 6 | 0 | 40% | not ready |
| FileLoader.cpp | CFileLoader::LoadCollisionModel | 4 | 0 | 0 | 100% | too few |
| Clouds.cpp | CClouds::Render | 28 | 2 | 0 | 93% | ready |
| Coronas.cpp | CCoronas::Render | 8 | 1 | 0 | 89% | careful |
| Particle.cpp | CParticle::Render | 32 | 3 | 0 | 91% | ready |
| PointLights.cpp | CPointLights::RenderFogEffect | 13 | 5 | 0 | 72% | not ready |
| Automobile.cpp | CAutomobile::ProcessControl | 3 | 0 | 0 | 100% | too few |
| Transmission.cpp | cTransmission::CalculateDriveAcceleration | 6 | 0 | 0 | 100% | ready |

## Operators

| Operator | Killed | Survived | No coverage | Covered score |
| --- | --- | --- | --- | --- |
| call_swap_2 | 13 | 0 | 0 | 100% |
| call_swap_1 | 12 | 0 | 0 | 100% |
| call_swap_6 | 7 | 4 | 0 | 64% |
| call_swap_3 | 11 | 0 | 0 | 100% |
| call_swap_10 | 9 | 1 | 0 | 90% |
| call_swap_8 | 8 | 2 | 0 | 80% |
| call_swap_4 | 4 | 6 | 0 | 40% |
| call_swap_7 | 7 | 2 | 0 | 78% |
| call_zero_12 | 8 | 0 | 0 | 100% |
| call_zero_1 | 3 | 0 | 0 | 100% |
| call_zero_4 | 3 | 0 | 0 | 100% |
| call_not_5 | 3 | 0 | 0 | 100% |
| call_swap_9 | 1 | 1 | 0 | 50% |
| call_swap_5 | 2 | 0 | 0 | 100% |
| call_swap_13 | 1 | 0 | 0 | 100% |
| call_swap_14 | 1 | 0 | 0 | 100% |
| call_swap_12 | 1 | 0 | 0 | 100% |
| call_swap_11 | 0 | 1 | 0 | 0% |
| call_zero_7 | 1 | 0 | 0 | 100% |
| call_zero_6 | 1 | 0 | 0 | 100% |
| call_zero_16 | 1 | 0 | 0 | 100% |
| call_zero_8 | 1 | 0 | 0 | 100% |

## Survivors (first 60)

- src/control/Script2.cpp:137 CRunningScript::ProcessCommands300To399 `ScriptParams[8], ScriptParams[9]` -> `ScriptParams[9], ScriptParams[8]` (call_swap_9)
- src/control/Script2.cpp:137 CRunningScript::ProcessCommands300To399 `ScriptParams[6], ScriptParams[7]` -> `ScriptParams[7], ScriptParams[6]` (call_swap_7)
- src/control/Script2.cpp:137 CRunningScript::ProcessCommands300To399 `ScriptParams[10], ScriptParams[11]` -> `ScriptParams[11], ScriptParams[10]` (call_swap_11)
- src/renderer/Clouds.cpp:285 CClouds::Render `szx*30.0f, szy*30.0f` -> `szy*30.0f, szx*30.0f` (call_swap_4)
- src/renderer/Particle.cpp:1595 CParticle::Render `particle->m_nColorIntensity,
							particle->m_nAlpha` -> `particle->m_nAlpha,
							particle->m_nColorIntensity` (call_swap_6)
- src/renderer/Particle.cpp:1623 CParticle::Render `particle->m_fSize * w, particle->m_fSize * h` -> `particle->m_fSize * h, particle->m_fSize * w` (call_swap_4)
- src/renderer/Clouds.cpp:260 CClouds::Render `szx*55.0f, szy*55.0f` -> `szy*55.0f, szx*55.0f` (call_swap_4)
- src/renderer/Coronas.cpp:338 CCoronas::Render `spritew * aCoronas[i].size * fogscale,
							spriteh * aCo` -> `spriteh * aCoronas[i].size * fogscale,
							spritew * aCoronas[i].size * fogscale` (call_swap_4)
- src/renderer/PointLights.cpp:226 CPointLights::RenderFogEffect `aLights[i].blue * intensity,
										intensity` -> `intensity,
										aLights[i].blue * intensity` (call_swap_8)
- src/control/Script2.cpp:137 CRunningScript::ProcessCommands300To399 `ScriptParams[5], ScriptParams[6]` -> `ScriptParams[6], ScriptParams[5]` (call_swap_6)
- src/renderer/Particle.cpp:1675 CParticle::Render `particle->m_Color.red,
									particle->m_Color.green` -> `particle->m_Color.green,
									particle->m_Color.red` (call_swap_6)
- src/renderer/PointLights.cpp:275 CPointLights::RenderFogEffect `spritew * size, spriteh * size` -> `spriteh * size, spritew * size` (call_swap_4)
- src/renderer/PointLights.cpp:226 CPointLights::RenderFogEffect `spritew * size, spriteh * size` -> `spriteh * size, spritew * size` (call_swap_4)
- src/renderer/PointLights.cpp:226 CPointLights::RenderFogEffect `aLights[i].green * intensity, aLights[i].blue * intensity` -> `aLights[i].blue * intensity, aLights[i].green * intensity` (call_swap_7)
- src/renderer/PointLights.cpp:226 CPointLights::RenderFogEffect `aLights[i].red * intensity, aLights[i].green * intensity` -> `aLights[i].green * intensity, aLights[i].red * intensity` (call_swap_6)
- src/control/Script2.cpp:137 CRunningScript::ProcessCommands300To399 `ScriptParams[9], ScriptParams[10]` -> `ScriptParams[10], ScriptParams[9]` (call_swap_10)
- src/control/Script2.cpp:137 CRunningScript::ProcessCommands300To399 `ScriptParams[7],
			ScriptParams[8]` -> `ScriptParams[8],
			ScriptParams[7]` (call_swap_8)
