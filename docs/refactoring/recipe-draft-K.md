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
