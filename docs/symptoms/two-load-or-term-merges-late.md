# An `||` term with two loads merges late, so the call's test comes last

Family: 4.2

**Symptom:** a condition `Call() || a <= b || f == 0.0f || g == 0.0f` (all four terms merged into one or-tree in the
original, the call's result tested last after the others, with `ittt ne` pairs) comes out with the call tested
first and alone (`cbz r0` to the return) and the other three merged, or with the call merged with the first term
only. The line table has just the merged branch, on the first `||`'s column.

**Try:** order the terms so the one that needs two loads before SROA (a compare of two parameters, read through
their `.addr` allocas) is last. The first SimplifyCFG runs before SROA with a bonus-instruction threshold of 1: a
term with one load folds into the block before it, one with two can't. Folded early, the cheap terms end up in the
two-load term's block, which then has too many instructions to fold into the call's block. With the two-load term
last, the cheap terms fold into the call's block early, the last one after mem2reg, and Reassociate puts the call's
compare (highest rank) last. Comparing with a `double` zero also blocks an early fold, but leaves an `fpext` with a
second use that blocks the late one. `CAEAudioEnvironment::GetDopplerRelativeFrequency` (call, scale, distance, time).
