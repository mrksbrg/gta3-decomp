# Code Health with cs-mcp 1.5.28, 2026-12-23 (commit d2e69b95)

The same 484 files as on 2026-12-11, whose code differs only by the engine-sound fix (one
line in Ped.cpp). 355 files get a score, as before; LOC-weighted mean 4.00. Three scores
changed, all because 1.5.28 finds *Code Duplication* that 1.5.24 did not report (both
versions run on the same files):

| File | 1.5.24 | 1.5.28 | Duplication newly reported in |
| --- | --- | --- | --- |
| `src/animation/AnimBlendSequence.cpp` | 9.53 | 8.95 | `Uncompress`, `CompressKeyframes` |
| `src/core/re3.cpp` | 4.26 | 4.14 | one more `ReadIniIfExists` overload |
| `src/objects/Object.cpp` | 6.86 | 6.46 | `DeleteAllMissionObjects`, `DeleteAllTempObjects`, `DeleteAllTempObjectsInArea` |

The other 352 scores are identical to the last digit. The 1.5.24 results stay in
`../2026-12-11/`.
