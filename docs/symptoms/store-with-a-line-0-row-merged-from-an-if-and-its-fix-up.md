# A store with a line-0 row is a speculated fix-up store

Family: 4.3

**Symptom:** the original stores a loop-invariant `select` (`tst.w r4, #0xff; it eq; mvneq r11, #0x7f`, hoisted out of
the loop) where ours stores the plain value, and the store's line-table row is line 0 (with the right column), between
an `if` and an inlined call whose call lines leave two or three source lines unaccounted for.

**Try:** a second store guarded by a test of the first: `p->Group = Colour; if (p->Group == 0) p->Group = 128;`
(`CPathFind::CountFloodFillGroups`: a colour that wraps to 0 in the UInt8 `Group` would read as "unvisited").
SimplifyCFG's `SpeculativelyExecuteBB` turns the conditional store into a `select` on the stored value and gives the
store `DILocation::getMergedLocation` of the branch and the store: different lines, so no location (a line-0 row).
GVN forwards the first store into the test (`trunc == 0`, hence the `tst #0xff`) and DSE drops the first store.
