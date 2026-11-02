# `!p` against `p == NULL` moves a failure path's literal-pool entries

Family: 4.1

**Symptom:** same instructions, same layout, but the GOT entries loaded on an early failure path (frees after a
failed allocation) come right after the entry block's in ours and after everything else in the original's literal
pool (`tools/idiff.py` says 1.000; only `ldr rN, [pc, #...]` offsets differ).

**Try:** spell each pointer test as `p == NULL` rather than `!p`. Pool entries are created in the order SelectionDAG
visits blocks (a reverse post-order, so the false successor of a branch comes first); `!p` is an `icmp ne` plus a
`not`, and InstCombine drops the `not` by swapping the branch's successors, which puts the failure block first.
`RpGeometrySortByMaterial` (`bapipew.cpp`) matched with `((normalsSrc == NULL) || (normalsDest == NULL))`,
`(posSrc == NULL) || ...` and `if ((vertexMap == NULL) || (newGeom == NULL))`; the line table confirms the second:
its `||` is at column 29, which only the parenthesised `== NULL` form gives. Same mechanism as the
`openglSkinAllInOneAtomicInstanceCB` row (`reinstance == FALSE`).
