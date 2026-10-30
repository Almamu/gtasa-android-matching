# The original compares the same float twice where ours repeats an inlined test

Family: 4.3

**Symptom:** The original makes the same `vcmpe` twice in a row: once for a `movlt` that is stored into a
bitfield, once for a branch. Ours inlines the whole test again (reloads the camera position, a second
`vsqrt`), so it is 30 bytes longer.

**Try:** Test the bitfield that was just stored instead of calling the function again:
`p.bIsPickupNearby = p.IsPickUpCloseEnoughForObjects(); ... if (p.bIsPickupNearby)`. GVN carries the stored bit
into the test, and the backend emits the compare again for the branch. The DWARF has only one inlined copy of the
function (`CPickups::GenerateNewOne`).
