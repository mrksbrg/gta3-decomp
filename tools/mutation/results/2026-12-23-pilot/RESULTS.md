# Pilot files: all 1,090 mutants of Sprite.cpp, Coronas.cpp and TrafficLights.cpp, 2026-12-23

Same tool, operators and harness as the full run of 2026-11-22 (19 scenarios x 3 seeds x
3000 frames, `run.py --sample 0 --lanes 4`), on commit 5b854d7b.

| File | Killed | Survived | Not reached | Killed where the replays reach |
| --- | --- | --- | --- | --- |
| `src/renderer/Sprite.cpp` | 497 | 92 | 2 | 84.4% |
| `src/renderer/Coronas.cpp` | 202 | 95 | 31 | 68.0% |
| `src/control/TrafficLights.cpp` | 97 | 74 | 0 | 56.7% |
| all | 796 | 261 | 33 | 75.3% |

**Interruption.** After 434 mutants every build began to fail at once (11:16; cause not
found) and 656 mutants were recorded as compile errors. Those records were removed after a
test build worked again, and the 656 mutants were run from 11:59 to 12:46. The final result
has no compile errors. All baselines were reproduced at the end.

**Recheck.** The campaign's replay baseline is commit b826b3a6, which adds the engine-sound
fix (one line in Ped.cpp). 100 of the 1,057 tested mutants, drawn at random (seed 20261223),
were run again on that version: all 100 verdicts are the same, at the same run and frame.

Raw data: `results.jsonl`, `recheck.jsonl`; `report.md` has every function and operator.
