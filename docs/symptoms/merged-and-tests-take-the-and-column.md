# Merged `&&` tests take the `&&`'s column

Family: 4.11

**Symptom:** a compare that the source writes as the *last* operand of an `&&` chain carries the column of the `&&`
before it, as if it were that `&&`'s first operand. Read naively, the column says the operands are in the other
order.

**Try:** when SimplifyCFG merges two tests into one `and i1` and codegen splits it back, the split branch keeps the
`&&`'s location. In `CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop` the `DistSqr` compare sits at line 9351
column 33: that is the `&&` of `pVehicle->GetIsLawEnforcer() && DistSqr < 10.0f * 10.0f)` with the line indented three
tabs (ours puts it at its `&&` too), so the law test first is the original's order (with `DistSqr` first the law test
is tail-merged with an identical one above). A continuation line's indentation is free: try other tab counts before
concluding the operand order is wrong.
