**Symptom:** a signed index test is `cmp r, #-1; ble` in ours and `cmp r, #0; blt` in the original, and the function
comes out a few bytes longer.

**Try:** test the failing case and return early: `if (ClosestIndex < 0) return;` before the code that uses the index,
instead of wrapping that code in `if (ClosestIndex >= 0)` (`CRestart::FindClosestHospitalRestartPoint`).
