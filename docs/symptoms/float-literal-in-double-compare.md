**Symptom:** a double comparison whose literal-pool constant is `0x3fc3333340000000` in the original and
`0x3fc3333333333333` in ours.

**Try:** a `float` literal promoted by the comparison (`OS_TimeAccurate() - m_fLastAnalogTime > 0.15f`): the
original's constant is the float's exact value widened to double.
