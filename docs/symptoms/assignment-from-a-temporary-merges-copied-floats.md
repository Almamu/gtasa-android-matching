# Assigning a vector from a constructed temporary or from three fields copies differently

Family: 4.3

**Symptom:** on arm64, a vector read from `ScriptParams` is copied with `ldur x9, [x8, #4]` / `str x9` where ours has
`ldp w9, w10` / `stp w9, w10`, or the other way round; or its z goes through `ldr s2` where ours has `ldr w11` and an
`fmov`. armv7 matches either way. Or stores of x and y stay apart around a call (`str s9, [sp, #0x40]` before `cosf`)
where the original pairs them after it.

**Try:** the store's column tells: on the `=` of `TempVec = ...`, one line after the `NewX`/`NewY`/`NewZ` loads, write
`NewX = ...; NewY = ...; NewZ = ...; TempVec = CVector(NewX, NewY, NewZ);` (script11.cpp). `Coors = CVector(a * sin,
b * cos, c);` with the z on the same column as the store gives the paired stores (`CPlaneTrails::Update`). Stores on
three lines with `.x`, `.y`, `.z` columns are field assignments: `TempCoors.x = ...` (`ldp`/`stp`, script8.cpp's case
1591). A helper used through a temporary can hide a compound: the DWARF's inlined `operator*=` and `operator/=` meant
`TempCoors *= CTimer::GetTimeStep(); TempCoors /= 50.0f;`, not `GetTimeStep() * CVector(...) * 0.02f`.
