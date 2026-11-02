# Loop base carried as one sum

Family: 4.5

**Symptom:** the code is the same size and the same instructions as the original's, but the registers differ around a
rotated loop that reads a plugin global (`RWxxxGLOBAL(var)`: the engine pointer plus a module offset). The original
recomputes the sum at the loop body's top (`adds r0, r4, r6`) from the engine pointer and the offset, kept in two
registers from the test before the loop and at the latch. Ours computes it once in the test and carries the sum
across the latch, so every register after it shifts (`RwResourcesAllocateResEntry`, baresour.cpp). In ours, EarlyCSE
gave the loop body the test's loads and its `gep`, and LoopRotate turned that `gep` into one phi. In the original,
neither EarlyCSE run reused the test's loads in the body (both are generation-based in LLVM 5: a block with several
predecessors, or any memory write, starts a new generation). GVN merged the loads into two phis only after the
rotation, and the body kept its own `gep`.

**Try:** check first by editing the front end's IR (`-S -emit-llvm -Xclang -disable-llvm-passes`, then
`tools/cc.sh --c f.ll f.o`): a lone `llvm.lifetime.start` on an escaping alloca at the top of the body's first block
blocks both EarlyCSE runs, and GVN sees through it. If the loop then matches, look for a natural source of a
multi-predecessor block there. A scope with a local around the test and the code that returns from it does it: the
returns and the scope's normal exit meet in a cleanup dispatch that JumpThreading removes only after the second
EarlyCSE. In `RwResourcesAllocateResEntry` that matched byte for byte and with the original's location lists, but
the DWARF has no such local (FAKEMATCH, #1304). The loop's structure (`break`, `for`, `do`, an `else`) changed
nothing. Integer arithmetic in the macro for the test alone (`(RwUInt32)RwEngineInstance + offset`) also stops the
reuse, but gives the two registers swapped.
