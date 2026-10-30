# A float call result kept in an integer register up to a script parameter store

Family: 4.6

**Symptom:** a float that two branches set (a call's result in one, `0.0f` in the other) and that's then stored
into `ScriptParams[N]` stays in an integer register in the original (`mov r5, r0` after the call, `movs r5, #0`
in the other branch, `str r5, [r0, #0xc]`); ours moves the result to `s0` (`vmov s0, r0`), loads `0.0` with
`vldr` and stores it with `vstr`.

**Try:** store the float's bits as an integer: `ScriptParams[3] = *(Int32 *)&NewHeading;` instead of
`*(float *)&ScriptParams[3] = NewHeading;`. The bitcast after the join makes the phi an `i32`. In the same case the
line table's `=` columns (`ScriptParams[0] = ` at the statement's column + 16) show the other parameters were
assigned as integers too (`script4.cpp`'s case 979, `FindNodeOrientationForCarPlacement`).
