# A loop local declared inside the `if` lets SimplifyCFG speculate the add

Family: 4.9

**Symptom:** a conditional accumulation (`if (x > 0) size += x + 12;`) is `cmp r0, #1; itt ge; addge; addge` in the
original, while ours computes the first add before the compare (`adds r1, r5, r0; cmp r0, #0; it gt; addgt`). Same
size; the sum's form changes nothing.

**Try:** declare the local where the DWARF's lexical block says. In `_rwPluginRegistryGetSize` (`batkbin.cpp`)
`thisSize`'s block is `+0x16..+0x30`, the whole `while` body, not the `if (entry->getSizeCB)` block: declaring it at
the top of the loop body and assigning it in the `if` (`thisSize = entry->getSizeCB(...)`) gave the original's
predicated adds, in `_rwPluginRegistryWriteDataChunks`' inlined copy too. Why the scope matters here is
**unconfirmed** (most likely the lifetime markers clang emits for the local, which change what the early SimplifyCFG
sees before SROA removes them; check with `-mllvm -print-after-all`). The columns also gave `size += (thisSize +
rwCHUNKHEADERSIZE);` (inner `+` at 35), which changes no code.
