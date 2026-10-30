# One case of a switch skips the code after it

Family: 4.1

**Symptom:** a loop body switches on a type to pick a list, then adds to it. The original's building case allocates
its node first and computes the list's address afterwards (`new`, then the clamped sector index), and the other cases
(and the default, with a NULL list) share one block that adds to a double-linked list. Ours, with both lists picked in
the switch and `if (pList2) pList2->Add(this); else pList->Add(this);` after it, keeps a NULL test and computes the
address before the `new` (20 bytes longer).

**Try:** add in the case itself and `continue` the loop: `case ENTITY_TYPE_BUILDING: pList2 = &...; pList2->Add(this);
continue;`, then `pList->Add(this);` after the switch for the others (`CEntity::Add(const CRect &)`, and
`CEntity::Remove` with `Remove` for `Add`).
