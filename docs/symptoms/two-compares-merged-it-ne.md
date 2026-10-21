**Symptom:** a test of one value against several constants compiles to a range check in ours (`subs r4, r0, #1; cmp r4,
#2; bhs`), while the original tests the constants one by one, highest first, and merges two of them that share a
target (`cmp r0, #3; beq ...; cmp r0, #2; it ne; cmpne r0, #1; bne ...`).

**Try:** give each of the merged constants its own `case` with its own (identical) body, instead of `case 1: case 2:`
or `Type == 1 || Type == 2`. The cases then reach the switch lowering as separate targets, which it tests one by one;
the identical bodies are merged only afterwards. `CCover::AddCoverPoint`'s check for an existing point of the same
type.
