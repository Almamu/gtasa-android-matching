# A test the original never makes on one path: it's inside the other branch

Family: 4.2

**Symptom:** an `if` after an if/else tests flags that the first branch may have changed (`CTrain::ProcessControl`'s
passenger block, `bDoorsReady && bAtStation && !bEngine && ...`, after `if (bEngine) {...} else {...}`); ours
reloads the flags and tests them on both paths, the original jumps from every path of the first branch straight
past the test and tests the second branch's flags in the register it loaded at the top (`and r0, r5, #0xb`).
Nothing proves the bits unchanged on the first path (it stores to the same flags word through a pointer).

**Try:** move the block into the other branch. The column of the condition says how deep it is (here `if(`
three tabs deep: `&&` at column 33); the now-redundant term (`!bEngine`) stays in the source and in the code.
