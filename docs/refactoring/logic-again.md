# Older steps judged again with logic.py

On 2026-12-30 `logic.py` was repaired (copies of truth values, start values, copies of a
reference). All kept steps were then judged again: 3022 of them could be judged, and 230 of
those are refused today for at least one function. `logic-again.csv` lists the 230.

Each was also judged with `logic.py` as it stood on the shared branch when the step was made:

| Then | Steps | What it means |
|---|---|---|
| accepted | 3 | read one by one, all right |
| refused | 86 | the step never rested on `logic.py`; column `stood_on` says on what instead |
| no `logic.py` yet | 141 | older than the check; column `stood_on` says on what instead |

The three that were accepted then and are refused now:

- `3b16fe56c0` SplashToAllSidesOfCar: offsets, factors and the order of the random numbers are
  the old ones at all four sides. Nothing there can change `i`, so today's refusal is too strict.
- `676d3c5bf9` ProcessProjectiles: the same text; `continue` became `return` at the end of the loop.
- `a2a9656ba0` CCutsceneMgr::Update: `ms_cutsceneName` is an array, so the function gets its
  address and reads the name when the old code did.

15 of the refused ones name no evidence of their own in the message, or only a pending one. They
were read as well and are right.

34 of the steps older than `logic.py` stood on nothing but the games of their round. They were
read beside the old code, too, with the lines around them where the outcome depends on those
(start values of `lostTraction` and `traction`, the loops in `WrapAngle` and `WrapPedAngle`, the
order of eleven arguments in `FindProximityOfCorner`, whether anything changes `pDriver` while the
car blows up). All 34 are right.

The other 178 rows had evidence of their own and were not read again: column
`read_on_2026_12_30` is empty there. No step was undone.
