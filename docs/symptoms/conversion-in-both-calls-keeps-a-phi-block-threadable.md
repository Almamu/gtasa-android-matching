# GetAt's null phi block not threaded: the conversions belong in both calls' arguments

Family: 4.2

**Symptom:** after an inlined `CPool::GetAt` and `if (p)`, ours keeps a `movs r0, #0; cmp r0, #0; beq` block that
GetAt's two failure edges go through; the original branches them straight to the end. `-debug-only=jump-threading`
says `Not threading BB '..GetAtEi.exit..' - Cost is too high: 7` (the limit is 6; phis and debug intrinsics are free):
values computed between the `GetAt` and the `if` sit in that block. In the original's line table the loads have their
lines but the arithmetic on them (`vmul`s) has **none** (it falls under the previous row), a sign of instructions
merged from two copies (`getMergedLocation` gives no line in LLVM 5).

**Try:** compute only the loads before the `if` and write the arithmetic in each call's arguments: SimplifyCFG hoists
the identical computations of both arms (dropping their lines) only after JumpThreading has seen a block of loads.
In `ProcessCommands1600To1699` cases 1666/1668 (#106) `TempVec.x = *(float *)&ScriptParams[1];` (and `.y`, `.z`) then
`DettachEntityFromEntity(TempVec.x * PI / 180.0f, -TempVec.y * PI / 180.0f, TempVec.z, true/false)` in both branches
of `if (ScriptParams[4])`: both cases match, with the float registers. The `y` load's column (the deref, not a minus)
puts the negation in the arguments too.
