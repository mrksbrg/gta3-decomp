# Draft: Recipe AA - Ask for the Group First

A proposal, not in force. It is Recipe O for the labels of a `switch`.

**Need:** in a `switch`, four or more labels in a row do the same thing, and CodeScene counts each label as a branch. The function is flagged as complex although it only knows three or four cases.

| File | Now | After | Function | Labels |
|---|---|---|---|---|
| `ControllerTextKeyboard.cpp` | 9.55 | 10 | `GetTextOfSpecialKey` | 12 |
| `events.cpp` | 8.97 | 9.38 | `SetNamedKey` | 12 |
| `CarCtrlChooseModel.cpp` | 9.68 | 10 | `ChooseCarModel` | 7 |
| `Script5AreaChecks.cpp` | 9.68 | 10 | `JudgePlayerInAreaCommand` | 4 |
| `ScriptCoordinates.cpp` | 9.68 | 10 | `JoinRoadsToCoords` | 5 |
| `ExplosionUpdate.cpp` | 9.68 | 10 | `DoEffectsOfType` | 5 |
| `CameraTrainNodes.cpp` | 9.52 | 9.84 | `LoadTrainCamNodes` | 12 |

Together 2.46 points. An estimate for every file below 10, in all lanes, gives at most about 9.5 points in 33 files, but it is too high: it only joins the labels and doesn't count the new `if`.

**How:**
1. The largest group of labels becomes `if (IsOneOf(value, A, B, C, D)) { ... } else switch (value) { ... }`, with `src/core/OneOf.h`. The constants keep their order.
2. The lines of the group move word for word, without their `break;`.
3. If the `switch` then has only its `default`, it goes, and its line stands behind the `if`.

**Not when**
- the case above runs on into the group, or the group runs on into a case that does something,
- the value is a call or changes something, since it is now read twice (`ShowSirenOrSign` was left out for that),
- the group does nothing: `ActByStatus` in `CarAIMission.cpp` goes from 9.63 to 10, but with an empty `if`,
- the score falls: `LoadPathSplines` in `CameraCutscene.cpp` goes from 9.14 to 8.93.

**For and against:** where the `switch` goes away (`ChooseCarModel`, `SetNamedKey`, `GetTextOfSpecialKey`), the code is shorter and plainly easier to read. In the other four, a list of labels becomes a list of arguments, and an
`if` stands in front of a `switch` over the same value. That is mostly better for the score and not for the reader. A narrower recipe with only the first three files brings 1.18 points.

**What the checks say** (`step.py --recipe O`, not committed): scope passes for all seven files. The table check refuses all seven ("not the old words"), since Recipe O only knows chains of `==` and `!=`.
So the later checks of `step.py` did not run. Asked by itself, `guard.py` passes all seven, and each file compiles with clang.

**Compared outside the game:** the compiled code of the old and the new file, with clang for two processors, each with `-O3` and `-Os`.
- The same in all four: `CarCtrlChooseModel`, `events`, `ExplosionUpdate`. The same in two of four: `ControllerTextKeyboard`, `ScriptCoordinates`, `CameraTrainNodes`.
  What differs in the other two settings: line numbers of `assert` (`ScriptCoordinates`), two instructions in another order (`CameraTrainNodes`), and at `-O3` a differently compiled `ControllerTextKeyboard`.
- `Script5AreaChecks` differs in all four, because the questions come in another order. A small program called the old and the new function with every command from -70,000 to 70,000, in 560,004 cases: no difference.
  Four planted mistakes were all noticed.

Nothing was run in the game, and nothing was compiled with the compiler of the Windows computer.

**Needs before it can be adopted:** a check that writes down for each label which lines run, in the old and in the new code. `splitswitch.py` already does that for two switches.
