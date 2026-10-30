# A store of an unchanged value that the original keeps

Family: 4.6

**Symptom:** the original stores a float back unchanged under a condition (`vcmpe; it gt; vstrgt s29` of the value it
just loaded), so its test (and its constant) are kept; ours has neither: `x -= 0.0f` folds to `x` in EarlyCSE and
the store of the value just loaded goes with it.

**Try:** `x += -0.0f` (or a negative constant added): it folds only after the two arms' stores have been merged into
one store of a phi, so the store and the test stay. `CTouchInterface::LoadFromFile` (the `> 480` edge offset).
The original's spelling is unconfirmed.
