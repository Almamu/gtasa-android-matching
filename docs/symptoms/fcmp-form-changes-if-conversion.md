**Symptom:** a compare chain of float tests matches except that one test is if-converted (`ittt eq` + predicated
`vldr`/`vcmp`) where the original branches with `bne`, or the other way round; sizes are equal.

**Try:** write the condition the other way (`x != a || y != b ...` instead of `x == a && y == b ...`, or the
reverse). LLVM's branch probabilities treat `fcmp oeq` and `fcmp une` differently, and the ARM if-converter follows
them. `RQVector::Set` had to use the `!=`/`||` form for `emu_glLightfv` (`EmuLighting.cpp`); its other users
(`emu_glMaterialfv`, `SetGlobalColor`, `emu_SetAltRTContrast`) match either way.
