# What to play by hand

Written by `tools/refactoring/unproven.py` from `not-proven.csv`: 0 steps that neither a test nor the compiler shows to be right.
The riskiest come first. If the game crashes or does something odd, `python tools/refactoring/unproven.py --in FUNCTION` names the
steps in that function or file, and `git revert COMMIT` takes one back.

Nothing at the moment.
