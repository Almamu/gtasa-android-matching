**Symptom:** a distance test after a call (`a && p->Call() && (x - y).MagnitudeSqr() < r`). The original loads both
vectors before the call (into callee-saved registers) and subtracts after it; ours loads the second vector after the
call.

**Try:** compute the difference into a local before the condition (`CVector v = p->GetPosition() - q->pos;`, then
`... && v.MagnitudeSqr() < r`): the loads stay before the call and the subtraction is scheduled after it
(`CShotInfo::Update`, whose local is even named `vecPedPos`). The DWARF shows the operator inlined in the outer block,
not in the condition's.
