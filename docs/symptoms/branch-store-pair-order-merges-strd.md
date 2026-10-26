**Symptom:** both arms of an `if`/`else` set the same two members (a pointer and NULL), and the original stores them
once after the arms with one `strd` of two `phi` registers, where ours stores one member in each arm (or only one of
the pair after the `if`).

**Try:** write the two assignments in the same order in both arms; LLVM only sinks the pair when the arms match
statement for statement. `RpHAnimHierarchyCreate`: `pMatrixArray` then `pMatrixArrayUnaligned` in both arms (the
order of the `strd`'s registers); unaligned first in one arm and last in the other kept separate stores.
