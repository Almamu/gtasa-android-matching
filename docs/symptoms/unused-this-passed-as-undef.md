**Symptom:** the original calls a member function without setting `r0` (whatever the previous call returned is left
there) and saves fewer registers; ours keeps `this` alive across the function to pass it.

**Try:** define the callee in the same unit. When a member function doesn't use `this`, dead argument elimination
passes `undef` for it at the unit's call sites, so the caller no longer needs `this` (`Fx_c::TriggerGunshot` matched
once `Fx_c::CreateMatFromVec` was written).
