# A duplicated case body that redoes block placement

Family: 4.1

**Symptom:** the same size as the original, every block in the same place, but one two-way branch has the other
polarity: ours `beq` to A and `b` to B, the original's `bne` to B and `b` to A. Its edges are a 50/50 tie (an
if-converted `&&`, say), and no spelling of the condition changes it, because every spelling gives the same IR. Branch
weights in the IR show it's a tie-break: any bias toward B, however small, gives the original.

**Try:** a case body the original may have written twice. A `switch` case with several labels can be two identical
cases (look for a gap in the line table between the cases around it: merged code has no rows of its own). The copies
are only tail-merged by the BranchFolder that block placement runs after laying out. Because that merge changes the
function, placement lays everything out again, and the second BranchFolder pass leaves the branch the other way round.
`-debug-only=block-placement,branchfolding` shows two "Selecting best successor for: BB#0" rounds instead of one.
`_rwOpenGLGetRasterFormat` (#1240): `case rwRASTERTYPECAMERATEXTURE:` and `case rwRASTERTYPENORMAL: case
rwRASTERTYPECAMERA:` with the same body, in the gap between lines 1052 and 1106. That flipped the z-buffer case's
`format == rwRASTERFORMAT16 && zdepth == 16` test.
