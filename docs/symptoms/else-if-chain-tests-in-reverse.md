**Symptom:** an `if`/`else if` chain on one value (a state field compared with two enum values) tests the values in
the opposite order from the original: ours compares with the second `if`'s value first (`cbz` for 0 before `cmp #1`),
the original with the other one; the code is otherwise the same, but its blocks and if-conversion differ.

**Try:** swap the two branches of the chain. In `CAESmoothFadeThread::RequestFade` the original's `cmp #1; beq;
cbnz` only came from `if (state == AE_FADE_STATE_IDLE) ... else if (state == AE_FADE_STATE_ACTIVE)`, and in
`CAESmoothFadeThread::Service` its `cmp #2` first only from `if (state == ACTIVE) ... else if (state == CANCELLED)`:
why is unconfirmed (probably clang turns the chain into a switch and lowers it from the last case back).
