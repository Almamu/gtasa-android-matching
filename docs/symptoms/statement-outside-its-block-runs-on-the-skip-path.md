# A statement drafted after a block that the original skips with it

Family: 4.2

**Symptom:** the original's failing condition branches straight to the function's last statement, past a block that
the draft runs unconditionally after the `if`; the function comes out the original's size minus a few bytes, with
short `b<cond>` branches in the draft where the original needs `.w` ones, because the skipped block sits between.

**Try:** check where each test's false branch lands (`tools/lines.py --cols`) and move the statement into the `if`.
`CCam::Process_AimWeapon`'s `m_fLookPitch` store (line 2456) belongs inside the heading block of line 2427: its
columns put it two tabs deep, and it casts to `CPlayerPed *` (six more characters than `CPed *`), which fits the
`=` at column 74. A logic fix, not just layout.
