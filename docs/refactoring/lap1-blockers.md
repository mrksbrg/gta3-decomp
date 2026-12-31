# Lane lap1: drafts that a check refused

Each one says what it would gain and what stopped it, so that another lane can try it. Nothing here is in `src/`.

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
