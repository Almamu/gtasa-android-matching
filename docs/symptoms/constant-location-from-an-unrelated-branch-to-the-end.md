# A constant location from an unrelated branch to the end of the function

Family: 4.11

**Symptom:** a local's location list in the original has an extra range holding a constant (`DW_OP_constu
0x3f800000, DW_OP_stack_value` for `1.0f`) that starts at a conditional branch the local has nothing to do with and
runs to the end of the function; ours has only the local's real ranges. `tools/dwcmp.py --loclists` shows it as
`loc! Width: original d0 =0x3f800000(1f) / ours d0`. The code is the same either way.

**Try:** a no-code assignment of that constant (`Width = 1.0f;`) in the block that ends with that branch, after its
last statement that has code. Its `dbg.value` is a constant, so `EmitSchedule` puts it just before the block's
terminator, and a constant location runs until the next `DBG_VALUE` of the local or the end of the function.
`CFont::PrintChar`: the `case 0: case 1: case 2:` block (whose `if` at line 987 is the branch) sets `Width = 1.0f;`
after `Texy = Texy / 12.8;`; the DWARF then agrees on armv7 and arm64.
