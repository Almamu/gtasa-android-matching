# A helper inlined into its caller where the original calls it

Family: 4.4

**Symptom:** the original calls a global helper out of line (several `blx` to it, here six in an unrolled loop) and
ours inlines it into the caller, which comes out much bigger; the helper's own out-of-line copy doesn't match
either and is a few bytes shorter than the original's.

**Try:** fix the helper first. Its cost decides the inlining, so a draft that compiles a little smaller than the
original can fall under clang's threshold. `SetOneAdjacentNodeForThisNode` (pathfind.cpp) was 328 bytes against
332 with `MAX(1, (UInt8)MIN(dist, 255.0f))`; with `MIN(255.0f, dist)` it matched, and `CPathFind::CompleteNewInterior`
then called it six times like the original and came out the original's size.
