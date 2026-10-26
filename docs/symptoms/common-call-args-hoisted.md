**Symptom:** the original computes a call's arguments (a global load, an inlined lookup) separately in each arm of
an `if`, ours computes them once before the branch, so ours is shorter (`ArrayState::Draw`, 120 against 152 bytes).

**Try:** look for an arm the original split further: SimplifyCFG hoists identical leading instructions of both arms,
and only a different first instruction stops it. `ArrayState::Draw` and `DrawWithIndex` (`ImplArrays.cpp`) matched
with the indexed draw written as two calls, `if (GPUresource) RQDrawIndexed(..., offset); else RQDrawIndexed(...,
NULL);`, which LLVM later merges into one call with a select, as in the original.
