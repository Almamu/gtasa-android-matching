# A compare whose value is already loaded comes one place early in an && chain

Family: 4.2

**Symptom:** a long `&&` chain of member compares matches except that one compare (on a value the loop already loaded,
such as the pointer tested for NULL in the loop condition) is tested one place earlier than the original, merged into
the previous `it` block.

**Try:** move that operand one place later in the source. SimplifyCFG speculates the cheap compare into an `and` with
the one before it, and Reassociate puts the lower-ranked (earlier loaded) operand first, so the source had it after
its neighbour: `CMessages::AddToPreviousBriefArray` matched with `NumberToInsert6 == NumToInsert6` before
`pMessage == pText` (the line table's columns place `NumberToInsert6` on the line before `pShortMessage`).
