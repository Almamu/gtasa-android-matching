**Symptom:** a switch that returns values from a lookup table reads the table with `adr` (the table sits in the
function's constant island) in ours, and through a pc-relative literal pointing into `.rodata` in the original.

**Try:** decompile the function the switch's owner is inlined into as well: LLVM moves a small constant table into
the constant island only when a single function uses it, and the original also inlines it elsewhere
(`CHeli::FindSwatPositionRelativeToHeli`, inlined into `SendDownSwat`).
