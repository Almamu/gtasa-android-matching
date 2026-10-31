# Two compares of one value stay two branches when apart in an `||` chain

Family: 4.2

**Symptom:** the original tests one masked value against two bounds with two branches (`cmp r4, #0xf800; bhi`,
then `cmp r4, #0x800; blo`); ours folds them into one range check (`sub #0x800; cmp #0xf000`), a few bytes
shorter. Putting an unfolded `or` of the two compares into our IR gives the original, but no way of writing the
second compare (casts, `0x0800u`, `(value >> 8) < 8`, `value & ~0xff`) keeps it apart without changing the operands.

**Try:** the order of the `||` terms. InstCombine folds only two compares of the same value that are neighbours in
the `or` chain: `(value & 0xff00) > 0xf800 || (value & 0x00ff) > 0x00f8 || (value & 0x00ff) < 0x0008 ||
(value & 0xff00) < 0x0800` keeps the high-byte pair as two branches and still folds the low-byte pair
(`IsBadSample`, inlined into `CAEStreamingChannel::FillBuffer`). The line table says which term comes first (its
`||` column) and which comes last (its compare carries the caller's branch line); trying all 24 orders took a
minute.
