# One 64-bit load for an 8-byte struct copied with memcpy

Family: 4.9

**Symptom:** on arm64, an 8-byte struct read from a buffer with `memcpy(&tag, pBuffer, 8)` is one `ldr x` in the
original (fields taken from it with shifts: `tag.size - 24` as `(tag + (-24 << 32)) >> 32`), and the extra live
64-bit register makes the original spill something else; ours loads the two 32-bit fields separately. The local has
no DWARF location in the original (`tools/dwcmp.py --loclists`: original `-`, ours a register).

**Try:** the copy reached the first SROA as something it couldn't split. The builtin memcpy is split there into
two `i32` loads; a call SROA can't see through (`&tag` escaping into a call that is gone after inlining, or a library
`memcpy` call rather than the intrinsic) leaves `tag` alone until InstCombine turns the 8-byte copy into an `i64`
load and store, and the later SROA keeps that one load (the IR edit: replace `llvm.memcpy` with `call @memcpy`).
`(*memcpy)(&tag, pBuffer, sizeof(ColTag))` reproduces it on both builds (`CFileLoader::LoadCollisionFile`,
`LoadCollisionFileFirstTime`), as a FAKEMATCH: what the original wrote is unknown.
