# A local declared late in an inlined callee sets the caller's allocation

Family: 4.3

**Symptom:** the caller is the same size with the same instructions, but registers and spill slots differ through a
whole loop (values spilled in the other order, a hoisted constant rematerialised inside the loop), and the entry
block's inlined copy of a small helper stores its globals in another order. The helper's own out-of-line copy matches,
and the arm64 build of the caller is identical. At the IR level the allocation sits on a tie: giving one branch a
probability a hair off its heuristic's (0.37 instead of the pointer heuristic's 0.375) fixes the loop.

**Try:** compare the helper's locals' declaration lines (`tools/locals.py` on the helper) with its statements' lines.
`FxEmitterBP_c::RenderHeatHaze` (fxEmitter.cpp, #1206) matched once `RenderBegin`'s `void *currRaster;` was declared
right before `RwRenderStateGet` (DWARF line 123, after the stores on 109-119) instead of at the top. Its
`llvm.lifetime.start` then follows the stores, which changes the first inlined copy's schedule and with it the tie in
the loop. Found by moving the marker in the optimised IR (`-Xclang -disable-llvm-passes` round trip).
