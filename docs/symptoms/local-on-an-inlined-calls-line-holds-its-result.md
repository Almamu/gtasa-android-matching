# A local declared on an inlined call's line holds that call's result

Family: 4.11

**Symptom:** one commutative float operation has its operands in the other order, or a value is computed twice.

**Try:** when `tools/locals.py` puts a local's declaration on the same line as an inlined call, the local is that
call's result. `CTaskComplexGoToPointAiming::ControlSubTask`: `fStrafeRange` (line 1115, with the inlined
`MagnitudeSqr`) holds the squared length: `float fStrafeRange = v.MagnitudeSqr(); if (fStrafeRange > r * r)
v /= CMaths::Sqrt(fStrafeRange);` fixed the fadd order (the draft called `MagnitudeSqr` twice).
