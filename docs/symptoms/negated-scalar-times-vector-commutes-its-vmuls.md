# A negated scalar times a vector: the three vmuls take the vector component first

Family: 4.6

**Symptom:** a `f * v` (`operator*(float, const CVector &)`) matches but for its three `vmul`s, whose operands are
commuted: the original multiplies `v.x * f` (`vmul s2, s2, s0`, the component reloaded after a call first), ours
`f * v.x`. Reassociate's ranks can't explain it (the reloaded component ranks after `f`), and `f`'s chain has a
negative constant folded into it (`vmul s4, s24, s4` with `-0.05` from the pool) but no `vneg`.

**Try:** negate the scalar at the multiply and flip the sign of the constant it carries: `ApplyTurnForce(-fSideForce
* GetMatrix().GetRight(), ...)` with `static float STOPPIE_RUDDER_EFFECT_MULT = 0.05f;` instead of `fSideForce * ...`
with `-0.05f` (`CBike::ProcessControl`, line 3355). The `fneg` is the operand with the lower complexity, so
InstCombine puts it second (after Reassociate has run), and the DAG combiner later pushes the negation into the
constant of `f`'s chain (`GetNegatedExpression`), so neither `vneg` nor a positive constant is left. Negating the
dot product the scalar starts from (`-DotProduct(...)`) gives the same order but loses its location list; the
variable itself stays positive this way. The commuted vmuls of `CBirds::Update` and `CFallingGlassPane::Update`
(`config/nonmatching.csv`) may be the same thing (unconfirmed).
