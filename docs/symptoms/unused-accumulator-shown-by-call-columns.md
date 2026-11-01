# An unused local with `DW_AT_const_value 0`: an accumulator the calls' columns show

Family: 4.11

**Symptom:** the DWARF lists locals that are `DW_AT_const_value 0` and never seem used, and calls whose line-table
column sits a fixed number of columns right of where the statement starts at its depth (a plain call at depth 1
takes column 2; these take 10, 11, 15...).

**Try:** an accumulator: `size += RwStreamRead(...)`. The prefix's length gives the variable (`size += ` is 8
columns, `animSize += ` 12). The sums are never read, so the adds are deleted early and their `dbg.value`s go with
them: only the `= 0` survives, as the constant. Where the `= 0` stands sets the locals' order in the DWARF (the order
of their first `DBG_VALUE`s): in `CAnimManager::LoadAnimFile` `size = 0` before the first read and `animSize = 0`
per animation, after `bLoadThisAnimCompressed`'s assignment, give the original's order, which initialising both on
their declaration line doesn't. No code changes.
