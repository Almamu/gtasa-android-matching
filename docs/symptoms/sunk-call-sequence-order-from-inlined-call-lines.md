# The order of calls in a sunk sequence comes from the inlined calls' lines

Family: 4.3

**Symptom:** after two `if`/`else if` arms with the same four setter calls are sunk into one block, our stores come
out in another order (the zero `SetBlendDelta` store late, the weapon-info load after the flags' read-modify-write).

**Try:** the line table can't show the order in a merged block, but the DWARF's inlined-subroutine entries still
carry each copy's call lines: `SetBlendAmount` at 3159, `SetBlendDelta` 3160, `GetMoveSpeed` 3161 and `SetFlag`
3176 (the other arm's) gave Amount, Delta, Speed, Flag; the other arm's negation was `SetBlendAmount(-fBlendX)` (its
column), not `fBlendX = -fBlendX` (`CTaskSimpleUseGun::SetMoveAnim`). The clamp there was
`1.0f - MAX(0.0f, MIN(1.0f, ...))` on one line (one column for all of it: a macro).
