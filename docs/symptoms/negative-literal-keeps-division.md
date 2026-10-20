**Symptom:** the original divides by a positive constant once and multiplies by negative ones
(`vdiv s0, h, 448; vmul s2, s0, -10; vmul s0, s0, -15`), ours divides by the negated constant, or clang merges the
expression with a similar one in another branch into a shared tail with a phi of constants.

**Try:** write the negative multipliers as literals: `h/2 + h / 448.0f * -10.0f + h / 448.0f * -15.0f` instead of
`h/2 - h / 448.0f * 10.0f - h / 448.0f * 15.0f` (`CHud::DrawSuccessFailedMessage`). The reverse case:
`x += h / -448.0f * a` came out with the add's operands swapped, `x -= h / 448.0f * a` matched
(`CHud::GetYPosBasedOnHealth`).
