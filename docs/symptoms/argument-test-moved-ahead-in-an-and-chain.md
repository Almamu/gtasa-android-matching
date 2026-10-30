# A test of an argument moved ahead in an && chain

Family: 4.2

**Symptom:** in `a <= -w && b <= -w && c <= -w && d <= -w && depth == 0 && ...` ours tests `depth` before `d` (and
pairs the compares differently, with one more spill: the original spills `depth` at entry, ours another local); the
original tests `a`..`d` in pairs, then `depth`, then the rest.

**Try:** an `if` nested in the first one for the tests from `depth` on. In the chain, the first SimplifyCFG (before
SROA, when each `-w` test still has three instructions) merges the cheap `depth` test into `d`'s block, and
Reassociate then puts the argument's compare first in that `and`. Nested, `depth` stays out of `d`'s group
(`assignindex`, `addvolume` in `palquant.cpp`). `(1 << depth) == 1` also works (two instructions), but isn't the
natural shape.
