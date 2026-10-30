# Constructor matches but its inlined copy doesn't

Family: 4.3

**Symptom:** a constructor matches, but `Clone` (which inlines it) schedules the member stores differently.

**Try:** the constructor's line table: members it assigns in the body (`m_bIsFinished = false;` after the
initializer list) must be assigned in the body, even when putting them in the initializer list already matches the
out-of-line constructor. `CTaskSimpleThrowControl` (lines 4140-4141) and its `Clone`; likewise the
`CTaskSimpleFightingControl` constructor stores its floats after `RegisterReference`.
