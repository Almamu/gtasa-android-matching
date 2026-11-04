# arm64: a widened counter with truncates at its uses means IndVars didn't know its start

Family: 4.5

**Symptom:** arm64 only: a loop counter promoted from a global (`TempBufferVerticesStored`, set just before the loop)
lives in one 64-bit register (`add x26, x26, #2`), the exit test is on it in 32 bits (`cmp w26, #45`) and its 16-bit
uses come straight from it (`sturh w26`, `sub w25, w26, #1`, the second at the local's declaration line and column:
LSR expanded it at the header). Ours keeps a separate 32-bit counter (`add w21, w21, #2`), rebuilds each use from it
and compares another induction variable. The block before the loop schedules differently too, so the difference
looks far bigger than it is.

**Why:** IndVars leaves the narrow phi alive when the `trunc` to `i16` is itself a recurrence after widening
(`getWideRecurrence`), which it can prove only with a constant start. With an unknown start the `trunc`s move to the
wide phi, the narrow phi dies, and LSR sees `i64` uses of `{5,+,2}`. The start is unknown if InstCombine's first run
after LICM doesn't forward the promoted load from the store: it scans only 6 instructions back
(`-available-load-scan-limit`), then GVN forwards it after IndVars.

**Try:** compile with `-mllvm -available-load-scan-limit=3`: the original's bytes mean this is the cause. Then index
with the global too (`m_3d[TempBufferVerticesStored + 0]`, not `Segment * 2 + 4`), so a `sext` of it triggers the
widening, and look for what stands between the store and the loop: LICM hoists the loop's invariant instructions there.
`CCoronas::RenderSunReflection` needed 3 more than ours had. It got them through a FAKEMATCH: an inline helper on the
loop's first colour, which EarlyCSE can't merge with the earlier colours and GVN can. The original's source for them
is **unconfirmed**. A helper that simplifies alone inlines as nothing (`return (v << 24) >> 24` on a `UInt8` argument),
and moving the two stores up changes the block's order.
