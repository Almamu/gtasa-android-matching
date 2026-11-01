# A loop counter returned from inside the loop gets an offset counter

Family: 4.5

**Symptom:** a small counting-down loop (`while (i >= 0 && i != limit)`) keeps the counter itself in one register in
the original (`movs r6, #4`, `subs r6, #1`, compares against `r6`), while ours counts from 0 down in another register
and rebuilds the value as `add fp, r8, #4` (with `cmp r8, #0` for `i == 4` and `addseq r0, r8, #2` for `i == 2`): a
different Loop Strength Reduction formula, with other registers and 36 more bytes.

**Try:** check what the loop's early `return` returns. In `CPedAcquaintanceScanner::ScanAcquaintanceTypes` the
original returns the `iAcquaintanceScanTypeExclusive` parameter (`mov r0, r4`, the parameter's register) where the
draft returned `iAcquaintanceScanType` (equal there: the enclosing test is `excl == -1 || excl == type`). Returning the
counter makes it live after the loop, which changes LSR's choice; returning the parameter matches. The register the
original returns shows which one the source names.
