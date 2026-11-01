# `vmax` operands the other way round: `if (x > m) m = x;`, not `m = MAX(m, x)`

Family: 4.6

**Symptom:** a running maximum compiles to `vmax.f32 d11, d11, d0` in ours and `vmax.f32 d11, d0, d11` in the original
(same registers, operands swapped), with `m = MAX(m, x)` in the draft.

**Try:** check the column of the `vmax` and of the load of `x`: in `CPhysical::ProcessCollisionSectorList` both sit
three columns after the statement's start, where a macro would put them at the `MAX` token. That is an `if(`: the
original is `if (fImpulseMagnitudeA > fMaxImpulseA) fMaxImpulseA = fImpulseMagnitudeA;`, whose select (`x > m ? x :
m`) becomes `vmax x, m`. `MAX(x, m)` would give the same operands, but not the columns.
