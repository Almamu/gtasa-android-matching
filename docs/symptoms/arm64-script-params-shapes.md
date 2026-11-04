# arm64: script parameter copies the armv7 code can't tell apart

Family: 4.3

**Symptom:** only on arm64 (armv7 matches either way), in `CRunningScript::ProcessCommands*`: (a) the original loads
`ScriptParams[0..1]` with one `ldp w, w` and stores them with `stp w, w` (line table: x/y on one line, z two lines
later), ours with `ldur x`/`str x`; (b) after an `if (bSuccess)` that copies a `CVector` into `ScriptParams[0..2]`
or zeroes them, the original shares one `str w8, [x21, #8]` for the third word (`fmov w8, s2` on the call's line, the
zero coming from the `cbz w8`), ours stores `str s2` in one branch and `str wzr` in the other; (c) a unique id
`add x0, x8, w19, uxtw` in the original, `add x0, x8, x19` in ours.

**Try:** (a) three member assignments instead of a `CVector(...)` constructor (`vec.x = *(float *)&ScriptParams[0];`
..., script2/script4/script13; `TempCoors`, `vPosition`, `vec`); (b) write the success branch as integer copies,
`ScriptParams[0] = *(Int32 *)&Temp.x;`, so both branches' last stores have the same type and SimplifyCFG sinks them
into one store of a phi (script3 case 705, script7); (c) `(UInt32)(u_native)this + (u_native)PCPointer`: the id is
truncated to 32 bits before the add (all four `HighlightImportantArea` calls of `ProcessCommands100To199`, one of
`700To799`; script5's still take `(u_native)this`). All three keep armv7 identical.
