# `sxth` on an unsigned short parameter

Family: 4.7

**Symptom:** a `UInt16` parameter is sign-extended (`sxth r3, r3`) before it is masked and shifted
(`and #0xf`, `ubfx #4, #4`); ours uses the register as it is and the function is 2 bytes shorter.

**Try:** cast the parameter to `Int16` where it is used: `(((Int16)RandomSeed & 15) - 7)`. With two uses of the
`sext`, neither InstCombine nor the DAG drops it. The column of the `sxth` in the line table is the cast's `(`.
`CPathFind::TakeWidthIntoAccountForCoors` and `TakeWidthIntoAccountForWandering`.
