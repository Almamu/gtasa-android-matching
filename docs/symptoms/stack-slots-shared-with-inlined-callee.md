# Stack slots shared with an inlined callee in another order

Family: 4.9

**Symptom:** Same code, but address-taken locals (here 16-byte `CQuaternion`s passed to `CQuaternion::Get` and
`UpdateCompressed`, and a `CVector`) sit at other `sp` offsets, in both the function and a static helper inlined into
one of its branches. The two share their slots (stack colouring), and the original pairs them the same way as ours.

**Try:** The layout follows clang 5's rules: the inlined callee's allocas are spliced in before the caller's;
stack colouring sorts slots by size (stable) and a merged pair keeps the earlier slot; the frame is laid out in slot
index order from the top (index 0 at the highest address). Work out which alloca order gives the original's
offsets, then reorder the declarations (callee's first: they decide the offsets; the caller's only decide which
slots pair up). In `AnimBlendUpdate.cpp`'s non-skinned frame callbacks the original needs orders the DWARF's
declaration lines contradict (FAKEMATCH); a script over every order (5040 for seven locals, four minutes at -j8)
finds them, and the one closest to the DWARF's is the one to keep.
