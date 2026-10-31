# An inlined callee's declaration order sets the caller's registers

Family: 4.9

**Symptom:** a function matches except for two registers swapped across most of it (a value kept in r2 against r3,
a loop counter the other way round), and no change to the function's own statements or locals moves them.

**Try:** the declaration order of the locals of the functions it inlines. `CAECollisionAudioEntity::ReportCollision`
inlines `GetCollisionSoundStatus`, whose search loop has two phis (the status and the index); the DWARF declares
`SoundStatus` (line 1069) before `CollisionIndex` (1070), the draft the other way round. Swapping them fixed the
caller's SurfaceB register everywhere (the callee's own out-of-line copy matched either way). Found by permuting the
phis of each loop header in the `-S -emit-llvm` output (rename the numbered values to names first, compile with
`tools/cc.sh --c f.ll f.o -Xclang -disable-llvm-passes`): only the inlined loop's pair mattered.
