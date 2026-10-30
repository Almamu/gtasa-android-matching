# A fence read before a local's declaration shares its stack slot

Family: 4.9

**Symptom:** A loop body loads a save-buffer fence (the inlined `ReadDataFence`'s `short`) and then a struct local;
the original reads both into the same stack slot (`mov r0, sp` for both) and has a smaller frame, ours gives the fence
its own slot (`sub.w r0, r7, #0x12`).

**Try:** Declare the local after the fence read, not before it: clang 5 starts a local's lifetime at its declaration,
so a local declared first overlaps the fence's and stack colouring can't merge them. Both are on one line in the
original's line table (a load macro), so the order isn't contradicted. `CAudioEngine::Load` (`mission_settings`)
and the task `CreateTask`s (`savegame_overlay.cpp`).

**Also:** In a function with a stack protector, the first local's position decides the prologue: declared before the
first fence test, its lifetime start chains the `UseDataFence` load after the stack-guard store (guard loaded first,
then `cbz`); declared after the fence test (fence, declaration, load), the original's order comes out (the fence
loaded first, the guard store between `cmp` and `beq`). `CTask::CreateTask`, `CTaskComplexPartnerChat::CreateTask`,
`CTaskSimpleRunNamedAnim::CreateTask`. Locals with constructors (`CPointRoute`) need the same order.
