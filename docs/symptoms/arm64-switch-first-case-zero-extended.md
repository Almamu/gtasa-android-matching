# A switch whose first case compares the zero-extended value

Family: 4.7

**Symptom:** arm64, a `switch` on an `Int16` parameter: the original tests the first case as `and w8, w1, #0xffff;
cmp w8, #6` and only then `sxth` for the other cases; ours `sxth` once and compares every case on it. armv7 matches.

**Try:** the switch's `sext i16 to i32` must be in the switch's block: then SelectionDAG narrows the first compare to
an `i16` equality (promoted with a zero extension) and sinks the `sext` to the next case block. Ours shared the `sext`
of an earlier `SoundType != 6` test in the entry block (EarlyCSE), so the switch read it as a live-in. Making that
earlier test unsigned, `(UInt16)SoundType != AE_SOUND_PLAYER_REVERSE`, keeps the two apart.
`CAEVehicleAudioEntity::UpdateBoatSound` (the original's spelling is unconfirmed: its `&&` column leaves room for a
longer first operand). Moving the `sext` in the IR (`tools/irfunc.py`) confirmed it before looking for the source.
