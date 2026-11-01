# A whole loop one tab deeper than the draft: anchor depths on statements that aren't `if`s

Family: 4.11

**Symptom:** some of a function's lines look one tab deeper than the draft's structure, but only some: `if`
conditions seem to sit at the expected depth while assignments in the same block don't, so it looks like an extra
block around a few statements.

**Try:** an `if (` and an `if(` one tab deeper put the condition at the same column, so `if` lines can't tell depths
apart. Use the lines that can: an assignment's `=`, a `x--`, a call's name, a `while`/`for` keyword (the loop's
compare-and-branch takes the keyword's column). In `CStreaming::RequestModelStream` (#65) they put the whole function
after the first `GetNextFileOnCd` inside a block (`while` and `for` at column 3, `ms_bLoadingBigModel = true` and
`ms_numModelsRequested--` at depth 3), i.e. `if (index != -1) { ... }` instead of an early return; the loop body
was never deeper than the loop. The DWARF's local order (first `DBG_VALUE` of each) then fixed the declarations:
`int32 totalSize = 0;`, `bOnHardDrive`/`bCopyToHardDrive = false` and `numIndex = 0` at their declarations (all
listed first, as constants), and `uint32 posn, size;` (size before startPosn). None of it changed the code.
