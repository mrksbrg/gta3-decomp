# Code Health and coverage baseline, 2026-12-11 (commit b8638279)

Tools: cs-mcp 1.5.24 (embedded CLI 1.0.59), driven by `tools/codehealth/score_all.py`;
coverage from `tools/replay_harness/coverage_run.sh` (19 scenarios in scenarios.txt x 3 seeds x 3000 frames).

## Code Health (local scoring, 355 of 484 files under src/)
Mean 7.84, median 9.46, LOC-weighted 4.0. Red (<4): 56 files, 135,908 LOC. Amber (4-9): 101 files,
58,668 LOC. Green (>=9): 198 files, 26,877 LOC. 129 files get no score (127 headers, plus
MenuScreens.cpp and TimeStep.cpp). Worst directories by weighted score: peds 2.1, skel 3.0, audio 3.4,
core 3.6, weapons 3.6, entities 3.6, control 3.6.

## Coverage (src/ only)
All runs: 53.25% lines, 45.42% branches. Startup only: 19.8% / 13.8%. Best single scenario 40.5% lines.
(The 2026-11-21 figure was 51.8% / 43.9% with 13 scenarios; the suite has since grown to 19.)

## Joined (ch_vs_cov.csv): 52 red files with coverage data, 92,492 lines, 51.7% covered
Red and well covered (start here): Physical 92%, Shadows 91%, Particle 85%, CarCtrl 84%, Ped 75%,
PathFind 72%, Streaming 69%, PedFight 70%, Automobile 68%, World 66%, Collision 62%.
Red and poorly covered (needs scenarios first): Script2-6 14-23%, Frontend 21%, Replay 20%,
ZoneCull 20%, Garages 26%, SceneEdit 3%.
