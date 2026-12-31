# Lane lap1: drafts that a check refused

Each one says what it would gain and what stopped it, so that another lane can try it. Nothing here is in `src/`.

## `sampman_milesStreams.cpp`, 8.88 to 9.84 (31 December)

The draft is in [`sampman-streams.patch`](sampman-streams.patch), seven steps with `--trial left-out`. Only the fourth is refused, Recipe E
`PlayMP3s` in `StartStreamedFile` (series lap1-417, undone, as the score only rises from this step on):

```
trial   FAIL: not the same words: line 284: PlayMP3s returns at several places, so its words cannot stand here for the call; nor the same logic
```

At one of its exits the old code does `nFile = 0; _bIsMp3Active = FALSE;`, then opens file 0. In the draft the helper sets the flag and gives
FALSE, and the caller then sets `nFile`. One of the two is a local variable whose address nobody takes, the other a flag of the file, both get a
number, and nothing reads either in between. So the wish for `logic.py`: two such assignments in a row may change places.

## `sampman_milesMP3List.cpp`, 8.30 to 9.37 (31 December)

The draft is in [`sampman-mp3list.patch`](sampman-mp3list.patch), six steps in `_FindMP3s` with `--trial left-out`. The two G steps that come
first are most of the gain (to 9.26). `trial` accepts them, `proof` does not (series lap1-418):

```
proof   FAIL: no kind of evidence, and it may not go without one either
  src/audio/sampman_milesMP3List.cpp _FindMP3s: `pList` may be read before it is set, so it needs identical code
```

`pList` is read only in the `else` of `if ( bInitFirstEntry )`. `bInitFirstEntry` is set to FALSE at two places, and each time
`pList = _pMP3List` stands a few lines before it in the same block. The one other way out of the first block sets it to TRUE. So `pList` is always
set when it is read. The wish: a row in `checked-variables.csv` for `_FindMP3s` and `pList`, if lane win reads it the same way.
