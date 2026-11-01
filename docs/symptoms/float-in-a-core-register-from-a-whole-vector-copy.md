# A float local lives in a core register: the vector is also assigned whole

Family: 4.9

**Symptom:** one component of a local `CVector` is kept in a core register (`ldr r6, [r0]` instead of `vldr`,
`mov r9, r6` copies, float constants built with `movw`/`movt` such as `0x3f6147ae` for 0.88f) while the other
components are in VFP registers; the DWARF location list puts that component in `R6`/`R9` and, further down, the
whole vector in `R1, R2, R3` (an argument of a by-value call). Ours keeps every component in `s` registers, and the
frame is 8 bytes smaller.

**Try:** the source reuses the local as a whole vector later (`TurnResistance = ... ; ApplyTurnForce(TurnResistance,
...)`): the aggregate copy gives SROA an integer access to the slice, so the component that is also used as a float
gets an `i32` type. `CBike::ProcessControl`'s `TurnResistance` (copied from `vecTestResistance`, then reused for the
two turn forces, as in `CQuadBike::ProcessControl`) matched the register classes, the spill slots and the frame size
once lines 1810-1829 were written that way (the columns gave `TurnResistance.x *= 1.0f/(...)`, separate `Pow`
lines, `CVector TurnOffset = ... + Multiply3x3(...)` at 1823 and `TurnOffset = ...` at 1828).
