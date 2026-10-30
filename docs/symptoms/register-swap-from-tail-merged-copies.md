# Two pointers swap callee-saved registers: count the instructions before allocation

Family: 4.9

**Symptom:** same size, same instructions, but two values that live across calls (a `CPed *` and a `CVehicle *`)
have their callee-saved registers swapped throughout.

**Try:** the greedy allocator queues live ranges by length in instructions before allocation, including copies that
are later coalesced and blocks that branch folding merges afterwards. Padding one path with `asm volatile("")`
measures how many instructions are missing; identical branches that were merged after allocation are a likely
source, and an unexplained gap in the line table shows where. `CRunningScript::SetCharCoordinates` matched with its
bike/boat teleport written as a `switch` with three identical `Teleport` cases (BOAT first, for the compare order),
which the line table's 13-line gap after the switch's line supports.
