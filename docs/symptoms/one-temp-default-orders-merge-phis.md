# A default stored through one temporary orders the merge's phis

Family: 4.3

**Symptom:** both arms of an `if` store three values to the same three places (the stores sunk into one block with
no line row), and the original's merge keeps them in registers in the order z, x, y (`ldrd r1, r2` / `ldr r0` in one
arm, `mov r1, r0; mov r2, r0` in the other); ours has x, y, z (`ldm`/`stm r3!, {r0, r1, r2}`) when the default arm
fills the three fields of the same `CVector` the other arm uses.

**Try:** let the default go through a single float: `tempfloat = -4000.0f; ScriptParams[0] = *(Int32 *)&tempfloat;`
(and the same for [1], [2]) in the `else`, the `CVector`'s fields in the `if` (`CRunningScript::ProcessCommands1900To1999`
case 1958, #970). One promoted scalar instead of three slices of one alloca changes the order mem2reg and the sinking
make the phis in. Check that the temporary's location list matches the original's: `NewX`/`NewY`/`NewZ` as the
temporaries also matched the bytes, but gave `NewZ` a location the original doesn't have; the function's `tempfloat`
has none in either.
