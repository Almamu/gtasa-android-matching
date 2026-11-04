# arm64 zero-extends a pointer used as an id or a hash: the original truncated it to 32 bits

Family: 4.7

**Symptom:** only on arm64 (armv7's pointers are 32 bits, so both spellings give the same code): the original passes
an id made from a pointer as `and x20, x19, #0xffffffff` (or `add w9, w10, #29` then an `and x0, x9, x8` with a
32-bit mask) to a function taking a 64-bit id, or adds a pointer to the timer in 32 bits (`add w8, w8, w19; and w8,
w8, #0x1ff; ucvtf s1, w8`), where ours keeps the whole pointer (`mov x0, x19`, `and x8, x8, #0x1ff; ucvtf s1, x8`).

**Try:** cast the pointer to 32 bits before it's used, as the 32-bit source did with `(UInt32)pEntity`:
`(UInt32)(u_native)pEntity` (a direct pointer-to-`UInt32` cast doesn't compile on arm64). `CPickups::DoMineEffects`
and `DoCollectableEffects` (the shadow and corona ids, and the glow phase `(CTimer::GetTimeInMilliseconds() +
(UInt32)(u_native)pEntity) & 511`), `CPickups::DoPickUpEffects` (`(UInt32)(u_native)&pPickUp + 29`). The arm64
DWARF's types don't show it (the id parameters are 64-bit either way); the zero-extension in the code is the
evidence. See also the script ids in `docs/symptoms/arm64-script-params-shapes.md` (c).
