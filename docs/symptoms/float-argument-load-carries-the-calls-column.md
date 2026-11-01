# A float argument's load carries the call's column: a load before an earlier call is an earlier read

Family: 4.4

**Symptom:** with `-mfloat-abi=softfp`, the original loads a member for a call's float argument (`ldr r5, [r4, #off]`)
before an earlier call, ours after it; the load's line-table row is the later call's column, not the member's
(`CPed::CalculateNewVelocity`: m_fDesiredHeading at 2179:18, before `LimitRadianAngle(m_fCurrentHeading)`). No
attribute on the callee moves a load above a call.

**Try:** read the member into the argument's variable before the first call (`fBestHeading = m_fDesiredHeading;`
then `fBestHeading = CGeneral::LimitRadianAngle(fBestHeading);`). The float load and its bitcast are combined into one
integer load that takes the call's location, and the early dbg.value is dropped with the replaced load, so the
local's location list doesn't show the early value either.
