# A local whose DWARF says `const 0` can still be assigned other values

Family: 4.11

**Symptom:** the DWARF gives a local `DW_AT_const_value 0` (`tools/locals.py` prints `= const 0`), which reads as
"only ever 0", but the code needs a saved copy of another variable that no DWARF local describes (here the count
of used triangles, restored before each attempt of a retry loop).

**Try:** assign it anyway (`trisUsedTemp = trisUsed;` before the loop, `trisUsed = trisUsedTemp;` at its top):
when the assigned value is merged or rewritten by later passes, its `dbg.value` loses its operand and is dropped,
and the only one left is the constant initialisation, which LLVM 5 emits as `DW_AT_const_value`. Compile with `-g`
and check our DIE (`llvm-dwarfdump --name=FUNC --show-children our.o`): `TriStripStripTris`' `trisUsedTemp` in
bameshop.cpp comes out `const 0` like the original's.
