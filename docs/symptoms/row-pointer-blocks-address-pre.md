**Symptom:** a function that writes a 4x4 block in two places (once in one branch, then in a section both branches
reach: `pixels[pitch * 2 + 1] = ...;` then `pixels[pitch * 2 + 1] |= ...;`) is far bigger in ours: the addresses
(`pixels + pitch * k`, `dxtBlock + 4`) are computed before the merge in both branches and kept in registers or
stack slots (pre-indexed `ldrb r6, [ip, #4]!`, a bigger frame), where the original recomputes them in the shared
section. GVN's PRE found the shared section's addresses available in one branch.

**Try:** write one section's rows through a row pointer, `(pixels + pitch * k)[x] |= ...`, and the other as
`pixels[pitch * k + x]`, so their GEPs differ. `DecodeDXTColorBlock` (xboxtex.cpp) went from 1066 to 940 bytes
(the original's 874; the byte-pointer PRE is still there, so this is only part of it).
