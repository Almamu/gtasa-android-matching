# arm64: branch arithmetic without line rows is written out in each branch

Family: 4.4

**Symptom:** a small `if (c) return f(A); return f(B);` (A, B two globals' members) loads B's address before A's on arm64
(`csel` operands and GOT loads in the other order), and the original's DWARF records no inlined `f` while the arithmetic
after the `csel` has no line rows of its own. Calling `f` in each branch lets SimplifyCFG sink the two calls before they
are inlined (a `select` of addresses, split by InstCombine in A, B order); with the expression written out in each
branch, SimplifyCFG speculates both branches whole, the loads keep the source's order and the merged arithmetic loses its
lines, as in the original.

**Try:** write the helper's expression out in each branch. `CFont::GetHeight` (font.cpp) matched on arm64 that way
(`ComputeHeight`'s expression in both branches); armv7 matches either way.
