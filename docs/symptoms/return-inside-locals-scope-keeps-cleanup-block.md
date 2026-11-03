# Returns inside an address-taken local's scope keep a cleanup block

Family: 4.9

**Symptom:** Only register allocation differs, and IR surgery says a branch weight is missing: `!prof` (or
`__builtin_expect`) on the function's first test gives the original's allocation, though nothing in the line table
wraps the condition. Here, `ApplyTurnForce`'s offset vector was copied with `ldrd`/`ldr` instead of `ldm`/`stm`.

**Try:** Compare the lexical block ranges in `tools/locals.py` (`{ +0x4c..+0x364`) with ours (`llvm-dwarfdump` on
our object). In the original, the block started at the `if` body's first statement and ran through its `return`s.
The draft had the address-taken locals (`vecWaterLoc`, `vecWaterNorm`, `WaterLevelStatus`) in a nested `{ }` that
closed before the returns. Declared straight in the `if` body, the returns leave their scope through a
`lifetime.end` cleanup. That keeps a two-level return phi (`cleanup` then `cleanup90`) instead of one three-way phi,
and that block gave the original's allocation with no weight at all. `cBuoyancy::ProcessBuoyancyBoat` (#886)
matched this way. `dwcmp --scopes` didn't flag the extra block, because its locals pair with the original's either way.
