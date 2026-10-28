# A word flag test after a float `&&`

Family: 4.7

**Symptom:** the original tests a 32-bit flag with `ldr` + `ands #mask` + `beq`, after a float compare that is
scheduled in the block before it. Ours narrows the test to `ldrb` + `lsls` (this extends the `||` row in §4.7).

**Try:** put the flag test first in the `&&`. In `CBike::SetupSuspensionLines`,
`(pHandling->mFlags & MF_FORCE_GRND_CLEARANCE) && bFirstTime` matches. SimplifyCFG merges the cheap float test
into the flag test's block, and `FindMergedConditions` splits them again with the float test first, so the flag's
load reaches the `and` as a register and isn't narrowed. With `bFirstTime && ...`, the load is narrowed.
