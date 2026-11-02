# A re-store of a field's own value is deleted before GVN can forward it

Family: 4.3

**Symptom:** the original stores the same register to a field twice (an assignment, then a later statement with its
own line that stores the same value again); every spelling of the second statement that leaves no code also leaves
no store.

**Try:** know the three ways it dies (`-print-after-all`, `-debug-only=dse,early-cse`): the first EarlyCSE removes
`p = p` as a writeback when no write sits between the load and the store; InstCombine removes `store (load P), P`
when the load is within 6 instructions before the store in its block (`InstCombineLoadStoreAlloca.cpp`), which also
catches anything it first reduces to the load (`* 1.0f`, `(UInt8)(float)x`, an integer MIN/MAX of a `UInt8`, a clamp
of a converted `UInt8` to 0..255); and DSE (block-local, after GVN) deletes the *first* store when both are in one
block with no read between. So the second right-hand side must stay a branch until GVN has forwarded the first
store's value and DSE has run, then fold away (the SimplifyCFG/InstCombine after DSE). A min/max select of an `fcmp`'s
own operands won't fold (`visitFCmpInst` and `FoldOpIntoSelect` leave an `fcmp` with one use that feeds such a select
alone), so `(UInt8)MIN((float)x, 255.0f)` keeps a `vmin`. What worked in `CPostEffects::Render` 2711-2716 and
`MobileRender` 3222-3227 (2026-11-01): the same clamp as the first assignment, `col.red = PE_CLAMP(col.red, 0.0f,
255.0f)`, with the clamp macro wrapping every use of `x` in an identity inline (`peid(x)`, a FAKEMATCH already needed
by the first clamps): the calls keep the branches apart until inlining, and after GVN the compares are no longer a
min/max idiom of one use, so everything folds and only the stores of the first clamp's registers are left. A repro of
the clamps plus the re-stores in a 40-line file compiles in a second and counts `strb`/`vmin` to test spellings.
