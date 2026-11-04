# A struct assignment that copies like a memmove: a temporary

Family: 4.3

**Symptom:** arm64: a struct assignment `a.m_bounds = colModel;` (the line table puts the copy at the `=`'s column,
no call) where the original loads every chunk before the first store (`ldr x11, [x1, #0x20]; ldp q0, q1, [x1]` then
`str x11`/`stp q0, q1`) and ours interleaves them (`ldr q0; str q0; ldr q0; str q0`). An IR edit of our
`llvm.memcpy` into `llvm.memmove` gives the original's bytes, but the source has no `memmove` call.

**Try:** a temporary of the assigned type on the right: `= (CBoundingBox)colModel;` (or `CBoundingBox(colModel)`).
MemCpyOpt forwards the temporary's memcpy into the assignment's, and makes the result a memmove when it can't prove
the destination and the original source don't alias. `CColAccel::addCacheCol` (copying a `CColModel&` into an
array's `CBoundingBox`, #1808); armv7 code is the same either way.
