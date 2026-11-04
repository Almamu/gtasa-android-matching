# arm64's 64-bit masks and selects show `sizeof` (or a pointer type) in the expression

Family: 4.7

**Symptom:** arm64 aligns or rounds with 64-bit operations (`and x8, x8, #0x1fffffff8`, `tst x20, #7`, a `csel x`)
or a mask of 7 where armv7 has 3; or the reverse, arm64 does in 32 bits (`csel w`, `cmp w0, w20`) what our source
does in 64.

**Try:** the original wrote the constant as a `sizeof`: the render queue's alignment is `sizeof(u_native) - 1`
(`RenderQueue.h`, `RQ_GetDataQueue`, `QueueDataAligned`, `HasFree`; but `QueueData` keeps 4), the plugin registry's
data rounding and its free list's alignment are a pointer's size (`batkreg.cpp`), the render queue's command sizes
are per-pointer sums (`RQCommands.inl`), `RwEngineInit`'s module sizes are `sizeof` the globals' structs
(`badevice.cpp`). The reverse needs a cast to 32 bits: `(RwUInt32)RwFwrite(...) != length` in `RwStreamWrite`,
`(RwUInt32)sizeof(convertBuffer)` in `RwStreamWriteReal`. A pointer stored as `0x00000000ffffffff` is
`(T *)0xFFFFFFFF`, not `(T *)-1` (`RQVertexState::Apply`).
