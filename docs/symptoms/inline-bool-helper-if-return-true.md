**Symptom:** an inline `bool` helper written as `return a && !b;`, tested inside a caller's `&&`/`||` condition,
leaves a flag in ours (`movs r5, #0` before the call, then `cmp; it eq; moveq r5, #1; cbnz r5`) where the
original branches straight from each test (`cbz r0, body`). Rewriting the caller's condition (`== true`, a local
`bool`, nested `if`s) doesn't help.

**Try:** write the helper's body as `if (a && !b) return true; return false;` (`CPad::DPadDownJustDown`, seen in
`CCheat::HandleCheatMenu`).
