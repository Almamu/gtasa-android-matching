**Symptom:** a loop that reads a command from a queue until a terminator has its read at the top in ours and both
before the loop and at its latch in the original (rotated), and the function is a few bytes off.

**Try:** an explicit `x = pop(); if (x != END) do { ... x = pop(); } while (x != END);`. With `while (x != END)` and
the pop at the end of the body, SimplifyCFG merges the two pops into the loop header and the loop isn't rotated
(`RQ_Command_rqSelectShader`, which got to the original's size this way). Also avoid `continue` in such a body: it
skips the latch's pop.
