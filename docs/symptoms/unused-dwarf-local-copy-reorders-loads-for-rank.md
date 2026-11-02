# An unused DWARF local is a copy that moves loads ahead of a rank

Family: 4.6

**Symptom:** one product of a blend like `a * f + b * (1.0f - f)` has its operands commuted (`(1 - f) * b.z` where
the original has `b.z * (1 - f)`); the rest matches. Reassociate's ranks show `b.z`'s load ranked above `1 - f`,
because `f`'s chain starts from a global's load that comes before `a`'s and `b`'s loads in the block. The DWARF
lists a function-scope local of `a`'s type with no location that the draft declares but never uses.

**Try:** copy the member into that local before computing `f` (`DesiredSpeed = pBird->DesiredSpeed;` before
`SpeedChange = ...`) and use the local: its loads now come before the global's, so `1 - f` ranks higher and
the multiply keeps its order. Check the line table for a row on the copy's line (here a `DesiredSpeed.z` load on the
original's line 922). `CBirds::Update` matched this way. A function graft from `config/nonmatching.csv` also hides
other differences: once the order matched, a wrong literal (`0.003f` for the original's `0.002f`) showed up in the
literal pool, which `funcdiff` reports only as a later first difference.
