# `cmp C+1; blo` where the original has `cmp C; bls`

Family: 4.2

**Symptom:** a function of the right size where one unsigned compare differs: ours `cmp #1501; blo`, the original
`cmp #1500; bls` (or `bhs`/`bhi`), everything around it equal.

**Try:** it comes from which block follows the compare at instruction selection: when the success block comes next,
LLVM inverts `ugt C` and rewrites it to `ult C+1`; when the fail block comes next it emits `bhi`, which block
placement turns into `bls C`. An early-return of the failure (`if (!a || b != c || d <= C) { ...; return NULL; }`)
gave the original in `CVehicle::GetPlaneWeaponFiringStatus`, but the columns show the positive `if(a && b == c &&
d > C)`, so it's a FAKEMATCH (#735): look for the shape that places the fail block first without contradicting them.
