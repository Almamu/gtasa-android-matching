**Symptom:** a null test whose early `return 0` is folded into a register preset before the compare (`mov r1, r0;
movs r0, #0; cmp r1, #0; bxeq lr`); ours branches to a separate `return 0` block.

**Try:** the dependent load written before the test, both tests in one condition: `uint8 *pInfo = PLUGIN(pGeom); if
(pGeom == NULL || pInfo == NULL) return 0;` (`CCustomBuildingDNPipeline::pluginExtraVertColourStreamGetSizeCB`).
The compiler still sinks the load past the test, but the blocks come out as the original's.
