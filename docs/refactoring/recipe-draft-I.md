# Draft: Recipe I - Start Value First

A proposal, not in force. Unlike the others, this one can change the game, so it needs a decision of its own.

**Need:** 128 variables in 77 files may be read before they are set (from-windows.csv). No block that sets one may move today.

**Use when:** a path leaves a variable unset, and a reader of the code can show what is then done with it.

**How:** one step gives the variable a start value where it is declared, and does nothing else. The next step moves the block by Recipe E.

**Probe:** Script5Save.cpp, SaveInvisibilitySettings: 9.24 -> 10.

**What the checks say:** the start value itself can't pass: it adds a number and changes what happens on the unset path. Here a saved game then holds 0 for an
entity of another kind instead of whatever stood in memory. The second step: logic.py finds old and new the same at every place, and clang makes the same 32 calls in the same order.

**Risk:** it fixes a bug of the original, which the playbook forbids today. The game could behave in another way than the original on that path.
