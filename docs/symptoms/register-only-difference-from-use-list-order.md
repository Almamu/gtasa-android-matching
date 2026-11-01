# Register allocation differs although the draft's own IR compiles to the original

Family: 4.9

**Symptom:** a function a few bytes off with the same instructions in other registers or spills, where nothing in
the source seems to change it.

**Try:** emit the draft's optimised IR as text (`-S -emit-llvm`), compile that with `-Xclang -disable-llvm-passes`:
if it matches, the difference is the in-memory use-list order (text IR drops it). Emit bitcode with
`-Xclang -emit-llvm-uselists`, list the orders with the NDK's `llvm-dis -preserve-ll-uselistorder`, and keep one
`uselistorder` directive at a time to find the value that matters; `-mllvm -opt-bisect-limit` finds the pass that
reorders it. `CTaskComplexFollowPointRoute::CreateFirstSubTask` (TaskGoTo.cpp): only the first loop's induction
variable mattered (LoopRotate reverses its use list); the source shape was `i0 = i % N`
(`loop-index-modulo-reattaches-uses-after-rotation.md`).
