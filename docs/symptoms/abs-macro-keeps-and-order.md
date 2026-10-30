# fabsf reorders an `&&` chain where an ABS macro doesn't

Family: 4.6

**Symptom:** `if (Mag > 0.3f && Abs(x) > 0.7f)` comes out with the two tests merged and the absolute-value test
first; the original tests in source order. The line table puts the original's `vabs` on the `.cpp` line at the
macro's column, and the DWARF has no inlined `CMaths::Abs`.

**Try:** the `ABS()` macro instead of `CMaths::Abs` (`CCarCtrl::SteerAICarWithPhysicsHeadingForTarget`; carctrl.cpp
uses `ABS`/`MIN`/`MAX` macros throughout). `DealWithBend_Racing` also needed `ABS()` at both uses of one value so the
shared `vneg` gave the original's select.
