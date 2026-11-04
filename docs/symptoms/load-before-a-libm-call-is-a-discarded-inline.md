# A load before a libm call, with a header's line, is a discarded inline call

Family: 4.4

**Symptom:** the original loads a member (`ldr s10, [sp, #0x50]`) before a `cosf`/`sinf` call whose result it is
added to, and the load's line-table row is an inline function's line in a header (`Vector2D.h:32`, here
`CVector2D::ConvertTo2D`), not the statement's; ours loads it after the call, at the statement's line. The arm64
DWARF lists that inline at a line where the draft has no such call.

**Try:** a discarded call to that inline on the line the DWARF names (`CVector2D::ConvertTo2D(WorldPosition);`).
Its load of `x` is dead, but EarlyCSE replaces the later `WorldPosition.x += ...` load with it first (the libm
call is `readnone` with `-fno-math-errno`, so it doesn't clobber), which keeps the early load and its location; `y`
is loaded again because the store to `x` ends EarlyCSE's generation. `CRadar::DrawEntityBlip` (arm64, line 1163).
