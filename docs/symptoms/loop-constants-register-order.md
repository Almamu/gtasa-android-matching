**Symptom:** a loop's hoisted float constants (`vmov.f32 s28, #3.0`, `vmov.f32 s19, #8.0`, ...) get the same values
but in other registers, so the loop body differs only in register numbers.

**Try:** the shape of a conditional at the top of the body: `CVector pos = base; if (i != 0) { pos.x += ...; }`
gave the wrong order, `CVector pos; if (i == 0) pos = base; else { pos = base; pos.x += ...; }` the original's
(`CExplosion::AddExplosion`'s fire loop). The constants are numbered in the order their first uses are selected.
