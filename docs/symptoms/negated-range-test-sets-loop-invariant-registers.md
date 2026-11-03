# A negated range test sets loop-invariant registers

Family: 4.9

**Symptom:** a loop's code is byte-identical except for the callee-saved registers that hold the hoisted
loop-invariant global addresses. The same values sit in other registers, the post-RA scheduler then orders the
preheader's GOT loads differently, and the loop counter moves too. In `ProcessLoadingChannel`, ours held
ms_memoryUsed and ms_memoryAvailable in r9/r10 and `i` in r8, and the original r10/r8 and r9. A `-debug-only=regalloc`
trace shows a long eviction cascade among intervals that all end at the loop's end, so the result depends on small
weight and order differences.

**Try:** respell a range test inside the loop. `if (index < A || index >= B)` became
`if (!(index >= A && index < B))`, which compiles to the same `sub; cmp; blo` but gives the original's registers.
Nested ifs and other statement changes in the loop made no difference. The original's row for the test is at the
column of the parenthesis after `if(!`, which supports this spelling. A quick brute force over the condition's
spellings (`||`, negated `&&`, an empty then-branch with an `else`) is cheap here: compile with `GTASA_CLANG=linux`
and use idiff's ratio.
