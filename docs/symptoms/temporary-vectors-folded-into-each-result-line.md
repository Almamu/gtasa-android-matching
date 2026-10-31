# Vector temporaries the line table has no row for: the operators belong to the result lines

Family: 4.11

**Symptom:** a near-miss in a run of vector stores at the end of a function: a few `vadd`s have their operands the
other way round, everything else matches. The draft updates intermediate vectors in their own statements
(`HigherPoint = HigherPoint + OffsetLength * MainVec; ... MainVecPerp = OffsetWidth * MainVecPerp;`) and then writes
`corners[0] = HigherPoint - MainVecPerp;`, but the line table has no row between the last computation and the
first `corners` store.

**Try:** `tools/locals.py` lists each inlined operator with its call line: there, line 521 had `operator*`,
`operator+`, `operator*`, `operator-`, 522 two `operator-`, 523 and 524 one `operator+` each (the CSE'd ones leave no
instructions and aren't listed). Writing each result as one expression (`corners[0] = HigherPoint + OffsetLength *
MainVec - OffsetWidth * MainVecPerp;` ...) matched `CPedGeometryAnalyser::ComputeEntityBoundingBoxCornersUncached`,
together with a chained `corners[0].z = corners[1].z = corners[2].z = corners[3].z = fHeight;` (three stores at
columns 16, 31, 46 of one line) and `ABS(x) + ABS(y)` where the columns put a 3-letter callee (`dwcmp.py` listed
`CMaths::Abs` as extra calls).
