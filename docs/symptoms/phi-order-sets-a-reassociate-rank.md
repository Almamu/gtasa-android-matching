# A local merged from an if/else commutes one product: its phis' order sets the rank

Family: 4.6

**Symptom:** after an `if`/`else if`/`else` whose arms each assign the same locals, one `vmul` that uses a sum of
those locals has its operands commuted (`OffsetLength * MainVec.x` where the original has `MainVec.x *
OffsetLength`), while the neighbouring components match. Statement order, operand swaps and compound assignments
change nothing.

**Try:** the declaration order of the merged locals within their line. mem2reg inserts the join block's phis in an
order that follows the allocas, phis rank by their position at the top of the block (they are "unmovable" for
Reassociate), and a sum of `ABS(phi)`s ranks one above its later phi; a load of the vector component that falls
between the two ranks is put first or second. `CEntity::CalculateBBProjection` matched with
`float OffsetLength1, OffsetLength2, OffsetLength;` and `float OffsetWidth1, OffsetWidth2, OffsetWidth;` (the DWARF
gives only the line, 2259 and 2260, for each group). `-mllvm -debug-only=reassociate` with `tools/cc-debug.sh`
prints the `Calculated Rank[...]` of each value; try every permutation of the line's declarators (a script over
`tools/cc.sh` takes seconds).
