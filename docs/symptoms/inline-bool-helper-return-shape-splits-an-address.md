# Inline bool helper's return shape splits an address at its call site

Family: 4.4

**Symptom:** after a call to an inline `bool` helper with an early exit (`IsClumpSkinned`), the original computes an
address both ways: from the walked pointer in the helper's last block (used by the then-arm and the else-arm reached
from there) and again from the index (`mla i, size, base`) on the helper's early-exit path; ours uses the pointer on
every path. The original's frame is a spill slot bigger (the base kept twice).

**Try:** the helper's last return. `if (pSkin) return true; return false;` gives the inlined return block a phi of
constants, jump threading threads every edge and InstCombine folds the copies of the address back into one; `return
pSkin != NULL;` leaves a value on one edge, so only the early exit is threaded and its copy survives to LSR
(`CCutsceneMgr::LoadCutsceneData_loading`; `IsClumpSkinned` in `RwStuff/handy.h`). Other users of the helper match
either way, so the call site with an address used on both arms decides it.
