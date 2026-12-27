# Draft: Recipe R - Results Struct

A proposal, not in force. It would replace the ban on out-parameter structs in Recipe E, point 4, in the cases below.

**Need:** 69 blocks in 30 .cpp files give back three or more values. Moving the best one of each file would add 8.1 points together, and four files would reach 10.
The search reads text, so the numbers are estimates.

**Use when:** a block adds to, or sets, three or more variables that belong together and that have one start value each.

**How:**
1. These variables become the fields of one local struct, made at the place of their old declarations with the same start values, all set.
2. The block moves to a function that gets the struct by reference and writes its fields. The struct has a name that says what the values are together.
3. Every later use reads the field. No field is left unset, and no other variable of the caller goes in.

**Probe:** FrameUpdate.cpp, two of its functions with the same block: 8.81 -> 9.09. The same in the two others lowered it to 8.54, with guard clauses 9.09, so it doesn't always pay.

**What the checks say:** as Recipe D, scope, guard, score and outputs of step.py pass; no known run executes the code, so step.py asks for identical code.
logic.py can't read a struct that is a variable. clang makes as many instructions and the same 48 calls in the same order; registers and places on the stack differ.

**Needs before it can be adopted:** logic.py has to treat the fields of such a local struct as variables of their own.
