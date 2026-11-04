# arm64: a member assigned in the body is stored before the mem-initialised members

Family: 4.3

**Symptom.** In a constructor, arm64 stores a pointer member before members the initializer list sets (`str x25, [x1,
#0x18]!` before the `CVector` zeroing), though the line table puts its assignment in the body, after the `{` and after
another body assignment (`CTaskSimpleGunControl`'s constructor: `{` on 3589, `m_bIsFinished = false;` on 3590,
`m_pTargetEntity = pTargetEntity;` on 3591). Moving the assignment into the initializer list matches but contradicts
the lines; leaving it in the body stores it last. armv7 matches either way.

**Cause.** The original initialises the member twice: `m_pTargetEntity(NULL)` in the initializer list (line 3586, the
one line between the base class's and the vectors') and `m_pTargetEntity = pTargetEntity;` in the body. The second
store kills the first, but the store that's left keeps the first one's place in the schedule.

**Fix.** Look for a line with no code between the initializer list's lines: a `(NULL)` mem-initializer for a member the
body assigns again.
