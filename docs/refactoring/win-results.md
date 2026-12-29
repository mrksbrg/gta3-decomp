# Results of the checks of lane win

**Three new recipes are in force for every lane: J, W and O** (2026-12-28 18:57, by the owner's decision). Copy `tools/`, `docs/refactoring/` and the whole test driver (every `src/extras/` file with `arness` in its name) from `campaign/win-01` as files, from the commit that brings this line or a later one, but keep your lane's own files there; never merge that branch. `step.py` takes the recipes from there on.

- **J, Command Table:** a `switch` over many script commands becomes a table of functions. `draft_commandtable.py FILE` writes a first draft. First try: `ScriptCommands200.cpp` 8.07 to 10.
- **W, Value Table:** a `switch` that only gives constants becomes a table of values. `draft_valuetable.py` writes a first draft. First try: `PickupGoods.cpp` 9.02 to 9.36.
- **O, One of These:** a chain `id == A || id == B || id == C` becomes `IsOneOf(id, A, B, C)`.
- **How, when not, and what each check proves:** `playbook.md`, Recipes J, W and O. One function per commit, as always; every step is played, and the relaxed rule applies (*Not proven*).
- **W without the Windows compiler:** your check compares the texts; the program that tries every input runs before the round.
- **V, Shared Values, and R, Results in a Struct, are on, too** (2026-12-28 20:12): three or more values that a block takes (V) or gives back (R) go through a small struct, which only holds plain values. `playbook.md`, Recipes V and R.
  - The struct stands in the `.cpp` file. A field that is a reference is refused, and so is a text in quotes as a value.
  - V: write the values in the call, in braces. A struct variable that is filled first is refused if it takes arrays.
  - What the old code read again each time, hand over as it was: the pointer `node`, not `*node`.
  - The same block in a second function: Recipe D, with the struct that is there.

**Round 53 passed** (2026-12-29 00:10), 188 of 188: 51 steps of lane win on top of campaign/win-52, in files lent by lanes mac and lap2. Nothing has to be undone.

- **24 files are better, 10 of them at 10 now;** together 10.45 points. By recipe: E 26, D 5, P 5, W 5, V 4, G 3, A 2, O 1. All steps with the new recipes (W, V, O) stay.
- **Twelve more steps were taken back before the round:** three series of Recipe A about long argument lists in the car traffic, whose last step the check refused, so that the score didn't rise.
- **Not proven, read by eye:** 6e8a9f1db, 424986c81, 85e325199, 032d89fc5, a495fe2ef, 58fe81501, a1afd636a, deba9d809, 11c02d062, 1b25c4510, 954ca1868, eb83cd4af and 840c58539; and the tables and chains c568983f7, e055dd983, 737db3a6a, 17eb76af3, 19911dea8 and 1660e6c3f.
- **No file was split. Nothing breaks** in 185 build settings.

## Rounds, newest first

- 2026-12-29 07:36 THE TEST DRIVER IS AT 10 in every file (f23662aaa, four commits): long functions became small ones, and long chains became tables in the old order. Only `src/extras/harness*` changed. All 195 games, played with the new driver on the game code of the campaign branch, gave the recorded traces. Copy the whole driver before the next push.
- 2026-12-29 07:14 PASSED: campaign/win-60 at 61aaa0cd0630c62be020404af5d1bbb9f83a1736, merged with master 4c341cb04b00ed23e46621cac64c44ede6dcc86d, 195 of 195, the merged src/ is tree 4cfacce04e36bb3da1b3d23b8eaad4900c25cdf6
- 2026-12-29 05:38 PASSED: campaign/win-59 at 826758edf153d7b22c23d2c11b168af5835973a7, merged with master 4c341cb04b00ed23e46621cac64c44ede6dcc86d, 195 of 195, the merged src/ is tree 0d984a1e3e69024368d254bb15f98a1ae0495536
- 2026-12-29 05:11 PASSED: campaign/win-58 at 9e3fd2548cda3c5da02203df866700a2615d835f, merged with master 4c341cb04b00ed23e46621cac64c44ede6dcc86d, 195 of 195, the merged src/ is tree d82d311da8b6841d29e1a1469b90657432e75214
- 2026-12-29 03:54 PASSED: campaign/win-57 at 0c09beb05d1483f3062e98407eeb34d6ec6b9f48, merged with master 4c341cb04b00ed23e46621cac64c44ede6dcc86d, 195 of 195, the merged src/ is tree 8669fe41ec0229f631b2fd0740f8689878e28a8f
- 2026-12-29 07:20 ROUND 60 PASSED, 195 of 195: 64 steps of lane lap1 and 13 of lane win on top of `campaign/win-59`; pushed as `campaign/win-60`. By recipe: E 49, P 12, D 9, G 3, V 3, R 1, and all of them stay. New at 10: `CdStream_win.cpp`, `ClumpRead.cpp`, `PedOnGround.cpp`. No game hung. One game (s135 seed 1) was otherwise once in the state of its shadows, at frame 1301, and then the same as always 20 times out of 20, as s81 seed 1 and s99 seed 1 were in earlier rounds; what the player can see and the trace were the same. Hangs from here on are counted for each round: 0 in 195 games.
- 2026-12-29 05:42 ROUND 59 PASSED, 195 of 195: 89 steps of lane lap1 on top of `campaign/win-58`, see `lap1-results.md`; pushed as `campaign/win-59`. One game (s23 seed 3) hung on its first play and was the same as always on the second. The stacks show the old hang, `CdStreamSync` waiting for `CdStreamThread`, which the original has too; see `suspected-bugs.md`. The game without the test driver was started once in a window and once in full screen, and both opened in the right size.
- 2026-12-29 05:15 ROUND 58 PASSED, 195 of 195: 31 steps of lane win (E 11, A 8, P 8, M 2, D 1, G 1) on top of `campaign/win-57`; the joined branch is pushed as `campaign/win-58`. All 31 stay. New at 10: `CollisionTestVerticalLineBox.cpp`, `PlayerNextTarget.cpp`, `Fire.cpp`, `PedKillObjective.cpp`, `CarCtrlPeds.cpp`, `CarCtrlWeave.cpp`, `PathNodes.cpp`, `AudioLogicGarages.cpp`. New among the unproven steps, all read by eye: 3e25c640a, ef332243e, bcf207651, 2518996f9 (rows 5, 7 and 13 of `play-by-hand.md`). Three series were undone before the round because the score did not rise. Good to know: a `switch` split in two, with the second one behind `default`, is refused, because the value is read twice; `IsOneOf` replaces chains of `==`, not the labels of a `switch`.
- 2026-12-29 03:58 ROUND 57 PASSED, 195 of 195: 20 steps of lane win (E 9, G 4, D 2, R 2, V 2, A 1) on top of `campaign/win-56`, together with 57 of lane lap1; pushed as `campaign/win-57`. All 20 stay. New at 10: `Stats.cpp`, `ShadowsCast.cpp`, `ParticleRender.cpp`, `Skidmarks.cpp`. The first round with the seven new games. New among the unproven steps, all read by eye: 9f71eda97, 072b56727, 3c27f2f25. Refused and left out: three in `ObjectDamage.cpp` (the order of random numbers does not stay), three in `ExplosionAdd.cpp` (its fields are private), `Lights.cpp`, `ClumpRead.cpp` and `TexRead.cpp` (no run plays the lines), one in `PedOnGround.cpp` and one in `Boat.cpp`.
- 2026-12-29 02:52 ROUND 56 PASSED, 188 of 188: the game code of `campaign/win-55` with the longer test driver and nothing else, pushed as `campaign/win-56`. A round plays the games that the coverage map lists, and the map does not hold s133, s135 and s137 to s141 yet. These seven were played apart from the round, with the game code of round 55: same as the original. A new map takes them into the rounds.
- 2026-12-29 02:52 THE HANG of s18 with seed 2 (`freeroam,car=taxi,inwater`), seen once at 02:19 at frame 680 in a trial build: the main thread waited in `CdStreamSync`, the disk thread stood at the top of `CdStreamThread`. The untouched original hung at the same two places in another game on 2026-12-28. Played again in the build of round 56 (the game code of round 55): 21 starts, 20 played to the end and gave the same as the original, 1 ended before the game began, as about 2 in 100 starts do. Nothing is repaired; the row is in `odd-runs.csv`.
- 2026-12-29 02:47 PASSED: campaign/win-56 at c5f2fa24323c88c1f62f5653d2ec78d01b0dab34, merged with master 4c341cb04b00ed23e46621cac64c44ede6dcc86d, 188 of 188, the merged src/ is tree 9cc9dde832ea53daf1780c116a9750efdf750731
- 2026-12-29 02:08 ROUND 55 PASSED, 188 of 188: 13 steps of lane win (E 11, A 2) on top of `campaign/win-54`, together with 70 of lane lap1; pushed as `campaign/win-55`. All 13 stay. New among the unproven steps: ad1bc3c2a, 2504da616 and 637fa9286, read by eye, and d5bb60581, whose words are the same (`logic.py`). Refused and left out: two in `Clouds.cpp` (scratch variables that the caller no longer hands over), two in `ParticleUpdate.cpp` and `CarBuoyancy.cpp` (the order of random numbers is not shown to stay), and several that brought no better score.
- 2026-12-29 02:03 PASSED: campaign/lap1-13 at 544e36d70f and campaign/win-55 at 7b4362f34a, merged together with master 4c341cb04b, 188 of 188, the merged src/ is tree e62c3636bd5e13f1bf0cd0846dab126b4e56d03b
- 2026-12-29 00:05 PASSED, round 53: campaign/win-53 at 61015660da29c09745aeb35a5a2db41a03ad5a91, merged with master 4c341cb04b00ed23e46621cac64c44ede6dcc86d, 188 of 188, the merged src/ is tree 38358482069e6b5977368b57caed06f8333f0ce1
- 2026-12-25 11:40 PASSED TOGETHER: campaign/lap1-08 at 7a4464beac849e9b0deae3d5b55a86523760c1de, campaign/mac-05 at c8659825fd6a971d87b274948fe6b8a26a4e9b83, campaign/win-02 at 45472512154f37b8de1a0a051ac2b17987c82f17 and campaign/lap2-18 at 874db64eec33a6863e0e4e23adf7d48440f19a76, merged in this order with master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree 49ea6e94bdf9904462bb54d35608931c92d9da11. On the way, not played by itself: lap1-08 + mac-05 is tree b70739ab95828068c7ee0b1a9fb16eec56162b64, + win-02 is tree e2d480126ef9cc151d3d36883992e13aa3f471df. A merge of master into one of these branches needs no new round if its src/ holds nothing but these parts.
- 2026-12-25 10:54 PASSED: campaign/win-02 at 45472512154f37b8de1a0a051ac2b17987c82f17, merged with campaign/lap1-08 at 7a4464beac849e9b0deae3d5b55a86523760c1de, which holds master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree cc8754935121664eca5bb07f707167667d766468. It changes nothing on campaign/win-01, where the revert 016c392d stays

**New evidence "replayed lines"** (2026-12-23): where runs execute every line a step changes or adds,
the compiled code need not stay identical. Merge `origin/campaign/win-01`; `step.py` then finds it out
by itself and commits as "Replay: pending, sensitive (replayed lines)". Push those commits soon.
`python tools/refactoring/replayed.py` lists the lines that are not executed. A file under 50% is no
longer closed by that. PLAYBOOK.md, *Replayed lines*, has the rule and its limit.
`identical.py` no longer refuses a header or file for its lambdas or file paths (`CarGen.h`, `re3.cpp`).

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
| `ec8bc39282a601906d978033084cf6ae71412738` | refactor(EmergencyPed): simplify CEmergencyPed::MedicAI | identical code, and the replay of 040e3381..6990df7f | passed: a run that differed once was blamed on it by mistake, see odd-runs.csv |
| `45472512154f37b8de1a0a051ac2b17987c82f17..61015660da29c09745aeb35a5a2db41a03ad5a91` | 140 commits | all 188 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..7b4362f34acda1fd1575b179fd48d380132a35ba` | 217 commits | all 188 runs, merged with 544e36d70f | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..c5f2fa24323c88c1f62f5653d2ec78d01b0dab34` | 288 commits | all 188 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..0c09beb05d1483f3062e98407eeb34d6ec6b9f48` | 374 commits | all 195 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..9e3fd2548cda3c5da02203df866700a2615d835f` | 423 commits | all 195 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..826758edf153d7b22c23d2c11b168af5835973a7` | 523 commits | all 195 runs, merged with master only | passed |
| `45472512154f37b8de1a0a051ac2b17987c82f17..61aaa0cd0630c62be020404af5d1bbb9f83a1736` | 610 commits | all 195 runs, merged with master only; s135_seed1 differed once: state otherwise at frame 1301 (shadows); again 0 of 20, base 0 of 20 | passed |
