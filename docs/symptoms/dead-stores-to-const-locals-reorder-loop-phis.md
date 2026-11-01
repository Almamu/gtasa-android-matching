# Dead stores to constant locals reorder a loop's phis

Family: 4.9

**Symptom:** two zero-initialised loop variables are materialised in the other order in the preheader (`mov.w r8, #0`
and `mov.w sl, #0` swapped), the rest identical. IR surgery confirms it is the loop header's phi order. The DWARF lists
locals that are `DW_AT_const_value 0` and never change (leftover flags and counters such as `bOnHardDrive`,
`bCopyToHardDrive`, `numIndex`), declared after the loop counter.

**Try:** `tools/m2rorder.py ... --search` with the wanted processing order. If it asks for several "other" (phi-path)
allocas declared after the counter, the constant locals are probably stored a second time in code that folds away
later (`if (bCopyToHardDrive) { aIndex[numIndex++] = index; bOnHardDrive = true; bCopyToHardDrive = false; }`): at the
first SROA each has stores in two blocks, so mem2reg takes the phi path for it instead of the quick path, which shifts
which alloca is pulled in from the end of the list; the block is gone after constant propagation, and the variables
stay `const 0` in the DWARF (check with `tools/dwcmp.py`). `CStreaming::RequestModelStream`; the exact statements are a
guess (FAKEMATCH), the mechanism isn't.
