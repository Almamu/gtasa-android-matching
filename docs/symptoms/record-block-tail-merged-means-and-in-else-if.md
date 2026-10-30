# A repeated record-and-reset block tail-merged in the original

Family: 4.2

**Symptom:** the original has one copy of a block (store records, call `SetNewRecordStat`, zero the counters) that
several branches jump into, with line 0 in the line table; ours has a copy per branch and is longer. A test
(`cnt == 0`) that ours makes before it is missing on one path.

**Try:** fold the nested `if`s into an `else if` with `&&` so every path that ends in the reset shares it:
`else if (cnt > 0 && buffer < 500) buffer += t; else { if (cnt >= 2000) record(); cnt = 0; ... }` instead of
`else if (cnt) { if (buffer < 500) ... else {...} } else { reset }`; a missing zero test is a plain `else` (a reset
of zero counters is harmless). Check that every reset zeroes the same members, or the stores stop the merge
(`CPlayerInfo::Process`'s two-wheel, wheelie and stoppie records; the line table's columns on the `else if` line,
`cnt > 0 && nTempBufferCounter`, gave the shape).
