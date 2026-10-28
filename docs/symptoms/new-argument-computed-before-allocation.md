# Argument computed before the task's allocation

Family: 4.3

**Symptom:** a `return new CTaskX(..., f(), ...)` where the original calls `f()` (a `rand()` range, a timer's time
left) before `operator new` and keeps the result in a callee-saved register (`vpush {d8}` for a float), and ours
allocates first and computes the argument between the allocation and the constructor call. Same size or a few bytes
apart.

**Try:** compute the argument into a local before the `new`:
`int32 standTime = CGeneral::GetRandomNumberInRange(500, 1500); return new CTaskSimpleStandStill(standTime, ...);`
(`CTaskComplexStareAtPed::CreateNextSubTask`, `CreateFirstSubTask` and `Clone`'s `m_timer.IsSet() ? GetTimeLeft() :
m_timeout`, and `CTaskComplexGangJoinRespond::CreateNextSubTask`'s `m_response == true ? ANIM_GANG_JOIN_YES : ...`). The
StareAtPed functions have that local (`time`) in the DWARF; GangJoinRespond's doesn't, so there it's a FAKEMATCH.
