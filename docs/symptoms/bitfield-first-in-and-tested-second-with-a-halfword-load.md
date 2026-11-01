# A bitfield tested second with a full-width load: it's the first operand of the &&

Family: 4.8

**Symptom:** `if (iRand > RAND_MAX / 8 && m_bDoSexAudio)` with a 16-bit bitfield container: both test `iRand` first,
but the original tests the flag with `ldrh`; `ands #0x200`; `beq` where ours narrows it to `ldrb`; `lsls #30`;
`bpl` (same size).

**Try:** write the flag first, `if (m_bDoSexAudio && iRand > RAND_MAX / 8)`: the code still tests `iRand` first,
but the flag's load isn't narrowed (most likely its load no longer has a single use when the DAG combiner looks at
it: `TargetLowering::SimplifySetCC` and ARM's `SelectCMPZ` both need one, unconfirmed). The columns agree: the flag
test has the member's own column and the `iRand` compare the `&&`'s. `CTaskComplexProstituteSolicit::ControlSubTask`
(TaskGangs.cpp 5304).
