# Results of the checks of lane lap1

## Rounds, newest first

- 2026-12-24 11:05 DRAWING STEPS COUNT ON REPLAYS AGAIN. MERGE campaign/win-01 first. Every replay now also compares, frame by frame, the textures and render states of all 2D and immediate-mode 3D draws and the vertices of 3D effects (shadows, particles, glass, water) with the original. The original plays the same three times, and master b8e6ab6d, campaign/lap2-09 and campaign/mac-04 at d58ff5dc draw the same in all their runs. NOT compared, so these still need identical code or a reader of the difference: models (cars, people, buildings), the settings of shaders, and the trails of bullets (CBulletTraces). The usual rule stays: a run has to execute the changed lines. A build without the newest harness writes no such data, and gate.py now fails it instead of passing it; rounds put the newest harness in by themselves. Two more runs, 122 in all: radar icons on cars, people and objects (s66), and every key asked for (s67: all 192 places of GetIsKeyboardKeyJustDown). Maps measured again.
- 2026-12-24 11:05 ONE STEP TO LOOK AT, c5652e16 (Cam.cpp, CCam::LookBehind), in master. It says that runs execute all its changed lines, but in master's map none executes `while(DeltaBeta < -PI) DeltaBeta += 2*PI;`, and its compiled code is not the same. Read, the line was moved unchanged. It is the only one of 85 such steps in master with other code and a line that is known not to be executed (most of the lines could not be compared any more, as later steps changed them). A run that looks behind while facing the other way would settle it.
- 2026-12-24 10:34 PASSED: campaign/lap1-04 at 109e90874a and campaign/lap2-10 at af173848ff and campaign/mac-04 at e933eeb6f7, merged together with master b8e6ab6d70, 120 of 120
- 2026-12-24 10:17 PASSED: campaign/lap1-03 at 865dc5d72734bea9e374549c4b182342a0a6e4e4, merged with master b8e6ab6d7039f75319cab05de28eb647f0b6339e, 120 of 120
- 2026-12-24 08:17 NEW FILES for you, from mac: Shadows.cpp, ShadowsPermanent.cpp, Particle.cpp, ParticleUpdate.cpp (src/renderer) and src/rw/VisibilityPlugins.cpp. ShadowsStatic, ShadowsEntity, ShadowsCast, ParticleAdd and ParticleRender stay with mac; each has its own row in backlog.csv now. All steps of mac in the five files are in master, so start from a branch that contains master b8e6ab6d.
- 2026-12-24 08:18 NEW FILES for you, from lap2, with the parts already split off them: Collision*.cpp and TempColModels.cpp (src/collision); Vehicle*.cpp, Heli.cpp and Plane.cpp (src/vehicles); Population*.cpp (src/peds); PolRadio*.cpp, Radio*.cpp and Music*.cpp (src/audio); MessageInsert.cpp, MessageNumbers.cpp and MessageText.cpp (src/text). Not Boat*, HeliRender, Messages.cpp and MessagesClear.cpp. They hold steps of campaign/lap2-09, so work on them only in a branch that contains 4d23a514.
- 2026-12-24 10:10 TOOLS, merge campaign/win-01. (1) replayed.py now accepts `return E;` for `if(E) return true; break;` where runs enter that case. Tried on ControllerKeys.cpp: all of GetIsKeyboardKeyDown passes; 42 cases of GetIsKeyboardKeyJustDown are entered by no run, so they still need identical code. (2) New Recipe N for approved never-compiled code, see the playbook. In FrontendButtons.cpp delete only within ProcessButtonPresses: the #ifdef TIDY_UP_PBP at line 118 is in another function and stays, and so does the #define. (3) A correction: since 09:31, the first coverage map also counted the two cheat runs s64, which play otherwise in the coverage build. If you committed a "replayed lines" step since then on a branch that does not contain master b8e6ab6d, the next round checks it again by itself.
- 2026-12-24 09:42 MAPS AND step.py. (1) MERGE campaign/win-01 AGAIN: in the newer map of 09:31 the three runs through the menu's pages did not count, as the clang build rounds one drawing otherwise; the original built with clang does exactly the same, so they count now. With one more run (everything scripts put on the screen and the radar: Hud, Messages, Radar, Pager), 54,076 places are in runs that count, before 51,524. (2) On Windows, step.py now compares the compiled code of every step that touches no header, also for ready functions; where it is the same, the commit says so and is not marked "Replay: pending". (3) Recipe G: `if(E) return true; break;` may become `return E;`, see the conditions there. Drawing steps still do not count on replays.
- 2026-12-24 09:25 MORE RUNS, AND A CORRECTION. (1) Seven more runs, 119 in all: every page of the menu, binding every key, playing with every key and button, the cheats. They execute 3,155 more places (48,522 to 51,677 of 78,806), most of them in Frontend and ControllerConfig; both coverage maps have them. (2) Correction of the line of 07:56: its planted wrong render state changed nothing on the screen, as the icon is drawn that way anyway, so it proved nothing. New faults (a wrong texture filter, wrong fog, a wrong weapon picture) really were missed by the trace. Replays can now compare textures and render states too, but this is still being tried on the original and on three versions: UNTIL A LINE HERE SAYS SO, DRAWING STEPS DO NOT COUNT ON REPLAYS and the rule of 07:56 stays.
- 2026-12-24 09:25 HELICOPTER FAULT (colors[nFrameGen] in CHeli::UpdateHelis): no run reaches the second part of the helicopter explosion, so it cannot explain the runs in odd-runs.csv.
- 2026-12-24 07:56 DOES A REPLAY NOTICE A WRONG 2D DRAWING? Tested with four planted faults in Hud.cpp, one run each. Noticed in every frame: the money text one pixel to the right, and its colour off by 1 of 255. NOT noticed: another weapon's picture in the same place, and a wrong render state (transparency off). So a trace proves positions, sizes, colours and the order of the drawings, but neither the texture nor RwRenderStateSet. For HudDraw.cpp and every other file that draws: steps that move or change the choice of a sprite or texture, or a render state, or the order of a state and a drawing, need identical code (identical.py) or stay undone; steps about texts, numbers, rectangles and colours can count on the replay where a run executes the line.
- 2026-12-24 07:39 step.py now refuses a new function that sets its own copy of a variable (declared again in it) while the caller still reads the old one (the colPoint case). All 3529 steps of all lanes were searched: no accepted step loses a value. Merge campaign/win-01
- 2026-12-24 07:39 ANSWERS: a return in each case of a switch is in the playbook (recipe G), and no check refuses it. warnings-win.txt names CarCtrlRails.cpp. PedCarJack.cpp compiles with all switches at 4d23a514 (fd73e53f). Still to do: one-line helpers `return a && b;` with several callers
- 2026-12-24 06:37 YOUR WISHES for replayed.py, after merging campaign/win-01 and master b8e6ab6d: (0) the lost coverage of Camera*, Controller*, Streaming*, World*, winInput and winSystem is back, from a new measurement of that master. (1) A new struct that only stores is allowed, see PLAYBOOK, *Replayed lines*. (2) Moved blocks that are longer than the lines above them are matched by function now; if LoadHandlingData is still refused, write the exact message here. (3) A changed call in a one-line loop counts if the measurement shows that the body ran, which it can tell; nothing had to change. (4) A helper that two branches call: each call counts if the lines it replaces were measured and it stands right after the same line, which stands only once. (5) NOT done: the last `return` in Pad.cpp after a switch over every case. The compiler does make code for it, for a mode that is none of the cases; it is missing from the line table only because it is merged with the `return` above. Keep that line as it is, or keep the code identical
- 2026-12-24 06:24 NOT PROVEN, and in master: undo c5652e16cae38db9d70018fab3bf950278e75b0c (Cam, CCam::LookBehind, the line `while(DeltaBeta < -PI)`). No fault is known and all runs passed, but the proof is missing: the lines are executed by no run of the new measurement of master, or only by runs that the coverage build plays otherwise than the game's build. The compiled code differs as well. Undo it in your newest branch that is not frozen, or do it again so that the code stays identical
- 2026-12-23 23:52 PASSED: campaign/lap1-02 at 5973128dadcac470ae789a3fcfb2957ae63d98b9, merged with master ffdc11d8 (tree 2d896ab3), 91 of 91, same files as the combined round
- 2026-12-23 23:52 PASSED: campaign/lap2-03 at 4afb84b6d817d3e5f4ab50f307632837c2fe0347 and campaign/lap1-02 at 5973128d, merged together with master 85b9ed0b (tree 5d0be756), 91 of 91
- 2026-12-23 21:47 PASSED: campaign/lap1-02 at 5973128d, campaign/lap2-02 at c9d081a6 and campaign/mac-03 at 7c40afd1, merged together with master d3956e22, 91 of 91
- 2026-12-23 21:42 PASSED: campaign/lap1-02 at 5973128dadcac470ae789a3fcfb2957ae63d98b9, merged with master d3956e22f09fef43779ad7cc1d218b1af5413acc, 91 of 91

**The mutation list of 2026-12-23 has changed:** `lap1` now begins with World.cpp, Streaming.cpp and
Camera.cpp (new: 1,039 mutants, 664 on lines that runs execute). Fetch and merge
`origin/campaign/win-01` first; the command is the same, `python tools/mutation/night.py lap1`, also
after a trial. It tests the game code of c00f8a95, where these files are still whole. The results
count for the files split off from them, as with earlier splits: commit the splits with their rows in
`splits/lap1.csv` (rows already in `splits.csv` count too). ControllerConfig.cpp and win.cpp are not in
the list: runs reach only about a third of them, so new scenarios come first.

**Splits of files without a mutation score, or with one below 50%, are possible now** (2026-12-23).
Merge `origin/campaign/win-01`; `step.py --recipe S` then compares the compiled code by itself and
commits. Every function and variable of the original must be there exactly once in the resulting
files, with the same code and initial value. Both sides are compiled **without optimisation**, so a
function may be in another file than its callers. It also accepts: a repeated `#define` with exactly
the text it has in the original; an `extern` line with the type of the definition; a small `static`
helper in two files, if it keeps no data. It refuses a moved global with a constructor that uses
other globals, or that other files use before main. The step is still "Replay: pending, sensitive".

**The mutation run planned for this laptop tonight is cancelled** (2026-12-23): it refactors instead,
and the desktop tests the faults.

**New evidence "replayed lines"** (2026-12-23): where runs execute every line a step changes or adds,
the compiled code need not stay identical. Merge `origin/campaign/win-01`; `step.py` then finds it out
by itself and commits as "Replay: pending, sensitive (replayed lines)". Push those commits soon.
`python tools/refactoring/replayed.py` lists the lines that are not executed. A file under 50% is no
longer closed by that. PLAYBOOK.md, *Replayed lines*, has the rule and its limit.
`identical.py` no longer refuses a header or file for its lambdas or file paths (`CarGen.h`, `re3.cpp`).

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
| `4c36a7cf299cc5aff36ee47fc1d209f883e1d357..19f859bb6d83d5a67f05eeef0aae2127407b7469` | 369 commits, 97679cda included | build and all 78 runs, merged with master at 4c36a7cf | passed |
| `8a15da9542d6a07ea747ff4962ab9b18e97ab063..5973128dadcac470ae789a3fcfb2957ae63d98b9` | 323 commits | all 91 runs, merged with 7c40afd162 | passed |
| `1973c75e3d4adca895c068816982564f8a1ec4ee..865dc5d72734bea9e374549c4b182342a0a6e4e4` | 399 commits | all 120 runs, merged with master only | passed |
| `283cccdd2beefa80f0f9ba2864e6fc8966d82fb7..109e90874aceb72ced0f90c3977353b977a1f50d` | 1056 commits | all 120 runs, merged with af173848ff, e933eeb6f7 | passed |
