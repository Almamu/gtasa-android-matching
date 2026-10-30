# A shifted compare is an unsigned less-than a multiple of a power of two

Family: 4.7

**Symptom:** the original tests a value with a shift and a small constant, `lsrs r0, r0, #3; cmp r0, #0x7c; bls`,
where ours has `cmp.w r0, #0x3e8; blo` (or the other way round).

**Try:** `lsrs #3; cmp #124; bls <target>` is the backend's form of `x < 1000` when that compare's *true* side is the
branch target (`(x >> 3) <= 124`); written as `x >= 1000` or `x > 999` the test comes out as `cmp #0x3e8`. Check
which way each branch of the condition goes before trusting a reading of it: in `LoadTask::TryLoadSound`
(`Code/Audio/AEMP3BankLoader.cpp`) both `bgt` and `bls` jump *into* the trimming loop, so the condition is
`isMP3 && (LoopStartOffset > -1 || length < 1000)`, not the `&&` chain a first reading gave (the line table's
columns agree: the `||` at column 53).
