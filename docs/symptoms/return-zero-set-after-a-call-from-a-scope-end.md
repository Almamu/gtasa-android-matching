# A returned 0 set after a call: the arm falls out of a scope that ends there

Family: 4.2

**Symptom:** A bool function's last `else` arm (`if (CLocalisation::PedsOnFire()) pPed->Say(...);`) sets the
register that carries the return value (`movs r6, #0`) in a block of its own after the call (the `cbz` jumps to it
and the call falls into it), and the call's zero arguments get their own `movs r0, #0`; ours sets `r6 = 0` before
the test and reuses r6 for the call's arguments. Same size.

**Try:** Look for a lexical block in the DWARF around a local of that function (`tools/locals.py`): in
`CTaskSimplePlayerOnFire::ProcessPed` the `CPedDamageResponse damageResponse` sits in a block (`+0x88..+0x18e`) that
ends right before the original's `movs r6, #0`. The arm falls out of that scope, so its end of scope (a
`lifetime.end`) is a block both paths join before the return block, and the return value's 0 is materialised
there. Here the scope was an `else { ... }` after `if (Players[0].pPed == pPed && FireProof) return false;`, and
the other arm needed an explicit `return false;` inside the `CEventDamage` scope (the line between the last
statement and the destructor's `}` in the line table): without it, that arm also joins the scope end and no longer
sets the 0 itself. Putting the body in `if (!(...)) { ... }` instead gives the same scope but a smaller function
(the early `return false` then goes through the end).
