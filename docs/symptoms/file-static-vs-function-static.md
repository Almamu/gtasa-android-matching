**Symptom:** every function and object section matches, but the relinked file's `.symtab` and `.strtab` differ: the
unit defines `_ZZN...E8wheelIds` (a function's static) where the original has `_ZL8wheelIds` (a file-scope static).

**Try:** move the `static const` table out of the function to file scope, just before the function
(`wheelIds` in `CVehicleModelInfo::GetWheelPosn`). Compare `llvm-nm` of `build/obj/<object>` and the piece in
`build/split/obj/` to find the name.
