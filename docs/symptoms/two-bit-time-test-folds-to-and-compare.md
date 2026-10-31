# A two-bit field test comes out as and/compare-equal

Family: 4.2

**Symptom:** the original tests bits of a counter with `ubfx rX, rY, #12, #2; cmp rX, #2; it ls`; ours has
`and rX, rY, #0x3000; cmp rX, #0x3000; it ne`. InstCombine knows `(t >> 12) & 3` (or `(t % 16384) / 4096`) is at
most 3, so `<= 2` becomes `!= 3`, and the backend then tests the masked bits in place.

**Try:** compare the remainder before dividing it: `CTimer::GetTimeInMilliseconds() % 16384 < 12288` keeps the
`ule` and gives the `ubfx`/`cmp #2`/`ls` (`CBike::ProcessControlInputs`'s comedy-controls gas test, Bike.cpp:4712).
