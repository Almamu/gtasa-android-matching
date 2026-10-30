# Or chain of flags in another order in an inlined helper

Family: 4.4

**Symptom:** an inlined helper's `A || B || C` on global flags, already loaded by the caller's own condition, is or'd
in another order than in the original (`(J | R) | K` against `(K | J) | R`). Same size, one or two instructions
differ. Reordering either condition in the source breaks other things.

**Try:** check whether JumpThreading turned one of the helper's loads into a phi (`-mllvm -print-after-all`; the
inserted load is in a new block holding nothing but it). It does that only for a load tested by a later branch
(here the helper's `else if (C)`), and only when `FindAvailableLoadedValue` reaches the top of the load's block
within 6 instructions. Reassociate then ranks the phi lowest. One more instruction in front of the load at
JumpThreading time stops it; moving a computation before the call proved it in `CFont::PrintChar`, but it also moved
that computation in the final code. Look for source the original had there that is gone by codegen. PrintChar
stayed in `config/nonmatching.csv`.
