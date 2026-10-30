# Prologue before the early-exit test, from a final call written in both branches

Family: 4.2

**Symptom:** the original saves registers and sets up its frame before an early-exit test (`push`, `sub sp`, then
`ldr`/`cbz`, and the early exit returns through a duplicated epilogue `add sp; pop`), where ours tests first and
pushes afterwards (shrink-wrapped, `it ne; bxne lr` up front). The code is the original's with
`-mllvm -enable-shrink-wrap=false`. The end of the function has a conditional call followed by an unconditional one
(`itt ne; blxne A; ...; blx B`) where the unconditional call has no row of its own in the line table: it sits under
the conditional call's line.

**Try:** write the final call in both branches (`if (r) { A(r, x); B(x); } else { B(x); }`, or with a `return` in
the `if`). Before tail merging the two calls are separate blocks that only meet at the return block, so
shrink-wrapping's restore point is the return block shared with the early exit, and the save point moves up to the
entry; branch folding then merges the calls (dropping their line) and duplicates the epilogue. In
`_rwCameraValOpen` (`RWMBR/SDK/src/bacamval.cpp`) `RwImageDestroy(image)` after `if (LogoRaster)
RwRasterSetFromImage(...)` took 4 bytes more; the early return itself, the locals' placement and their
initialisation made no difference.
