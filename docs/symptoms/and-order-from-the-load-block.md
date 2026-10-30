# `&&` tests reordered around a word loaded earlier

Family: 4.2

**Symptom:** ours tests a bitfield of a word the function already loaded (`lsls r0, r0, #0x18; bpl`) before a
member compare the original tests first (`ldrsh; adds r2, r0, #1; beq`), and ours narrows that compare to
`ldrh; cmp 0xffff`. Reassociate orders the `or` SimplifyCFG builds from two failed tests by the block each load sits
in, so the already-loaded word's test always goes first.

**Try:** another `&&` operand order, guided by the line-table columns (the second `&&`'s column showed which operand
followed the first): `m_nParentModelIndex != -1 && ObjectCreatedBy == TEMP_OBJECT && m_nObjectFlags.bParentIsACar`
(`CObject::Render`), so the flag test merges with the later load's block instead.
