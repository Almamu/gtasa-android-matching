# One model compare left after the switch, zero-extended

Family: 4.1

**Symptom:** the original turns a model test into a switch but tests one value (the last) after it with `uxth` and
an `it ne; movne r0, #1` select, while the switch's cases branch to the function's shared `movs r0, #0; bx lr`. Ours
folds that value into the switch, or presets r0 = 0 before the switch.

**Try:** an `if (m == A || m == B || ... || m == LAST) return false; return true;` chain (SimplifyCFG builds the
switch from all but the last compare, which feeds the return value): CanUseCameraHeightSetting in
`Vehicles/Vehicle.cpp`. Switch statements with `return false` cases and a separate last test, `break` cases with a
default return, or a `return a && b && ...` chain never gave the shared false block.
