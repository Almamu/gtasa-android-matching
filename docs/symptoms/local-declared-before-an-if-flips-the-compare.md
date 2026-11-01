# `cmp #1; bge` where the original has `cmp #0; bgt`: a local the DWARF declares before the `if`

Family: 4.11

**Symptom:** `if (nNoOfCollisions > 0)` right after a call compiles to `cmp rN, #1; bge` in ours and to `cmp rN, #0;
bgt` in the original, same targets: one of the two inverted the branch during instruction selection (the inverted
`<= 0` is canonicalised to `< 1`), so the blocks' order differed there.

**Try:** check the DWARF's lexical blocks for a local that has no code: in
`CPhysical::ProcessCollisionSectorList_SimpleCar` the cast `CPhysical *pPhysical = (CPhysical *)pEntity;` is declared
at 5236 in the block that holds the call (5232), before the `if` at 5240, not inside it. Moving the declaration
there matched the function (the DWARF's `bool bDone`, declared inside the `if`, made no difference).
