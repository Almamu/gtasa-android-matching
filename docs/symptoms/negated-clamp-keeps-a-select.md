# A clamp kept as a vcmpe/vmov select where an `if` clamp gives vmin: the clamp compared negated values

Family: 4.6

**Symptom:** the original clamps with `vcmpe; it gt; vmovgt` (a select) where the natural `if (x > limit) x = limit;`
gives `vmin.f32`/`vmax.f32`; no spelling of the clamp (`MIN`, `CMaths::Min`, swapped operands, `<` for `>`) keeps
the select, and the clamped value is then used negated (a `vnmul`, or a `vsub` from an accumulator).

**Try:** clamp the negated quantity against a negated bound: `float fImpulseMagnitude = -fSpeedAlongSurface;`
`fAdhesiveLimit *= CTimer::GetTimeStep() / m_fMass;` `if (fImpulseMagnitude < -fAdhesiveLimit) fImpulseMagnitude =
-fAdhesiveLimit;` (`CPhysical::ApplyFriction(float, CColPoint &)`, both blocks). InstCombine folds `fcmp pred (fneg
x), (fneg y)` into `fcmp swap(pred) x, y` with a `new FCmpInst` that has no fast-math flags
(`build/clang-r15c-src/llvm/lib/Transforms/InstCombine/InstCombineCompares.cpp`, "fcmp pred (fneg x), (fneg y)"), so
`matchSelectPattern` no longer knows the operands aren't NaN, returns `SPF_UNKNOWN`, and SelectionDAGBuilder keeps the
select instead of `FMINNAN`. A clamp against `-(a * b)` where only one side is negated keeps the flags and still
gives `vmax` (`ApplyFriction(CPhysical *, ...)`, `if (fImpulseMagnitudeA < -fAdhesiveLimit)` after
`fAdhesiveLimit *= CTimer::GetTimeStep()`). Which value ends up in the tied register follows the comparison's operand
order after the swap, so the `if`'s operand order still matters (`-fSpeedAlongSurface > fImpulseMagnitude` and
`fImpulseMagnitude < -fSpeedAlongSurface` give different registers). The columns help: `x *= ...` puts the
multiplication at the `*=`.
