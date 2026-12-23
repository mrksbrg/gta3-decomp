# Proposal: Reuse the General Overload

Status: open. Lane win, 2026-12-23. Not applied in any commit.

**The need.** `src/renderer/Sprite.cpp` is at 8.54 and Recipe D has nothing left for its
two `CSprite::Set6Vertices2D` overloads: they are reported as *Code Duplication*, but
differ in eight coordinates, and D allows one differing value.

**The probe.** The rectangle overload's 60 lines were replaced by a call of the other
overload:

    Set6Vertices2D(verts, r.left, r.bottom, r.right, r.bottom, r.left, r.top, r.right, r.top, c0, c1, c2, c3);

Score 8.54 -> 9.09. Guard passes with `--dedup`. The build has no errors. Replay passes:
3 runs, all regions of the functions executed.

**The recipe.** *Use when* two overloads do the same work and one takes its input in a more
general form. *How:* the special one calls the general one, converting only its arguments.
Compare the bodies line by line: same statements, same order, and each differing expression
is exactly the argument passed. *Not when* an argument has side effects, a type changes on
the way, or the special version skips or adds a statement.
