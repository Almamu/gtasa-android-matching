# A local with no location still owns a stack slot

Family: 4.11

**Symptom:** two function-scope vectors (`CVector TempVec, CentreVec;`) take each other's stack slots in some cases
of a big function, and declaring them the other way round only moves the swap to other cases. The DWARF gives one of
them a slot (`TempVec` at sp+0x24) and the other `[no location]`, which reads as "kept in registers"; but the
original's code uses a second address-taken vector at the other slot (sp+0x18), which the DWARF gives to a block
local of another case (`pNearestEffect`, which stack coloring let share it).

**Try:** read the slots from the code, not the names: list each case's vector by the slot the original passes or
fills (`add rN, sp, #0x18`), and give every use of the slot without a DWARF owner to the `[no location]` local. In
`CRunningScript::ProcessCommands2300To2399` (script12.cpp) cases 2376, 2384 and 2396 (its particle position) use
`CentreVec`, the others `TempVec`, with `TempVec` declared first; every slot then matched.
