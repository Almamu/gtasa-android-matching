# A compare on the wrong member shortens another value's live range

Family: 4.9

**Symptom:** same size, every instruction aligned, but two values loaded together get each other's registers and the
rotation carries through the rest of the function. In the greedy trace the value that should get the first register
is queued after ranges defined later, because its live range is shorter than the original's. In the original, a
later compare (`cmp r0, #0xc`) reads a register that still holds that early load; ours compares a freshly loaded
member at the same spot (`ldrb r1, [...]; cmp r1, #0xc`), so the instructions line up and funcdiff only shows
registers. The arm64 build shows it the same way (`cmp w8, #0xc` with `x8` the early load).

**Try:** follow the register each compare uses back to its definition in the original, on every path into it. A use
of the early value there is a logic slip in the draft, and fixing it gives the range its length back.
`CTaskSimpleFight::ProcessPed` (TaskAttack.cpp, #1261): the moving attack's test is `m_nComboSet ==
MCOMBO_CHAINSAW` (the `m_nComboSet` loaded at line 361), not `m_nNextCommand == MCOMMAND_ATTACK_2` (both 12); line
463's columns fit the first exactly. Branch-weight, block-order and instruction-order sweeps on the optimised IR
changed nothing, because the allocation wasn't on a tie.
