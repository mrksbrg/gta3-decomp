# Results of the checks of lane lap1

**The mutation list of 2026-12-23 has changed:** `lap1` now begins with World.cpp, Streaming.cpp and
Camera.cpp (new: 1,039 mutants, 664 on lines that runs execute). Fetch and merge
`origin/campaign/win-01` first; the command is the same, `python tools/mutation/night.py lap1`, also
after a trial. It tests the game code of c00f8a95, where these files are still whole. The results
count for the files split off from them, as with earlier splits: commit the splits with their rows in
`splits/lap1.csv` (rows already in `splits.csv` count too). ControllerConfig.cpp and win.cpp are not in
the list: runs reach only about a third of them, so new scenarios come first.

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..30a891bb03d0ab0499e46a595a45ae1a754490fb` | 115 commits | all 78 runs, merged with the shared branch only | passed |
| `542a3705bce45c02a59e8a4ff4ca6fa3f0da77b4..50882a6ac05f58e0be48c8fd2110f8c932dc0d9e` | 164 commits | build and all 78 runs, merged with master at 542a3705 | passed |
| `24b9ed7b7858ebdab005e60fc7c0ff187ee2d920` | refactor(Cam): split src/core/CamFree.cpp off | pure move | passed |
| `6077cba63cc922a9c243026129b654ecd06625f2` | refactor(Cam): split src/core/CamCar.cpp off | pure move | passed |
| `090e5ea2692a9c828d1499616819b7c6a909be81` | refactor(Cam): split src/core/CamPed.cpp off | pure move | passed |
| `eafa72cd57c0a1e0ef7a2a049813d47dfdb71483` | refactor(Cam): split src/core/CamAim.cpp off | pure move | passed |
| `fd22b1b80295da4054122d276f4c7d54b667eae0` | refactor(Cam): split src/core/CamScene.cpp off | pure move | passed |
| `fb487cc27772f624708f60744ee1d447839bb52a` | refactor(Cam): split src/core/CamDebug.cpp off | pure move | passed |
| `34788472984ca7b0730fe56ed31bb2cc7d685426` | refactor(Cam): split src/core/CamTopDown.cpp off | pure move | passed |
| `040e338189a81e48ee4d80e85abd0fb9009cf646..d3db4ec59a69706f0a0ddbf68a83499038af63ff` | 50 of the 51 steps that rest on it | identical code (MSVC 19.44.35215) | passed |
| `94b2c5f953d03e4c3da529f219536fb6869e2da6` | (Cam): simplify CCam::ClipIfPedInFrontOfPlayer | identical code | kept: identical with MSVC 19.44.35230, another loop layout with 19.44.35215; 11 runs execute it and pass |
