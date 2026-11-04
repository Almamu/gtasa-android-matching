# A struct with pointers that arm64 lays out at 4-byte alignment

Family: 4.10

**Symptom:** a function matches on armv7 but on arm64 every access into an array of a struct is a few bytes off
(the loop's stride `add x28, x28, #0x50` against ours `#0x58`, LSR's base offset `+0x54` against `+0x5c`): the
struct is larger in our arm64 build. The arm64 DWARF puts a pointer member at an offset that isn't a multiple of 8
(`CPhone::apMessages` at `0x0c`).

**Try:** check the struct's arm64 layout (`llvm-dwarfdump --name=X --show-children lib/arm64-v8a/libGTASA.so`): a
pointer at a 4-aligned offset means the class was packed (`#pragma pack(push, 4)` around it). armv7 doesn't change.
`CPhone` (`phones.h`): `CPhoneInfo::Update` and eight more functions of `phones.cpp` then match on arm64.
`CObject` (`Object.h`: 0x1f8 bytes, `m_pObjectInfo` at 0x1c4; an `operator new(0x1f8)` against ours of 0x200, then
every member after `m_fScale` off by 4 or 8) and `CPickup` (`pickups.h`: 0x24 bytes, `pObject` at 0x04) are the
other two. Find them all by streaming `llvm-dwarfdump --debug-info lib/arm64-v8a/libGTASA.so` (~15 s) for class
members of pointer type (or arrays of pointers) at an offset that is 4 modulo 8: on 2026-11-04 those three were
the only classes. Classes deriving from a packed one aren't packed themselves (`CHandObject::m_pTexture` at 0x208).
