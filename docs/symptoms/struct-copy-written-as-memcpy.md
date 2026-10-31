# A struct copy written as memcpy

Family: 4.4

**Symptom:** a struct copy (`T b = a;`, `dst[i] = src[j];`) whose line row starts at the statement's first column
(the call's column, not the `=`'s), and fields read right after the copy reloaded from the copy where ours reuses
the source's registers; sizes equal or a few instructions off, with registers swapped.

**Try:** `memcpy(&b, &a, sizeof(T));` and read the fields back from the copy (`b.width /= 2`, not
`b.width = a.width / 2`). `TextureDatabaseRuntime::LoadFullTexture` (`droppedMip`, line 678 at column 4, matched)
and the reorder loop of `SortEntries` (each copy's row at the `memcpy`'s column, the index's load at the column
`memcpy(&newEntries[i], &entries[sortedArray[i].index], ...)` puts it). DSE trims a copy whose last field is
overwritten next (17 bytes become a 16-byte `vld1`/`vst1` and a `strb`).
