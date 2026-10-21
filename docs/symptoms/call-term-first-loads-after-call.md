**Symptom:** an operand of an expression that also calls a function (`rand()`) is loaded after the call in the
original and before it in ours, which shifts the registers of the rest of the function.

**Try:** write the call's term first: `life.x + ((rand() % 10000) * 0.0002f - 1.0f) * life.y`, not
`life.x + life.y * (...)`; clang evaluates left to right and a load can't move across the call
(`FxEmitter_c::CreateParticle`, where every random term had to come first).
