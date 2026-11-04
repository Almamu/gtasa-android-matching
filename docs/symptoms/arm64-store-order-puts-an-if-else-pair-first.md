# Each case's if/else pair is stored before the statements above it

Family: 4.3

**Symptom:** a `switch` whose cases all start with `m_TimeExpires = ...; m_fPropagationRate = 0.5f;` and then `if
(noDamage) { radius = 0; force = 0; } else { radius = R; force = F; }`: armv7 matches, but arm64 computes the
`tst`/`fcsel` pair first in every case and stores radius and force before the time and the rate (ours stores the time
and the rate first, keeps `noDamage` in the other callee-saved register, and is 16 bytes longer once tail merging
pairs the cases differently). The radius/force stores have no line of their own in either original (SimplifyCFG's
selects), and the time's line follows the case labels by a gap that fits the if/else.

**Try:** the `if (noDamage)` pair first in each case, then the time and the rate (arm64 keeps the stores in source
order, `docs/decompiling.md` §4.3). `CExplosion::AddExplosion`: every function of `Explosion.cpp` then matches both
builds.
