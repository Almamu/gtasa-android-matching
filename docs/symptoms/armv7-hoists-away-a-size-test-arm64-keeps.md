# armv7 hoists away a size test that arm64 keeps

Family: 4.11

**Symptom:** a function is longer on arm64 (`idiff` shows extra compares and a second store of another width), and
`tools/locals.py` lists locals and a block on arm64 that armv7's DWARF lacks, while armv7's instructions sit on
`file:0` lines. It looks like an `#ifdef`, but it needn't be one.

**Try:** the same source for both, written from arm64's locals and lines. On armv7 `u_native` is `uint32`, so both arms
are the same store: they're hoisted into one instruction with line 0, nothing is left in the block's scope, and its
locals drop out of the DWARF. `CVehicleModelInfo::ResetEditableMaterials`: `if (T == 8) *pValue = pData[2]; else
*(uint32 *)pValue = pData[2];` gives both originals. Check that armv7 still matches before reaching for a conditional.
