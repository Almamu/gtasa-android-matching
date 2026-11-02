# A switch whose cases only set a constant may be an else-if chain

Family: 4.1

**Symptom:** a `tbb` switch whose case blocks each set a constant and jump to one shared lookup, where the original
sets one case's constant before the `tbb` and ours another; a `switch` statement only matches with its cases in an
order nothing supports. In the DWARF the switched variable's location list has no constants (it's never reassigned),
the one inlined copy of the lookup left (`tools/dwcmp.py --inlined`) has a single `DW_AT_const_value` (the first
branch's constant), and the switch compare's column is an `&&`'s, not a `switch (`'s condition start.

**Try:** an else-if chain in the enum's order, each branch testing the variable and its own lookup:
`if (upgrade == VEH_UPGRADE_BONNET && Get(VEH_UPGRADE_BONNET_DAMAGED).id != -1) p = &Get(VEH_UPGRADE_BONNET_DAMAGED);
else if (upgrade == VEH_UPGRADE_BONNET_LEFT && ...)`. SimplifyCFG turns the compares into the switch and sinks the
lookups into one block with a phi of the constants, which puts the constants in the order the original has.
`CVehicle::AddUpgrade` (Vehicle.cpp, line 8178).
