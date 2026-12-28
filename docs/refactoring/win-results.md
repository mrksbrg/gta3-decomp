# Results of the checks of lane win

**Three new recipes are in force for every lane: J, W and O** (2026-12-28 18:57, by the owner's decision). Copy `tools/`, `docs/refactoring/` and the whole test driver (every `src/extras/` file with `arness` in its name) from `campaign/win-01` as files, from the commit that brings this line or a later one, but keep your lane's own files there; never merge that branch. `step.py` takes the recipes from there on.

- **J, Command Table:** a `switch` over many script commands becomes a table of functions. `draft_commandtable.py FILE` writes a first draft. First try: `ScriptCommands200.cpp` 8.07 to 10.
- **W, Value Table:** a `switch` that only gives constants becomes a table of values. `draft_valuetable.py` writes a first draft. First try: `PickupGoods.cpp` 9.02 to 9.36.
- **O, One of These:** a chain `id == A || id == B || id == C` becomes `IsOneOf(id, A, B, C)`.
- **How, when not, and what each check proves:** `playbook.md`, Recipes J, W and O. One function per commit, as always; every step is played, and the relaxed rule applies (*Not proven*).
- **W without the Windows compiler:** your check compares the texts; the program that tries every input runs before the round.
- **V, Shared Values, and R, Results in a Struct, are on, too** (2026-12-28 20:12): three or more values that a block takes (V) or gives back (R) go through a small struct, which only holds plain values. `playbook.md`, Recipes V and R.
  - The struct stands in the `.cpp` file. A field that is a reference is refused, and so is a text in quotes as a value.
  - V: write the values in the call, in braces. A struct variable that is filled first is refused if it takes arrays.
  - What the old code read again each time, hand over as it was: the pointer `node`, not `*node`.
  - The same block in a second function: Recipe D, with the struct that is there.

## Rounds, newest first

- 2026-12-25 11:40 PASSED TOGETHER: campaign/lap1-08 at 7a4464beac849e9b0deae3d5b55a86523760c1de, campaign/mac-05 at c8659825fd6a971d87b274948fe6b8a26a4e9b83, campaign/win-02 at 45472512154f37b8de1a0a051ac2b17987c82f17 and campaign/lap2-18 at 874db64eec33a6863e0e4e23adf7d48440f19a76, merged in this order with master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree 49ea6e94bdf9904462bb54d35608931c92d9da11. On the way, not played by itself: lap1-08 + mac-05 is tree b70739ab95828068c7ee0b1a9fb16eec56162b64, + win-02 is tree e2d480126ef9cc151d3d36883992e13aa3f471df. A merge of master into one of these branches needs no new round if its src/ holds nothing but these parts.
- 2026-12-25 10:54 PASSED: campaign/win-02 at 45472512154f37b8de1a0a051ac2b17987c82f17, merged with campaign/lap1-08 at 7a4464beac849e9b0deae3d5b55a86523760c1de, which holds master 2401cf291b3e69df4e92ab766e6fff88bf363844, 142 of 142, the merged src/ is tree cc8754935121664eca5bb07f707167667d766468. It changes nothing on campaign/win-01, where the revert 016c392d stays

**New evidence "replayed lines"** (2026-12-23): where runs execute every line a step changes or adds,
the compiled code need not stay identical. Merge `origin/campaign/win-01`; `step.py` then finds it out
by itself and commits as "Replay: pending, sensitive (replayed lines)". Push those commits soon.
`python tools/refactoring/replayed.py` lists the lines that are not executed. A file under 50% is no
longer closed by that. PLAYBOOK.md, *Replayed lines*, has the rule and its limit.
`identical.py` no longer refuses a header or file for its lambdas or file paths (`CarGen.h`, `re3.cpp`).

Results only, oldest first. `passed`: keep. `refused` or `failed`: must be reverted.

| Commit or range | What | Checked by | Result |
|---|---|---|---|
| `ec8bc39282a601906d978033084cf6ae71412738` | refactor(EmergencyPed): simplify CEmergencyPed::MedicAI | identical code, and the replay of 040e3381..6990df7f | passed: a run that differed once was blamed on it by mistake, see odd-runs.csv |
