**Symptom:** a function sits in the original's `.text` right after a caller's other callees (first-reference order),
but nothing in the caller's code calls it: in ours it lands at its definition's place instead.

**Try:** the caller does call it, and the call was removed: an empty function (`CPostEffects::Grain`) inlined to
nothing still gets its place in the module when its first call is generated. `CPostEffects::Render` calls
`Grain(m_NightVisionGrainStrength, true)` after `NightVision` (and after `InfraredVision`); adding those calls put
`Grain` between `NightVision` and `InfraredVision`, as in the original, without changing `Render`'s code.
