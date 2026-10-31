# "No DWARF" from the tools, but the definition DIE has locals

Family: 4.11

**Symptom:** `tools/dwcmp.py` says `no DWARF` and `tools/locals.py` lists nothing for a function (so the draft
invents its own locals), yet the function is ordinary code with a line table.

**Try:** the definition DIE has no `DW_AT_linkage_name` (it points at the declaration through `DW_AT_specification`),
so the tools' lookup by mangled name misses it. `llvm-dwarfdump --name=FunctionName lib/armeabi-v7a/libGTASA.so`
lists it after the declarations (a `DW_TAG_subprogram` with only a `DW_AT_decl_line`); dump it with
`llvm-dwarfdump --debug-info=0xOFFSET --show-children`. `CWaterLevel::FindNearestWaterAndItsFlow` had `TestX`, `TestY`,
`NearestDistFound`, `NearestDistFoundIgnoringFlatWater`, `HeightOfNearestWaterIgnoringFlatWater`,
`XDist, YDist, Distance`, a `Quads` loop counter and `Dist1`..`Dist4`, and no `pV1`-style vertex pointers: rewritten
with `m_aVertices[m_aQuads[Quads].Index1]` everywhere, as the 170-column line-table rows show, it matched.
