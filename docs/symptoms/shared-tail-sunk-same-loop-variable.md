**Symptom:** two search loops each end in the same "found" block (`if (pIndex) *pIndex = i; ms_last = i; return p;`);
ours merges the two blocks into one shared tail (with a `mov` of the index before it) and is a few bytes shorter, while
the original keeps a separate copy for each loop.

**Try:** give the second loop its own variable (`for (int32 j = ...)`) instead of reusing the first loop's `i`.
`CModelInfo::GetModelInfo(const char *, int32 *)` matched that way; when it is inlined into `GetModelInfoUInt16`, the
caller's out-variable also needs initialising (`int32 index = 0;`), because the original stores 0 when nothing is found.
