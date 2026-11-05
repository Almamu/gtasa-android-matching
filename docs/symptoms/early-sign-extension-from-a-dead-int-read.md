# An early sign extension from a dead int read

Family: 4.7

**Symptom:** a narrow local (`Int16`) assigned from a wider call result and used later as an `int` (a divisor turned
into a float): the original sign-extends right after the assignment, before a later call, with the truncation's
row (the column of the cast's operand), while ours sign-extends next to its use and keeps the call result live in a
callee-saved register across that call (arm64 shows it; armv7 can match either way). `(int)(Int16)x` gives the
original's code, but its row is the inner operand's column, not the original's.

**Try:** a dead read of the local as an `int` right after the assignment, such as `(void)(SoundLengthMs > 0);` (it
stands for an assertion whose release form still evaluates its condition; the line table leaves its lines empty). The
pre-inline EarlyCSE meets the read's `sext i16 to i32` while the dead compare still uses it, makes the later use's
`sext` reuse it, then deletes the compare; the sign extension stays at the assignment. Seen in
`CAEAudioHardware::RescaleChannelVolumes` (#1962: `SoundLengthMs = (Int16)(m_p...->GetLength());` fits the columns,
both builds identical; `if (SoundLengthMs > 0) { }`, an `if` whose body compiled to nothing, gives the same code, and
may be likelier: see #731's row in §4.4). The same mechanism as `dead-read-before-a-call-orders-its-argument-loads.md` (§4.4), where it
orders two loads.
