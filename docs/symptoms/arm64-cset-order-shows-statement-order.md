# The arm64 build shows the statement order armv7's or-trees hide

Family: 4.3

**Symptom:** several independent assignments give identical armv7 bytes in any of several orders, because Reassociate
sorts the `|`s or the stores land in the same block, but on arm64 the same function differs: the `cmp`/`cset` groups
come in another order, or `x8`/`x9`/`x10` go to other values with every instruction aligned.

**Try:** permute the statements and compile for both architectures: arm64 usually leaves one order. The line table
fits it once it's found. `SortPolygons`: `rptm` (raster, pipeline, texture, material, the order of their BIT values)
out of 24 orders of which 18 match armv7. `_rwOpenGLLightsOpen`: `openglLightsMaxLights = 8` before the black stores
(lines 196 to 199), the only one of 6 orders that matches.
`_rwOpenGLLightsGlobalLightsEnable`: `openglUseAmbientLight = FALSE`, the ambient stores, `ClearLightApplied()`
(`tools/locals.py` shows the inlined call at line 374, after the stores at 366 to 369). Locals too: declaring
`_rpTriStripTunnelFind`'s locals in the DWARF's line order (`tools/locals.py`) fixed `RpTriStripMeshTunnel`'s `x8`/`x9`
swap, which armv7 had never shown.
