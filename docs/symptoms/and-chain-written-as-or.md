# An && chain written as ||

Family: 4.2

**Symptom:** A three-part condition whose blocks the original lays out elsewhere (the then-block placed out of line,
other blocks moved after it) and a size gap of 100 bytes or more, with every call and inlined accessor accounted for.
In the original all three tests branch to the same skip target, and the first test's compare takes the column of an
`&&` right after its call (no `== true`, no parenthesis before the second operand).

**Try:** Read the condition from the branch targets, not from the draft: `CPlayerPed::SetRealMoveAnim`'s turn-on-the-
spot test is `GetForceCameraBehindPlayer() && AimWeaponLeftRight(NULL, NULL) && Mode == MODE_FOLLOWPED` (all three
skip to line 1382), where the draft had `== true || (... != 0.0f && ...)`, a logic slip. **Also:** the test before it
is `GetPlayerData()->m_moveBlendRatio == 0.0f && pSprint == NULL` (the load at the member's column 27, the `&&` at 52),
which gives the original's if-converted block (`itttt eq` over the ratio test) instead of a branch to a far block.
