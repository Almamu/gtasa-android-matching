# A local the DWARF gives a constant isn't what the code tests

Family: 4.11

**Symptom:** A draft that tests a local copied from a struct field (`bool partial = pData->includePartial;
if (partial)`) loads the field at another point than the original, and the scheduling around it differs.

**Try:** Look at the local's DWARF before using it: `DW_AT_const_value (0)` on `partial` in every inlined copy meant
`bool partial = false;`, declared and never used; the `if` tests `pAnimBlendUpdateData->includePartial` directly
(`FrameUpdateCallBackWith3dVelocityExtractionSkinned` and the other velocity functions in `AnimBlendUpdate.cpp`). A
local with no location at all (`syncBlendSum` in `RpAnimBlendClumpUpdateAnimations`) is declared without an
initialiser and unused; the accumulator was `blendSum`, whose location list only shows its initial 0.
