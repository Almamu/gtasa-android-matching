**Symptom:** a range test on a value read from a static table indexed by the loop counter is missing from ours
(`cmp r3, r1; ittt lt` where the original has `cmp r3, r1; bge ...; cmp r3, #0; ittt ge`): the table is never
written, so LLVM treats it as constant and InstCombine folds the compare of an indexed load (`standards[i].nStandard
>= 0`) against every element. Making the table non-static keeps the test but loads it through the GOT.

**Try:** walk the table with a pointer (`standards->nStandard`, `standards++`) instead of indexing it: the fold only
recognises `table[i]` addressing (`_rwOpenGLSetStandards`, `driver/mbr/bastdogl.cpp`).
