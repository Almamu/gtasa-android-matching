# A loop counter's type shows in an inlined copy's location list

Family: 4.11

**Symptom:** a static getter with a two-pass loop (`for (pass = 0; pass < 2; pass++) if (...) return ...;`) is
inlined everywhere, fully unrolled. `tools/dwcmp.py --inlined` flags its counter in every copy: the original's is
`=0 =1` (a constant location per unrolled iteration), ours is `const=0`. One caller differs by two instructions in a
block of its own (a `movs r5, #0` after an `add.w` instead of before it); every other caller matches.

**Try:** the counter's type from the DWARF (`llvm-dwarfdump --name=Getter --show-children`, or every local of that
name in the unit). `MatFXGetData`'s and `MatFXGetConstData`'s `pass` are `RwUInt8` in the original, like the five
other `pass` counters in `rpmatfx.cpp`, and the draft had `RwUInt32`. With `RwUInt8` every copy's location list
matched and `MatFXMaterialStreamRead` (its dual-pass case) matched too.
