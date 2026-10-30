# A push/pop stack's pointer starts one element into the array

Family: 4.9

**Symptom:** A local stack array used with `*stackTop++ = x` / `x = *--stackTop` is at the same frame offset in both,
but the original's pointer register starts one element in (`add r1, sp, #0xe8; add.w r6, r1, #0x40` for a stack of
`RwMatrix`, `add r2, sp, #0xe8; adds r2, #4` for one of pointers) where ours starts at the array (`add r6, sp, #0xe8`).
Everything after it differs in registers. Placing the array at `base + element` instead is impossible when it would run
past the frame (a 0x800-byte array at 0x128 in a 0x8f0 frame).

**Try:** Initialise the pointer to `&stack[1]` (element 0 is never used). The line table's column for the statement
lands on the `[` (`stackTop = &parentStack[1];`: column 28 in both of `rphanim.cpp`'s stacks). `RpHAnimHierarchyUpdateMatrices`
went from ratio 0.944 to 0.981 (tools/idiff.py) with it. Pre-increment pushes (`*++stackTop = x`) give the same
register but smaller, different code.
