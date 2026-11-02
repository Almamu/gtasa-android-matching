# Two returns inside a local's scope sink into one call with a select

Family: 4.2

**Symptom:** a `case` with a local in its own `{}` block ends in `if (d2 > r) return F(A); return F(B);`. Ours
computes the argument with a select (`movs r1, #B` ... `it gt; movwgt r1, #A`) and makes one call; the original
branches to two call set-ups (`mov r0, r5; movw r1, #A; b tail` and a `ble` into another case's `F(B)` tail that
BranchFolding shares). The idiff is a handful of instructions around the call, same size.

**Try:** close the local's scope before the second return: `{ CVector vDiff = ...; float d2 = ...; if (d2 > r)
return F(A); } return F(B);`. Inside the scope, both returns go through the scope's lifetime-end block, a join of
just those two calls, and SimplifyCFG's `SinkThenElseCodeToEnd` sinks them into one call; with the second return
outside, the calls' successors differ and nothing sinks. The DWARF's lexical block (its range ends with the first
return's set-up) and `--scopes` agree. `CTaskComplexFollowPedFootsteps::CreateNextSubTask` (#1278).
