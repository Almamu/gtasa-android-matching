# A search loop stepping an index by a stride: count the blocks instead

Family: 4.5

**Symptom:** a loop searches for a free slot in strides of 12 and a second loop then copies to the slot it found.
The original keeps one IV in the search loop (`ldrh r2, [r4, r1, lsl #2]`, `adds r1, #0xc`, the add on the loop
statement's line and column) and starts the copy loop's index from it minus 12 (`subs r1, #0xc` with the copy
loop's line); the copy loop has two IVs, the index (`str.w r2, [r4, r8, lsl #2]`, `strb.w r4, [r2, r8]`) and the
counter. Ours, `Int32 FreeBlock = Base; while (!a[FreeBlock].IsEmpty()) FreeBlock += 12;`, adds byte-offset IVs to
the search loop and addresses the copy through them (`str.w r0, [r4, r8]`, `strb r3, [r0, #-12]`), 24 bytes longer.
LSR runs on the copy loop first (sibling loops in reverse order) and rates a register that is an AddRec of another
loop as free when that loop has a phi with exactly that SCEV (`isExistingPhi`): `FreeBlock += 12`'s phi is
`{Base,+,12}`, the copy's start, so the cheapest solution reuses it. The DWARF gave the shape away: the original's
`FreeBlock` has no location at all (LSR deleted its phi), where ours tracks the phi.

**Try:** count blocks, `Int32 FreeBlock = 0; while (!a[Base + FreeBlock * 12].IsEmpty()) FreeBlock++;` and
`ToIndex = Base + FreeBlock * 12;`: the phi is `{0,+,1}`, `{Base,+,12}` is no longer free, and the copy loop takes
`{ToIndex,+,1}`. `CPathFind::AddDynamicLinkBetween2Nodes_For1Node` (pathfind.cpp) matched (614 to 590 bytes). Look at
`-mllvm -debug-only=loop-reduce`'s "New best" lines: a register listed as an AddRec of the other loop costs nothing
there only while that phi exists.
