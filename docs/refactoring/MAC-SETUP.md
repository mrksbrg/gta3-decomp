# Setting up the MacBook

Written on Windows on 2026-12-23 and **not yet tried on the Mac**. Correct it there.

1. Get the campaign branch and the submodules:

   ```
   git clone --recursive <the campaign's repository> gta3 && cd gta3
   git switch campaign/win-01
   ```

2. Install what the build needs: `brew install premake glfw openal-soft mpg123 libsndfile`.
3. Install the pinned scorer, `npm install -g @codescene/codehealth-mcp@1.5.28`, and set
   `CS_ACCESS_TOKEN` in the environment (never in a file in the repository).
4. Check the tools: `python3 tools/refactoring/test_tools.py` (the gate tests are skipped),
   and `python3 tools/refactoring/score.py src/renderer/Shadows.cpp` must print 1.84.
5. Build once and record the compiler's existing warnings, so that new ones stand out:

   ```
   python3 -c "import sys; sys.path.insert(0, 'tools/refactoring'); import machine; ok, e, w = machine.build(regenerate=True, rebuild=True); print(ok, e[:5]); open('docs/refactoring/warnings-mac.txt', 'w').write('\n'.join(w) + '\n')"
   ```

   Commit `warnings-mac.txt`. On an Intel Mac, or if premake writes other names, put
   `{"mac_config": "..."}` in `build/refactoring-machine.json`.
6. `git switch -c campaign/mac-01`, and start with `src/control/CarCtrl.cpp`: functions
   in `ready-functions.csv` by the usual checks, the others only as identical code. The Mac lacks
   the compiler for that: `step.py` commits such a step as `Evidence: identical code, pending`,
   and a Windows computer lists those to revert.

The game's data files are not needed on the Mac: it does not replay. Never commit them.
