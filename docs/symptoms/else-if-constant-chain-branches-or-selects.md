# Else-if chain of constants: branches or selects

Family: 4.2

**Symptom:** the original picks one of three constants with branches; ours folds the chain into selects (`it`
blocks), or the other way round.

**Try:** the way the middle condition is written decides it. `CCam::Process_Cam_TwoPlayer_Separate_Cars_TopDown`
matched with `if (a && b) x = 1.0f; else if (!a && !b) x = 0.45f; else x = 0.75f;`; the same logic as
`else if (a || b) x = 0.75f; else x = 0.45f;` became selects.
