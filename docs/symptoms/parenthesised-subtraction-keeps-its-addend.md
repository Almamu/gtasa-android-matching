# Parenthesised subtraction keeps its addend

Family: 4.7

**Symptom:** an index such as `V - n - 3` comes out as `V + (0xfffd - n)` in ours (`movw rX, #0xfffd; subs; add`,
the constant folded into a hoisted `-3 - n`), while the original hoists `n + 3` (`adds rX, rY, #3`) and subtracts it
(`subs rZ, rV, rX`). The line table puts the subtraction at the column of the first `-`, right after `V`.

**Try:** parenthesise the subtrahend: `V - (n + 3)` (`TempBufferVerticesStored - (SizeInPolys - YLoop + 3)` in
`CWaterLevel::RenderHighDetailWaterTriangle_OneLayer`, while the `- 2` term of the same block stays
`- (SizeInPolys - YLoop) - 2`). It also made the function the original's size.
