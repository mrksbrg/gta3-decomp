# Draft: Recipe B - Both Halves

A proposal, not in force. It is a kind of split, Recipe S for half a function.

**Need:** some functions hold two whole bodies: `#ifdef A`, one body, `#else`, the other body, `#endif`, and nothing else. A reader needs only one of
them, and a finding in either half counts for the file. In this lane, five .cpp files below 10 gain from the split. The scores are of the file that
keeps the half of the played game, then of the new file:

| File | Now | Keeps | New |
|---|---|---|---|
| CollisionVertical.cpp | 6.42 | 9.21 | 6.92 |
| CollisionLineModel.cpp | 8.17 | 9.21 | 8.43 |
| CollisionTestLine.cpp | 8.79 | 9.53 | 9.22 |
| CollisionLine.cpp | 9.17 | 9.27 | 9.68 |
| SampleManagerStart.cpp | 7.86 | 8.25 | 9.38 |

The first two are drafted here. The others are measured by a script only. For the last one, the half of Linux and macOS would move and the half of Windows stay, or the other way round.

**Use when** the whole body of the function is such a pair, each half has at least 10 lines, and the new file has a clear theme (here: the version for the vector unit of the PS2).

**How:**
1. The half that the played game leaves out goes with the same function head into a new file, `#ifdef A` around it, with the same `#include` lines.
2. The other half stays, with the same head, and `#ifndef A` around it.
3. No word of either body changes.

**Not when** a line stands before or after the pair, or when a half uses a `static` function or variable of the file.

**What the checks say:** guard.py passes, and logic.py finds every place the same. everybranch.py stops: it finds the function twice and knows no rule for that.
What the compiler reads was compared before and after, once with VU_COLLISION and once without: the same text each time. The machine code
of the played setting (clang, Mac build) is identical.

**Needs before it can be adopted:** a rule in everybranch.py that compares both settings of the switch after the preprocessor, as done here, and splits.csv has to take half a function.
