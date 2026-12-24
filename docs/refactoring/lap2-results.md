# Results of the checks of lane lap2

**Moved to lane lap1 on 2026-12-24:** `src/vehicles/HandlingMgr.cpp`. Push or drop uncommitted work in it first, and change nothing in it afterwards.

## Rounds, newest first

- 2026-12-24 15:17 PASSED: campaign/lap2-11 at a33a09efc31e0c77a4a26493c2b36740b2fb47dd, merged with master 363f68f9c2a91f592269dcf1bfc7fcb3a4ee0906, 131 of 131, the merged src/ is tree 479ab37485157391252524a8872407adf9dfe7b6
- 2026-12-24 14:05 NEW RUNS: 131 now, with arrests and deaths, cameras of scripts, roofs, garages, the cinematic camera, and saves (s68 to s75). They execute 2,043 more places, most in Garages, Camera, GenericGameStorage, Pools, Script5 and World. Both coverage maps have them: take the newest `tools/` and `docs/refactoring/` from campaign/win-01.
- 2026-12-24 13:50 PASSED: campaign/lap1-05 at 8caa802a66 and campaign/lap2-10 at 546444fd1d and campaign/mac-04 at fe34dac1d5, merged together with master c2588d4d4a, 122 of 122
- 2026-12-24 13:35 PASSED: campaign/lap1-03 at 54e260db32 and campaign/lap2-10 at 546444fd1d, merged together with master c2588d4d4a, 122 of 122; pictures compared; src tree of the merge 9f76052877a6903100de82e6916bfe0b7d1ea28a
- 2026-12-24 13:12 PASSED: campaign/lap2-10 at 546444fd1dec874229bb9d8c877485114f4c0010, merged with master c2588d4d4a3e7a730f4bea400a952972b1e83d62, 122 of 122
- 2026-12-24 12:28 MOVED to mac: these 11 files belong to lane mac now: `src/vehicles/CarUpdate.cpp`, `src/audio/sampman_oal.cpp`, `src/audio/oal/stream.cpp`, `src/animation/FrameUpdate.cpp`, `src/audio/AudioActive.cpp`, `src/extras/debugmenu.cpp`, `src/audio/AudioCollisionSound.cpp`, `src/vehicles/CraneUpdate.cpp`, `src/audio/AudioQueue.cpp`, `src/vehicles/Train.cpp`, `src/vehicles/CranePickUp.cpp`. The files already split off three of them stay yours: `TrainPassengers.cpp`, `TrainRender.cpp`, `TrainTrackFile.cpp`, `CraneMove.cpp` and `AudioReflections.cpp`.
- 2026-12-24 11:05 DRAWING STEPS COUNT ON REPLAYS AGAIN. MERGE campaign/win-01 first. Every replay now also compares, frame by frame, the textures and render states of all 2D and immediate-mode 3D draws and the vertices of 3D effects (shadows, particles, glass, water) with the original. The original plays the same three times, and master b8e6ab6d, campaign/lap2-09 and campaign/mac-04 at d58ff5dc draw the same in all their runs. NOT compared, so these still need identical code or a reader of the difference: models (cars, people, buildings), the settings of shaders, and the trails of bullets (CBulletTraces). The usual rule stays: a run has to execute the changed lines. A build without the newest harness writes no such data, and gate.py now fails it instead of passing it; rounds put the newest harness in by themselves. Two more runs, 122 in all: radar icons on cars, people and objects (s66), and every key asked for (s67: all 192 places of GetIsKeyboardKeyJustDown). Maps measured again.
- 2026-12-24 10:34 PASSED: campaign/lap1-04 at 109e90874a and campaign/lap2-10 at af173848ff and campaign/mac-04 at e933eeb6f7, merged together with master b8e6ab6d70, 120 of 120
- 2026-12-24 08:18 MOVED to lap1, with the parts already split off them: Collision*.cpp and TempColModels.cpp (src/collision); Vehicle*.cpp, Heli.cpp and Plane.cpp (src/vehicles); Population*.cpp (src/peds); PolRadio*.cpp, Radio*.cpp and Music*.cpp (src/audio); MessageInsert.cpp, MessageNumbers.cpp and MessageText.cpp (src/text). Change nothing in them after campaign/lap2-09. Boat*, HeliRender.cpp, Messages.cpp and MessagesClear.cpp stay yours.
- 2026-12-24 10:10 TOOLS, merge campaign/win-01. (1) replayed.py now accepts `return E;` for `if(E) return true; break;` where runs enter that case. Tried on ControllerKeys.cpp: all of GetIsKeyboardKeyDown passes; 42 cases of GetIsKeyboardKeyJustDown are entered by no run, so they still need identical code. (2) New Recipe N for approved never-compiled code, see the playbook. In FrontendButtons.cpp delete only within ProcessButtonPresses: the #ifdef TIDY_UP_PBP at line 118 is in another function and stays, and so does the #define. (3) A correction: since 09:31, the first coverage map also counted the two cheat runs s64, which play otherwise in the coverage build. If you committed a "replayed lines" step since then on a branch that does not contain master b8e6ab6d, the next round checks it again by itself.
- 2026-12-24 09:42 MAPS AND step.py. (1) MERGE campaign/win-01 AGAIN: in the newer map of 09:31 the three runs through the menu's pages did not count, as the clang build rounds one drawing otherwise; the original built with clang does exactly the same, so they count now. With one more run (everything scripts put on the screen and the radar: Hud, Messages, Radar, Pager), 54,076 places are in runs that count, before 51,524. (2) On Windows, step.py now compares the compiled code of every step that touches no header, also for ready functions; where it is the same, the commit says so and is not marked "Replay: pending". (3) Recipe G: `if(E) return true; break;` may become `return E;`, see the conditions there. Drawing steps still do not count on replays.
- 2026-12-24 09:25 MORE RUNS, AND A CORRECTION. (1) Seven more runs, 119 in all: every page of the menu, binding every key, playing with every key and button, the cheats. They execute 3,155 more places (48,522 to 51,677 of 78,806), most of them in Frontend and ControllerConfig; both coverage maps have them. (2) Correction of the line of 07:56: its planted wrong render state changed nothing on the screen, as the icon is drawn that way anyway, so it proved nothing. New faults (a wrong texture filter, wrong fog, a wrong weapon picture) really were missed by the trace. Replays can now compare textures and render states too, but this is still being tried on the original and on three versions: UNTIL A LINE HERE SAYS SO, DRAWING STEPS DO NOT COUNT ON REPLAYS and the rule of 07:56 stays.
- 2026-12-24 07:56 DOES A REPLAY NOTICE A WRONG 2D DRAWING? Tested with four planted faults in Hud.cpp, one run each. Noticed in every frame: the money text one pixel to the right, and its colour off by 1 of 255. NOT noticed: another weapon's picture in the same place, and a wrong render state (transparency off). So a trace proves positions, sizes, colours and the order of the drawings, but neither the texture nor RwRenderStateSet. For HudDraw.cpp and every other file that draws: steps that move or change the choice of a sprite or texture, or a render state, or the order of a state and a drawing, need identical code (identical.py) or stay undone; steps about texts, numbers, rectangles and colours can count on the replay where a run executes the line.
- 2026-12-24 08:18 NOT READY: campaign/lap2-08 at 0915da01bbe5970a8c573de8a8c4e6f922d68e8e passed 112 of 112, but holds the commits to undo above or below this line
- 2026-12-24 08:18 PLAYED, BUT NOT READY: campaign/lap2-08 at 0915da01bb and campaign/mac-04 at d58ff5dcc5, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 08:08 FAILED: undo 239413fd86a362c0016154dd2dcc1178271e0600, refused: replayed lines, but no run that counts executes them, and the compiled code differs
- 2026-12-24 08:08 FAILED: undo 32e3e8c7d1e6354f825bae0644e5eb8e8a1786be, refused: replayed lines, but no run that counts executes them, and the compiled code differs
- 2026-12-24 07:42 UNBROKEN BLOCKS: replayed.py accepts each line of a block that moved unchanged into a new helper, also a single `continue;` or `}while(cont);`. The block must have stood in the old function once and unbroken, no jump may leave it, one call (`Help(...);` or `x = Help(...);`) must stand in its place, keep the brackets of an `if` around it, and nothing else in the function may change except declarations without a value at its top. So one block for each step. Each line still has to be measured. The helper may begin with such declarations and end with a `return`. Tried on PathLinks.cpp at 4d23a514 (the search for nearestId): accepted, refused before. Merge campaign/win-01
- 2026-12-24 07:39 step.py now refuses a new function that sets its own copy of a variable (declared again in it) while the caller still reads the old one (the colPoint case). All 3529 steps of all lanes were searched: no accepted step loses a value. Merge campaign/win-01
- 2026-12-24 07:39 switches.py is in campaign/win-01 and runs with Python 3.7 too. At 4d23a514 it names only the two known files, ShadowsEntity.cpp and PedModelInfo.cpp. Still to do: unbroken blocks moved into a helper (PathLinks.cpp), and whether a replay notices a wrong 2D drawing
- 2026-12-24 07:36 PASSED: campaign/lap2-09 at 4d23a5141060222cbd75d99be09b35d7a7f36852, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 07:27 PASSED: campaign/lap2-09 at 4d23a51410 and campaign/mac-04 at 3767db9ff9, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 07:06 CHECKED: the undone steps in campaign/lap2-09 at 4d23a514. What is left in CarRender rests on measured lines (100 runs, 6 for the middle wheels, 3 for the Dodo). What is left in WeaponImpact does too: both calls AddSparks(point, 16) replace loops whose bodies 18 and 17 runs executed. The four new steps with replayed lines (b0c27f71, 94e20832, c7593dcc, 62726e37) hold as well. lap2-08 is left out, lap2-09 takes its place
- 2026-12-24 06:37 Clang build of campaign/lap2-08 at 0915da01: all ten boat runs (s10, s11, s25) reach the end, and so do the other 102. They play as the original's baseline does, apart from runs that master's clang build plays otherwise too; two runs differed once (s3_seed3, s31_seed1) and not in 6 and 4 repeats
- 2026-12-24 06:24 replayed.py reads functions with `#if` now. At master b8e6ab6d all seven that you named can be read: CPed::Fight, CPed::CollideWithPed, CPed::SetObjective, CPlayerPed::ProcessPlayerWeapon, CPhysical::ApplyCollisionAlt, CPopulation::ManagePopulation and CBoat::ProcessControl. A changed line inside an `#if` counts only if that very line was measured. Merge campaign/win-01 to get it
- 2026-12-24 06:24 NOT PROVEN: undo, the newest first, 95b67f195681024a4b5e4cb6685680a0df9e3e62 and ae985a5828928b15f60b8b307ab332dee9e37d46 (CarRender, CAutomobile::Render): the front wheels of the Rhino are never drawn in a run that counts. No fault is known and all runs passed, but the proof is missing: the lines are executed by no run of the new measurement of master, or only by runs that the coverage build plays otherwise than the game's build. The compiled code differs as well. Undo it in your newest branch that is not frozen, or do it again so that the code stays identical
- 2026-12-24 06:24 NOT PROVEN: undo 182393b354716537c0cc555d9fab584bba8f9d00 (WeaponImpact, CWeapon::DoBulletImpact, the AddSparks with 8), 239413fd86a362c0016154dd2dcc1178271e0600 (VehicleDamage, MakeOccupantsFlee, the passengers) and 32e3e8c7d1e6354f825bae0644e5eb8e8a1786be (PedFightStrike, CPed::FightStrike, `unk2 = 101`). No fault is known and all runs passed, but the proof is missing: the lines are executed by no run of the new measurement of master, or only by runs that the coverage build plays otherwise than the game's build. The compiled code differs as well. Undo it in your newest branch that is not frozen, or do it again so that the code stays identical
- 2026-12-24 06:20 REPAIRED in campaign/lap2-08 at 0915da01: the six helpers that got a variable that may be unset by value (0366c9f1, d51b78c1, 4e891af2, c354ca24, db8a1d2d, 1ad93c13) are undone or changed there. The "undo 0366c9f1" line below is done with that
- 2026-12-24 06:42 PASSED: campaign/lap2-07 at 7dae04fc083120c44d883b309411a1b7ed1bdc13, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 06:32 PASSED: campaign/lap2-07 at 7dae04fc08 and campaign/mac-04 at dafd4874e9, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 05:37 FAULT IN MASTER: undo 0366c9f135205646e72370fe1797ad11fa2abacc (PedEnterCar, CPed::SetEnterCar) in your newest branch that is not frozen; frozen branches stay as they are. For a boat `door` is never set. The old condition read it only with a door flag; the new helper CannotEnterCar gets it handed over always, which is undefined behaviour: built with clang, the game crashes when the player enters a boat. If the revert conflicts, keep `doorFlag && !car->IsDoorReady(door) && !car->IsDoorFullyOpen(door)` as a condition of its own in SetEnterCar and leave `door` out of the helper. The Windows code is identical, so the check could not see it
- 2026-12-24 04:09 PASSED: campaign/lap2-07 at 8af7085e8f and campaign/mac-04 at e815e5f42a, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 03:49 PASSED: campaign/lap2-06 at 8d26eb14b0308971aa2a7d1b73cca62b5dde1405, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 03:44 PASSED: campaign/lap2-05 at 30dcccbb76de8f0372d10ea3a0b846fbc881786c, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 112 of 112
- 2026-12-24 03:17 PASSED: campaign/lap2-06 at 8d26eb14b0308971aa2a7d1b73cca62b5dde1405, not by itself, only together with the branch named in the next line, 112 of 112
- 2026-12-24 03:17 PASSED: campaign/lap2-06 at 8d26eb14b0 and campaign/mac-04 at f8f92d53ec, merged together with master b8e6ab6d70, 112 of 112
- 2026-12-24 02:06 PASSED: campaign/lap2-05 at 30dcccbb76de8f0372d10ea3a0b846fbc881786c, not by itself, only together with the branch named in the next line, 97 of 97
- 2026-12-24 02:06 PASSED: campaign/lap2-05 at 30dcccbb76 and campaign/mac-04 at 578a99d0b4, merged together with master b8e6ab6d70, 97 of 97
- 2026-12-24 01:30 PASSED: campaign/lap2-04 at c88ab694ffdd1010f0b99ce5b4d1c7c7083233f0, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 91 of 91
- 2026-12-24 01:02 PASSED: campaign/lap2-03 at 4c0b9a7751ae5891111d35d37845f26e4566d1da, not by itself, only together with the branch named in the next line, 91 of 91
- 2026-12-24 01:02 PASSED: campaign/lap2-03 at 4c0b9a7751 and campaign/mac-04 at 66d4cb321f, merged together with master b8e6ab6d70, 91 of 91
- 2026-12-24 00:36 PASSED: campaign/lap2-04 at b91f5311663e36dcc765fb6fbff02277799e9ce1, not by itself, only together with the branch named in the next line, 91 of 91
- 2026-12-24 00:36 PASSED: campaign/lap2-04 at b91f531166 and campaign/mac-04 at c4599a92d8, merged together with master b8e6ab6d70, 91 of 91
- 2026-12-23 23:57 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347, merged with master b8e6ab6d (tree 5a9a2ab2), 91 of 91
- 2026-12-24 00:00 PASSED: campaign/lap2-04 at d5358aced930eca1ac1261935c17d7e9b03c3256, not by itself, only together with the branch named in the next line, 91 of 91
- 2026-12-24 00:00 PASSED: campaign/lap2-04 at d5358aced9 and campaign/mac-04 at 94b2f59c19, merged together with master b8e6ab6d70, 91 of 91
- 2026-12-23 23:52 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347, merged with master 85b9ed0b, 91 of 91
- 2026-12-23 23:52 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347 and campaign/lap1-02 at 5973128d, merged together with master 85b9ed0b (tree 5d0be756), 91 of 91
- 2026-12-23 22:24 PASSED: campaign/lap2-03 at 3d6b393726779d1f11876f61906febd228cfb6a7, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 21:47 PASSED: campaign/lap1-02 at 5973128d, campaign/lap2-02 at c9d081a6 and campaign/mac-03 at 7c40afd1, merged together with master d3956e22, 91 of 91
- 2026-12-23 22:12 PASSED: campaign/lap2-03 at 8839c8b0e69d38453d85d9137f4bb1dcb687f26e, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 22:07 PASSED: campaign/lap2-03 at 3a1008fa6d84988a3000a78d68446ee0a0259517, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 21:35 PASSED: campaign/lap2-02 at c9d081a66fb05ce879b0158d74f092a7ae6a3426, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91
- 2026-12-23 20:56 PASSED: campaign/lap2-02 at f46e98abed519cf1d3c6c52dff050618e0a23ec4, merged with master 1254fa783c157597a9b0be02d4aba87f5edd0498, 91 of 91
- 2026-12-23 19:53 PASSED: campaign/lap2-02 at e048a2887a51a8ca06a0fea928e50e1f07486591, merged with master 1254fa783c157597a9b0be02d4aba87f5edd0498, 78 of 78
- 2026-12-23 19:48 PASSED: campaign/lap2-02 at 4cebad262ac9e73505c43a5d02c9cbad7f0ccf95, merged with master 1254fa783c157597a9b0be02d4aba87f5edd0498, 78 of 78
- 2026-12-23 19:18 PASSED: campaign/lap2-02 at 8835c8a69d91d7cef84202e0d119935441ddb53a, merged with master 48df617ff22229f9df8b1474925865ed1607bdec, 78 of 78

**Splits of files without a mutation score, or with one below 50%, are possible now** (2026-12-23).
Merge `origin/campaign/win-01`; `step.py --recipe S` then compares the compiled code by itself and
commits. Every function and variable of the original must be there exactly once in the resulting
files, with the same code and initial value. Both sides are compiled **without optimisation**, so a
function may be in another file than its callers. It also accepts: a repeated `#define` with exactly
the text it has in the original; an `extern` line with the type of the definition; a small `static`
helper in two files, if it keeps no data. It refuses a moved global with a constructor that uses
other globals, or that other files use before main. The step is still "Replay: pending, sensitive".

**New evidence "replayed lines"** (2026-12-23): where runs execute every line a step changes or adds,
the compiled code need not stay identical. Merge `origin/campaign/win-01`; `step.py` then finds it out
by itself and commits as "Replay: pending, sensitive (replayed lines)". Push those commits soon.
`python tools/refactoring/replayed.py` lists the lines that are not executed. A file under 50% is no
longer closed by that. PLAYBOOK.md, *Replayed lines*, has the rule and its limit.
`identical.py` no longer refuses a header or file for its lambdas or file paths (`CarGen.h`, `re3.cpp`).

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..257f80fb6640fecef7c109dc3f264049893527f3` | 194 commits | all 78 runs, merged with the shared branch only; build | passed |
| `c861c75446e7aedd0ad95a0dda5f4fb8f1ef803a` | split of PedAI.cpp | pure move | passed |
| `644e8a3d68a7278bf44f979ec4ef73aa00b2629e` | split of Automobile.cpp | pure move | passed |
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..257f80fb6640fecef7c109dc3f264049893527f3` | the 42 steps that rest on it | identical code | passed |
| `adcdf70934fba9d87b45b5950f2ef192806e0c55..257f80fb6640fecef7c109dc3f264049893527f3` | 194 commits | all 78 runs, merged with the shared branch only | passed |
| `2211bcb860923b7622fd5adbfb0c9f3b77a5cf77` | the front wings of CAutomobile::VehicleDamage (recipe M) | build and all 78 runs, on its own, merged with 542a3705 and 50882a6a | passed |
| `542a3705bce45c02a59e8a4ff4ca6fa3f0da77b4..6ff0616ec11ff4c6f381106c64f6ce46f5971079` | 184 commits | build and all 78 runs, merged with 542a3705 and 50882a6a | passed |
| `257f80fb6640fecef7c109dc3f264049893527f3..6ff0616ec11ff4c6f381106c64f6ce46f5971079` | 122 of the 126 steps that rest on it | identical code (MSVC 19.44.35215) | passed |
| `bcf7d10df947e0a812d235751cad99293c08ae3f^..9f77a7012892eb17d9920c8bc20045fcac0e3b54` | the four steps in CCrane::Update | identical code (MSVC 19.44.35215) | passed: identical for the four together; one by one the order of additions in an unchanged line (x*x + y*y or y*y + x*x) goes back and forth |
| `0fa2ff1e1e35fee1dfc8f6cfc323c20d8073cc0b..8835c8a69d91d7cef84202e0d119935441ddb53a` | 199 commits | all 78 runs, merged with df99d89b9e | passed |
| `c0761f5546c6c6e2206903ef2f505bfcad49765f..4cebad262ac9e73505c43a5d02c9cbad7f0ccf95` | 67 commits | all 78 runs, merged with a5239741b2 | passed |
| `c0761f5546c6c6e2206903ef2f505bfcad49765f..e048a2887a51a8ca06a0fea928e50e1f07486591` | 92 commits | all 78 runs, merged with 3a2e6e0eaf | passed |
| `e459ead7656f8a315690bb3c600596d120447c55..f46e98abed519cf1d3c6c52dff050618e0a23ec4` | 115 commits | all 91 runs, merged with the shared branch only | passed |
| `ce46a3215fae3f66f3239e5dbbec140fce49cff6..c9d081a66fb05ce879b0158d74f092a7ae6a3426` | 224 commits | all 91 runs, merged with 3f8c912752; s21_seed3 differed once: diverged at frame 1832; again 0 of 20, base 0 of 20 | passed |
| `9c25470b66f0a960c2b9f4abc3685c4f4428c0f4..3a1008fa6d84988a3000a78d68446ee0a0259517` | 317 commits | all 91 runs, merged with the shared branch only | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..8839c8b0e69d38453d85d9137f4bb1dcb687f26e` | 347 commits | all 91 runs, merged with the shared branch only | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..3d6b393726779d1f11876f61906febd228cfb6a7` | 356 commits | all 91 runs, merged with 84b5d586db | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..d5358aced930eca1ac1261935c17d7e9b03c3256` | 217 commits | all 91 runs, merged with 94b2f59c19 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..b91f5311663e36dcc765fb6fbff02277799e9ce1` | 260 commits | all 91 runs, merged with c4599a92d8 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..4c0b9a7751ae5891111d35d37845f26e4566d1da` | 169 commits | all 91 runs, merged with 66d4cb321f | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..c88ab694ffdd1010f0b99ce5b4d1c7c7083233f0` | 481 commits | all 91 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..30dcccbb76de8f0372d10ea3a0b846fbc881786c` | 682 commits | all 97 runs, merged with 578a99d0b4 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..8d26eb14b0308971aa2a7d1b73cca62b5dde1405` | 798 commits | all 112 runs, merged with f8f92d53ec | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..30dcccbb76de8f0372d10ea3a0b846fbc881786c` | 682 commits | all 112 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..8d26eb14b0308971aa2a7d1b73cca62b5dde1405` | 798 commits | all 112 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..8af7085e8fa8d5698d9f3781dbe6b2f1aedb9f81` | 862 commits | all 112 runs, merged with e815e5f42a | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..7dae04fc083120c44d883b309411a1b7ed1bdc13` | 976 commits | all 112 runs, merged with dafd4874e9 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..7dae04fc083120c44d883b309411a1b7ed1bdc13` | 976 commits | all 112 runs, merged with master only | passed |
| `182393b354716537c0cc555d9fab584bba8f9d00` | refactor(WeaponImpact): simplify CWeapon::DoBulletImpact | replayed lines, checked again | reverted where it was not proven, by 336d655f; what is left was measured |
| `239413fd86a362c0016154dd2dcc1178271e0600` | refactor(VehicleDamage): simplify MakeOccupantsFlee | replayed lines, checked again | refused: replayed lines, but no run that counts executes them, and the compiled code differs |
| `32e3e8c7d1e6354f825bae0644e5eb8e8a1786be` | refactor(PedFightStrike): simplify CPed::FightStrike | replayed lines, checked again | refused: replayed lines, but no run that counts executes them, and the compiled code differs |
| `95b67f195681024a4b5e4cb6685680a0df9e3e62` | refactor(CarRender): simplify CAutomobile::Render | replayed lines, checked again | reverted where it was not proven, by 5e3bf3ce; what is left was measured |
| `ae985a5828928b15f60b8b307ab332dee9e37d46` | refactor(CarRender): simplify CAutomobile::Render | replayed lines, checked again | reverted where it was not proven, by 5e3bf3ce; what is left was measured |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..4d23a5141060222cbd75d99be09b35d7a7f36852` | 1024 commits | all 112 runs, merged with 3767db9ff9 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..4d23a5141060222cbd75d99be09b35d7a7f36852` | 1024 commits | all 112 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..0915da01bbe5970a8c573de8a8c4e6f922d68e8e` | 998 commits | all 112 runs, merged with d58ff5dcc5 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..af173848ff1eb4ab90f58bb6f1af26bb044c2b2e` | 1082 commits | all 120 runs, merged with 109e90874a, e933eeb6f7 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..546444fd1dec874229bb9d8c877485114f4c0010` | 181 commits | all 122 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..546444fd1dec874229bb9d8c877485114f4c0010` | 181 commits | all 122 runs, merged with 54e260db32 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..546444fd1dec874229bb9d8c877485114f4c0010` | 181 commits | all 122 runs, merged with 8caa802a66, fe34dac1d5 | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..a33a09efc31e0c77a4a26493c2b36740b2fb47dd` | 157 commits | all 131 runs, merged with master only | passed |
