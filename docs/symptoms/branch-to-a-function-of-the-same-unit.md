# Branch to a function of the same unit

Family: 4.10

**Symptom:** a tail call (`b.w`, or a conditional `ble.w`) to another function of the same unit differs only in its
offset. The function matched while the callee wasn't in the draft, and stops matching once the callee is drafted.

**Try:** nothing in the function itself. A branch to a function in the same section, like the conditional tail
calls, is resolved when the unit is assembled, so its offset depends on the size and order of every function in
between. It matches once those match. Check a function with this difference with `tools/idiff.py`, then leave it
(`CPlayerPed::SetPlayerMoveBlendRatio` against `SetRealMoveAnim`, `MakeChangesForNewWeapon(int)`).
