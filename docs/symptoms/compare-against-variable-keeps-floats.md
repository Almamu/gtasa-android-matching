**Symptom:** the original keeps a local vector's components in float registers and switches them with `vmoveq`
after a comparison, comparing one component with the register (`vcmp s0, s18`); ours computes a flag in an integer
register and selects later.

**Try:** compare against the variable itself rather than an equal constant: `if (*dir == randVec)` where `randVec`
was just set to (0, 0, -1), not `if (*dir == CVector(0.0f, 0.0f, -1.0f))` (`Fx_c::CreateMatFromVec`).
