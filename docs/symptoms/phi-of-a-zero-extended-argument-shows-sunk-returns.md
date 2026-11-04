# A 32-bit phi of a zero-extended `UInt16`: two copies of the tail, sunk

Family: 4.4

**Symptom:** arm64 only. The original zero-extends a `UInt16` parameter early (`and w9, w1, #0xffff`) and merges it with
`mov w9, wzr` before indexing, where `if (id == x) id = 0;` keeps the 16-bit value and extends it after the join. The
parameter's location is one register for the whole function, so it's never assigned, and there's no other local.

**Try:** spell the tail twice, with the constant index in one copy: `if (slot.singleSound == SoundID) { *frequency =
slot.sounds[0].frequency; return slot.sounds[0].buffer; }`, then the range test, then the same two lines with
`[SoundID]`. SimplifyCFG sinks the copies and makes the phi from `operator[]`'s `unsigned int` arguments. The DWARF's
inlined `index` parameter (`w9`) and the gap between the two tests' lines fit: `CAEMP3BankLoader::GetSoundBuffer`.
