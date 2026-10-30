# Two calls sunk into one with a phi argument

Family: 4.4

**Symptom:** one call whose argument is a negated inlined `bool` helper (`emu_ArraysStore(!UseSkinning(geometry),
GL_TRUE)` in `skinmbr.cpp`'s `openglSkinAllInOneAtomicInstanceCB`), and the original computes the helper's last tests
without a branch (`movgt`/`moveq`, `orrs`) where ours branches, 8 bytes short. The DWARF gives it away: the inlined
helper's `call_line` (1035) is three lines above the call's own row (1038, column of a call one tab deeper).

**Try:** two calls in an `if`/`else`, `if (UseSkinning(geometry)) ref = emu_ArraysStore(GL_FALSE, GL_TRUE); else ref =
emu_ArraysStore(GL_TRUE, GL_TRUE);`. SimplifyCFG sinks them into one call with a phi of the constants, and the phi of
the inlined helper's results then folds into a speculated `or`; the helper's out-of-line copy and its other callers
are unchanged.
