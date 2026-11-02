# Flag location lists pin the order of a flag-setting switch's cases

Family: 4.1

**Symptom:** A `switch` that only sets local `bool` flags (`case 3: bA = true; bB = true; break; ...`) leaves no
line-table trace of its case order, and several orders give code of the same size. But `tools/dwcmp.py --loclists`
shows some flags as `const=0` on one side and `=0 =1` on the other. Each case's flag stores become `DBG_VALUE`s in that
case's block, so they record which blocks survived. The one case whose block SimplifyCFG folded into the switch
(the first in source order among cases with the same target) keeps no `=1`. A case whose phi-copy block branch folding
tail-merged into another case's keeps none either (the merged tail keeps the other case's `DBG_VALUE`s).
`CRope::Update` (#1203): the original has `=0 =1` for case 3's flags and `const=0` for case 4's bPickUpObjects1. That
means case 1 comes first and case 3 after cases 4 and 6. Ours had case 3 first (kept for its size).

**Try:** Compile every case order (`itertools.permutations` with `tools/cc-debug.sh`, about 1 s each) and keep the
ones whose `dwcmp.py --loclists` output has no flag rows. Choose among those by code, not the other way round. Read
the original's ranges with `llvm-dwarfdump --name=<flag>`: the address where `=1` starts is in the block that
survived.
