**Symptom:** a counter compared with a target and then incremented: ours adds conditionally
(`movne r3, #1; add r2, r3`), the original adds unconditionally before the compare (`adds r3, r2, #1; cmp r2, r1;
mov r2, r3`).

**Try:** `if (Counter++ == N) return pAnim;` instead of comparing and incrementing in two statements
(`RpAnimBlendClumpGetMainAssociation_N`).
