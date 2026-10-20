**Symptom:** a skip loop whose counter runs from `4 - len` up to 0 (`adds r6, #4; bne`) behind a `len >= 5` test; ours
counts `len - 4` down with a `> 0` test.

**Try:** `if (len > 4) while (len != 4) { ...; len -= 4; }` (`CCustomBuildingDNPipeline::pluginExtraVertColourStreamReadCB`):
the equality exit is what lets the loop count to exactly 0.
