**Symptom:** the original tests a value against two constants that differ in one bit with two compares
(`movw r1, #0x38f; cmp r0, r1; itt ne; movwne r1, #0x38d; cmpne r0, r1`); ours ORs the bit in and compares once
(`orr r0, r0, #2; movw r1, #0x38f; cmp r0, r1`) and is four bytes shorter. A `switch`, an `||`, an `else if` chain or
two `if`s all fold the same way.

**Try:** give each case its own body, even an identical one (here each case does its own entity check): the
switch is lowered with two destinations, so the one-bit fold doesn't apply, and the tails merge later.
`CTaskCategories::IsFleePedTask` matched with the `TASK_COMPLEX_FLEE_ENTITY` case before
`TASK_COMPLEX_SMART_FLEE_ENTITY`, each case finishing its own `if`.

The case order then decides which constant is compared first. `_rwD3D8FindCorrectRasterFormat`
(`driver/mbr/d3d8tex.cpp`) compares `0x400` then `0x600` in the original; it matched with the `rwRASTERFORMAT888`
case written before the `rwRASTERFORMATLUM8` one (the other order compares `0x600` first), and with the LUM8 case's
body differing (`format &= ~rwRASTERFORMATLUM8;` before the shared `format |= rwRASTERFORMAT888;`).
