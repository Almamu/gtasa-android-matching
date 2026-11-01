# `cmp #0; bne` from a constant dbg.value at the end of the test's block

Family: 4.11

**Symptom:** one copy of a test is `cmp rN, #0; bne` in the original and `cbnz` in ours, while other copies of the
same test (another case of the switch, the other copy of a jump-threaded or peeled loop body) are `cbnz` in both.
In `CAnimManager::LoadAnimFile` only case 4 of the first-node copy of the ANP3 switch has it.

**Try:** a constant (or argument) `dbg.value` as the last non-terminator of that block in the IR. Its SDNode order
is the branch's, so `EmitSchedule` puts the `DBG_VALUE` after the first node with that order, the compare, and
before the branch, which stops the constant-island pass forming `cbz`. A `dbg.value` of an instruction can't do this:
CodeGenPrepare's `placeDbgValues` moves those right after their definitions before instruction selection, so only
constants and arguments stay where they are (an argument's one dangles, `cbz-blocked-by-a-dangling-dbg-value.md`).
Confirm with IR surgery: insert e.g. `call void @llvm.dbg.value(metadata i8 0, i64 0, metadata !VAR, metadata !EXPR)`
just before that block's `br` in the optimised IR (drop the `uselistorder` lines for `@llvm.dbg.value` and `i64 0`),
compile with `-Xclang -disable-llvm-passes`. Then look for the source of a constant there: an inlined call with a
constant argument whose code was merged away (in LoadAnimFile, probably the `SetCompressed(true)` of an if/else whose
`false` twin is the one the DWARF keeps, with `constu 0` as its parameter); the source shape is still unknown.

Update (2026-11-01): `bFirstNode = false;` right after case 4's `RwStreamRead` reproduces it in `LoadAnimFile` (no
code, the DWARF stays the same) and is in `src/` as a FAKEMATCH (cleanup #1085): the `dbg.value` sits at the end of
both copies of the case, but only the peeled copy gets the `DBG_VALUE` between the compare and the branch (in the
other the spill reload of the tested value comes after it). The same statement at the end of the loop body, after or
before the switch, or before case 4's `break` doesn't do it; in every case it changes the peeling. The original's
statement is still unknown.
