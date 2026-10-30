# A redundant `it eq; addeq` after a branch on the same condition, before a counting loop

Family: 4.5

**Symptom:** Before a loop, the original tests a flag of the first element (`and r0, r0, #1; cmp r0, #0; bne skip`),
then, on the fall-through where the condition is known, still does `it eq; addeq r1, #0x10` (advance the pointer) and
`eor r0, r0, #1` (set the counter from the flag), all with line 0 rows. Every do/while, while and `for` shape of the
loop is 4-12 bytes short.

**Try:** An `if` before the loop that both sets the counter and advances the pointer (SimplifyCFG turns the two
assignments into selects, then loop rotation adds the guard on the same condition):
`numNodes = 1; framesOnStack = 0; if (!(pNodeInfo->flags & POP)) { framesOnStack = 1; pNodeInfo++; } while (framesOnStack)
{ ...; numNodes++; pNodeInfo++; }` matched `RpHAnimHierarchyCreateSubHierarchy` (`rphanim.cpp`); the line's column
(`flags` at 22 with a 4-space indent) gives the `if (!(`, and only `while (framesOnStack)` (not `> 0`) matches.
