**Symptom:** a jump table on a signed byte field (`int8`) loads it with `ldrb` in the original, `ldrsb` in ours (then
`subs`, `cmp`, `tbb` in both).

**Try:** an `if`/`else if` chain on the field instead of a `switch`: SimplifyCFG turns the chain of byte compares into
a switch on the `i8` itself, which the backend zero-extends; a `switch` on the promoted `int` keeps the sign extension
(`FxEmitterBP_c::Render` and `RenderHeatHaze`, `renderInfo.currTexId`). A `(uint8)` cast also matches, but isn't
likely to be the source.
