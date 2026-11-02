# A line-0 row's column is the previous row's

Family: 4.11

**Symptom:** `tools/lines.py --cols` shows rows like `file:0:66` right after a row at column 66, and it's tempting to
read the column as evidence (an operator at column 66 for the line-0 code too).

**Try:** ignore the column of a line-0 row. LLVM 5's `DwarfDebug::beginInstruction` (in
`build/clang-r15c-src/llvm/lib/CodeGen/AsmPrinter/DwarfDebug.cpp`) writes a line-0 row for an instruction with no
location only at the top of a block or after a label, and gives it the column of the last row with a real line "to
save space". In the middle of a block, an instruction with no location adds no row at all, so it shows up under the
previous row's line. Seen in `GetCurrentCJMood` (#533): the voice compares SimplifyCFG built are at `0:66`, the
column of the first compare's `||`.
