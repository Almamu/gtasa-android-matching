# A load scheduled before a libm call: the source read it into a local first

Family: 4.3

**Symptom:** two values are loaded and converted (`vldr s0, [r0, #12]`, `vldr s2, [r0, #16]`, both `vcvt`) before
the first of two `logf` calls in the original; ours loads the second value after the first call, as the source
`log((float)RwRasterGetWidth(r)) / log(2.0f)` then the same for the height reads. The calls are chained in the DAG,
so a load written after a call stays after it. Moving the second load above the first call in the IR (and compiling
with `-disable-llvm-passes`) matched. The DWARF lists two `Int32` locals with no location that the draft didn't use.

**Try:** read both values into those locals before the calls: `iScreenSizeX = RwRasterGetWidth(pRaster);
iScreenSizeY = RwRasterGetHeight(pRaster);` then `log((float)iScreenSizeX)`. The loads fold into the `vldr`s and
take the `log` lines, as in the original's line table. `CPostEffects::ImmediateModeFilterStuffInitialize`
(PostEffects.cpp) matched.
