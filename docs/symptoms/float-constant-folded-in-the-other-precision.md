# A literal-pool constant one ulp off, or a float-rounded constant in double maths

Family: 4.6

**Symptom:** every instruction matches, but a literal-pool float differs in its last bit (ours `0x3d23d70b`, the
original's `0x3d23d70a`), or a `vmul.f64` constant prints as `0.007200000341981649` (a float value widened) where the
draft's double literal gives `0.0072`.

**Try:** the arithmetic that produced the constant. `x*x` of a float local holding `0.2f` folds in float to
`0x3d23d70b`; the original compared with the literal `0.04f`. A float constant inside double maths is a product
folded in double: `0.9 * 0.008f * CTimer::GetTimeStep() * m_fMass` gives `(double)0.008f * 0.9`, exactly the
original's `0.0072000003` (the dodo's tail-plane cap in `CVehicle::FlyingControl`). Also check which registers hold the
operands: there the draft's formula was wrong, and only the register naming showed it.
