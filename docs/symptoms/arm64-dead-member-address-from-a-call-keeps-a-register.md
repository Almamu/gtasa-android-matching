# A dead use of a member's address keeps it in a register for later stores

Family: 4.9

**Symptom:** arm64 computes a member's address once (`add x22, x20, #0x48`, on a line whose statement leaves no other
code) and later copies into that member store through it (`str w8, [x22, #8]; str x8, [x22]`), even across blocks;
ours folds the offset into each store (`[x20, #0x50]`), and BranchFolder may then merge stores the original keeps
apart.

**Try:** a statement on that line that passes the member by reference to a call clang doesn't inline before EarlyCSE
(an inline member function or constructor): its GEP survives the first SROA, EarlyCSE gives the later stores' GEPs to
it, and the dead computation goes later. `CTaskComplexGoToCarDoorAndStandStill::ControlSubTask`: `vDiff.FromSubtract(
vNewTarget, m_vTarget);` (line 567, column 36: `m_vTarget`'s). A plain copy (`const CVector v = m_vTarget;`) doesn't do
it: SROA rewrites the `memcpy` into an unread alloca with a new `i64` GEP that EarlyCSE can't match (#2023 for the
line where only a constructor call matched).
