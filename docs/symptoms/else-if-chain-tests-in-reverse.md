**Symptom:** an `if`/`else if` chain on one value (a state field compared with two enum values) tests the values in
the opposite order from the original: ours compares with the second `if`'s value first (`cbz` for 0 before `cmp #1`),
the original with the other one; the code is otherwise the same, but its blocks and if-conversion differ.

**Try:** swap the two branches of the chain. In `CAESmoothFadeThread::RequestFade` the original's `cmp #1; beq;
cbnz` only came from `if (state == AE_FADE_STATE_IDLE) ... else if (state == AE_FADE_STATE_ACTIVE)`, and in
`CAESmoothFadeThread::Service` its `cmp #2` first only from `if (state == ACTIVE) ... else if (state == CANCELLED)`:
why is unconfirmed (probably clang turns the chain into a switch and lowers it from the last case back).

Swapping whole branches of a chain can also fix the return blocks when the tests already come out in the right order:
`CTaskSimpleFacial::ProcessPed` only shared the original's `movs r6, #1` / `movs r6, #0` blocks with `else if
(!m_timer.IsSet()) { ... } else if (pAnim) { ... }`, the not-set branch first (the line table has it at lines
345-352, before the set branch's 366-368); with the set branch first every `return` got its own constant.
