# Loads and stores interleaved when an inline helper fills a CVector reference

Family: 4.3

**Symptom:** the original loads all three source values (e.g. three `int16`s) before it stores `x`, `y`, `z`; ours
interleaves each load with its store (with `-fno-strict-aliasing` the stores may alias the next load), and the
function is a few bytes off or SLP vectorises differently.

**Try:** assign a temporary in the helper: `v = CVector(a, b, c);` instead of three member stores. `CPathNode::
GetCoors(CVector &)` (pathfind.h, one line, 308, in the original: the stores at column 43, the three conversions at
52, 76 and 100) made `CTaskComplexFollowNodeRoute::ComputePathNodes` match.
