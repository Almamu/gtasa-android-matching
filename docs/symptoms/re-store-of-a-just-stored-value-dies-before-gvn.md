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
block with no read between. So the original's second right-hand side only became the stored value after GVN (GVN
forwards the load across blocks; EarlyCSE and InstCombine don't), and something kept the two stores apart at DSE
time and went away after it (ADCE, the last SimplifyCFG/InstCombine). A form InstCombine can't reduce, like
`(UInt8)MIN((float)col.red, 255.0f)`, shows the middle step: GVN forwards it, the earlier stores in other blocks
survive, but its code stays. Open in `CPostEffects::Render` 2711-2716 and `MobileRender` 3222-3227 (the draft's first
comment lists the spellings tried).

Nearest spelling found (2026-11-01): `col.red = (UInt8)PE_CLAMP((float)col.red, 0.0f, 255.0f);` (the draft's
clamp macro) keeps every store, the clamps' and the re-stores': its `> 0` half becomes `icmp eq x, 0` and stays a
branch until GVN because its arm (load, uitofp, the MIN select) costs more than SimplifyCFG's threshold of 2. But
`vcvt; vmin` stay: by then the MIN is a select of the fcmp's own operands, and `visitFCmpInst` leaves an fcmp that
feeds a min/max select alone, so `uitofp(x) < 255.0f` never becomes `x != 255` and the select never folds. With a
`prefsMultiplier *` inside, the MIN folds before GVN and the re-store dies again.
