# A zero test before a reciprocal square root is the source's own

Family: 4.6

**Symptom:** the original skips a normalisation when the squared length is zero (`vcmp.f32 s0, #0; beq` past
`vsqrt`/`vdiv`), ours always divides. `CMaths::RecipSqrt` has no zero test of its own (41 inlined copies checked).

**Try:** write the test in the source: `lengthR = x * x + y * y; if (lengthR != 0.0f) lengthR =
CMaths::RecipSqrt(lengthR);` (`CVehicle::DoHeadLightReflectionTwin`).
