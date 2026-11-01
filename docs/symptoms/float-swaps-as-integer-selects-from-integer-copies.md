# Float min/max swaps done with integer conditional moves: the floats were filled by integer copies

Family: 4.6

**Symptom:** a box test swaps each pair of coordinates so the first is the smaller (`if (fX1 > fX2) {...}`) and the
original does it on integer registers: the parameters are loaded with `ldm`/`ldrd`, moved to VFP registers only for the
compare (`vmov s10, r1; vmov s8, r2; vcmpe.f32 s10, s8`), and swapped with `movgt r9, r2; movgt r2, r1` before
`vmov s26, r9`. Ours loads them with `vldr` and the swap becomes `vmin.f32`/`vmax.f32` (finite-math select folding),
25 instructions shorter.

**Try:** copy the parameters into the floats as integers, `*(Int32 *)&fX1 = ScriptParams[0];`. The integer store makes
SROA type the variable's slice `i32`, InstCombine turns the parameter load into an `i32` load (its only user is the
bitcast), and the selects stay integer selects (this compiler predates InstCombine's bitcast-of-select fold). A
float-punned swap alone (`*(Int32 *)&fX1 = *(Int32 *)&fX2`) isn't enough: EarlyCSE folds the bitcast pair and the
float load keeps its float users. This contradicts the line table there (`float fX1 = *(float *)&ScriptParams[0];`,
the same columns as a case that loads floats), so it's a FAKEMATCH until the real shape is found (#1014).
`CRunningScript::ProcessCommands2400To2499` case 2499 (#98).
