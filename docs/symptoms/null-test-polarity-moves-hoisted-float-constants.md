# A loop's hoisted float constants land in other registers: a null test's polarity in a ternary

Family: 4.9

**Symptom:** a big loop matches instruction for instruction except for the S registers: the float constants hoisted
into the preheader (`vldr sN, [pc, ...]`) come out in another order, so every use of them names another register
(here `1/255.0f` loaded second in ours and last in the original, after `255.0f`).

**Try:** the polarity of a pointer test that guards the constant's use. In
`CCustomCarEnvMapPipeline::CustomPipeRenderCB`, `pEnvMatData->GetfShininess()` (which multiplies by `1.0f / 255.0f`)
sat in `float shininess = pEnvMatData ? pEnvMatData->GetfShininess() : 0.0f;`; written
`pEnvMatData == NULL ? 0.0f : pEnvMatData->GetfShininess();` the block holding the multiply is visited later when
MachineLICM hoists the constants (before if-conversion turns it into the same `itttt ne`), and the constants and
every S register matched (0.923 to 0.998 in `tools/idiff.py`). `!pEnvMatData ? ...` and an `if` gave the first order.
