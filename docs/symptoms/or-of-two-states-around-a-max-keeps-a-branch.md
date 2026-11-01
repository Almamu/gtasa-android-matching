# One arm's `if (x > max) max = x;` stays a branch where ours if-converts

Family: 4.2

**Symptom:** a running maximum updated only for two states compiles in the original to a state test, then a copy of
`x > max` in each path: the first path keeps `ble; vmov` (a branch), the other tests the second state with a
predicated `vmoveq`. Ours, written `if (status == A) { if (x > max) max = x; } else if (x > max && status == B)
max = x;`, has the same code but `it gt; vmovgt` in the first path, and no branch weight stops the if-converter
there. The line table has the status test's `||` column (`if(GetStatus()==STATUS_PLAYER || ...`) and a single
inlined `GetStatus` for both state tests.

**Try:** the plain `||` with one nested test: `if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PHYSICS) {
if (fWheelRatioDiff > fBumpShakePad) fBumpShakePad = fWheelRatioDiff; }`. Jump threading duplicates the inner test
into both paths, and the copies' blocks are no longer a triangle the if-converter takes. `CBike::ProcessControl`
(the bump-shake loop, lines 3124-3144).
