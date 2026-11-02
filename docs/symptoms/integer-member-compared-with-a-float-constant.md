# An integer member tested against a float constant shares its conversion with both arms

Family: 4.6

**Symptom:** a `uint8` member is converted to float once, before the branch on its value (`ldrsb; cmp #0;
uxtb; vmov; vcvt.f32.u32; blt`), and the second arm subtracts a float constant (`vadd` with -128.0); ours loads it
unsigned, sign-extends for the test and converts in each arm, with an integer `subs #0x80` in the second. The
conversion carries the condition's line and the member's column.

**Try:** compare against the float constant (`if (prtPtr->m_randR < 128.0f)`) and subtract the float in the arm
(`(prtPtr->m_randR - 128.0f) / 128.0f`): InstCombine turns the float compare into the sign test, and EarlyCSE has
already given both arms the condition's conversion. `FxEmitterBP_c::UpdateParticle`.
