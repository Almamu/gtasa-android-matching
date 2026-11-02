# An inlined call's constant parameter shows a literal's exact bits

Family: 4.6

**Symptom:** a float addition the original drops is kept in ours: `CVector Coors(100.0f, 0.0f, 10.0f); Coors +=
TheCamera.GetPosition();` keeps `0.0f + y` (it isn't `y` when `y` is `-0.0f`, and the game has no `-fno-signed-zeros`),
while the original uses the camera's `y` as it is.

**Try:** read the inlined constructor's parameters in the DWARF (`llvm-dwarfdump --name=MANGLED --show-children`):
each constant argument has a location list `DW_OP_constu <bits>, DW_OP_stack_value` with the float's bit pattern, so
`0x80000000` is `-0.0f` and `0x0` is `0.0f`. `CClouds::Render`'s extra star (#454) passes `0x80000000` for `y`
(its loop's star `0x0`), so `-0.0f` was the original's argument, not a workaround. How it was spelled (`-0.0f`, or an
expression that folds to it) can't be told.
