# Lane lap1: drafts that a check refused

Each one says what it would gain and what stopped it, so that another lane can try it. Nothing here is in `src/`.

## `sampman_milesChannels.cpp`, 9.84 to 10 (31 December)

The draft is in [`sampman-channels.patch`](sampman-channels.patch): four steps, one after the other.

| step | recipe | what | score after it | check |
|---:|---|---|---:|---|
| 1 | E | `InitialiseChannel`: finding the address of a sample goes to `cSampleManager::FindAddressOfSample` | 9.68 | **refused**, below |
| 2 | E | `InitialiseChannel`: giving a 2D channel its sample goes to `Initialise2DChannel` | 9.84 | passed, identical code |
| 3 | E | `InitialiseChannel`: giving a 3D channel its sample goes to `Initialise3DChannel` | 9.84 | passed, ready function |
| 4 | G | `FindAddressOfSample`: return at once for a sample of a ped | 10 | never came to its turn |

Step 1 lowers the score by itself, so the steps need a series. Without step 1 there is no gain: series lap1-405 (steps 2 and 3
only, reverted) and lap1-406 (none) were undone.

The new function needs private members of the class, so `sampman.h` gets one line for it. Two forms were tried: the plain line, as in
the patch, and the line in an `#ifdef AUDIO_MSS` pair of its own. The plain line passes `member`. For the second form there is no
other verdict: series lap1-406 stopped it first, as it was opened for the .cpp file only.

What `step.py` says about step 1 with the plain line:

```
same    NOT PROVEN IDENTICAL: not the same code in src/audio/sampman_milesChannels.cpp: cSampleManager::InitialiseChannel differs
the function is not put back, because of:
  src/audio/sampman_milesChannels.cpp is empty in the played build: only identical code counts
nor in another way: not a step of Recipe C, D or E in one .cpp file
calls   ok, no order of two calls in one expression is seen to change
proof   FAIL: logic.py cannot follow this step, or the order of two calls is not to be seen.
  not the same words: line 99: cSampleManager::FindAddressOfSample returns at several places, so its words cannot stand here for the call
```

## `FrontendPs2Input.cpp`, 9.38 to 10 (31 December)

The draft is in [`frontend-ps2-shoulders.patch`](frontend-ps2-shoulders.patch): Recipe G with `--trial left-out`, one step for each of
`ReadLeftShoulder` and `ReadRightShoulder`. They are twins, a `switch` with one case that does something. The file compiles with
PS2_MENU on. Both steps were refused with the tools of 0bfdcc29d (series lap1-408, undone):

```
trial   FAIL: not the same words: ReadLeftShoulder, line 180: `PAGESTATE_HIGHLIGHTED PAGESTATE_SELECTED` became ``; nor the same logic: with defined PS2_MENU true: src/core/FrontendPs2Input.cpp ReadLeftShoulder
trial   FAIL: not the same words: ReadRightShoulder, line 198: `PAGESTATE_HIGHLIGHTED PAGESTATE_SELECTED` became ``; nor the same logic: with defined PS2_MENU true: src/core/FrontendPs2Input.cpp ReadRightShould
```

`logic.py`, asked for each half of the change by itself:

| part | answer |
|---|---|
| only the empty cases go | the same; but the score stays at 9.38 |
| the `switch` with its one case becomes an `if` | did `switch menu -> m_pageState`, now `test menu -> m_pageState == PAGESTATE_NORMAL` |
| the two `if` become one with `&&` | the same |

So one thing is left: a `switch` with one single value and no default does the same as `if(x == value)`.

## `mainSplash.cpp`, 9.68 to 10 (31 December)

Recipe A for `LoadingScreen` (its two lines of text as one struct, about 40 calls in 11 files) is refused by `proof`: "WinMain: `message` may be read before it is set, and the step does not touch it"; and no run executes 20 of its 44 changed lines.
