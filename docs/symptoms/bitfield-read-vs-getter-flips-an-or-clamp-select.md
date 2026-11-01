# A bitfield read vs its getter flips an `||` clamp's select

Family: 4.8

**Symptom:** `if (a() || flags.b) x = 0.0f;` comes out as `vmov s17, 0; it eq; vmoveq s17, value` (a select on
"neither bit set") where the original has `it ne; vmovne s19, 0` with the value computed straight into the
destination; the bit test (`tst #3`) is the same and a ternary, `|` or `== true` change nothing.

**Try:** read the second flag through its inline getter (`pPed->GetWasStanding()` instead of
`pPed->m_nPedFlags.bWasStanding`, `CTaskSimpleJetPack::ProcessThrust`). The pre-inlining InstCombine canonicalises a
direct bitfield test's branch to `icmp eq` with swapped successors, so SimplifyCFG later merges the `||` as
`and (eq, eq)` and the select comes out the other way; a call's result keeps the `||`'s polarity until after
inlining. An inline that leaves no instructions isn't in the DWARF, so its absence there doesn't rule it out.
