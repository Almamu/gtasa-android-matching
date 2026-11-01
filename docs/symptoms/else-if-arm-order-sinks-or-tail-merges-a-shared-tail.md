# Stores and subtractions interleaved differently in an arm that shares its tail

Family: 4.3

**Symptom:** an else-if arm that stores a vector and then computes `DotProduct(vecTemp, v)` has the same
instructions as the original but scheduled differently (the original puts each component's store between the
subtractions: `vsub z; vstr z; vsub y; vstr x; ...`); another arm's identical dot product branches into the middle
of this one in both. The original's DWARF has the other arm's `operator-` on a later line than this arm's
statements, and the arm's test bit is tested with the arm's own condition (`else if(m_nPhysicalFlags.bInfiniteMass)`
at the line's condition column).

**Try:** the arms in the original's order (`else if (bInfiniteMass) { ... } else fSideForce = DotProduct(...);`
rather than `else if (!bInfiniteMass) ... else { ... }`). In ours SimplifyCFG sank the two dot products into a
shared block, so the post-RA scheduler saw the stores at the end of their block with the subtractions live out; in
the original order the dot products stay in each arm, the post-RA scheduler schedules the stores together with the
multiplies, and branch folding merges the two tails afterwards. `CBike::ProcessControl` (lines 2892-2900).
