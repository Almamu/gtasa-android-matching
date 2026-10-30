# A bool test compiles to cmp #1 or cbz depending on the branch polarity

Family: 4.2

**Symptom:** a test of a call's `bool` result, or a bool local, differs only between `cmp r0, #1; bne` and
`cbz r0` (or `cmp #0` folded into an IT block or an `orrsne`), with the rest of the function the same.

**Try:** turn the test around. `CPedGroupPlacer::PlaceFormationGroup`'s line-of-sight test needed
`else if (!CWorld::GetIsLineOfSightClear(...)) { RemovePed } else { ... }` (its `RemovePed` calls, merged with line
0, showed an `if`/`else if` chain whose failing branches come first). `CPedGroup::PlayerGaveCommand_Attack` needed
`if (b) { if (pAttackedPed) { ... } }` instead of `if (pAttackedPed && b)`: with the pointer test first, InstCombine
turns it into `icmp eq` and SimplifyCFG merges the two into `or (p == 0), (xor b)`, tested with `cmp #0`; the bool
first keeps an `and`, tested with `cmp #1`. The merged branch keeps the first `if`'s line and column (3548:5 there).
