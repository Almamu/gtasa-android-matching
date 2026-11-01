# Declaration order on one line sets a merge's phis

Family: 4.9

**Symptom:** an if/else computes the same values in both branches from different inputs, and the original computes
them once after the merge (InstCombine folds the branches' subtractions into phis of their operands). Ours has the
same instructions there, scheduled in another order, with other registers. The DWARF's local listing (the order of
the first `dbg.value`s) has those locals in another order than ours, while their declaration line is the same.
Permuting the statements (the same order in both branches) doesn't help; giving the branches different orders
breaks the sinking.

**Try:** the declaration order of the locals on that line: the DWARF gives the line, not the order within it (its
listing order is not the declaration order). Each order gives another alloca order, so mem2reg puts the merge
block's phis in another order (`tools/m2rorder.py` shows it), and the folded instructions follow. Sweep the
permutations from a script. `CWaterLevel::RenderHighDetailWaterTriangle_OneLayer` matched with the four wave deltas
declared in the order they're assigned (`DeltaBigWavesXDir, DeltaBigWavesYDir, DeltaSmallWavesXDir,
DeltaSmallWavesYDir`), the only one of the 24 that does.
