# A compare with the merged value second isn't threaded

Family: 4.2

**Symptom:** on a path where a pointer is known to be unchanged, the original still copies it and tests it
(`mov r4, r8; cmp r8, r4; beq`) before a final `free`. Ours threads that path straight to the return, and the
register allocation differs from the first instruction.

**Try:** swap the comparison's operands so the value merged from the branches (the phi) is the second one:
`if (queueData != imgData) free(imgData);`. LLVM 5's jump threading only looks through a phi in a compare's
first operand. InstCombine keeps the order of two instructions of the same complexity, so the source order
survives. Found in `RQ_Command_rqTextureMip`; the `cmp` operand order (`cmp r8, r4`, with `r8` the unchanged
`queueData`) gives the order away.
