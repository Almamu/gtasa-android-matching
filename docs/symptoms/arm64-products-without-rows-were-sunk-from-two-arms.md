# arm64: products with no line rows were sunk from two arms

Family: 4.3

**Symptom:** arm64 differs only in where a few loads are scheduled around a chain of `fmul`s (`vecRudderForce = GetRight()`'s
three loads after the products in the original, before them in ours), and in the original's line table the products
have no rows of their own: they follow the `if (` test's row (`fcmp`/`fcsel` on 3810:7), while ours give each `fmul`
its column. Ours writes the test as `if (x == k) x = y;` before one statement that uses `x`.

**Try:** the statement in both arms, `if (x == k) v *= y * a * b; else v *= x * a * b;`. SimplifyCFG's
`SinkThenElseCodeToEnd` sinks the two arms' products into one (a `select` for the differing operand), and
`DILocation::getMergedLocation` in this LLVM returns no location when the two lines differ, so the sunk instructions
have none (inlined operator copies keep theirs: same line and column, other `inlinedAt`). The line table also leaves
the arms' lines without rows: the next statement is several lines after the test. `CVehicle::FlyingControl`'s roll
force (Vehicle.cpp line 3810); armv7 matches either way. Compare §4.6's `x *= (flags & 2) ? a : b` row.
