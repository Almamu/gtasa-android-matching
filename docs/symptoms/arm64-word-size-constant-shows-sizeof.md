# A constant that's 3 on armv7 and 7 on arm64 is a sizeof

Family: 4.7

**Symptom:** a function all of whose instructions align on arm64 differs only in alignment constants: `add x8, x8, #7`
and `and x0, x8, #~7` where ours has `#3` and `#~3`, or `add x9, x19, #3` and `and x9, x9, #0x1fffffffc` (a 64-bit add
of a zero-extended `unsigned int`) where ours has `add w9, w19, #3`. Same-width code on armv7 can't show it. An atomic
that's `ldaxr w10` in ours and `ldaxr x10` in the original is the same thing: a pointer cast to `int *`.

**Try:** spell the constant through `sizeof`, or the type through `u_native`/`s_native`: `(p + sizeof(void *) - 1) &
~(sizeof(void *) - 1)` gives both builds' constants, and `(bytes + sizeof(unsigned int) - 1) & ~(sizeof(unsigned int) -
1)` does the arithmetic in `size_t` with armv7 unchanged. `RenderQueue::QueueAlign`, `QueueData`, `HasFree`, and
`__sync_fetch_and_add((s_native *)&mainPointer, ...)` in `ApplyQueued` (`QueueImmCPUData`, `emu_glReadPixels`). A
`umull x0, w9, w10` where ours folds to `n * 72` is the same family: the 32-bit multiple comes first, `3 * n *
sizeof(T)`, not `sizeof(T) * 3 * n` (`RpTriStripMeshTunnel`).
