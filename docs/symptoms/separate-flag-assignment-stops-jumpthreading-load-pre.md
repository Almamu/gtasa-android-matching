# A separate `if (flag) local = false;` keeps JumpThreading from threading a load, and GVN from PRE-ing a value

Family: 4.3

**Symptom:** a value is reloaded and extended in one place in the original (`sxth` at one call, a fresh `ldrsh` at
another) where ours loads it once and extends it in a tail the two calls share: GVN's load PRE made it a phi because the
call block had two predecessors before GVN. Those came from the early JumpThreading threading an edge through a
partially redundant load it found within its 6-instruction scan (`-mllvm -available-load-scan-limit=5` gives the
original's code, as a diagnostic only). `CCamera::CamControl`'s `StartTransitionWhenNotFinishedInter(ReqMode)`.

**Try:** an extra statement between that load and the branch the threading uses, from the line table: a flag read on
its own line that a later test reuses (`if (m_bWaitForInterpolToFinish) SafeToInterpolate = false;` then
`if (SafeToInterpolate) ...` instead of `if (SafeToInterpolate && !m_bWaitForInterpolToFinish) ...`; the original's
branch at the condition's start column means a one-operand condition). Check with `-print-after-all` that the edge is no
longer threaded before GVN.
