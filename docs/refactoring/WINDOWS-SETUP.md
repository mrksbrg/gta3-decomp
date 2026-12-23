# Setting up another Windows computer

Written on 2026-12-23 and **not yet tried on a second computer**. Correct it there.

1. Install Git, Python 3, Node.js, and Visual Studio 2022 Build Tools with *Desktop
   development with C++* and a Windows 10 or 11 SDK. Keep the computer plugged in and turn
   sleep off.
2. Get the code: `git clone --recursive <the campaign's repository> gta3`, then
   `git switch refactoring/campaign`.
3. Prepare the game folder as `tools/replay_harness/README.md` says (*Comparing two
   builds*): your own GTA III PC installation, re3's `gamefiles/` copied in, the Play
   disc's `audio/`, and the two DLLs from `vendor/`. Never commit any of it.
4. Write `build/refactoring-machine.json`, for example
   `{"lane": "lap1", "game_dir": "D:/gta3", "parallel_games": 2}`.
5. If it will refactor and not only replay:
   `npm install -g @codescene/codehealth-mcp@1.5.24` and `CS_ACCESS_TOKEN` in the
   environment.
6. `python tools/refactoring/test_tools.py`. The gate tests need MSYS2's gcc.
7. `python tools/refactoring/gate.py init` builds the baseline (no window opens).
8. The determinism check, which does open game windows. Do not use the computer for
   replays until every run is identical:

   ```
   python tools/replay_harness/compare.py F_BASE F_BASE --game-dir D:/gta3 --seeds 2 --frames 2000 --jitter 3 --scenario freeroam,armed,wanted=3
   ```

   with `F_BASE` = `<game folder>/harness_refactoring/baseline/re3_baseline.exe`.
