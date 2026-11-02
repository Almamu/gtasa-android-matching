# A merged call's inlined line names the copy written first

Family: 4.11

**Symptom:** the code differs by one scheduled instruction in a specialised copy of an inline (a jump-threaded
`CPointRoute::Add` for an empty route: `movs r1, #1` before the three point stores in the original, after the first
in ours), and `tools/dwcmp.py` says `calls-moved`: the original's copy has the inlined call's `DW_AT_call_line` of
the *last* `Add` in the source, ours that of the first. The draft writes the special case first
(`if (GetSize() == 0) Add(pos); else { ...; Add(pos); }`).

**Try:** write the general case first and the special one in the `else`: `if (m_PointRoute->GetSize()) { ...;
Add(pos); } else Add(pos);` (the line table's test is at the condition's start column, a plain truth test).
SimplifyCFG sinks the two identical inlined bodies into one and keeps the first predecessor's location, which jump
threading then copies back onto the empty-route path; the call line shows which copy came first, and that order also
decides the copy's schedule. `CTaskComplexFollowPedFootsteps::ControlSubTask` matched this way (and its
`newTaskType`'s location list starting at `=200` gave the initialiser `TASK_NONE`).
