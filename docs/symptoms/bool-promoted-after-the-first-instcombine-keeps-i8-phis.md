# A bool local whose phis stay i8: promoted after the first InstCombine

Family: 4.8

**Symptom:** the `bRestore` row of §4.8 (a bool set by several `if (...) b = true;`, the original's i8 byte arithmetic
`orn`/`and #1` and `cbz` against ours' `lsls`/`moveq` and `cmp #1`): a `uint8` local matches, a `bool` never does,
whatever the assignments look like.

**Try:** this is pass order, not the assignments. With the local promoted by the early SROA (or mem2reg), the first
InstCombine meets its phis before their only users, the `trunc`s of the loads, and slices them into i1. If the local is
still in memory at that InstCombine, the final test's `trunc i8 -> i1` is canonicalised to `icmp ne i8 %x, 0`
first, and the phis the late SROA builds after inlining have a non-trunc user and stay i8. Shown in
`CStuntJumpManager::Update` (stuntjump.cpp, #1162): `bool bRestore` matches when one assignment goes through an
inline `static void SetTrue(bool &b) { b = true; }` (the address escapes until the inliner; a helper that only stores
a constant leaves no inlined-subroutine DIE). Any one of the four assignments through the helper is enough, and so are
all four. What the original had there is still unknown, but the DWARF narrows it: the original's compile unit has no
`bool &` or `bool *` type at all (a compiled helper of ours leaves none either), so it wasn't a member function of a
class the unit describes (class definitions list every method's declaration with its parameter types). A free inline
function or template taking the local by reference or pointer fits; the draft now spells it as such a helper (still a
FAKEMATCH, but with the DWARF's `bool`).
