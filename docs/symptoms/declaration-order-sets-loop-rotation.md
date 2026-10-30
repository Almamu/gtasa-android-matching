# Declaration order of locals sets a loop's rotation

Family: 4.5

**Symptom:** a search loop (`while (a < b && n < N)`) tests its bound at the top in ours and at the latch in the
original (or the reverse), although a second loop of the same shape in the same function matches.

**Try:** the order the loop's locals are declared in: mem2reg creates the header's phis in declaration order, and
that decides how the loop is rotated. `CAutomobile::SetRandomDamage` matched with `nonDamaged` declared before
`door` on its one-line declaration (the DWARF lists `door` first, which fits: two locals first set at the same
address come out in reverse source order).
