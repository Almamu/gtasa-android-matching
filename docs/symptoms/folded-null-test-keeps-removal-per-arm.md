# A null test that folds away keeps code out of a hoist

Family: 4.2

**Symptom:** In a loop that inserts a dummy link, calls a callback and removes the link on both paths, ours hoists
the removal (or its first loads) above the callback's result test and is a few bytes shorter; the original keeps a
removal in each arm, and its two loops' failure removals are tail-merged into one block with no line row (plain
`ldr`s, not `ldrd`).

**Try:** A test before the call that gives the success block a second predecessor: SimplifyCFG only hoists common
leading code when both arms have a single predecessor. `RpWorldSectorForAllLights` (baworobj.cpp) matched with the
directional-light loop written like the sector loop, `if (light) { if (!callback(light, data)) { remove; return
sector; } }`: `light` is the link minus an offset, so the test itself folds away and leaves no code.
