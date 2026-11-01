# An extra local symbol for a function's constant table (`_ZZ...E5infos`)

Family: 4.10

**Symptom:** `make` differs in `.symtab`/`.strtab` by one local data symbol, `_ZZN<function>E<name>`, a table of
constants inside a function, which the original lacks; the DWARF has the table as a local with no location.

**Try:** declare it as a plain local array (`RemapInfo infos[36] = {...};`), neither `static` nor `const`: with
`-fmerge-all-constants` (clang 5's default) a `const` local with a constant initialiser is emitted as an internal
global named like a static, while a non-const one is copied from a private constant that LLVM then reads in place
(the copy goes away), leaving no symbol. `CVehicleModelInfo::SetupCommonData` (#137).
