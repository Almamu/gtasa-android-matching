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

**Also:** a member read before `operator new` (`ldrb r5, [r4, #0x18]`) and turned into the argument by a select
inside the inlined constructor (`ite ne; movne r2, #2; moveq r2, #1` among the constructor's stores), where ours
computes `m_beAggressive ? 2 : 1` after the allocation: two returns that differ only in that argument,
`if (m_beAggressive) return new CTaskGangHasslePed(m_pDriver, 2, ...); else return new CTaskGangHasslePed(m_pDriver,
1, ...);`, which clang merges (`CTaskGangHassleVehicle::ControlSubTask`; the DWARF has no local for it).

**Also:** an address argument (`add r5, r6, #0xc` for `&pTaskGoTo->m_vTarget`) computed before `operator new` in the
original but after it in ours, though the reference local is declared before the `new`: declare it in an earlier
block, before the test that guards the `new`. MachineSink then puts it at the top of the `new`'s block, ahead of the
call; computed in the same block, the scheduler places it after. `CEventHandler::ComputeObjectCollisionResponse`
matched with its locals in the DWARF's order (`vTarget` before `bIsHeadOnCollision` and the `if (pObject)`).
