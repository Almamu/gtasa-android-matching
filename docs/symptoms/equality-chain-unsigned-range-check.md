**Symptom:** the original tests a small enum value with an unsigned range check (`cmp r1, #3; bhs`), ours with a
signed one (`cmp r1, #2; bgt`): we wrote `x < C` on an enum, which promotes to `int` and compares signed.

**Try:** write the cases out as an equality chain, `x == A || x == B || x == C` with consecutive values from 0; clang
folds it into `x <u 3`. In `CHIDKeyboard`'s four mouse-state functions (`src/Code/FrontEnd/HIDKeyboard.cpp`),
`MouseButton == LEFT_MOUSE_BUTTON || == RIGHT_MOUSE_BUTTON || == MIDDLE_MOUSE_BUTTON` matched where
`MouseButton < MOUSE_WHEEL_FORWARD` didn't.
