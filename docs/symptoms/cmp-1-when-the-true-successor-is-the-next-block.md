# `cmp rN, #1; bne` on a bool call result: the true successor is the next block

Family: 4.2

**Symptom:** a branch on a `bool` returned by a call is `cmp r0, #1; bne` in one build and `cbz r0` (or
`cmp r0, #0; beq`) in the other, everything else the same. No `xor` or `== true` is in the IR.

**Try:** reorder the blocks in the source, not the condition. SelectionDAG lays out blocks in IR order, and when a
conditional branch's *true* successor is the next block it inverts the condition with an `xor cond, 1`
(`SelectionDAGBuilder.cpp:1883` in `build/clang-r15c-src`), which the DAG combiner turns into `setne cond, 1`:
`cmp #1`. So the shape that decides it is which block the source puts right after the test. `CStreaming::
StreamOneNewCar` (#65): the last taxi test's true block (the store to `LastLoadedTaxi`) comes next in the original,
as `if (TaxiToLoad != -1) { MI = TaxiToLoad; LastLoadedTaxi = TaxiToLoad; }` inside the `HasModelLoaded` block
(the store's column puts it at depth 5) followed by `if (MI < 0) { Group = ...; }`; the draft's `if (TaxiToLoad ==
-1) ... else ...` after the block gave `cbz`. `CStreaming::DeleteRwObjectsInSectorList`: the reverse, ours had
`cmp #1` with `if (x < 0 || Lives(...)) { if (!flags) DeleteRwObject(); }`; the original's
`if (flags) continue; DeleteRwObject();` (the call at depth 3, three lines below the test) gives `cbz`.
