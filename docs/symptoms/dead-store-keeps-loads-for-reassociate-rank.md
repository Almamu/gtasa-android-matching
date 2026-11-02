# A dead store keeps a member's load alive, so Reassociate ranks the sum's last term high enough

Family: 4.6

**Symptom:** a `Magnitude()` (or any `a*a + b*b + c*c`) of a difference against an address-taken local comes out
`c*c + (a*a + b*b)` (`vadd s6, s10, s6`) where the original adds `c*c` last (`vadd s6, s6, s10`); every other
instruction matches. In the IR before Reassociate (`-print-after-all`), the local's x and y are still loads (it was
copied from a struct SROA typed as `i32`, so EarlyCSE can't forward the `i32` stores to the float loads), but z was
written as a float just before (`Temp.z += 0.3f`), so EarlyCSE forwards it. The loads are unmovable and carry their
block's rank, which puts `a*a + b*b` above `c*c`, so Reassociate's `canonicalizeOperands` swaps the add.

**Try:** a write to memory between the float store and the reads (any write bumps EarlyCSE's generation, so z also
stays a load, after y, and the ranks tie). A dead store does it and DSE deletes it after Reassociate, leaving no code
and no line-table rows: look for code-less lines between the two statements in the original's line table.
`CPickups::CreatePickupCoorsCloseToCoors` matched with `Temp2 = PickUpCoors;` before `Temp2 = Temp + ...` (the
original's lines 3763-3764 have no rows; `Temp2 = Temp;` or `= StartCoors;` match too, so which one is unconfirmed).
Writing the z store through another address (`(&Temp.x)[2] += 0.3f`) also matches and confirms the mechanism, since
EarlyCSE keys the forwarding by pointer value.
