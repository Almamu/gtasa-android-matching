# Lexical-block depth shows a misplaced scope (and a bigger frame)

Family: 4.11

**Symptom:** the frame is a few bytes bigger than the original's and some address-taken locals sit in other stack
slots (`tools/dwcmp.py --frame`): a local that shares a slot with others in the original (stack colouring) has its
own here, because its scope overlaps theirs. Nothing in the line table says where a scope ends.

**Try:** compare the DWARF nesting depth of every local, ours against the original's, in declaration order. LLVM
emits a `DW_TAG_lexical_block` only for a scope that declares variables (scopes with only child scopes are flattened,
`DwarfCompileUnit::constructScopeDIE`), so the depth of a local counts its enclosing scopes that declare something,
and a difference shows exactly which block the draft opens too early, too late or not at all. In `CCamera::CamControl`
(#122) the ped garage code's `CVector player, door1, ...` block sat inside `if (pToGarageWeAreIn ||
PretendPlayerInAGarage)` (depth one more than GroundFound's) where the original has it after that block, in the
enclosing one (one less): moving it out let GroundFound share its slot, gave the original's frame and every stack
offset, and took the function from 13412 to 13376 bytes. Three explicit `{}` blocks around `pZoneLikeAGarage`
and `iVehicleType` were wrong the same way (the original declares them directly in the `else` blocks, which then
enclose the zoom and weapon-mode locals one level deeper). `locals.py` prints the original's nesting as indentation;
`tools/dwcmp.py --scopes` compares it with an object's. On the draft before these fixes it prints four `nest!`
groups for `CamControl` and nothing after them: the original's `iVehicleType` and `pZoneLikeAGarage` blocks enclose
the zoom and weapon-mode locals and ours (the `{}` blocks) don't, and the garage code's two blocks are nested the
other way round (`original {9691 ...} (depth 4: GroundFound,HeightUp,GroundZ) doesn't` enclose `player`... where
`ours {7628 ...} (depth 3: GroundFound,GroundZ,HeightUp) encloses them`).
