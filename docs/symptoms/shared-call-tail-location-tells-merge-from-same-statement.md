# A shared call tail's line says whether it was merged or is one statement

Family: 4.11

**Symptom:** several paths end in one `vmov r0, s0; blx f` (or any shared tail) and ours shares a different subset of
them, or the same subset with other instructions. Source spellings of the paths change nothing.

**Try:** read the shared instructions' rows in `tools/lines.py --cols` before rewriting the paths. BranchFolder's tail
merging gives each merged instruction `DILocation::getMergedLocation` of all the copies, which in this compiler is the
location if every copy had the same line and column and otherwise none (a line-0 row). So a shared instruction that
keeps a real line was never merged with code from another statement: every path that reaches it runs that
statement's own code (the same IR block, or a clone of it), not a separate call that BranchFolder folded in, while a
line-0 one is a merge of different statements. Also, this compiler's SimplifyCFG never sinks a call with no result
(`canSinkInstructions` requires one use for anything but a store), so shared tails of `void` calls are always
machine-level merges. `CPostEffects::Render`'s SpeedFX: the original's `vmov r0, s0` at 2830:4 (the manual-speed
else) is also run by the fFwdSpeed path and only the `blx` is line 0 (merged with the Magnitude path's), so the
fFwdSpeed path doesn't make its own `SpeedFX` call; ours does, and its shared `vmov`/`blx` are line 0.
