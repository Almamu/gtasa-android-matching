**Symptom:** a loop compares a value against the negation of a flag computed before the loop (`rsbs r0, r1, #0`
hoisted, then `cmp r1, r2` in the loop), where the source seems to test two things separately.

**Try:** the two were added: InstCombine rewrites `(a + b) == 0` as `a == -b` and hoists `-b`.
`RQ_Command_rqSetVertexDescription` matched with `unsigned int force = RQ_PopFromQueue<unsigned int>(qData) +
invalidateActiveAttribs;` and `if (... || force || ...)` in the loop.
