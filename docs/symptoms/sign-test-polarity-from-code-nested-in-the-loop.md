# Search-loop sign test as "cmp #-1; bgt" instead of "cmp #0; bge"

Family: 4.5

**Symptom:** a search loop's found test (`if (match && x >= 0) break;`) compiles to `cmp.w rN, #-1; bgt found`, the
original to `cmp rN, #0; bge found`, same size otherwise. InstCombine makes every `x >= 0` an `sgt x, -1`; `setge x, 0`
only appears when ISel inverts a branch whose true edge falls through, so the original's found block wasn't where ours
is.

**Try:** the line table: if the code after the loop has a deeper column than the loop's `if` and follows the found
branch directly, the rest of the function was inside the `if` (ending in `break` or `return`) instead of after
`if (i >= N) return;`. `CAEPoliceScannerAudioEntity::AddAudioEvent` matched that way.
