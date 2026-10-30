# A local the DWARF gives a constant was initialised, then flipped in an if

Family: 4.11

**Symptom:** the DWARF lists a local with `DW_AT_const_value` (`locals.py` prints `= const 1`) though the code clearly
picks between two values (a `±0.1f` from a two-entry table with `it lt; addlt`). Our `Sign = cond ? -1 : 1;` builds
the same select, but the earlier select changes what InstCombine and SimplifyCFG see later in the function: in
`CWorld::ProcessVerticalLineSectorList_FillGlobeColPoints` it left an extra `CEntity**` phi (InstCombine's
bitcast-of-phi fold on the list node) and the loop test's compares in the other order, 4 bytes over.

**Try:** the shape the constant says: `int Sign = 1;` at the declaration, then `if (cond) Sign = -1;` (the `-1`
assignment's debug value is lost when SimplifyCFG speculates it, so only the `1` survives as `const_value`). That
matched `ProcessVerticalLineSectorList_FillGlobeColPoints` outright.
