**Symptom:** an `if`/`else` on a local `bool` flag has both blocks right but in the other order: ours branches over
the `else` block to the `then` block (`bne`), the original falls through into the `then` block and branches to the
`else` block (`beq`).

**Try:** compare the flag with a literal instead of negating it: `if (UseConstantVelocity == false)` rather than
`if (!UseConstantVelocity)` (same for `== true`). `FindSplinePathPositionFloat` and `FindSplinePathPositionVector` in
`cutscenecamera.cpp`.
