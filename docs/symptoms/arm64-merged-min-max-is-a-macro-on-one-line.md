# arm64: a clamp on one line at a macro's column is MIN/MAX

Family: 4.6

**Symptom:** arm64's original computes a default (`fmov s8, wzr`) before the value it clamps, then keeps the value
only on one side of the compare (`b.gt` to a `mov v8, v0`), and every instruction of the clamp has the same
line-table row, whose column is past the `=` (`1530:11` for `\t\tAngle = MAX(...)`: macro tokens share one column).
Ours, written as `Angle -= ...; if (Angle <= 0.0f) Angle = 0.0f;`, computes into the result register and resets it.
armv7 matched either way.

**Try:** `Angle = MAX(Angle - step, 0.0f);` / `MIN(Angle + step, limit)` with the value first (`MAX(0.0f, x)` gives
other code). `CObject::ProcessTrainCrossingBehaviour` (#1870).
