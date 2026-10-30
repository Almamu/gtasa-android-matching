# A flag set by an `if` instead of an assigned compare

Family: 4.8

**Symptom:** after `bool b = false;`, the original sets the flag with `ite ge; movge #1; movlt #0`, ours with
`movs #0; it ge; movge #1`.

**Try:** `if (a >= b) inWater = true;` instead of `inWater = a >= b;` (`CVehicle::AddExhaustParticles`).
