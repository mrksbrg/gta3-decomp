# The safeguards: what each one stops, and which could be relaxed

Status: a proposal, 2026-12-27. Numbers marked (m) are measured, (j) are judged by reading.
They come from the commits, the results files and the fault tests, which are at 95% of their list; the shares will move a little.
"Points" are Code Health points of single files, added up. The base is the tree of round 39.

**Decided on 27 December 2026:** A to D are allowed for one round, 41, and for lane mac only (`trial.py`). E stays as it is.

**Decided on the same day, after round 41:** A to D hold from now on, without an end, for lane mac (after 4d70eee0d) and lane lap2 (after 158ecf1f4, campaign/win-41). The checks stay as in the trial, and so does the line `Trial:` in each commit. Structs with a reference field (E) stay refused.

| Rule | Tried | Kept | Points in single files, kept steps |
|---|---|---|---|
| return | 4 | 4 | 0.9 |
| declaration | 3 | 3 | 3.2 |
| declaration and left-out | 2 | 2 | 2.5 |
| left-out | 51 | 47 | 16.3 |
| long series | 0 | 0 | |

The tools and 183 runs found no fault in them. The runs can't see code that the played build leaves out, so for `left-out` that says little; `everybranch.py` is the check there.

## Where the campaign stands

- 924 files have a score, 529 of them are below 10. They miss 637 points together (m). 333 of the 529 are at 9.0 or above, 14 below 5.
- 14,229 planted faults ran in at least one test game, and the games noticed 50% of them (m). Of 85 files with at least five such faults, 52 reach half, 33 don't.
- The faults were planted in the original code, in the files that the campaign began with. Many small files and helpers have none, so a low share means "look closer", and no share means "not known".

| Faults on | Ran | Noticed |
|---|---|---|
| all lines | 14,229 | 50% |
| a line with `return` | 434 | 53% |
| the line before a `return`, or on it | 916 | 54% |
| a call | 4,747 | 45% |
| an `if` or `while` | 4,336 | 49% |
| a line that draws a random number | 201 | 60% |

So the games alone are no proof for any kind of line: about every second mistake would pass them.

## 1. The checks

| Check | What it stops | Steps refused in rounds since 26 December (m) | Real faults it has found | Recommendation |
|---|---|---|---|---|
| Same compiled code, or another proof (`identical.py`, `putback.py`, `replayed.py`, `logic.py`) | a changed meaning | 7: four in `FireInstantHit`, three that compile differently | not counted here | keep; steps without proof stay on the not-proven list |
| Unset variables (`unset.py`) | a helper that is given a variable by value before it is set | 1 | six helpers in one batch of 24 December | keep |
| Order of calls and random numbers (`callorder.py`, `drawn.py`) | the game draws its random numbers in another order | 0, but 1 in a comparison of splits | two: a blood spot and the rain splashes | keep |
| Left-out code (`everybranch.py`, `wrapped.py`) | a change in code that the played build leaves out | 10 | none | relax, see C |
| All test games before a merge | whatever the others miss | 0 in round 38 | not counted here | keep |
| One function per commit | nothing by itself, but a fault can be found and undone | - | - | keep |

None of the 18 steps refused in rounds since 26 December is known to change the game (j). Most of the harmless refusals came from left-out code.

**Time (m):** the test games of a round take about 10 minutes, the comparison of ten splits 26 seconds, all tool tests about 13 minutes.
The time of `step.py` for one step was not measured.

## 2. The candidates

### A. Moved blocks that contain a `return`

Today such a block may move only if the compiled code stays the same. Asked: may it move as "not proven", too?

- **Opens (m, estimated from drafts that were scored, not all compiled):** 61 files gain, 8.0 points with one step each. In 34 of them (4.5 points) no
  block without a `return` helps. Six files reach 10 at once. Later steps in the same files would add more; that was not measured. Tried were the
  five largest blocks per function and kind, of at most 70 lines and four parameters, in which every `return` gives the same constant or nothing.
- **Which script proves it:** `logic.py`. It fills the helper in again and walks both versions side by side. It found 56 of the 61 the same. Into these I
  planted 168 slips: a wrong `return` in the helper, a wrong value at its end, a call that forgets the `return`. It noticed 145. I read the places of
  the other 23: none of them changes anything, because nothing follows the block or its end is never reached.
- `putback.py` helps less: of 13 drafts that compiled, 5 had the same code and 2 more with the helper put back.
  44 others didn't compile, mostly because my quick drawing doesn't pass on class members; a hand-drawn step does that.
- **What stays unseen:** the types of expressions, and whatever `logic.py` can't read (5 of 61, which would stay refused). For 54 of the 61, no planted fault
  that ran is known in the function, so the games' eye for them isn't known.
- **Recommendation: allow**, if `logic.py` finds both versions the same, the block moved word for word, all other checks pass and the step goes onto the
  not-proven list. Not in left-out code, and not with different values in the `return`s.

### B. Splits with a new declaration line, or with a repeated constant table

| File | Score now | After the split, in the drafts | New file |
|---|---|---|---|
| `crossplatform.cpp` | 6.08 | 8.54 | 7.51 |
| `GameTidy.cpp` | 6.75 | 8.95, with the steps of C | 7.81 |
| `Particle.cpp` | 7.73 | 10 | 8.23 |
| `ControllerConfig.cpp` | 8.38 | 9.24, drawn at 7.88 | 9.20 |
| `ControllerText.cpp` | 9.34 | 9.68, drawn at 8.77 | 9.58 |
| `FileLoader.cpp` | 9.38 | 9.24, drawn at 8.67: no longer worth it | 9.68 |

- **Risk:** low (j). A wrong declaration doesn't compile or doesn't link, and Windows compares the compiled code of every function. One draft did define
  three variables twice; the check for splits refused it, before any commit.
- **Recommendation: allow** one new declaration, and constant tables of several lines that stand unchanged in both files, if the compiled code is the same.

### C. Left-out code: moves, and new helpers that no build here compiles

- **Opens (m):** `Script5Collective.cpp` 5.19 to 9.11 (new files 6.35 and 8.81), `GameTidy.cpp` 6.75 to 7.50, `AudioQueue.cpp` 8.17 to 9.45 (with a split),
  `AudioLogicVehicle.cpp` 9.09 to 9.84, `PadRead.cpp` 6.42 to about 6.7. The steps are drawn already: `steps-that-wait.csv`.
- **Risk:** the played game can't change, because this code isn't in it. A mistake would show only when somebody builds for another platform, and no test
  here would notice. `everybranch.py` found the first ten waiting steps the same in text or logic, and reading them showed no fault. For the move of
  `Script5Collective.cpp` the files also compile with the code switched on.
- **Recommendation: allow**, on a list of their own ("not proven, not playable"), if `everybranch.py` or `logic.py` finds old and new the same.

### D. Longer series that may drop in between

- A series may already lower the score on the way; only its end counts. The limit is 20 steps.
- **Measured from the series logs:** 964 series were kept and 246 undone. 156 of the undone ones had no accepted step at all, 86 had one to five, only 4 had more.
  Of the kept ones, 25 had 16 to 20 steps. So the length of a series is rarely what stops a file.
- **Would open:** at most a few large files such as `Script6.cpp` (4.50) and `CamHeight.cpp` (7.14). Not measured.
- **Risk:** low. Every step keeps all its checks, and the series is undone as a whole if it misses.
- **Recommendation: allow** up to 60 steps, if the goal score is written down at the opening. Expect little from it.

### E. Structs with a reference field

- **Would open:** `Clouds.cpp` (8.67), `ShadowsStatic.cpp` (9.38), `ShadowsEntity.cpp` (9.68): 2.3 points at the very most.
- **Risk:** these functions write to the argument, they don't only read it. The games notice 220 of 237 faults in `Clouds.cpp`, but only 3 of 36 in
  `StoreStaticShadow`.
- **Recommendation: not now.** If at all, for `Clouds.cpp` alone.
- `Sprite2d.cpp`, `EventList.cpp` and `ParticleAdd.cpp` wait for something else: functions of the same name. That is a limit of the tool, not a rule (1.8 points at most).

### Relax more where the games notice most faults?

As a second look, yes; as the rule, no. Only 85 files have a usable share, and most functions that candidate A would open have none.

## 3. What would open the most at the least risk

1. **A**: by far the most files.
2. **B** and **C**: few files, but among the lowest, and the work is drawn already.
3. **D**: harmless, with little to expect.
4. **E**: leave it.

A to D add up to a small part of the 637 missing points. Most of the 529 files are held back by what their code is like, not by a rule.
Which check holds back each single file isn't counted yet; that part follows with the last numbers of the fault tests.
