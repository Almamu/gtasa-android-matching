**Symptom:** a search loop's found flag and counter end up in each other's registers (`orr r8, r8, r1` /
`add r4, r0` against the original's `orrs r4, r1` / `add r8, r0`), everything else identical.

**Try:** swap the two declarations (`bool bFound = false; int nCount = 0;` instead of the other way round):
`cHandlingDataMgr::FindExactWord`. The loop itself had to be `while (true) { ...; if (nCount >= nMaxCount)
break; if (bFound) break; }` for clang not to fold the flag away (a `do`/`while (nCount < nMaxCount && !bFound)`
let it know the flag is clear at the top and dropped the `orr`).
