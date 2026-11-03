# A register difference caused by a conversion elsewhere

Family: 4.9

**Symptom:** a same-size function whose first difference is register allocation in one loop (a value spilled
across it in the original, reloaded inside it in ours, an extra spill slot or two, other registers from the
function's first loop on), with every line, column and DWARF local agreeing there. `idiff.py`'s full alignment
(not `-m`, which folds them) shows a real difference much further down: `vcvt.s32.f32` plus `uxtb`/`uxth` in the
original where ours has `vcvt.u32.f32` (a float passed to a `UInt8`/`UInt16` parameter).

**Try:** fix the conversion first (an `(int)` cast before the narrow parameter, see 4.6's `vcvt.s32` row): the
values live across the loops change, and with them the greedy allocator's split of `this`.
`CWidgetMissionTimers::Draw` matched once `DrawBarChart`'s width and height were cast to `int`, after many loop
rewrites had made no difference.
