# arm64 subtracts in 32 bits before sign-extending an index: the subtraction is unsigned

Family: 4.7

**Symptom:** an `int32` parameter adjusted and then used as an array index: the original computes `sub w10, w1, #20;
sxtw x19, w10`, ours `sxtw x10, w1; sub x19, x10, #20` (same size, registers shuffled).

**Try:** an unsigned operand in the subtraction (`camId -= 20u;`). A signed `-=` has `nsw`, so InstCombine moves the
`sext` before it and does the arithmetic in 64 bits; an unsigned one has no `nsw` and stays 32-bit. armv7 can't see it.
`CCam::IsTimeToExitThisDWCineyCamMode` (and its inlined copies); how the original spells the unsigned constant is
unconfirmed.
