**Symptom:** a signed value's sign test is `cmp rN, #-1; ble` (to the negative case) in the original and
`cmp rN, #0; blt` in ours, with the two cases' blocks swapped; or a slot index taken after a sign test is shifted
`asrs` in ours and `lsrs` in the original.

**Try:** write the negative case first, `if (VisibleModel < 0) { ... } else { ... }` rather than
`if (VisibleModel >= 0)` with the cases swapped (`CCarGenerator::DoInternalProcessing`, and RenderWare's sector walks: `type < 0` with the world sector first in
`RpWorldStreamGetSize`, `PlaneSectorStreamGetSize`, `PlaneSectorStreamWrite`; the line table has the
negative case's lines first). For the shift, nest the rest under the test, `if (index >= 0) { slot = index >> 8; ...
} return NULL;`, rather than an early `if (index < 0) return NULL;` (`CPool::GetAt`, seen in `CCarGenerator::Process`).
