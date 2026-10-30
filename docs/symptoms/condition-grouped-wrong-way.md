# A reload or re-test that the original threads away

Family: 4.2

**Symptom:** after a branch that sets a flag (`bWheelie = true`), ours reloads the flag and tests it again where the
original jumps straight past the test; or a test guards fewer paths in the original than in ours (a call made on
one path only). Same size or a few bytes off, so it reads as scheduling.

**Try:** check how the condition's `&&`/`||` operands are grouped against the original's branch targets: the draft
had `a && (b || c)` where the original is `(a && b) || c` (ProcessWheelie in `Core/Pad.cpp`: with one "not set"
predecessor, GVN's load PRE forwards the store and jump threading skips the test), and an `IsTouched(...) == true`
that the original applies to both sides of an `||` (GetCarGunFired). These are logic fixes, not shape tweaks.
