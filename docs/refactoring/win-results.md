# Results of the checks of lane win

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
