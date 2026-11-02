# A merged store's join placed by a return inside the block

Family: 4.2

**Symptom:** both arms of an `if`/`else` end in a store to the same field with no line row of its own (InstCombine's
`storemerge`, a phi'd value), and in the original each arm keeps its own copy (`it ne; strne ...; str r1, [...]; b`),
where ours shares one store block: an inner `if (p) p->x = y;` of one arm isn't if-converted (`cbz` and a tail
duplicated copy of the store, 2 bytes short). In ours the join holding the merged store is the cleanup block at the
end of the function (the scope's other paths `return`), BranchFolder moves it after the arm that is first among its
predecessors in ISel's RPO order, and tail duplication then leaves that arm falling into it.

**Try:** an explicit `return` at the end of the block that holds both arms (`return memory;` after the `if`/`else`):
the join then stays right after the second arm in the IR, so it falls through from that arm's inner `if`, and the
other arm gets the copy. `memory = newMem;` in place of the other path's `return newMem;` did the same.
`_rwResHeapRealloc` (resmem.cpp, #1248) matched this way; the merge itself needs the store to be each arm's last
statement. To find where the join has to be, move the block in the optimised IR (`-S -emit-llvm` with
`tools/cc-debug.sh`, then `--c f.ll -Xclang -disable-llvm-passes`) before trying sources.
