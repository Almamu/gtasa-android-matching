# arm64: a shared null return keeps a zeroing move

Family: 4.2

**Symptom:** arm64 only: after `p = Create(); if (!p) return NULL;` the original's `cbz x19, ...` jumps straight to the
epilogue's `mov x0, x19`, while ours jumps to a `mov x19, xzr` block shared with the other `return NULL`s (same size,
only the branch target differs). AArch64's redundant-copy elimination drops a `mov xN, xzr` only in a block whose single
predecessor is the `cbz xN`; ours is shared because every `return` inside a block with an address-taken local (a struct
read into, here `a304`) goes through one lifetime-end cleanup, and the function's last `return p;` falls out of the block
through another.

**Try:** move the final `return p;` inside the block (no fall-through out of the scope), so the cleanups split the other
way; `ClumpAtomicGtaStreamRead` (ClumpLoad.cpp) matched on arm64 with that alone (armv7 matches either way). Spellings
that keep one shared cleanup (`return pAtomic;` in the `if`, `status = ...; if (!status)`) change nothing.
