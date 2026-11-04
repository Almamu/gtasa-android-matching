# arm64's 32-bit counter beside a pointer step shows the pointer in the `for`

Family: 4.5

**Symptom:** armv7 matches; on arm64 the original's loop counter stays 32-bit (`ldr w21` bound, `add w23, w23, #1`,
`cmp w23, w21`, `b.lt`) and the element pointer has its own `add x24, x24, #0x18`, where ours sign-extends the bound
(`ldrsw x21`) and widens the counter to 64 bits (`out[n]` indexes with it).

**Try:** step the pointer in the `for` itself: `for (n = 0, out = node->nodeDef->io.outputs; n < numouts; n++,
out++)` and `out->name` in the body. The counter is then only compared (and used once after the loop), so IndVars
doesn't widen it. The line table shows it: the pointer's initial load on the `for` line, two increments (`n++`,
`out++`) on the increment clause's columns. `RxPipelineNodeFindOutputByName` (#1750).
