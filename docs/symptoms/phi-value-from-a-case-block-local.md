# A value carried across an if, with no local in the function's list

Family: 4.11

**Symptom:** one store after an `if` takes a value from each path (a phi: the old value from the then-arm, a
constant from the other), so the source needs a variable, but the function-scope locals the DWARF lists don't fit:
reusing one (`ModelIndex`) matches the code but gives that local location-list ranges the original's doesn't have.

**Try:** the lexical blocks: `llvm-dwarfdump --name=MANGLED --show-children` lists the `DW_TAG_lexical_block`s with
their address ranges and locals, so look for one covering the case's addresses. `ProcessCommands2600To2699`'s case
2648 had a block-local `int nSelectedEntry` (initialised to -1, set in the then-arm, stored after the `if`); its
location list (a `-1` constant, then a register) is what our compile gives for it.
