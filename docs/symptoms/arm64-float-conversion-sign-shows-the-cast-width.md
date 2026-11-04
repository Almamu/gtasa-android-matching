# arm64's float conversion and armv7's together show the cast's type

Family: 4.6

**Symptom:** armv7 matches, and arm64 differs in one instruction: `fcvtzu w8, s0` in ours where the original has
`fcvtzs w8, s0`, or the other way round. armv7 has `vcvt.u32.f32` either way, so it doesn't tell the casts apart.

**Why:** a conversion to a narrow unsigned type (`(uint8)f`, `(uint16)f`: `fptoui` to i8/i16) is promoted on arm64
to a signed 32-bit conversion (`fcvtzs`, any value of the narrow type fits in an `int32`), with no mask after it
(the result is asserted zero-extended), while armv7 lowers it to `vcvt.u32`. `(uint32)f` gives `fcvtzu` and
`vcvt.u32`, `(int32)f` gives `fcvtzs` and `vcvt.s32`. So the pair (arm64, armv7) gives:

| arm64 | armv7 | cast |
|---|---|---|
| `fcvtzs` | `vcvt.s32` | `(int32)` (or another signed type) |
| `fcvtzs` | `vcvt.u32` | `(uint8)` or `(uint16)` (not told apart: no mask either way) |
| `fcvtzu` | `vcvt.u32` | `(uint32)` |

**Try:** the cast the table names. `CAutomobile::DoBurstAndSoftGroundRatios` and `CBike::DoBurstAndSoftGroundRatios`
(`98 + (uint8)(40.0f * fForwardSpeed)` for `(uint32)`, which armv7 accepted; `(int32)` fixes arm64 and breaks
armv7), `CVehicle::GetBodyDirtLevelUInt8` (Vehicle.h, inlined in `CVehicle::Render`: `return (uint32)nBodyDirtLevel;`
from a `uint8` function, for `(uint8)`). Whether `uint8` or `uint16` is **unconfirmed** (same code).
