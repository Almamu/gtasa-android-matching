# Vector scaled by a selected factor written as if/else

Family: 4.4

**Symptom:** `v += w * (cond ? 2.0f : 1.2f)` matches the code (a `vmoveq` select of the factor, then one multiply)
but the DWARF has an inlined `operator*(float, const CVector&)` on the `if`'s next line with one instruction, and a
second one with the `operator+=` two lines below; ours has `operator*(const CVector&, float)` on one line.

**Try:** `if (cond) v += 2.0f * w; else v += 1.2f * w;`: SimplifyCFG sinks the two arms into one multiply of a
selected factor, and the line table keeps a trace of each arm. `CAutomobile::FireTruckControl` (lines 694-697).
