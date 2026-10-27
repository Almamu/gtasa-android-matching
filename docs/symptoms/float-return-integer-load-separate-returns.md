# A float return value is built in integer registers in the original

**Symptom:** the original returns a float constant with `movw`/`movt` into `r0`, or loads it from a two-entry table
with `ldr r0, [...]`; ours uses `vldr s0` and `vmov r0, s0`.

**Try:** return the constants directly from separate `return` statements
(`if (a || b) return 750.0f; return 80.0f;`) instead of computing them into a float local or a `?:` that's returned
once: a float phi goes through VFP registers. `CPopulation::FindDummyDistForModel`.
