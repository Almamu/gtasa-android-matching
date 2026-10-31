# A clean-up call inlined at a line after the function's error blocks: a goto

Family: 4.2

**Symptom:** a long function whose failure paths all reach one inlined clean-up (`LockPipelineExpandData`) that the
DWARF puts at a line after the parameter checks' `RWERROR` blocks at the end of the function, and whose success
paths share a `pipeline->locked = FALSE; return pipeline;` row one level in.

**Try:** `goto failed;` from each failure (`if (!ReallocAndFixupSuperBlock(...)) { goto failed; }`, after the
termination loop), the success falling out to the shared statement, then the error `else` blocks and `return NULL;`,
then `failed: LockPipelineExpandData(pipeline, pipeline); return NULL;`. `RxLockedPipeUnlock`
(`wip/RWMBR/SDK/src/pipe/p2/p2define.cpp`) follows that now (still 16 bytes long, registers).
