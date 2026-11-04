# A jump-table case changes a later spill decision

Family: 4.2

**Symptom:** A same-size function aligns almost completely, with a spill reload moved from before a test
to the ends of its successors. Branch shapes, local block orders and weights near that test do not fix it.
There is an earlier jump table whose default and accepted-case destinations appear to align once offsets
are adjusted, but an individual entry was not checked.

**Try:** Decode every entry against the original's case value, including holes in the range. In
`CWeapon::FireProjectile` (#1265), the source mistakenly accepted camera mode 46 (MODE_CAMERA), whereas
the original's TBH entry targets the failure return. Removing that case corrects the branch frequencies
and naturally restores the later `pTargetEnt` reloads, matching the full 2,012 bytes. Instruction alignment
alone can hide this table-data difference; validate the complete function bytes and the final link.
