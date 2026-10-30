# A ternary or store-then-override merges stores the original keeps apart

Family: 4.3

**Symptom:** the original stores a constant on each branch (or selects between two `vldr`s with `ite`), ours has a
single store of a select (`adr` + `add` + `vldr` constant-table select), or the reverse.

**Try:** match the source's form: `x = c ? 0.0f : 0.4f;` becomes a select early, so write `if (c) x = 0.0f; else x =
0.4f;` when the original keeps a store per branch (`CCarCtrl::FlyAIHeliInCertainDirection`, `SteerAICarWithPhysics`'s
brake). `*pGas = -0.1f; if (d < -5) *pGas = -0.2f;` gives the `ite` with two predicated `vldr`s
(`SteerAICarWithPhysicsTryingToBlockTarget_Stop`).
