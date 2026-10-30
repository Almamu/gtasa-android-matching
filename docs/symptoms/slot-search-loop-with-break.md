# Slot search written as a loop with break

Family: 4.5

**Symptom:** a function that finds a free (or used) slot and then acts on it is a few bytes off: a `cmp r0, #0; beq`
where the original has it and ours has `cbz` (2 bytes short), or 40 bytes too long, with the action's code in
another place.

**Try:** a local like `iSlot` in the DWARF next to `i` says the loop only records the slot:
`int iSlot = -1; int i; for (i = 0; i < 7; i++) { if (...) { iSlot = i; break; } } if (iSlot != -1) { ... }`,
with the action after the loop, instead of acting and returning inside it (`CPedGroupMembership::AppointNewLeader`,
`AddFollower`). The `iSlot != -1` test itself leaves no code.
