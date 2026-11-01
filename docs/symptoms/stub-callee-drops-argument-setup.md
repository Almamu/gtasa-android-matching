# A stub callee drops the caller's argument setup

Family: 4.4

**Symptom:** a call to a function defined in the same unit is passed fewer registers or stack arguments than its
signature has (`r0` or `r2` never set before the `blx`), or its result isn't tested although the source assigns it.
In the original, `CWeapon::Fire` calls `TakePhotograph` and `FireSniper` without setting `this` or the target
arguments, and never tests `FireInstantHit`'s or `FireAreaEffect`'s result.

**Try:** this is interprocedural: dead argument elimination replaces arguments the callee never reads with `undef` at
the call sites (the callee is defined in the unit, with an exact definition), and IPSCCP replaces the result of a
callee that always returns the same constant. Write the call and the assignment normally (`bWeaponFired =
FireInstantHit(...)`). When you stand in a stub for a callee that isn't drafted yet, make the stub read every
parameter, `this` included (pass them all to an external function), and return what the real one returns, or the
caller's code changes under you.
