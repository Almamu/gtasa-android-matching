# Flags always set together: each guards its own term

Family: 4.8

**Symptom:** several bool locals are always set together (one `case` sets `bPickUpObjects4..7`), and the draft uses
only the first in the real test (`bPickUpObjects4 && (A || B || C || D)`) and the rest only in an outer
`(f1 || ... || f7)`; one branch in the code tests the opposite sense (`cmp #0; beq` against the original's
`cmp #1; bne`), and the line table has one model test per line with a flag test (`&&` column) only on the first.

**Try:** give each flag its own term, `(f4 && A) || (f5 && B) || (f6 && C) || (f7 && D)`: the equal phis merge, so
f5-f7's tests fold and leave no rows, but the branch sense follows the original (`CRope::Update`'s objects test,
Core/Ropes.cpp lines 917-920).
