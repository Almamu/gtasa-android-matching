# A flag getter tested with `ands` after a float compare

Family: 4.8

**Symptom:** a float compare branches first, then an inline bool getter's bit is tested with `ldrb` + `ands r0, r0,
#4` + `bne` where ours has `ldrb` + `lsls r0, r0, #0x1d` + `bmi`; a `movs rN, #0` is also rematerialised at the
start of that `case`, so ours comes out 4 bytes short. Swapping the `&&` operands or nesting the `if`s doesn't help.

**Try:** a bitwise `&` with the getter first: `if (((CTaskSimpleGoToPoint *)m_pSubTask)->WasTaskSuccessful() &
(dz < 3.0f))` in `CTaskComplexGoToCarDoorAndStandStill::CreateNextSubTask`. The line table's columns confirmed it:
the float compare's row carries the `&`'s column and the `3.0f` load the `<`'s.
