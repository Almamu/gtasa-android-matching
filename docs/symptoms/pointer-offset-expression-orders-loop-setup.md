# Equivalent pointer offsets change the loop's pointer setup order

Family: 4.5

**Symptom:** the loop body matches, but the preheader increments its three
pointers in another order. In CHoldEffect::SetVertices, array indexing gives
132 bytes with the pVert, pTc and vertex setup reordered; changing the index's
multiply to a shift or commuting its operands does not fix it.

**Try:** spell the input addresses as `*(pVert + i * 2)`,
`*(pVert + i * 2 + 1)` and the corresponding pTc expressions. This preserves
the reads, stores and loop, and matches all 132 bytes with Linux and Windows
NDK r15c. Advancing the parameter pointers directly instead gives 124/128 bytes.
The loop counter is the DWARF's int32; types, scopes, frame and location lists
agree. The exact compiler pass responsible for the setup-order change is
unconfirmed; an IR/pass comparison would establish it.
