# A local whose only other store is dead: a NULL initialiser still moves the whole allocation

Family: 4.9

**Symptom:** a big function is 100 bytes short of the original, with spill code different all over it (other values
spilled around the early loops, other registers for the long-lived pointers), and the location lists of the
long-lived locals disagree everywhere. A pointer local is declared without an initialiser and assigned once in an
`if`, and that assignment feeds nothing that survives: here `pPlanesA` only feeds `TestSphereTriangle`'s plane
argument, which DeadArgElim replaces with `undef` at the call sites (the original leaves `r3` unset at the call).
The DWARF lists the local `[no location]` in both.

**Try:** `= NULL` on its declaration (`CColTrianglePlane *pPlanesA = NULL;`). With two stores the alloca leaves
mem2reg's single-store path, which changes the order phis and values are created in for the rest of the function
(`null-initialiser-on-an-unrelated-local-reorders-loop-phis.md`); the dangling null `dbg.value` leaves no location,
like the original's. `CCollision::ProcessColModels` went from 6240 to 6344 bytes (6340 in the original), ratio by
mnemonic 0.85 -> 0.92; the initialiser alone (with the assignment deleted) or `= NULL` on other single-store locals
changed nothing. Try it on every uninitialised local that is assigned once, even when its value looks unused.
