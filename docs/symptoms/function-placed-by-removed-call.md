**Symptom:** the build differs only in function order: a function of the unit sits earlier in the original than its
definition (and than where clang's first-reference rule puts it), right after a function whose code doesn't call it,
often an empty one (`bx lr`).

**Try:** the earlier function referenced it in code the optimiser removed: a loop around a call to a side-effect-free
function whose result only fed a debug print, or an inline accessor whose use compiles to the same code. Clang creates
the `llvm::Function` at that reference, so it still sets the order. `CTheZones::CheckZonesForOverlap` (empty) calling
`ZoneIsEntirelyContainedWithinOtherZone` in a dead double loop; `CTheZones::GetNavigationZone` used in one of
`DoesPointLieWithinZoneWithGivenName`'s loops (using it in both changes that function's code). Compare
`llvm-nm -n` of the piece and ours.
