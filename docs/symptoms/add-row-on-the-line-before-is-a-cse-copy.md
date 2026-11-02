# An add's row on the line before its own statement

Family: 4.11

**Symptom:** two declarations like `a = (x + 3) % 4;` and `b = (x + 4) % 4;` on consecutive lines, and the line table
puts `b`'s `+ 4` add on `a`'s line, two columns before `a`'s `+` (`926:37` and `926:39`, `b`'s remainder at
`927:42`). Declared in the DWARF's order, ours computes the remainders in the other order and is 4 bytes longer;
declaring `b` first matched (a FAKEMATCH against the DWARF's lines).

**Try:** an expression on the first line that contains the second's: `a = (x + 4 - 1) % 4; b = (x + 4) % 4;`.
EarlyCSE keeps the first `x + 4` (with the first line's location, at the inner `+`) and removes `b`'s copy, and
InstCombine folds `(x + 4) - 1` into `x + 3` at the `-`'s column. The column arithmetic fits exactly:
`(iPlane2+4-1)%4` puts the `+` at 37, the `-` at 39 and the `%` at 42 (one tab, `const int iTargetCorner1 = (`).
`CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox`'s target and start corners (#943).
