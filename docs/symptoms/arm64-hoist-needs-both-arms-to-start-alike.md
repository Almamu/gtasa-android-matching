# A hoist needs both arms to start alike

Family: 4.2

**Symptom:** arm64 only: the original computes a product and a member load above an `if (rand & 1)` that ours
computes in each arm. `CPed::KillPedWithCar`'s bonnet: `0.1f * GetRight()` and `m_vecMoveSpeed.x` are hoisted; the
arms are `X + 0.1f * R + ...` and `X - 0.1f * R + ...`.

**Try:** write the arms so their instructions agree one by one from the start: SimplifyCFG's
`HoistThenElseCodeToIf` walks both blocks in lockstep and stops at the first difference. With `0.1f * R + GetMoveSpeed()`
in one arm and `GetMoveSpeed() - 0.1f * R` in the other, the getter's GEP comes first in only one; `GetMoveSpeed() +
0.1f * R` puts it first in both, and the hoist stops exactly after `m_vecMoveSpeed.x`'s load (`fadd` against `fsub`).
Same bytes on armv7.
