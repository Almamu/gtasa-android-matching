# pop.w {.., lr}; bx lr where the original pops pc

Family: 4.2

**Symptom:** ours ends with `pop.w {r4, .., lr}` followed by `bx lr` on the closing brace's line, 4 bytes longer.
The original ends with `pop {r4, .., pc}`, and the line table has no row for the closing brace after the last
call. The function also has a shrink-wrapped early exit (`it eq; bxeq lr` before the `push`).

**Try:** turn a nested `if (call()) { ... }` body into an early return, `if (!call()) return;`. With the body nested,
the epilogue lands in a block that falls through into a separate return block, and the `bx lr` can't merge into the
`pop`. `CMirrors::BeforeMainRender` (`if (!RsCameraBeginUpdate(Scene.camera)) return;`).
