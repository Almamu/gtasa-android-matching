# Constructor arguments loaded on lines of their own: assignments to function-scope locals

Family: 4.3

**Symptom:** `CVector v(a, b, 0.0f)` gives `stm r2!, {r0, r1, r6}` where the original has `strd r0, r1` and a later
`str r6` for the constant `z`. In the line table the arguments' loads sit on the lines before the variable's
declaration line (DWARF `decl_line`), and the DWARF has no block-scope local for them.

**Try:** assign them to the function's own locals first (`NewX = ...; NewY = ...; CVector vecDive(NewX, NewY, 0.0f);`),
the pattern other cases of the same function use; block-scope `const float` locals give the same code but add DWARF
locals the original lacks. In `ProcessCommands1600To1699` case 1651 (#106) the function-scope `NewX`/`NewY` keep the
original's location lists (no range in the case, as in the original) and the stores come out as `strd` plus `str`.
