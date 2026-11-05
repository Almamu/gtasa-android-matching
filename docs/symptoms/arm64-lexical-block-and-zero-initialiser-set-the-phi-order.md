# A lexical block and a `= 0` initialiser set two saved values' phi order

Family: 4.9

**Symptom:** two counters saved before a call and restored after it (`nNoOfTris = -1; nOtherNoOfTris = -1; if (...) {
save both }; call; if (nNoOfTris >= 0) restore; ...`) come out in swapped registers on arm64 only (armv7 matches);
an earlier pass reproduced the arm64 order with `tools/m2rorder.py` (`--split 17:3`: an HFA temporary's quick-path
slices) but found no source for it.

**Try:** `tools/dwcmp.py --scopes --loclists` first: both DWARFs put every local after the early returns in a lexical
block (a bare `{ ... }` from the first declaration to the `return`), and the function's result counter's location list
starts at the constant 0 (`int32 nNoOfCollisions = 0;`, assigned again later). With both, the phis come out in the
original's order on arm64 and armv7 still matches. `CTrailer::ProcessEntityCollision`.
