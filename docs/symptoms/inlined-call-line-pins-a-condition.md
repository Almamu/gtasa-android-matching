# An inlined call's call line pins the condition it's in

Family: 4.11

**Symptom:** two inlined calls (or a reload after them) come out merged or in one block in ours, where the original
keeps them in separate tests; the line table alone doesn't say which `if` each call belongs to, because inlined code
carries the header's lines.

**Try:** read `DW_AT_call_line` of the `DW_TAG_inlined_subroutine` entries (in the unit's `llvm-dwarfdump` output):
each says which source line the call is written on. In `CAutomobile::ProcessCarWheelPair`, `IsFrontWheelDrive` at
11526 and `IsRearWheelDrive` at 11528 forced `bool b = false; if (bFront && IsFrontWheelDrive(..)) b = true; else if
(!bFront && IsRearWheelDrive(..)) b = true;`, and the function matched (from an idiff ratio of 0.82). In `PreRender`
the `GetPosition` call line (the local's declaration line) against the `operator+` call line (the call's line) showed
that `Temp` held only the position, which fixed a `vadd` operand order.
