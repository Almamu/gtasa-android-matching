# An array filled through a countdown: the index is `Count - N`

Family: 4.5

**Symptom:** a loop that stores one result per iteration walks the array with a post-incremented pointer
(`str r0, [r9], #4`) and counts with a register that starts at `Count + 1` and is tested after the decrement
(`sub.w r11, r11, #1`, `cmp.w r11, #1`, `bgt`), the decrement on the loop line's comparison column. Ours, a
`for (N = 0; N < Count; N++) ... Array[N] = x;`, keeps `N` and rereads the array argument from the stack each
iteration (`str.w r0, [r1, r5, lsl #2]`), 12 bytes shorter. LSR only folds the bound into the counter for an
equality compare or an existing down-counting IV; spellings of the up-counting loop (`while`, `if`/`else`, `break`,
`return`) all compile alike. The store's column gave the index away: its `=` sat 27 characters after the statement's
start, the length of `ClosestNodes[NoOfNodes - N]`, and the DWARF's `N` was `const 4` (then 3) in an unrolled caller,
the count, not 0.

**Try:** `Int32 N = NoOfNodes; while (N > 0) { ... else { ...; ClosestNodes[NoOfNodes - N] = NodeFound; N--; } }`.
`CPathFind::RecordNodesClosestToCoors` (pathfind.cpp) matched (288 to 300 bytes), and with it its inlined copy in
`Find2NodesForCarCreation`.
