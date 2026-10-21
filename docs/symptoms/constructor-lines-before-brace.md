**Symptom:** a constructor's stores are scheduled differently from the original's, and the original's line table
puts the member stores on lines *before* the line with the vtable store (the constructor's `{`).

**Try:** a member initialiser list (`: CTaskSimpleAnim(bHoldLastFrame), m_animGroup(animGroup), m_animID(animID),
...`) instead of assignments in the body. Bitfields can be initialised there too (`CTaskSimpleAnim`'s
`m_bIsFinished(false)`). Stores whose lines come after the `{` stay in the body.
