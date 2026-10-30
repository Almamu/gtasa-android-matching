# Loop counter declared before the for

Family: 4.5

**Symptom:** a loop matches, but the code after it (the same test written once more for one slot) is if-converted
in ours (`cmp; it ne; orrsne; beq`) where the original keeps `cbz; orrs; cmp #1; bne`.

**Try:** declare the counter on its own line, `int i; for (i = 0; i < 7; i++)`, when the DWARF puts `i` a line
before the loop (`CPedGroupDefaultTaskAllocatorFollowAnyMeans`, `FollowLimited`, `Random`: `i` at line 459, the loop
at 460). The blocks after the loop then come in the original's order and keep the `cmp #1` test.
