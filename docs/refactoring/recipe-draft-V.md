# Draft: Recipe V - Shared Values

A proposal, not in force. Counted on 2026-12-27 in all .cpp files below 10, with single blocks that raise the score by 0.05 or more.

**Need:** 120 blocks in 63 files need more than four parameters. Moving the best one of each file would add 18.9 points together,
and nine files would reach 10. No other obstacle stops as many points. The search reads text, so the numbers are estimates.

**Use when:** two or more blocks of a large function are the same but for a few values, and also use more values than four parameters hold.

**How:**
1. Values that the blocks only read become the fields of one struct, which the call writes there and then: `{ contactSpeeds, ... }`.
2. An array goes in as its address, an object that a called function wants as a non-const reference as a copy. That function must only read it.
3. What differs most (the wheel, the thrust) stays a parameter. No reference fields, no logic in the struct, no variable that may be unset.
4. The helper and its struct may end in a new file, as in Recipe S.

**Probe:** CarUpdatePhysics.cpp, four blocks for four wheels. 8.53 -> 9.22, new file 10.

**What the checks say:** step.py refuses it as Recipe M (not the same words). guard.py passes. logic.py reads the struct, if it holds the
address of the one wheel state, but does not find old and new certainly the same. clang makes the same 60 calls in the same order with the helper filled in.

**Needs before it can be adopted:** logic.py has to follow such a struct to the end, and test games have to run all four blocks.

**Not when:** the struct would be needed at one place only and its name says nothing.
