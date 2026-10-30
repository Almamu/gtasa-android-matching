# Two values the original SLP-vectorises stay scalar in ours

Family: 4.11

**Symptom:** the original computes two related floats as one d-register pair (`vmov.32 d10[0], r0` /
`vmov.32 d10[1], r0` after two calls, `vcvt.f32.s32 d16, d10`, `vmul.f32 d17, d9, d8[0]`), ours does the same
arithmetic on single registers and is a few dozen bytes shorter or longer around it.

**Try:** read the locals' `DW_AT_const_value` and locations in that block (`llvm-dwarfdump --name=MANGLED
--show-children`). A local whose value is a constant (`fShakeTweak` = 250.0f) or that lives in the register of an
intermediate (`fShakeRange` = `speedFXShake / 250`) was a named step in the source, and locals whose ranges start
at their constant 0 were initialised at their declarations. Writing those steps out (`float fShakeTweak = 250.0f;
float fShakeRange = speedFXShake / fShakeTweak; float fShakeRangeU = fShakeRange * ms_imf.fFrontBufferU2;`, the
random values initialised to `0.0f` where they're declared) made the SLP vectoriser pair them
(`CPostEffects::SpeedFX`). Reordering the `if`/`else` assignments or the declarations didn't.
