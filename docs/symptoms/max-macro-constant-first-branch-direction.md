# A MAX macro around a repeated call branches the other way

Family: 4.2

**Symptom:** `MAX(f(x) / -50.0f + 1.0f, 0.0f)` (evaluated twice) matches except that the original branches with `bge`
to the second evaluation and falls through into the `0.0` block, where ours branches `ble` to a `0.0` block placed
elsewhere.

**Try:** the constant first, `MAX(0.0f, ...)`: the compare becomes `0 > a`, the branch direction follows and the zero
block falls through. The ceiling's wing force in `CVehicle::FlyingControl`.
