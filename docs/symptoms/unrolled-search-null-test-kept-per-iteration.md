# Unrolled search keeps the argument's null test in every iteration

Family: 4.5

**Symptom:** an unrolled search loop calling an inlined `p && slot == p` test: the original tests the slot first
and then `cbz r0` in every iteration (and folds the last iteration into `ands`), ours hoists one `cmp r0, #0; beq`
to the start and is 24 bytes shorter (`CPedGroups::IsGroupLeader`).

**Try:** the shape the DWARF's lexical block gives: the cheap global flag tested first, the helper in a nested `if`
through a block-local reference (`if (ms_activeGroups[i]) { CPedGroup &r = ms_groups[i]; if
(r.GetGroupMembership()->IsLeader(pPed)) return true; }`) instead of `if (IsLeader(pPed) && ms_activeGroups[i])`.
The local `r` and the helper's `call_line` one line below the `if` are the evidence.
