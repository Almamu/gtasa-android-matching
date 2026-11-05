# A store in an else block makes the next if/else sink its arms

Family: 4.2

**Symptom:** an `if (p) x = f(clump, A); else x = f(clump, B);` whose two calls load the same value first: arm64's
original selects the argument (`csel`) and only then reloads the shared value (`ldr x0, [x19, #0x20]` after the
`csel`, with no line of its own), while ours loads it before the compare and keeps it in another register (the first
SimplifyCFG hoisted the arms' identical loads, then sank the calls). armv7 matches either way.

**Try:** look for something that starts a basic block right before the `if`: when the `if` is the first statement of
a block of its own, the first SimplifyCFG merges that block into its predecessor and moves on, so it reaches the arms
(and sinks everything from them, the select made while the test is still `ne`) before it comes back to hoist.
`CTaskSimpleGetUp::StartAnim` (TaskJumpFall.cpp) matched with the store before it (`pPed->m_pNOCollisionVehicle =
NULL;`, line 218 at column 31: two tabs, one level deeper than the function body) put in an `else { }` of the
preceding `if (bStuckUnderCar) { ...; return false; }`. Spelling one arm differently (`GetRwObject()`, a dead store)
also sinks, but gives the select the other sense (`csel ..., eq`): InstCombine flips the branch before the later
SimplifyCFG builds it.
