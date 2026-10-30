# An empty `default: break;` keeps a switch's per-case stores out of a lookup table

Family: 4.1

**Symptom:** an inner `switch` whose cases each store a constant to the same place (`ScriptParams[0] = N; break;`)
is a jump table in the original, with one small block per case (`ldr lit; movs r1, #N; add r0, pc; b tail`) and a
shared `ldr; str r1` tail that codegen's tail merging made. Ours, written `case X: ScriptParams[0] = N; break;` with
no `default`, is a `.Lswitch.table` (SimplifyCFG sank the stores into one block with a phi and turned the switch
into a table); returning from every case instead keeps the jump table but lets the zero case reuse the return
register's 0 and keep its own store.

**Try:** an explicit `default: break;`. It gives the join block an unconditional predecessor with nothing but the
branch, which LLVM 5's `SinkCommonCodeFromPredecessors` can't step through, so the stores stay in their cases.
`CRunningScript::ProcessCommands1700To1799` case 1766 (script9.cpp) matched with it in both of its switches, as
`store; break;` cases that fit the line table's spacing (see also `switch-cases-sunk-into-address-lookup-table.md`).
