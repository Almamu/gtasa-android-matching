# One inlined call covers the pop before a loop and the latch's pop

Family: 4.5

**Symptom:** a queue-reading loop where the original has one inlined pop (one `DW_TAG_inlined_subroutine`, call
line at the loop body's end) whose ranges cover both the pop before the first exit test and the latch's pop, and the
next pop in the body reuses the kept queue pointer (`ldr r0, [r4]; mov r2, r0; ldr r1, [r2], #4` then
`ldr r3, [r2]; add.w r2, r0, #8`). Ours pops twice (`if (x != END) do { ... x = pop(); } while (x != END)`), or keeps
the pop in an unrotated header where the exit test and the body's first test became a `switch`.

**Try:** a plain `while (x != END)` with `x = pop()` before it and at the body's end. SimplifyCFG sinks the two
identical pops into the loop header (the merged location keeps one call's inline scope: `getMergedLocation` ignores
the inlined-at chain), and loop rotation clones the header back in front of the loop. Rotation only happens if the
header still ends in a conditional branch: when the body's first block is only a compare on the same value,
SimplifyCFG folds both tests into a `switch` first. A real instruction at the body's top stops that; in
`RQ_Command_rqSelectShader` (RQES2Shader.cpp, #1243) it was `GLint uniformID = shad->bonesLocation;`, whose
location list starts as `[r5+0]` (the salvaged load) at the loop's top.
