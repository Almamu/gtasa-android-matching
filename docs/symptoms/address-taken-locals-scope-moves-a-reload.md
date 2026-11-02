# Address-taken locals' scope moves a reload into the join block

Family: 4.9

**Symptom:** one or two loop-invariant values (here the light pointers, r2/r3) are reloaded right after a call in
ours and in the block both of the call's outcomes reach in the original; the frame, the locals' stack slots and the
rest of the code are the same, and no form of the test after the call moves the reload.

**Try:** compare where the DWARF declares the address-taken locals passed to that call (`tools/locals.py` shows the
nesting; a local one block deeper than ours is declared in a scope we open too early). Their scope decides where
clang puts the `llvm.lifetime.start`/`end` markers, and those calls shape the blocks SimplifyCFG and the register
allocator see. `CPointLights::RenderFogEffect`: `float ScaleX, ScaleY;` moved from the `FogPos` block into the block
of the `CalcScreenCoors` call (the DWARF's scope at line 524) matched; `RecipZ` became the `const float` the DWARF
declares inside the success block (527, 593). `tools/dwcmp.py --scopes` flags all three on the draft before the
fix (`scope! ScaleX:524`: the original's block `{525 +0x3c2..+0x4ba}` at depth 6, ours the `FogPos` block
`{294 +0x2f0..+0x4c4}` at depth 4; `RecipZ` at depth 7 against the function's own scope) and none after it.
