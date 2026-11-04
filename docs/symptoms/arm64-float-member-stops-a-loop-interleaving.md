# arm64 interleaves a long loop of ours: a member of a union was written as the float

Family: 4.5

**Symptom:** a loop of more than 128 iterations comes out interleaved in ours on arm64 (two copies of the stores, a
stride twice the size, one more iteration after the loop), the original has the plain loop. The loops of fewer
iterations around it match (`TinyTripCountInterleaveThreshold`); `-Rpass=loop-vectorize` says `interleaved loop`.

**Try:** the stores' columns: `.lastValue = ` at 38 and 39 in the same line shape gives away `lastValuef`, the union's
float member, `= 0.0f`. The float store costs the loop enough not to interleave. `InitProfileData` (Telemetry.cpp).
