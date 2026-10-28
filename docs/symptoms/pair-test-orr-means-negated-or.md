# A two-value test with `orr` instead of `bic`

Family: 4.2

**Symptom:** a test that a value isn't one of two neighbouring constants comes out as `bic r0, r0, #1; cmp r0, #0x36`
where the original has `orr r0, r0, #1; cmp r0, #0x37` (the same test, folded the other way).

**Try:** write it as a negated `||`, `!(x == A || x == B)`, not as `x != A && x != B` (in either order) or as a
range test. `FireOneInstantHitRound` (`Weapon.cpp`) matched with `!(nPedState == PED_DIE || nPedState == PED_DEAD)`.
