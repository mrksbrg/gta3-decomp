# Draft: Recipe K - Table of Constants

A proposal, not in force. It is Recipe T for any file, with a stronger check.

**Need:** 28 .cpp files below 10 have a switch with four or more labels that only choose a constant. As tables they gain 7.9 points together,
and ten files reach 10: Bones, AudioLogicMission, RadioStation, Script5Collective, EventCrime, SurfaceTable, Wanted, WantedCrimes, CraneMilitary, Vehicle.
The scores are measured; the tables in the count were written by a script and not compiled.

**Use when:** every case returns a constant, or gives the same variable a constant with the same operator, and does nothing else.

**How:**
1. One `static const` table before the function: a row per label, in the order of the switch, constants copied word for word, in fields with
   the types of the variables. If all labels give the same answer, the table is only a list of the labels.
2. The function goes through the table and returns the constant of the row that fits. The default comes after the loop.
3. If the value that is looked up comes from a call, it is read once, before the loop.

**Not when** a case has a condition, calls something, falls through into another action or sits in an `#if`; when two rows could have
the same label in another setting; or in code that runs very often, as a loop is slower than a switch.

**Probe:** EventCrime.cpp 9.60 -> 10, WantedCrimes.cpp 9.60 -> 10, CraneMilitary.cpp 9.68 -> 10.

**What the checks say:** guard.py refuses a step that replaces several operators by one, and logic.py can't read the loop. The compiled code
is another one. But such a function has one number as its input: a small program calls the old and the new function with each
of the 2^32 values and compares the results. No value differed in the three probes, and it noticed one wrong row in each.
That is a proof for this compiler, not a test on examples, and takes a few seconds per function.

**Needs before it can be adopted:** that program as a tool of the campaign, run by step.py on every computer and once with the compiler of the played build.
