# A constant location missing on a tail-call path: the dbg.value sits after the call

Family: 4.11

**Symptom:** the original's location list has a constant range (`consts +0`) in a block that ends in a tail call
(`b func` after the epilogue), starting right after the call's argument moves; ours has none, the code is the same.

**Why:** SelectionDAG stops visiting a block's instructions after a tail call (`SDB->HasTailCall`), so a `dbg.value`
between the call and the `ret` is dropped. A constant location there comes from a `dbg.value` before the call: an
assignment of that constant in the source, before the call's statement, even when the variable already holds it.

**Try:** add the redundant assignment before the call (`OptionProcessing = 0;` before line 1067's
`StretchY(StartingYPos);` in `CMenuManager::DrawControllerBound`, whose declaration also initialises it: the
function's first constant range still starts at the declaration). `tools/dwcmp.py --loclists` shows the range
appear.
