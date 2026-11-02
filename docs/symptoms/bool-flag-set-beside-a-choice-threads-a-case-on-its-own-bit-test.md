# A switch case branches on its own `rand() & 1` instead of comparing the chosen value

Family: 4.8

**Symptom:** a value picked per `switch` case (an animation id) is tested after the switch (`if (nAnim < X)`), and
one case picks it with a coin flip. The original's case computes the value as `ands r0, r0, #1` then
`add rN, base, r0, lsl #3` and branches on the `ands` flags straight into either arm of the later test; ours computes
`and.w r0, 8, r0, lsl #3` + `add` and compares the value (`cmp rN, #0x1f; bls`). The compare order of the switch
differs too (the original's case block follows the switch block, so SelectionDAG swaps it to the end of the compare
chain). Same size. `tools/locals.py` lists a `bool` local in the block whose value is `DW_AT_const_value 1`.

**Try:** the test after the switch is on that bool, not on the value: `bool bFall = true;` before the switch, set to
`false` beside each choice that doesn't fall (`if (CGeneral::GetRandomNumber() & 1) { nAnim = A; bFall = false; }
else nAnim = B;`), then `if (bFall)`. SimplifyCFG folds the case's if/else into two selects on one condition; the
flag's select shares the `and x, 1`, so InstCombine keeps `shl (and x, 1), 3` for the value (one `and`, used twice)
and jump threading leaves the case branching on the bit. With the value tested instead, InstCombine turns the
select into `and (shl x, 3), 8` early and nothing folds the compare. The flag's other assignments die in threaded
blocks, which is why the DWARF only has its initial `true`. `CTaskSimpleBeHitWhileMoving::StartAnim`'s high-impact
switch (line 4395's `bFall`).
