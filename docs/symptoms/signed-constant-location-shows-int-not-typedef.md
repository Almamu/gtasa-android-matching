# Signed constant location shows int, not a typedef

Family: 4.11

**Symptom:** `tools/dwcmp.py --loclists` (or `--inlined`) shows a counter's constants as `=+2 =+1` in the original
and `=2 =1` in ours: the original's location list has `DW_OP_consts`, ours `DW_OP_constu`. The code may be the same.

**Try:** declare the local with the plain basic type (`int i`, not `Int32 i`). LLVM 5 emits `DW_OP_consts` only
when the variable's type is a signed `DIBasicType` itself (`emitDebugLocValue` in `DwarfDebug.cpp`); a typedef
isn't, so it falls back to `DW_OP_constu`. The original's DIE also names the type (`DW_AT_type "int"`).
`CStats::ConstructStatLine`'s inlined radio-station loops count with `int i`.
