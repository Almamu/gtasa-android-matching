# A search loop's pointer based at entry + 0x50 instead of + 0x28: a reference local the original doesn't have

Family: 4.9

**Symptom:** a loop comparing a new array entry's fields with every earlier entry's (`a[n].f == a[loop].f && ...`)
matches but for the pointer Loop Strength Reduction walks: ours starts at the entry plus the element size and loads
with negative offsets, the original at the middle of the entry with offsets around zero. `tools/dwcmp.py` lists a
local of ours the original lacks (`info`).

**Try:** drop the reference (`CObjectInfo &info = ms_aObjectInfo[nObjectIndex];`) and spell `ms_aObjectInfo[nObjectIndex]`
out at each use, as the columns show (each member at the same column, 29 characters after the expression's start):
the GEPs SROA and InstCombine leave differ, and LSR picks another formula. `CObjectData::Initialise` (#137).
