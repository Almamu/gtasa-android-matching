**Symptom:** two values picked by the same condition (`r = c ? 0.4 : 0.2`, `t = now + (c ? 3000 : 10000)`). The
original selects both with `it eq` (a constant-table address bump and a `movweq`); ours branches into two blocks.

**Try:** order the assignments the same way in both branches with the one the original computes first leading:
`if (c) { TimeExpires = ...; fSpeed = 0.4f; } else { TimeExpires = ...; fSpeed = 0.2f; }`
(`CProjectileInfo::AddProjectile`'s rockets). With `fSpeed` first in each branch clang kept the branches.
