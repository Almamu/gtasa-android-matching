**Symptom:** `make` reports one extra `.symtab` entry; ours has a local `r` symbol `_ZZ<function>E<name>` for a
small table the original keeps in anonymous `.rodata`.

**Try:** drop `const` from the local array: a `const` local with a constant initialiser becomes a named internal
constant, a non-const one a private (`.L`) copy the optimiser reads from directly
(`GetStatFromChangingStatIndex`, `shopping.cpp`).
