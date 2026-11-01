# A flag set by an `||` chain term, not a separate `else if`

Family: 4.8

**Symptom:** a bool local set to `true` in several arms of an if/else-if chain: the original keeps it in one register
and sets it with one shared `mov rN, #1` block (a tail merge that the jump-table cases also branch to) and an
if-converted `moveq rN, #1` for the last test; ours materialises `movs r0, #1` before the `tbh`, builds the last test
as `orr` (a `select` folded to `or` in IR) and the flag moves between registers. The flag's location list has one
`=1` range more here.

**Try:** fold the last `else if (...) flag = true;` into the previous arm's condition as one more `||` term, so both
share one `= true` block: SimplifyCFG can't speculate a block with several predecessors into a `select`. In
`CCamera::CamControl` (#122): `else if (ReqMode == MODE_PED_DEAD_BABY || ... || ReqMode == MODE_LIGHTHOUSE ||
(Cams[ActiveCam].Mode == MODE_PED_DEAD_BABY && ReqMode != MODE_PED_DEAD_BABY)) NeedToDoAJumpCutForGameCam = true;`
(the mode test first: its compare carries the `&&`'s column): 13328 bytes to the original's 13356, idiff by
mnemonic 0.855 to 0.954.
