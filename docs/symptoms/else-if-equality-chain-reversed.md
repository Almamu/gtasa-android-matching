**Symptom:** an `if (x == A) ... else if (x == B) ...` chain whose compares come out in the other order (ours tests
`B` first where the original tests `A` first, or the reverse).

**Try:** swap the two branches in the source: clang emitted `cmp #2` first for `if (x == 1) ... else if (x == 2)`
(`CBulletInfo::Update`'s `m_gunBreakMode`).
