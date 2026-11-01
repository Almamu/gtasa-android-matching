# Inlined copies swap two loop increments; the out-of-line copy matches

Family: 4.5

**Symptom:** a small token helper matches out of line, but where it's inlined twice in a row (the second call scans
the first one's static buffer) the copy loop's two `adds` come out in the other order (ours `adds r2, #1; adds r5,
#1`, the original the pointer first). The original's line table gives the pointer's increment the loop's `while`
line and a row of its own one line above the counter's (`94:4`, `95:6`).

**Try:** read those columns as statements: `s++;` (the `++` at the statement's second column) and `len++;` in the
loop body, i.e. a loop that steps a pointer and a count together, `while (!charIsSeparator(*s)) { s++; len++; }`,
copying from the token's start, instead of indexing `s[len]`. Both give the same out-of-line code; only the inlined
copies, where LSR makes a pointer IV for the buffer store, show the order (`findDataNextToken` and
`findDataStringEOL` in nv_syscaps.cpp, whose locals `s`/`d` the DWARF lists, #32).
