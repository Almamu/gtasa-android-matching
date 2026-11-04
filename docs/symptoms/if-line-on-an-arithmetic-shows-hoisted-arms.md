# An arithmetic instruction on an `if`'s line and column was hoisted from both arms

Family: 4.11

**Symptom:** arm64 misses two tail merges of the same stores, or ours has a load and `fadd` in each arm; in the
original one `fadd` sits between the condition's `fcmp` and the branch, with the `if`'s own line and column.

**Try:** SimplifyCFG's hoist seems to leave the common instruction on the branch's location (inferred from this case), so both arms start with that
expression. The location list then tells what was held where: `CAEWeatherAudioEntity::UpdateParameters` has one
inlined `GetEmittedVolume` per side and `fOldEmittedVolume` holds the plain value until the `fadd`, so it's read once
before the test, and `- 0.3f` is the first thing in each arm of the `if` on the residue. With both arms' registers
equal, BranchFolder merges the two `SetEmittedVolume` stores by itself. The same function's `fMaxCityNoiseVolume` holds
what the old draft called `fEventVolume` (`tools/dwcmp.py --loclists` names the variable in each register).
