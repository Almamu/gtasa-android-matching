# Zeroing stores' order: which one EarlyCSE forwards into an inlined helper

Family: 4.3

**Symptom:** a loop zeroes a small array and then calls an inlined helper that reads its first element
(`AddBoneWeight(&boneWeights[0], ...)`: `if (pWeights[i] == 0.0f)`); ours is ~100 bytes short with other registers
(a base kept in a register in the original is spilled in ours, an address the original computes once before the
first call's test is folded into each use). The zeroing's memset row in the original is the column of the line's
first `=` (or another line than ours), ours a later `=`. MemCpyOpt gives the memset the debug location of the
*second* store in program order (`TheStores[0]`, the first store is added last), so that column tells the order of
the stores. With a chained `a[0] = a[1] = ... = a[4] = 0.0f` the last store is `a[0]`: EarlyCSE forwards it into
the helper's first test, the first call collapses early, InstCombine sinks the call's argument (and its address)
into the call's single block, and LSR expands the address there instead of before the test
(`build/clang-r15c-src/llvm/lib/Transforms/Scalar/LoopStrengthReduce.cpp`, `HoistInsertPosition`).

**Try:** one store per line in index order (`boneWeights[0] = 0.0f;` ... `boneWeights[4] = 0.0f;`): the last store
is `[4]`, nothing is forwarded, and the memset's row is the `[1]` line's (the original's 1491:18 and 1363:18/1368:18
are such lines). The 2-name `CClothesBuilder::BlendGeometry` matched (2628 to 2732); the 3-name one keeps matching
(`src/Code/Clothes/ClothesBuilder.cpp`). IR surgery (moving the argument's GEP back before the test) confirmed the
LSR insert point, but only the store order fixed the register allocation.
