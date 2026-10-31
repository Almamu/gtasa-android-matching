# A bool member tested with `cmp #1` where every positive test gives `cbz`

Family: 4.8

**Symptom:** a `bool` member (`CAnimBlock::m_loaded`) is loaded with `ldrb` and tested with `cmp rN, #1; bne` in
the original; `if (b)`, `== true`, `== 1`, `!= false` and a `bool` local all give `cbz`/`cbnz`, and only a byte
read through a cast (`*(uint8 *)&p->m_loaded == 1`) matched.

**Try:** the negative test against `true`, with the not-taken body first: `if (pAnimBlock->m_loaded != true)
{ CStreaming::RequestAnimations(...); } else { AddAnimBlockRef(...); ... }`. Clang folds `b != true` to
`icmp eq i8 b, 1` (a compare of the whole byte), where `b == true`, `b` and `!b` all become `icmp eq i8 b, 0`. The
line table shows the order: the inlined `RequestAnimations` is on an earlier line than `AddAnimBlockRef`. Fixed this
way: the three `StreamRequiredAnims` of TaskPartner.cpp (#432), `InteriorGroup_c::ReferenceAnims` (#449), and the
same test in TaskGangs.cpp's and `CPlayerPed::ProcessAnimGroups`' drafts.

A call's `bool` result in a select has the same symptom: `CPlayerPed::FindSprayableBuilding` ends with
`cmp r0, #1; it eq; moveq` after `LOSBlockedBetweenPeds`, and `if (p && LOSBlockedBetweenPeds(this, p) == true)
p = NULL;` gives `cmp r0, #0; it ne`. The original is `if (p == NULL || LOSBlockedBetweenPeds(this, p) == true)
p = NULL;` (the null path's own `mov r9, #0` is the assignment it doesn't need); that also fixed the function's
register choice from the start.
