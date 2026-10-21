**Symptom:** a call whose argument is chosen by another call (`f(p->m, g(p) ? A : B)`). The original makes the inner
call first and reloads `p->m` after it, then selects the argument with `mov r2, #A; it eq; moveq r2, #B`; ours loads
`p->m` before the inner call and keeps it in a callee-saved register.

**Try:** write it as `if (g(p)) x = f(p->m, A); else x = f(p->m, B);`: clang merges the two calls into one with a
selected argument (`CBulletInfo::Update`'s `CAnimManager::BlendAnimation`).
