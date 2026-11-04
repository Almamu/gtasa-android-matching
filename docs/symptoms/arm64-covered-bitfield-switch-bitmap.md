# arm64 builds a 64-bit bitmap for a switch on a 2-bit field that armv7 tests case by case

Family: 4.1

**Symptom:** a small `switch` on a 2-bit bitfield returning 16-bit constants matches armv7 (tests for 0, 3, 2, then
the rest) but on arm64 the original loads a 64-bit constant (`mov`/`movk` x4) and shifts it by `((n & 3) ^ k) << 4`,
where ours has a range check and a linear map. A source with every value as a case matches arm64 and breaks armv7.

**Try:** list all four values with the default merged into the one armv7 tests first, written last:
`case 1: ...; case 2: ...; case 3: ...; case 0: default: ...`. With all four `i2` values covered SimplifyCFG drops the
default and builds a covered lookup table; it fits a register on arm64 (a bitmap) but not on armv7, which lowers the
switch with the merged case's higher weight tested first and the lowest-numbered of the rest as the fall-through.
`C2dEffect::Roadsign_GetNumLinesFromFlags` and its two siblings (2dEffect.cpp).
