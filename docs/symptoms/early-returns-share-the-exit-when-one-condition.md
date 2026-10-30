# Early returns share the function's exit when written as one condition

Family: 4.2

**Symptom:** the original sets the result before its first test (`movs r0, #0` before `cbz`, or `movs r4, #0`)
and branches from every early check to the one exit block at the end of the function (`it ne; popne`, `bne` to the
final `sxth`/`pop`); ours gives each early `return` its own `movs r0, #0; pop` copy, or shares it with later
failures the original keeps apart. Same instructions, a few bytes off or the same size.

**Try:** the early checks as one condition, as the line table's columns say (all tests on one line, each `||`/`&&`
on its own column): `if (DisablePlayerControls || CTimer::m_UserPause || CTimer::m_CodePause) return 0;` instead
of two `if`s (`CPad::LookAroundLeftRight`), and a wrapping `if (!DisablePlayerControls && pPlayer) { ... } return
false;` around the body (`CPad::ShiftTargetLeft/RightJustDown`; the `&&` column put `DisablePlayerControls` first,
LLVM moves the null test up one place). The same family: `if (DisablePlayerControls || bDisablePlayerJump ||
CRopes::IsPlayerControllingACrane()) return false;` kept the second flag's own `cbz` in `JumpJustDown` and
`SprintJustDown`.
