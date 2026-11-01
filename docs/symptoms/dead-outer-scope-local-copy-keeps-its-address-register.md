# A dead local copy at the outer scope keeps its address in a low register

Family: 4.9

**Symptom:** a big switch function is 64 bytes long, and nearly every difference is a `.w` encoding: ours keeps
`this` in a high register (`sb`) and an argument in a low one, the original the other way round. The DWARF lists a
`CVector` local with no location at the case's outer block, on a line whose only code is `add rN, this, #off` (the
address of the member it reads).

**Try:** declare the local where the DWARF has it, as the original did, even though its value is dead:
`CVector vTargetPos = m_pTargetPed->GetPosition();` before the `if` chain instead of a reference inside one branch
(with `float fRadius;` declared on the line before it, as the DWARF has). The kept `&m_pTargetPed` changes the whole
function's register assignment (`CTaskComplexKillPedOnFootArmed::CreateSubTask`, 1488 to 1424 bytes).
