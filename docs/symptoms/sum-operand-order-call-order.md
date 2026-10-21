**Symptom:** two calls feeding a sum (`sinf`/`cosf`) are made in the other order, so their results land in different
registers (one kept in a core register, one in `s16`) and the sum's operands swap.

**Try:** swap the sum's operands: `TempUp * CMaths::Sin(a) + Forward * CMaths::Cos(a)` instead of
`Forward * CMaths::Cos(a) + TempUp * CMaths::Sin(a)` (`CObject::SetMatrixForTrainCrossing`). The calls follow the
order of the operands.
