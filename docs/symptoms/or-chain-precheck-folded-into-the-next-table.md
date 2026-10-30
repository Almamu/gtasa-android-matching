# A two-value precheck folded into the next jump table

Family: 4.1

**Symptom:** the original tests two event types (`cmp r6, #0x49; it ne; cmpne #0x24; beq`) in front of a `tbb` jump
table on the same value; ours has no precheck and puts the two values in the table (12 bytes short). The line
table's column for the table's range check (`sub; cmp; bhi; tbb`) is not the `switch`'s but falls on an `||`
(column 44 for `if (iEvent == CEventTypes::EVENT_DAMAGE || ...` at three tabs).

**Try:** write the "switches" as `||` chains of `==` tests (SimplifyCFG makes the tables), the precheck as an `if`
and the following chain as its `else if`: `if (iEvent == A || iEvent == B) { Tick(); return false; } else if
(iEvent == EVENT_DAMAGE || iEvent == EVENT_VEHICLE_DAMAGE_WEAPON || ...) { ... }`
(`CTaskComplexKillCriminal::MakeAbortable`). A real `switch` after the precheck, nested `if`s and other chain orders
all got folded. The chain's first two operands also matter: a later `iEvent == EVENT_DAMAGE || iEvent ==
EVENT_VEHICLE_DAMAGE_WEAPON` test reuses their `orr r6, r6, #0x20` (which the line table puts on the chain's line).
