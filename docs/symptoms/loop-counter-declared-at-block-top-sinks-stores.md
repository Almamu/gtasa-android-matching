# A loop counter declared at the top of the block lets an else-if chain's stores sink

Family: 4.3

**Symptom:** the original merges the identical `X = NULL` stores at the end of an `if`/`else if` chain into one
store with a selected address; ours keeps each store in its branch, and the function is a few instructions longer.

**Try:** declare the loop counter where the DWARF puts it, at the top of the enclosing block (`Int16 i;` then
`for (i = 0; ...)`), not in the `for`. `CAEVehicleAudioEntity::UpdateParameters` (652 to 668 bytes, the original's
size): with `for (Int16 i = 0; ...)` the chain's stores stay separate.
