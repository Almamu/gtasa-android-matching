# Literal pool order set by an inlined helper's case order

Family: 4.1

**Symptom:** a function that switches on the result of an inlined helper which is itself a `switch` returning an
enum (`switch (GetActionType(Action))`) matches except for the order of its literal pool entries; the caller's own
case order is fixed by the DWARF's call lines. The helper's out-of-line copy is a lookup table, so it matches with its
case groups in any order.

**Try:** permute the helper's case groups (group = the cases sharing one `return`): after inlining, the caller's
blocks come out in the order the helper first returns each value. `CControllerConfigManager::DeleteMatchingActionInitiators`
matched with `GetActionType` listing COMMON_CONTROLS, THIRD_PERSON, then IN_CAR before FIRST_THIRD_PERSON (5 of 120
orders match; IN_CAR_THIRD_PERSON, which the caller does nothing inline for, can go anywhere). The caller's pool order
in ours was the reverse of the helper's group order.
