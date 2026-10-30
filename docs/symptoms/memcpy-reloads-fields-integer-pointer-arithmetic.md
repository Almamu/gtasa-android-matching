# Fields re-read after each memcpy into a malloc'd buffer

Family: 4.9

**Symptom:** after a `memcpy` into a buffer from `malloc`, the original reloads `this`'s fields (a copy loop
re-reads its bounds and source on every iteration, and its first iteration is peeled), as if the destination could
alias `this`; ours keeps them in registers, and the function comes out a different size.

**Try:** write the destination (and source) offsets as integer arithmetic,
`memcpy((void *)((UInt32)buf + offset), ...)` instead of `(UInt8 *)buf + offset`: the `inttoptr` hides the
`malloc` result from alias analysis, which then can't tell the copy from a store to `this`
(`CAEStaticChannel::SetAudioData`; `AEStreamingChannel.cpp` writes `(unsigned long)pBuf + dwBytes` the same way).
