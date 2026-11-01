# A dangling argument dbg.value puts debug values between a compare and its branch

Family: 4.2

**Symptom:** the original has `cmp rN, #0; beq` where ours has `cbz` (2 bytes short), the compare and branch ending a
block that has other debug values, and no variable in the original's DWARF has a location range starting at the
`beq` (so the debug value that blocks `cbz` belongs to a scope with no code, or repeats a location already live).

**Try:** know how SelectionDAG can put debug values *after* the compare. `ScheduleDAGSDNodes::EmitSchedule` inserts a
block's debug values by IR order, walking them in the order they were created; the first one whose order is already
behind the walk stops it, and it and every later one go "before the terminator", i.e. between the `cmp` and the
`beq`. A dbg.value of a function argument (or a phi) that nothing in the block has used yet dangles
(`SelectionDAGBuilder`'s `DanglingDebugInfoMap`) and is only created at the value's first use, with its old order, so
if another debug value comes between, the walk stops. In `CCarCtrl::CreateConvoy` (carctrl.cpp, 2026-11-01) adding
`dbg.value(<any variable>, %pLeader)` at the top of the vehicle-type test's block of the -O2 IR, before an
instruction with code, matched the function (`tools/cc-debug.sh --c f.ll f.o -x ir -Xclang -disable-llvm-optzns`).
A dbg.value of an instruction doesn't do it: CodeGenPrepare moves those right after their definitions. The source
shape is still unknown there: the candidate, an inlined `pLeader->GetMoveSpeed()` whose `this` InstCombine salvages
to the argument, is dropped by ADCE because LICM hoisted the accessor's only instruction and cleared its location,
leaving its scope with no live instruction.
