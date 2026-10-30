# Two-test guard not if-converted

Family: 4.2

**Symptom:** an early `return false` guard on two parameters is one `itt ne` / `cmpne` sequence in the original,
with the false result preloaded in a callee-saved register before the branch; ours branches twice to a separate
`movs rN, #0` block.

**Try:** write the tests with `!`: `if (!numBytes || !SampleRate) return false;` rather than `== 0`
(`CAEStaticChannel::SetAudioData`, `UInt32` and `UInt16` parameters).
