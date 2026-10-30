# A function inlined into a caller that calls it in the original

Family: 4.4

**Symptom:** a caller is much longer than the original because it inlines a function the original calls, while the
callee itself matches or nearly does (`NVEventAppMain` inlined `AND_FileUpdate`: 1720 bytes against 1520). The
callee's call to another function may have line 0 in the original, a sign that two copies were merged late.

**Try:** measure the callee's inline cost: `-Rpass=inline -Rpass-missed=inline` and lower `-mllvm
-inline-threshold=N` until the "too costly (cost=X)" remark appears (the default is 225). Then look for the shape
that costs more without changing the code: `AND_FileUpdate` matched, and stopped being inlined, with the first
file's `UpdateRead` called once before a `while ((curFile = curFile->nextAsyncFile))` loop instead of a `do`/`while`.
The two calls cost 225 exactly; LLVM 5's late SimplifyCFG merges them into the one call with line 0.
