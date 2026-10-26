**Symptom:** a store to a struct field happens before the loads of an indirect callee in ours (`str r0, [r4, #0x10]`
right after the `adds`), while the original loads the function pointer through the globals first and stores just
before the call; the DWARF gives the store and the call the same line.

**Try:** write the update inside the call's argument instead of as its own statement:
`RwRealloc(freeBlocks, sizeof(rxHeapFreeBlock) * (heap->entriesAlloced += 32), 0)` in `HeapFreeBlocksNewEntry`
(`p2heap.cpp`).
