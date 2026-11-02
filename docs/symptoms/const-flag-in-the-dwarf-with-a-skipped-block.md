# A flag the DWARF calls constant, with a block that's skipped anyway

Family: 4.11

**Symptom:** a `bool` flag the DWARF gives as `DW_AT_const_value 1`, while the code skips the block the flag guards
on some paths. The draft clears the flag on those paths (`bLookForTarget = false;`), and its own DWARF then has a
location list (`=1 =0`, `tools/dwcmp.py --loclists`). The bytes may match only with extra workarounds: here the loop
after it swapped two registers until an `__asm__` binding forced them back.

**Try:** the constant doesn't mean the flag is never cleared. An `if (x) flag = false;` whose then block holds only
the `false`'s `dbg.value` after SROA is deleted as empty by SimplifyCFG, and its `dbg.value` goes with it (see the
`DrawControllerBound` row in §4.11). A clear in a block that has real code survives, so the paths with code return
early instead. In `CTaskSimpleFight::ChooseAttackPlayer` (#1072), `if (m_pTargetEntity) bLookForTarget = false;`
stays as written (its value reaches the scan's test as the early-loaded `m_pTargetEntity`, line 1524). The
ground-target branch ends with `return nChosenMove;` instead of clearing the flag. That gives the constant, and the
loop's registers then match without the binding.
