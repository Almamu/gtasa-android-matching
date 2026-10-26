**Symptom:** one arm of an `if`/`else` copies a float field and the other computes it, then both store it to the same
field. The original loads the copy as a float (`vldr s0`) and stores both through one shared `vstr`; ours copies with
an integer `ldr`/`str` in its own arm and keeps the computed store in the other.

**Try:** compute the value into a local in both arms and store it once after the `if`
(`RpAtomicGetWorldBoundingSphere`: `atomicScale = atomicScale * radius;` / `atomicScale = radius;`, then
`worldBoundingSphere.radius = atomicScale`). With two stores, InstCombine turns the load only used by a store into an
integer copy before the stores can be sunk into one, and the phi keeps it a float.
