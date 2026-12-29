# Candidates for new recipes

Status, 2026-12-28 18:57: the owner has adopted H, W with K, O, V and R for all lanes. B and I are not adopted.
**In force:** H, which is **Recipe J** in the playbook because H was taken, W (with K), O, V and R.
The text below is that of the proposals. What holds is in [`playbook.md`](playbook.md).
"Points" are Code Health points of single files, added up, counted again on the joined code after round 43 (campaign/win-43, 34ece9e7d). The drafts of lane win are on campaign/win-try, which is never merged; they were built and played together on 2026-12-28 with the 188 games.

## What holds the files below 10 down

548 files were below 10 after round 41, and they missed 618.5 points; with lane mac at e9eca4fd9 it is 522 files and 589.9 points. The table is from round 41. A file can have several of these findings.

| Finding | Files |
|---|---|
| Complex Method | 361 |
| Bumpy Road Ahead | 251 |
| Large Method | 163 |
| Excess Function Arguments | 121 |
| Deep, Nested Complexity | 98 |
| Complex Conditional | 87 |
| Primitive Obsession | 77 |

## The candidates

| Candidate | Points counted | Files that reach 10 | Checked how | What no game runs | Recommendation |
|---|---|---|---|---|---|
| H: table with one function per command | +20.7, 11 files | 5 | `commandtable.py`, every `#if`; 188 of 188 games the same | 101 of 1,278 places, half of them in `Script6.cpp` | **adopt**; the greatest gain per file. Split `Script6.cpp` first |
| W and K: table of values for a switch, one recipe with one check | +5.9 for the 8 files of lane win, +1.1 for the 3 of lane mac (`EventCrime.cpp` is in both); +7.9 for 28 files by lane mac's script | 4 and 3; 10 by the script | `constants.py`, every input tried; the drafts of lane win: 188 of 188 games the same | 73 of 233 places, 14 of them all of `Bones.cpp` | **adopt**; the program tries what no game does |
| O: is the value one of these? | +5.05, 14 files; 17 files would gain 5.37 | 4 | 188 of 188 games the same; no tool yet | 22 of 250 places | **adopt**, once its check is a tool |
| V: shared values in a struct | estimated 18.9 in 63 files | 9 | read only | 4 of 47 places in the file that was tried | open; see below, part of it works without the recipe |
| R: results in a struct | +0.28 for the one file tried; estimated 8.1 in 30 files | 4 | read only | in that file the three `...Skinned` functions | open; the tools need a change first |
| B: Both Halves | +3.75 for the 2 files drafted, about +5.1 for 5; but 5 new files below 10 | 0 | read only | all of the half that moves | open; the tools need a change first |

## H: a table with one function per command

**Need:** eleven script files are one `switch` over about 100 commands each. Moving single cases out by Recipe C helps little, because every case stays a branch.

**How:** each case becomes a static function that gets the script, `static int8 IsCharInControl(CRunningScript *script, int32)`. Its statements move word by word; a member gets `script->` in front.
A table pairs each command with its function, in the order of the old cases. One short function looks the command up and runs it; `default` stays what it does when nothing is found.

**What keeps the behaviour the same:** the same statements in the same order, one row per old case label, no label twice. The search reads up to about 100 rows for a command, where the old code jumped at once.

**The check:** `python tools/refactoring/commandtable.py COMMIT`. It puts the cases together again from the new file and compares them with the old switch, token by token, for every way to choose the `#if` lines. 37 planted faults are refused.
It asks for more than the first draft did: each new function has a name that the file did not use before, and a file has one switch, or both would then know each other's commands. So `Script6.cpp` needs a split first.
The other ten drafted files are the same: 907 labels.

**What no game runs:** 101 of the 1,278 changed places. Most are in `Script6.cpp` (50), `Script4.cpp` (16) and `ScriptCommands100.cpp` (9). There the check is the only proof.

**What stays:** cases that are almost the same become functions that are almost the same, so *Code Duplication* appears in six of the eleven files. Recipe D takes these on afterwards. `Script6.cpp` also has too many functions and needs a split.

## W: a table of values for a switch

**Need:** a `switch` whose cases only return or set a constant. Recipe T does this for the phrases of people on foot only.

**How:** one row per case label, constants copied word for word, and `FindValue(table, key, otherwise)` with the old default. A switch without a default gives back the value that the variable had.

**The check:** `python tools/refactoring/constants.py COMMIT`, for W and for K alike. The rows are compared with the old cases word for word, for every way to choose the `#if` lines.
Then a program with the compiler of the played build calls the old and the new lines with **every** value of the input, up to 2^32, and compares. It takes about 5 to 25 seconds a function.
With each constant of the table wrong, and with each label wrong, the program has to notice every row. On a Mac only the texts are compared (`--text`); the program runs before a round.

**What it said about the drafts:** the same for every input in eight functions of seven files, among them two of lane mac's three (`EventCrime.cpp`, `CraneMilitary.cpp`).
Two functions that the played build leaves out have only the comparison of the texts (`ControllerJoyButtons.cpp`, `WantedCrimes.cpp`).
**One draft is refused, rightly:** `ChooseRaster` in `ParticleInitialise.cpp` would now read a field of the entry for every type, also where the old code touched nothing.

**What no game runs:** `Bones.cpp` 14 of 14 places, `PedRadio.cpp` 37 of 62, `SurfaceTable.cpp` 10 of 35, `Pickups.cpp` 9 of 31, `CraneMilitary.cpp` 6 of 9, `EventCrime.cpp` 2 of 15. Here that matters little, because the program tries every input.

**Not when** a case does anything else, when the variable may be unset, or when the table would hold a variable: the switch reads it each time, the table only once.

## O: is the value one of these?

**Need:** one value compared with three or more constants: 147 places in 72 files.

**How:** `id == A || id == B || id == C` becomes `IsOneOf(id, A, B, C)`; `!=` with `&&` becomes `!IsOneOf(...)`.

**What keeps the behaviour the same:** the value is a variable or a field, not something that changes when it is read. The chain may not stand beside an `&&` without brackets of its own.

**The check:** `python tools/refactoring/oneof.py COMMIT` writes the call out again and compares it with the old text.

**What no game runs:** `FrontendBackground.cpp` 10 of 10 places, `CivilianPed.cpp` 7 of 7, `PedProcess.cpp` 5 of 74.

## X: a switch over several functions

A draft of 29 December 2026, not in force. It needs the owner's decision.

**Need:** 122 functions in 112 files are too complex mainly because of a `switch` with many cases. Moving the statements of a case out does not help, because every label counts.

**How:** some cases stay. The others go to a new static function with the same `switch`, and `default:` hands the value on: `default: return IsOther(ped, what);`, or `default: DoOther(menu, option); break;`.
Cases go in groups that belong together, and the new function gets the name of the group. The old `default` stands in the last function.

**What keeps the behaviour the same:** every value runs the same statements as before. Only the way there is another one: the value may be looked at in two or three functions, one after the other.

**The check:** `python tools/refactoring/splitswitch.py COMMIT` compares the cases of all these functions with the old ones, word for word, for each way to choose the `#if` lines. It also looks at what follows the
switch, at the variables that are handed on, and at the rest of the file. It needs no compiler.

**Planted faults:** 11,287 in 13 drafted steps. 11,229 are refused. The other 58 change nothing: 48 leave out the last `break` of a switch, 10 hand on a copy of a value that nobody writes. The first tries had found
two gaps, both closed: a `static` variable handed on as a copy, and a copy in the middle of three functions.

**What it brings:** less than the number of files suggests. A file has to stay at a mean complexity of 4, and new functions with up to eight cases raise the mean. Of 14 drafts, 10 raise the score:
`PedChat.cpp`, `AudioEntities.cpp`, `ParticleObjectUpdate.cpp` and `PedLeader.cpp` reach 10, five more go up by 0.2 to 0.3. `FrontendProcess.cpp` would reach 10 too, but the check refuses it so far: it calls a macro. Four go down (`HeliCatalina.cpp`, `CarBodywork.cpp`, `PedSetEntityObjective.cpp`,
`PedObjectiveTarget.cpp`), and step.py refuses a step that does not raise the score.

**What it does not prove:** the compiled code is another one than before, so it needs the relaxed rule: every step plays all test games and stands in the list for playing by hand if no game runs its lines.

**Not when** the value is a call, a case is left with `goto` or `continue`, or the `switch` does not stand by itself in the function.

### Do the cases form a group?

Read on 29 December 2026, for the case that a split is only wanted where the moved cases belong together and the new function gets a name that says so. "Drafted" means that its score was measured.

| File, function | Moved cases | Name | A group? |
|---|---|---|---|
| `PopulationAddPed.cpp`, `AddPed` (drafted, up) | nine gangs; ambulance, fire brigade and others | `AddGangPed`, `AddPedWithJob` | the gangs yes; the second one takes in criminals, too, so only with those left where they are |
| `ParticleObjectAdd.cpp`, `SetEffectOfType` (drafted, up) | water; fire, smoke and flashes | `SetEffectOfWater`, `SetEffectOfFire` | yes |
| `ParticleObjectUpdate.cpp`, `EmitParticles` (drafted, 10) | three splashes, two gun flashes | `EmitSplash`, `EmitGunflash` | yes, if they are two functions; the draft has one |
| `EntityLights.cpp`, `FindLightState` (drafted, up) | six flashing lights; random and bridge lights | `FindStateOfFlash`, none | the first yes, the second no |
| `PedChat.cpp`, `ChoosePlayerSound` (drafted, 10) | shot, pulled out of a car, defending | `ChooseSoundOfHitPlayer` | yes: all three become the sound of a hit |
| `PedLeader.cpp`, `FollowObjectiveOfLeader` (drafted, 10) | objectives with a person or a car; guard and taxi | `FollowLeaderToTarget`, none | the first yes, the second no |
| `FrontendProcess.cpp`, `SaveLoadFileError_SetUpErrorScreen` (drafted, 10, refused by the check) | the three failed deletions | `ShowErrorAfterDeleting` | yes; the draft also moves the damaged file, which does not belong there |
| `AudioEntities.cpp`, `DestroyGameCreatedEntity` (drafted, 10) | script object and default | none | no |
| `FrontendOptionValues.cpp`, `ChangeValueOfOption` (drafted, up) | sound card, speakers, control method, own options | none | no; radio, sound card and speakers would be one, but do not stand together |
| `AudioLogicPedTalkGang.cpp`, `GetDiabloTalkSfx` (drafted, up) | half of the sounds | none | no; Recipe T does it, too |
| `PedSetEntityObjective.cpp`, `IsObjectiveRepeated` (drafted, down) | objectives with a car | `IsRepeatedWithCar` | yes, but the score falls |
| `PedObjectiveTarget.cpp`, `SetTargetOfObjective` (drafted, down) | persons; cars | `SetPedOfObjective`, `SetCarOfObjective` | yes, but the score falls |
| `CarBodywork.cpp`, `DamageHitPiece` (drafted, down) | doors; wings | `DamageHitDoor`, `DamageHitWing` | yes, but the score falls |
| `HeliCatalina.cpp`, `FindTargetOfCatalina` (drafted, down) | numbers of points on a path | none | no |
| `PlayerProcessStates.cpp`, `ActByState` | getting in and out of cars and trains; fighting and aiming; fleeing and seeking | `ActWithVehicle`, `ActInFight`, `ActOnTheWay` | yes |
| `PopulationInCar.cpp`, `AddPedInCar` | police and army; taxis | `AddOfficerInCar`, `AddTaxiDriver` | yes |
| `ExplosionUpdate.cpp`, `DoEffectsOfType` | cars and helicopter | `DoEffectsOfVehicle` | yes, but the helicopter does not stand beside the cars |
| `Text.cpp`, `GetTextFileName` | Polish, Russian, Japanese | `GetFileNameOfAddedLanguage` | yes: the original game does not have them |
| `CarUpdate.cpp`, `IsDoneAfterStatus` | abandoned, wrecked, disabled | `BrakeByStatus` | yes: all three let go of the pedals and brake |
| `postfx.cpp`, `Render` | four kinds of blur in the opening film | `RenderIntroBlur` | to be read again: the function has two switches |
| `EmergencyPedMedic.cpp`, `MedicAI` | the four steps of first aid | `GiveFirstAid` | yes |
| `skeleton.cpp`, `RsEventHandler` | start and end of the graphics | `HandleGraphicsEvent` | yes, but they do not stand together |
| `PedInvestigateEvent.cpp`, `InvestigateEvent` | fire and explosion; ice cream and stall | none | no: too small |
| `PedFormation.cpp`, two functions | places in front; places behind | `ChooseOffsetInFront` | yes; Recipe W or L fits better |
| `CarCtrlChooseModel.cpp`, `ChooseCarModel` | seven classes that all do the same | none | no; a table does it (Recipe W) |
| `RadarSprites.cpp`, `GetRadarTraceColour` | colours | none | no |
| `AudioLogicScriptPlaces.cpp`, `ProcessPornCinema` | one film each | none | no; a row table fits better |

The functions without a draft were judged by the names of their cases, not by every line. The other candidates are in files that lane win may not borrow (scripts, camera, garages, pick-ups, radio, chases, fights) and were not judged.

**So:** with that condition, 5 of the 10 drafts that raise the score stay as they are or with a small change (`PopulationAddPed`, `ParticleObjectAdd`, `ParticleObjectUpdate`, `PedChat`, `FrontendProcess`). Two more would keep one of their two
functions (`EntityLights`, `PedLeader`) and have to be scored again. Of the files without a draft, 7 look good: `PlayerProcessStates`, `PopulationInCar`, `ExplosionUpdate`, `Text`, `CarUpdate`, `EmergencyPedMedic`, `skeleton`. None of them has been scored.

**Seen since:** `_InputTranslateKey` in `winInput.cpp` (55): keys that exist twice on a keyboard ask `SetKeyOrPadKey`, all others give one constant. The first group can go to a function `TranslateDoubledKey`, and Recipe W can take the rest.

## The drafts of lane mac

They were read, not built here, but for K. No fault was seen in any of them. The work below is a guess, for lane win with its tools, tests and planted faults included.

- **K (table of constants):** the same idea as W, and the same check holds for both (above).
- **V (shared values in a struct):** the copies are safe. Tried on `CarUpdatePhysics.cpp`. **Needs:** `logic.py` has to follow a struct that is written in the call: put each value back where its field is read, tell an address from a copy, and refuse a field that the helper writes. **Work: 2 to 3 hours.**
  **Part of it works today:** lane mac has since brought the same file from 8.53 to 9.68 by the usual recipes, with a struct that holds plain values and pointers (088bd360f to e9eca4fd9). So V would gain less than the estimate; count again before the tools are changed.
  No game runs 4 of the 47 places of `MoveCarByPhysics`; all four wheels are run.
- **R (results in a struct):** `CAnimBlendNode::Update` always sets both results. Tried on `FrameUpdate.cpp`. **Needs:** `logic.py` has to treat each field of such a local struct as a variable of its own, also through the reference, and check that all are set at the start. **Work: 1 to 2 hours.**
  No game runs any of the three `...Skinned` functions in this file, and only seven games run the one with 3D velocity.
- **B (Both Halves):** the half that the played game leaves out moves to a file of its own, no word changes. The scores of the new files (6.92 to 9.68) count too, so the number of files below 10 rises.
  **Needs:** `everybranch.py` has to compare both settings of the switch after the preprocessor, and `splits.csv` has to take half a function. **Work: 1 to 2 hours.** No game runs the half that moves, by its nature; the half that stays is run almost fully.

## Kept apart: I, a value for every variable at the start

This one **changes what the game saves**, so it is no refactoring. On a path that leaves a variable unset, the old game saves whatever was left in memory, the new one 0. Today's checks refuse it by design, and it is not counted with the others.
It would need the owner's decision that such a change is wanted. Tried on `Script5Save.cpp`; 128 variables in 77 files are of this kind. Two games run the saving, and they leave 8 of the 15 places of `SaveInvisibilitySettings` out.
