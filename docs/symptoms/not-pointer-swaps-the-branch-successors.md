# `!p` instead of `p == NULL` in an `||` swaps the branch's successors and the literal pool

Family: 4.1

**Symptom:** Same code, but the literal pool is in another order: one block's entry (a GOT address for the success
path's call) sits before an error block's string in ours and after it in the original. The two blocks are the
targets of an `if (a || p == NULL) { error; return; } success;`.

**Try:** `if (a || !p)`. Clang emits `!p` as a compare and an `xor ..., true`, and InstCombine drops the `xor` by
swapping the branch's successors, so after SimplifyCFG merges the `||` the success block is the true successor and
instruction selection's reverse post-order visits the error block first (its constants are created first; see the
`&&` term order row for the mechanism). `p == NULL` keeps the error block first. The line table can't tell them
apart by the operand's column alone (both put `p` one column after `!`/`(`). `NVThreadGetCurrentJNIEnv`
(nv_thread.cpp, in OSWrapperInt.cpp's unity build).
