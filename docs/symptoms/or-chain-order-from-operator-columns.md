# Or-chain operand order read from the operators' columns

Family: 4.2

**Symptom:** A blend-out test `a || b || c` where ours tests the operands in another order, keeps the address of the
stored field in a register and spills a different value; the original's line table puts the condition's
instructions at odd columns of one line (the `vnmul` at one column, the compare at another, the first test's branch
at a third).

**Try:** Read the columns as operator positions: a binary operator's instructions take its operator's column (`*`,
`<`), the first operand of `||`/`&&` takes the `||`'s column. In `CAnimManager::BlendAnimation` (both overloads) the
`vnmul` at column 16, the compare at 42 and the isPartial test at 67 fit only `if (-delta * pAnim->GetBlendAmount() <
pAnim->GetBlendDelta() || !isPartial)` at four tabs; moving `!isPartial` out of the first place matched the
hierarchy overload (352 bytes). The same reading found `if (pAnim->GetAnimHierarchy() && pAnim->GetAnimHierarchy()
== pHier)` (the `cbz` at the `&&`'s column), a test the original has and the draft didn't.
